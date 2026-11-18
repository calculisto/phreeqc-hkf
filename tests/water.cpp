// Phase 2 tests: the water models of CALCULISTO_WATER_MODEL (doc/plan.md,
// "IAPWS water", "Keywords" and "Validity ranges").
//
// 1. water.h against reference values of the IAPWS releases.
// 2. The hooks, through PHREEQC runs: the values PHREEQC uses (rho_0, eps_r,
//    DH_A, ...) against water.h and PHREEQC's formulas, and against PHREEQC's
//    own fits within their range.
// 3. The saturation pressure of solutions, the log K of H2O(g), the choice
//    of models, the warnings, and LLNL-type databases.
//
// Usage: test_water DATABASE_DIRECTORY

#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#include "access.h"
#include "water.h"

using calculisto::phreeqc::access;
namespace water = calculisto::phreeqc::water;

namespace
{
    int failures = 0;
    constexpr double atm = 101325.;

    void
    check (bool condition, const std::string& what)
    {
        std::cout << (condition ? "ok:     " : "FAILED: ") << what << '\n';
        if (!condition)
            ++failures;
    }

    // |a - b| <= tolerance * |b|
    void
    check_close (double a, double b, double tolerance, const std::string& what)
    {
        const bool ok = std::fabs (a - b) <= tolerance * std::fabs (b);
        std::ostringstream text;
        text.precision (10);
        text << what << " (" << a << " vs " << b << ", relative tolerance "
             << tolerance << ")";
        check (ok, text.str ());
    }

    std::string
    read_file (const std::string& path)
    {
        std::ifstream file (path);
        std::ostringstream text;
        text << file.rdbuf ();
        return text.str ();
    }

    // A Phreeqc instance with a database loaded, whose messages are kept in
    // messages (PHRQ_io deletes the stream it is given).
    struct instance
    {
        std::unique_ptr<Phreeqc> p = std::make_unique<Phreeqc> ();
        std::ostringstream* messages = new std::ostringstream;

        explicit instance (const std::string& database)
        {
            p->Get_phrq_io ()->Set_output_ostream (messages);
            p->Get_phrq_io ()->Set_error_ostream (messages);
            p->Get_phrq_io ()->Set_log_ostream (messages);
            p->Get_phrq_io ()->Set_screen_on (false);
            p->do_initialize ();
            p->Get_phrq_io ()->push_istream (new std::istringstream (database));
            check (p->read_database () == 0, "database loaded");
            p->Get_phrq_io ()->clear_istream ();
        }

        // Runs input; returns the number of errors. The messages are cleared
        // first.
        int
        run (const std::string& input)
        {
            messages->str ("");
            p->Get_phrq_io ()->push_istream (new std::istringstream (input));
            const int errors = p->run_simulations ();
            p->Get_phrq_io ()->clear_istream ();
            return errors;
        }

        int
        count (const std::string& text) const
        {
            const std::string s = messages->str ();
            int n = 0;
            for (auto i = s.find (text); i != std::string::npos;
                 i = s.find (text, i + 1))
                ++n;
            return n;
        }

        Phreeqc& operator* () { return *p; }
    };

    std::string
    solution (double tc, double pa, const std::string& extra = "")
    {
        return "SOLUTION 1\n    temp " + std::to_string (tc) + "\n    pressure "
            + std::to_string (pa) + "\n" + extra + "END\n";
    }

    // The quantities derived from the dielectric constant, with the formulas
    // of Phreeqc::calc_dielectrics (independently of the hooks).
    struct derived
    {
        double DH_A, DH_B, DH_Av, QBrn;
    };

    derived
    derive (double T, double rho, double d_rho_d_p, double eps,
        double d_eps_d_p)
    {
        const double e2_DkT = 1.671008e-3 / (eps * T);
        const double B = std::sqrt (8 * pi * AVOGADRO * e2_DkT * rho / 1e3 / 1e3);
        const double kappa = d_rho_d_p / rho * atm;
        return { B * e2_DkT / (2. * std::log (10.)), B / 1e8,
            B * e2_DkT * R_LITER_ATM * 1e3 * T
                * (d_eps_d_p * atm / eps - kappa / 3.),
            d_eps_d_p * 1e5 / eps / eps * 41.84004 };
    }

