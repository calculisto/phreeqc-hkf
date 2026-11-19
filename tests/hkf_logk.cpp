// Phase 3 tests: log K of PHREEQC's reactions from the HKF data (doc/plan.md,
// "Computing log K with HKF").
//
// phreeqc.dat's reactions, with HKF data from SUPCRT92 (-supcrt) for the
// species and phases of a few reactions, are compared with the log K that
// SUPCRT92 itself computes (SUPCRT92 1.1 built from its original sources,
// reactions written with SUPCRT92's names). The tolerances allow for the
// different water models (IAPWS-95 and R8-97 here; Haar-Gallagher-Kell and
// Johnson-Norton in SUPCRT92; see hkf's doc/models.md): 0.005 up to 100 C
// at low pressure (0.03 at 500 and 2000 bar), 0.15 up to 300 C, 0.35 at 400
// and 500 C.
//
// Also: the reference values of water (entry H2O), the fallback to PHREEQC's
// log K for reactions without HKF data, the pressure dependence of log K
// within a simulation, and the equilibrium and saturation indices using the
// same log K. Input errors are tested by bad_input.sh.
//
// Usage: test_hkf_logk DATABASE

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "access.h"
#include "harness.h"

using calculisto::phreeqc::access;
using namespace calculisto::phreeqc::tests;