    // Part 1: water.h against IAPWS reference values.
    void
    test_water_h ()
    {
        std::cout << "-- water.h\n";
        // IAPWS-95 (R6-95(2018)), Table 8: saturation.
        struct { double T, p, rho_l, rho_v; } sat[] = {
            { 275., 0.698451167e3, 999.887406, 0.00550664919 },
            { 450., 0.932203564e6, 890.341250, 4.81200360 },
            { 625., 0.169082693e8, 567.090385, 118.290280 },
        };
        for (const auto& s : sat)
        {
            const auto r = water::saturation (s.T);
            const std::string at = " at " + std::to_string (s.T) + " K";
            check_close (r.pressure, s.p, 1e-7, "saturation pressure" + at);
            check_close (r.liquid_density, s.rho_l, 1e-7, "saturated liquid" + at);
            check_close (r.vapor_density, s.rho_v, 1e-6, "saturated vapor" + at);
        }
        // IAPWS-95, Table 7: rho = 996.556 kg/m3 at 300 K gives 0.0992418352 MPa.
        check_close (water::density (300., 0.0992418352e6, nullptr), 996.556,
            1e-8, "IAPWS-95 density at 300 K");
        // R8-97: about 78.41 at 25 C and 0.101325 MPa.
        {
            const double rho = water::density (298.15, atm, nullptr);
            const auto d = water::dielectric_iapws (298.15, rho,
                water::d_density_d_pressure (298.15, rho));
            check_close (d.eps, 78.41, 2e-4, "R8-97 at 25 C, 1 atm");
        }
        // Saturation pressure of a solution: Raoult's law at aw close to 1,
        // and below it otherwise (non-ideal vapor).
        {
            const auto pure = water::saturation (373.15);
            check_close (water::solution_saturation_pressure (373.15, 0.999, pure),
                0.999 * pure.pressure, 1e-4, "aw = 0.999 at 100 C: Raoult");
            const auto pure2 = water::saturation (473.15);
            const double p = water::solution_saturation_pressure (473.15, 0.8, pure2);
            check (p < 0.8 * pure2.pressure && p > 0.75 * pure2.pressure,
                "aw = 0.8 at 200 C: slightly below Raoult's law");
        }
        // Metastable liquid below the saturation pressure, and no liquid
        // beyond the spinodal.
        {
            const auto pure = water::saturation (423.15);
            const double rho = water::density (423.15, 0.2 * pure.pressure, &pure);
            check (rho > 900., "metastable liquid at 150 C, 0.2 psat");
            bool thrown = false;
            try
            {
                const auto near = water::saturation (645.);
                water::solution_saturation_pressure (645., 0.2, near);
            }
            catch (const water::failure_e&)
            {
                thrown = true;
            }
            check (thrown, "no liquid at 645 K for aw = 0.2 (spinodal)");
            // Close to the critical point: the root is found between the
            // spinodal and the saturation pressure (the linearized estimate,
            // P_sat - P = -RT ln aw / (v_v - v_l), gives 0.969 psat at
            // 360 C for aw = 0.99), and different water activities give
            // different results.
            const auto s360 = water::saturation (633.15);
            const double p99 = water::solution_saturation_pressure (633.15, 0.99, s360);
            check (p99 / s360.pressure > 0.965 && p99 / s360.pressure < 0.975,
                "aw = 0.99 at 360 C: 0.97 psat");
            const double p999 = water::solution_saturation_pressure (633.15, 0.999, s360);
            check (p999 > p99 && p999 < s360.pressure, "aw = 0.999 at 360 C: between");
            thrown = false;
            try
            {
                water::solution_saturation_pressure (633.15, 0.9, s360);
            }
            catch (const water::failure_e&)
            {
                thrown = true;
            }
            check (thrown, "no liquid at 360 C for aw = 0.9 (spinodal)");
        }
        // Log K of H2O(g) at 25 C: phreeqc.dat gives 1.506.
        {
            const auto pure = water::saturation (298.15);
            check_close (water::log_k_h2o_gas (298.15, atm, &pure), 1.506,
                3e-3, "log K of H2O(g) at 25 C");
        }
    }

    // Part 2: the hooks, against water.h and PHREEQC's fits.
    void
    test_hooks (const std::string& database)
    {
        std::cout << "-- hooks, -eos iapws95 (with -dielectric iapws)\n";
        instance original (database), iapws (database);
        iapws.run ("CALCULISTO_WATER_MODEL\n    -eos iapws95\nEND\n");
        struct { double tc, pa; } states[] = {
            { 25., 1. }, { 100., 1. }, { 150., 1. }, { 200., 1. },
            { 300., 1. }, { 25., 500. }, { 300., 500. },
        };
        for (const auto& s : states)
        {
            const std::string at = " at " + std::to_string (s.tc) + " C, "
                + std::to_string (s.pa) + " atm";
            check (iapws.run (solution (s.tc, s.pa)) == 0, "run" + at);
            check (original.run (solution (s.tc, s.pa)) == 0, "original run" + at);
            Phreeqc& p = *iapws;
            const double T = s.tc + 273.15;
            const double P = access::patm_x (p) * atm;
            // The pressure is raised to the saturation pressure (pure water).
            const auto sat = water::saturation (T);
            check_close (P, std::max (s.pa * atm, sat.pressure), 1e-4,
                "pressure" + at);
            const double rho = water::density (T, P, &sat);
            const double d_rho_d_p = water::d_density_d_pressure (T, rho);
            check_close (access::rho_0 (p) * 1e3, rho, 1e-12, "rho_0" + at);
            check_close (access::kappa_0 (p), d_rho_d_p / rho * atm, 1e-12,
                "kappa_0" + at);
            const auto d = water::dielectric_iapws (T, rho, d_rho_d_p);
            check_close (access::eps_r (p), d.eps, 1e-12, "eps_r" + at);
            const auto x = derive (T, rho, d_rho_d_p, d.eps, d.d_eps_d_pressure);
            check_close (access::DH_A (p), x.DH_A, 1e-10, "DH_A" + at);
            check_close (access::DH_B (p), x.DH_B, 1e-10, "DH_B" + at);
            check_close (access::DH_Av (p), x.DH_Av, 1e-10, "DH_Av" + at);
            check_close (access::QBrn (p), x.QBrn, 1e-10, "QBrn" + at);
            // Against PHREEQC's fits, within their range.
            Phreeqc& o = *original;
            check_close (access::rho_0 (p), access::rho_0 (o), 1e-3,
                "rho_0 against PHREEQC's fit" + at);
            check_close (access::eps_r (p), access::eps_r (o), 1e-2,
                "eps_r against PHREEQC's fit" + at);
            check_close (access::DH_A (p), access::DH_A (o), 1e-2,
                "DH_A against PHREEQC's fit" + at);
            // Log K of H2O(g) from IAPWS-95.
            check_close (p.calc_logk_p ("H2O(g)"),
                water::log_k_h2o_gas (T, P, &sat), 1e-12, "log K of H2O(g)" + at);
            check (std::fabs (p.calc_logk_p ("H2O(g)") - o.calc_logk_p ("H2O(g)"))
                < 0.02, "log K of H2O(g) against phreeqc.dat" + at);
            check (iapws.count ("WARNING") == 0, "no warning" + at);
        }

        std::cout << "-- saturation pressure of a brine\n";
        {
            check (iapws.run (solution (200., 1., "    units mol/kgw\n    Na 6\n"
                "    Cl 6\n")) == 0, "6 mol/kgw NaCl at 200 C");
            Phreeqc& p = *iapws;
            const double T = 473.15;
            const double aw = access::ah2o_x (p);
            const double expected = water::solution_saturation_pressure (T, aw,
                water::saturation (T));
            check (aw < 0.85, "water activity below 0.85");
            // The pressure is raised to the saturation pressure computed with
            // the water activity of the previous iteration.
            check_close (access::patm_x (p) * atm, expected, 1e-3,
                "pressure: saturation pressure of the solution");
            check (iapws.count ("metastable liquid water") == 1,
                "metastable warning");
        }

        std::cout << "-- choice of the dielectric model\n";
        {
            instance i (database);
            // -dielectric before -eos: still explicit.
            i.run ("CALCULISTO_WATER_MODEL\n    -dielectric phreeqc\n"
                "    -eos iapws95\nEND\n" + solution (100., 1.));
            check_close (access::eps_r (*i), [&] {
                original.run (solution (100., access::patm_x (*i)));
                return access::eps_r (*original);
            } (), 1e-12, "-eos iapws95 -dielectric phreeqc: PHREEQC's eps_r");
            // A later block with -eos only resets the dielectric model.
            i.run ("CALCULISTO_WATER_MODEL\n    -eos iapws95\nEND\n"
                + solution (100., 1.));
            const double T = 373.15, P = access::patm_x (*i) * atm;
            const auto sat = water::saturation (T);
            const double rho = water::density (T, P, &sat);
            check_close (access::eps_r (*i), water::dielectric_iapws (T, rho,
                water::d_density_d_pressure (T, rho)).eps, 1e-12,
                "-eos iapws95 alone: IAPWS dielectric constant");
            // -eos phreeqc -dielectric iapws: R8-97 with PHREEQC's density.
            i.run ("CALCULISTO_WATER_MODEL\n    -eos phreeqc\n"
                "    -dielectric iapws\nEND\n" + solution (100., 1.));
            original.run (solution (100., 1.));
            check_close (access::rho_0 (*i), access::rho_0 (*original), 1e-12,
                "-eos phreeqc -dielectric iapws: PHREEQC's density");
            const double rho_p = access::rho_0 (*original) * 1e3;
            const double d_rho_p = rho_p * access::kappa_0 (*original) / atm;
            check_close (access::eps_r (*i), water::dielectric_iapws (T, rho_p,
                d_rho_p).eps, 1e-12, "-eos phreeqc -dielectric iapws: R8-97");
            // Back to PHREEQC's models: identical to the original.
            i.run ("CALCULISTO_WATER_MODEL\n    -eos phreeqc\nEND\n"
                + solution (100., 1.));
            check (access::rho_0 (*i) == access::rho_0 (*original)
                && access::eps_r (*i) == access::eps_r (*original)
                && access::DH_Av (*i) == access::DH_Av (*original),
                "-eos phreeqc again: identical to the original");
            // The other dielectric models run.
            check (i.run ("CALCULISTO_WATER_MODEL\n    -eos iapws95\n"
                "    -dielectric uematsu_1980\nEND\n" + solution (100., 1.)) == 0
                && access::eps_r (*i) > 50. && access::eps_r (*i) < 60.,
                "uematsu_1980 at 100 C");
            check (i.run ("CALCULISTO_WATER_MODEL\n    -dielectric "
                "sverjensky_2014\nEND\n" + solution (100., 1.)) == 0
                && access::eps_r (*i) > 45. && access::eps_r (*i) < 65.,
                "sverjensky_2014 at 100 C");
            check (i.count ("Sverjensky et al. (2014)") == 1,
                "sverjensky_2014 below 1 kbar: warning");
        }
    }