namespace
{
    // HKF data from SUPCRT92 for phreeqc.dat's carbonate system, water,
    // O2 and H2, with SUPCRT92's convention for water.
    const std::string hkf_blocks = R"(
CALCULISTO_WATER_MODEL
    -eos iapws95
CALCULISTO_HKF_SPECIES
H2O
    -supcrt H2O
Ca+2
    -supcrt Ca+2
CO3-2
    -supcrt CO3-2
HCO3-
    -supcrt HCO3-
CO2
    -supcrt CO2,aq
OH-
    -supcrt OH-
O2
    -supcrt O2,aq
H2
    -supcrt H2,aq
CALCULISTO_HKF_PHASES
Calcite
    -supcrt CALCITE
CO2(g)
    -supcrt CARBON-DIOXIDE
)";

    // A nearly pure water solution at T (C) and P (atm), with calcite and
    // CO2(g) in the model (a little Ca and C). The pe is lower than
    // PHREEQC's default of 4: with SUPCRT92's O2, whose log K at high
    // temperature is much higher than phreeqc.dat's (-37.95 against -51.3 at
    // 300 C), pe 4 would make O2 absurdly concentrated.
    std::string
    solution (double T, double P)
    {
        return "SOLUTION 1\n    -temp " + std::to_string (T)
            + "\n    -pressure " + std::to_string (P)
            + "\n    pe -2\n    Ca 1e-3\n    C 1e-3\nEND\n";
    }

    // log K computed by SUPCRT92 at T (C) and P (bar; 0: saturation
    // pressure), for the reactions written with SUPCRT92's names:
    //   calcite  CALCITE = Ca+2 + CO3-2
    //   hco3     HCO3- = CO3-2 + H+
    //   kw       H2O = OH- + H+
    //   co2      CO2,aq + H2O = HCO3- + H+
    //   co2g     CO2,g = CO2,aq            (standard state 1 bar)
    //   o2       2 H2O = O2,aq + 2 H2,g    (= 2 H2O = O2 + 4 H+ + 4 e-)
    //   h2       H2,g = H2,aq              (= 2 H+ + 2 e- = H2)
    struct reference
    {
        double T, P;
        double calcite, hco3, kw, co2, co2g, o2, h2;
    };
    const std::vector<reference> supcrt92 = {
        { 25, 1, -8.480, -10.329, -13.995, -6.345, -1.469, -86.003, -3.105 },
        { 100, 0, -9.309, -10.084, -12.255, -6.388, -1.969, -66.157, -3.098 },
        { 150, 0, -10.100, -10.200, -11.631, -6.724, -2.046, -56.731, -2.977 },
        { 200, 0, -11.049, -10.465, -11.284, -7.197, -2.020, -49.232, -2.810 },
        { 250, 0, -12.197, -10.871, -11.167, -7.787, -1.933, -43.104, -2.613 },
        { 300, 0, -13.679, -11.464, -11.300, -8.528, -1.811, -37.962, -2.384 },
        { 100, 500, -8.862, -9.842, -12.095, -6.192, -2.213, -66.129, -3.290 },
        { 200, 500, -10.524, -10.191, -11.086, -6.983, -2.212, -49.212, -2.971 },
        { 300, 500, -12.696, -10.987, -10.908, -8.167, -1.952, -37.991, -2.535 },
        { 400, 500, -15.244, -12.067, -11.356, -9.842, -1.584, -29.767, -1.956 },
        { 100, 2000, -7.746, -9.205, -11.685, -5.695, -2.904, -66.031, -3.842 },
        { 200, 2000, -9.323, -9.529, -10.629, -6.479, -2.768, -49.126, -3.428 },
        { 300, 2000, -11.017, -10.121, -10.237, -7.506, -2.418, -37.935, -2.955 },
        { 400, 2000, -12.807, -10.856, -10.226, -8.640, -1.999, -29.928, -2.472 },
        { 500, 2000, -14.698, -11.689, -10.475, -9.854, -1.561, -23.861, -1.987 },
    };

    // log10 (1 atm / 1 bar): PHREEQC's gas pressures are in atm.
    const double atm_per_bar = std::log10 (1.01325);

    void
    check_abs (double a, double b, double tolerance, const std::string& what)
    {
        std::ostringstream text;
        text.precision (12);
        text << what << " (" << a << " vs " << b << ", tolerance "
             << tolerance << ")";
        check (std::fabs (a - b) <= tolerance, text.str ());
    }

    void
    test_supcrt92 (const std::string& database)
    {
        std::cout << "-- log K against SUPCRT92\n";
        instance i (database);
        check (i.run (hkf_blocks + "END\n") == 0, "HKF data accepted");
        for (const auto& r : supcrt92)
        {
            // SUPCRT92 uses 1 bar at 25 C; the saturation pressure otherwise
            // (PHREEQC raises 1 atm to the saturation pressure of the
            // solution, nearly that of pure water).
            const double P = r.P == 0 ? 1. : r.P / 1.01325;
            const std::string at = " at " + std::to_string (int (r.T)) + " C, "
                + (r.P == 0 ? std::string ("saturation")
                            : std::to_string (int (r.P)) + " bar");
            if (i.run (solution (r.T, P)) != 0)
            {
                check (false, "solution" + at);
                continue;
            }
            Phreeqc& p = *i;
            const double tolerance = r.T <= 100 ? (r.P <= 1 ? 0.005 : 0.03)
                : r.T <= 300 ? 0.15 : 0.35;
            check_abs (p.calc_logk_p ("Calcite"), r.calcite, tolerance,
                "Calcite" + at);
            check_abs (-p.calc_logk_s ("HCO3-"), r.hco3, tolerance,
                "HCO3- = CO3-2 + H+" + at);
            check_abs (p.calc_logk_s ("OH-"), r.kw, tolerance, "Kw" + at);
            check_abs (p.calc_logk_s ("HCO3-") - p.calc_logk_s ("CO2"), r.co2,
                tolerance, "CO2 + H2O = HCO3- + H+" + at);
            check_abs (p.calc_logk_p ("CO2(g)"), r.co2g + atm_per_bar,
                tolerance, "CO2(g), standard state 1 atm" + at);
            check_abs (p.calc_logk_s ("O2"), r.o2, tolerance,
                "2 H2O = O2 + 4 H+ + 4 e- (electron)" + at);
            check_abs (p.calc_logk_s ("H2"), r.h2, tolerance,
                "2 H+ + 2 e- = H2 (electron)" + at);
        }
    }

    void
    test_water_reference (const std::string& database)
    {
        std::cout << "-- reference values of water\n";
        // Kw at 25 C with SUPCRT92's convention, CODATA's (the default), and
        // CODATA's given explicitly in SI and in SUPCRT92's units.
        const auto kw = [&] (const std::string& water) {
            instance i (database);
            std::string blocks = hkf_blocks;
            blocks.replace (blocks.find ("H2O\n    -supcrt H2O\n"),
                std::string ("H2O\n    -supcrt H2O\n").size (), water);
            check (i.run (blocks + solution (25, 1)) == 0, "accepted");
            return i.p->calc_logk_s ("OH-");
        };
        const double supcrt = kw ("H2O\n    -supcrt H2O\n");
        const double codata = kw ("");
        const double si = kw ("H2O\n    -parameters -237140 -285830 69.95\n");
        const double cal = kw ("H2O\n    -units supcrt92\n    -parameters "
            "-56677.82027 -68315.54493 16.718451\n");
        check_abs (supcrt, -13.995, 0.002, "Kw at 25 C, SUPCRT92's water");
        // G(H2O) of CODATA is 9.2 cal/mol above SUPCRT92's.
        check_abs (supcrt - codata, -9.2 * 4.184 / (8.3145 * 298.15
            * std::log (10.)), 3e-4, "Kw: CODATA against SUPCRT92's water");
        check (codata == si, "CODATA by default, as given in SI");
        check_abs (cal, si, 1e-6, "-units supcrt92 for water: calories");
    }

    void
    test_fallback (const std::string& database)
    {
        std::cout << "-- reactions without HKF data\n";
        // At a pressure above the saturation pressure, so that both
        // instances are at the same T and P. The ionic strength, on which
        // PHREEQC's volume terms depend, differs slightly (by the speciation
        // of carbon): the tolerance, 1e-5, is well below the differences
        // between HKF's and PHREEQC's log K.
        instance hkf (database), original (database);
        check (hkf.run (hkf_blocks + solution (150, 100)) == 0
            && original.run ("CALCULISTO_WATER_MODEL\n    -eos iapws95\n"
                + solution (150, 100)) == 0, "accepted");
        // CaHCO3+ has no SUPCRT92 data; CaCO3 (aq) neither.
        check_abs (hkf.p->calc_logk_s ("CaHCO3+"),
            original.p->calc_logk_s ("CaHCO3+"), 1e-5,
            "species without HKF data (CaHCO3+): PHREEQC's log K");
        check_abs (hkf.p->calc_logk_s ("CaCO3"),
            original.p->calc_logk_s ("CaCO3"), 1e-5,
            "species without HKF data (CaCO3): PHREEQC's log K");
        check_abs (hkf.p->calc_logk_p ("Aragonite"),
            original.p->calc_logk_p ("Aragonite"), 1e-5,
            "phase without HKF data: PHREEQC's log K");
        check (std::fabs (hkf.p->calc_logk_p ("Calcite")
            - original.p->calc_logk_p ("Calcite")) > 1e-3,
            "phase with HKF data: HKF's log K");
    }

    void
    test_consistency (const std::string& database)
    {
        std::cout << "-- equilibrium and pressure\n";
        instance i (database);
        // Equilibrium with calcite at 200 C and 1000 atm, then the pressure
        // raised to 2000 atm within the same simulation (only the pressure
        // changes: log K must still be recomputed).
        check (i.run (hkf_blocks + "SOLUTION 1\n    -temp 200\n    -pressure "
            "1000\n    pH 7 charge\n    Ca 1\n    C 2\nEQUILIBRIUM_PHASES 1\n"
            "    Calcite 0 10\nSAVE SOLUTION 2\nEND\nUSE SOLUTION 2\n"
            "REACTION_PRESSURE 1\n    2000\nEND\n") == 0, "accepted");
        Phreeqc& p = *i;
        LDBLE iap = 0, si = 0;
        p.saturation_index ("Calcite", &iap, &si);
        check_abs (access::patm_x (p), 2000, 1e-9, "pressure 2000 atm");
        instance fresh (database);
        check (fresh.run (hkf_blocks + solution (200, 2000)) == 0, "accepted");
        check_abs (p.calc_logk_s ("OH-"), fresh.p->calc_logk_s ("OH-"), 1e-12,
            "log K after a pressure change: as in a new simulation");
        check_abs (p.calc_logk_p ("Calcite"), fresh.p->calc_logk_p ("Calcite"),
            1e-12, "log K of a phase after a pressure change");

        instance eq (database);
        check (eq.run (hkf_blocks + "SOLUTION 1\n    -temp 200\n    -pressure "
            "1000\n    pH 7 charge\n    Ca 1\n    C 2\nEQUILIBRIUM_PHASES 1\n"
            "    Calcite 0 10\nEND\n") == 0, "accepted");
        eq.p->saturation_index ("Calcite", &iap, &si);
        check_abs (si, 0, 1e-6, "equilibrium with calcite: SI = 0 with "
            "HKF's log K");
        check_abs (iap, eq.p->calc_logk_p ("Calcite"), 1e-6,
            "equilibrium with calcite: IAP = K");
    }
} // namespace

int
main (int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: test_hkf_logk DATABASE\n";
        return 2;
    }
    try
    {
        const std::string database = read_file (argv[1]);
        test_supcrt92 (database);
        test_water_reference (database);
        test_fallback (database);
        test_consistency (database);
    }
    catch (const std::exception& x)
    {
        std::cout << "FAILED: exception: " << x.what () << '\n';
        ++failures;
    }
    return report ();
}