    // Part 3: warnings and LLNL-type databases.
    void
    test_warnings (const std::string& phreeqc_dat, const std::string& llnl_dat)
    {
        std::cout << "-- warnings\n";
        // Each case in its own instance: a run that does not converge stops
        // the following ones. Above the critical temperature, the state must
        // be dense enough for PHREEQC's aqueous model to converge.
        const std::string iapws = "CALCULISTO_WATER_MODEL\n    -eos iapws95\nEND\n";
        {
            instance i (phreeqc_dat);
            check (i.run (iapws + "SOLUTION 1\n    temp 400\n    pressure 1000\n"
                "SOLUTION 2\n    temp 410\n    pressure 1000\nEND\n") == 0,
                "supercritical: runs");
            check (i.count ("above the critical temperature") == 1,
                "supercritical: warning, once per simulation");
            i.run (solution (400., 1000.));
            check (i.count ("above the critical temperature") == 1,
                "supercritical: warning again in the next simulation");
        }
        {
            instance i (phreeqc_dat);
            i.run (iapws + solution (25., 11000.));
            check (i.count ("Pressure above the validity range of IAPWS-95") == 1,
                "above 1000 MPa: warning");
        }
        {
            instance i (phreeqc_dat);
            i.run ("CALCULISTO_WATER_MODEL\n    -eos iapws95\n    -dielectric "
                "phreeqc\nEND\n" + solution (360., 500.));
            check (i.count ("Bradley and Pitzer") == 1,
                "PHREEQC's dielectric constant above 350 C: warning");
        }

        std::cout << "-- LLNL-type database\n";
        instance l (llnl_dat);
        check (l.run (solution (310., 1.)) != 0,
            "without the extension: error beyond the B-dot tables");
        instance m (llnl_dat);
        check (m.run ("CALCULISTO_WATER_MODEL\n    -eos iapws95\nEND\n"
            + solution (25., 1.)) == 0, "IAPWS-95 with llnl.dat");
        check_close (access::rho_0 (*m), 0.99705, 1e-4,
            "physical density with llnl.dat (not the placeholder 1)");
        check (access::eps_r (*m) > 78. && access::eps_r (*m) < 79.,
            "physical dielectric constant with llnl.dat");
        check (m.run (solution (310., 1.)) == 0,
            "with the extension: no error beyond the B-dot tables");
        check (m.count ("LLNL_AQUEOUS_MODEL_PARAMETERS tables") == 1,
            "with the extension: warning beyond the B-dot tables");
    }
} // namespace

int
main (int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: test_water DATABASE_DIRECTORY\n";
        return 2;
    }
    const std::string dir = argv[1];
    try
    {
        test_water_h ();
        test_hooks (read_file (dir + "/phreeqc.dat"));
        test_warnings (read_file (dir + "/phreeqc.dat"),
            read_file (dir + "/llnl.dat"));
    }
    catch (const std::exception& x)
    {
        std::cout << "FAILED: exception: " << x.what () << '\n';
        ++failures;
    }
    std::cout << (failures ? "FAILED\n" : "PASSED\n");
    return failures ? 1 : 0;
}
