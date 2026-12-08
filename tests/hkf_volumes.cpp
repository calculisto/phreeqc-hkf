// Phase 4 tests: molar volumes of aqueous species from the HKF data
// (doc/plan.md, "Decisions", molar volumes with HKF, and "calc_vm").
//
// V = V°(HKF) + z^2 A_v sqrt(I) / 2 (extended form with b_Av) + the
// ionic-strength terms vmi1...vmi4, as in PHREEQC; V°(HKF) alone with
// LLNL_AQUEOUS_MODEL_PARAMETERS tables. Checked: V° against the volumes
// computed by SUPCRT92 itself (with tolerances for the different water
// models), the ionic-strength terms, the agreement of the volumes of the
// model (calc_vm, used for the density) with Basic VM (calc_vm0), LLNL-type
// databases, species without HKF data, the warning where SUPCRT92
// computes only the Gibbs energy of charged species, and volumes asked at
// 1 atm above 100 C.
//
// Usage: test_hkf_volumes DATABASE_DIRECTORY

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
        std::string const
    hkf_blocks = R"(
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
)";

    // A solution at T (C) and P (atm), with Ca and C (mmol/kgw) and Cl for
    // the charge balance.
        std::string
    solution (
          double T
        , double P
        , double ca = 1e-3
        , double c = 1e-3
        , double cl = 0
    )
    {
            std::string
        s = "SOLUTION 1\n    -temp " + exact_to_string (T)
            + "\n    -pressure " + exact_to_string (P) + "\n    pe -2\n"
            + "    Ca " + exact_to_string (ca)
            + "\n    C " + exact_to_string (c) + "\n";
        if (cl > 0)
            s += "    Cl " + exact_to_string (cl) + "\n";
        return s + "END\n";
    }

        double
    vm (Phreeqc& p, char const* name)
    {
        return p.calc_vm0 (
              name
            , access::tc_x (p)
            , access::patm_x (p)
            , access::mu_x (p)
        );
    }

        void
    check_abs (double a, double b, double tolerance, std::string const& what)
    {
            std::ostringstream
        text;
        text.precision (10);
        text << what << " (" << a << " vs " << b << ", tolerance "
            << tolerance << ")";
        check (std::fabs (a - b) <= tolerance, text.str ());
    }

    // Standard molal volumes (cm3/mol) computed by SUPCRT92 at T (C) and P
    // (bar; 0: saturation pressure), printed with one decimal.
        struct
    reference
    {
            double
          T
        , P;
            double
          ca
        , co3
        , hco3
        , co2;
    };
        std::vector <reference> const
    supcrt92 = {
          { 25, 1, -18.4, -6.1, 24.2, 32.8 }
        , { 100, 0, -19.6, -11.7, 24.7, 35.6 }
        , { 200, 0, -29.8, -42.9, 13.5, 36.9 }
        , { 300, 0, -71.5, -229.6, -67.5, 38.7 }
        , { 100, 500, -16.2, -7.3, 26.0, 34.2 }
        , { 200, 500, -23.4, -28.3, 18.8, 35.2 }
        , { 300, 500, -50.6, -112.9, -14.1, 36.1 }
        , { 100, 2000, -10.6, -0.1, 28.0, 31.9 }
        , { 300, 2000, -21.7, -32.3, 16.6, 32.7 }
        , { 500, 2000, -39.7, -142.5, -34.2, 34.0 },
    };

        void
    test_supcrt92 (std::string const& database)
    {
        std::cout << "-- V° against SUPCRT92\n";
            instance
        i (database);
        check (i.run (hkf_blocks + "END\n") == 0, "HKF data accepted");
        for (auto const& r : supcrt92)
        {
            // Nearly pure water: the ionic-strength terms are negligible.
                double const
            P = r.P == 0 ? 1. : r.P / 1.01325;
                std::string const
            at = " at " + std::to_string (int (r.T)) + " C, "
                + (r.P == 0
                    ? std::string ("saturation")
                    : std::to_string (int (r.P)) + " bar");
            if (i.run (solution (r.T, P, 1e-6, 1e-6)) != 0)
            {
                check (false, "solution" + at);
                continue;
            }
            // The water models differ (IAPWS-95 and R8-97 here, against
            // Haar-Gallagher-Kell and Johnson-Norton): mostly through the
            // Born function Q, by a few percent, which matters for ions.
                auto const
            tolerance = [] (double V) { return 1 + 0.06 * std::fabs (V); };
            check_abs (vm (*i, "Ca+2"), r.ca, tolerance (r.ca), "V° Ca+2" + at);
            check_abs (
                  vm (*i, "CO3-2")
                , r.co3
                , tolerance (r.co3)
                , "V° CO3-2" + at
            );
            check_abs (
                  vm (*i, "HCO3-")
                , r.hco3
                , tolerance (r.hco3)
                , "V° HCO3-" + at
            );
            check_abs (vm (*i, "CO2"), r.co2, 0.1, "V° CO2" + at);
        }
    }

        void
    test_ionic_strength (std::string const& database)
    {
        std::cout << "-- ionic-strength terms, calc_vm and calc_vm0\n";
        // At 100 C and 100 atm (above the saturation pressure, so that both
        // solutions are at the same T and P, hence the same V°, A_v and B).
            instance
          dilute (database)
        , salty (database);
        check (
              dilute.run (hkf_blocks + solution (100, 100, 1e-6, 1e-6)) == 0
                && salty.run (hkf_blocks + solution (100, 100, 100, 1, 200))
                    == 0
            , "accepted"
        );
            Phreeqc&
        p = *salty;
            double const
          mu = access::mu_x (p)
        , mu0 = access::mu_x (*dilute);
        check (mu > 0.2, "ionic strength above 0.2");
        // The terms of PHREEQC's calc_vm with the species' parameters.
            auto const
        terms = [&] (species const* s, double I) {
                double const
              z2 = s->z * s->z
            , sqrt_I = std::sqrt (I);
                double
            V = s->logk[b_Av] < 1e-5
                ? z2 * 0.5 * access::DH_Av (p) * sqrt_I
                : z2 * 0.5 * access::DH_Av (p) * sqrt_I
                    / (1 + s->logk[b_Av] * access::DH_B (p) * sqrt_I);
                double const
            TK_s = 100 + 45.15;
                double const
            bi = s->logk[vmi1] + s->logk[vmi2] / TK_s
                + s->logk[vmi3] * TK_s;
            V += s->logk[vmi4] == 1.0
                ? bi * I
                : bi * std::pow (I, s->logk[vmi4]);
            return V;
        };
        // Ca+2 has an ion-size parameter b_Av, OH- none (the extended and
        // the limiting forms).
        for (char const* name : { "Ca+2", "OH-" })
        {
                species const*
            s = access::s_search (p, name);
            check_abs (
                  vm (p, name) - vm (*dilute, name)
                , terms (s, mu) - terms (s, mu0)
                , 1e-9
                , "V - V° of " + std::string (name)
                    + ": PHREEQC's ionic-strength terms"
            );
        }
            species const*
        s = access::s_search (p, "Ca+2");
        // The volumes of the model (calc_vm, which the density uses) are
        // those of Basic VM (calc_vm0).
        check_abs (
              s->logk[vm_tc]
            , vm (p, "Ca+2")
            , 1e-9
            , "Ca+2: volume of the model = VM"
        );
        check_abs (
              access::s_search (p, "CO3-2")->logk[vm_tc]
            , vm (p, "CO3-2")
            , 1e-9
            , "CO3-2: volume of the model = VM"
        );
        check_abs (
              access::s_search (p, "CO2")->logk[vm_tc]
            , vm (p, "CO2")
            , 1e-9
            , "CO2: volume of the model = VM"
        );

        // Species without HKF data keep PHREEQC's volume; the ionic
        // strength differs slightly between the two instances.
            instance
        original (database);
        check (
              original.run (
                  "CALCULISTO_WATER_MODEL\n    -eos iapws95\n"
                      + solution (100, 100, 100, 1, 200)
              ) == 0
            , "accepted"
        );
        check_abs (
              vm (p, "CaHCO3+")
            , vm (*original, "CaHCO3+")
            , 1e-3
            , "species without HKF data (CaHCO3+): PHREEQC's volume"
        );
        check_abs (
              vm (p, "Cl-")
            , vm (*original, "Cl-")
            , 1e-3
            , "species without HKF data (Cl-): PHREEQC's volume"
        );
        check (
              std::fabs (vm (p, "Ca+2") - vm (*original, "Ca+2")) > 0.1
            , "species with HKF data: HKF's volume"
        );
        check (
              std::fabs (access::rho_0 (p) - access::rho_0 (*original)) < 1e-12
                && std::fabs (p.calc_dens () - original.p->calc_dens ()) > 1e-6
            , "the solution density changes with the volumes"
        );
    }

        void
    test_llnl (std::string const& database)
    {
        std::cout << "-- LLNL_AQUEOUS_MODEL_PARAMETERS\n";
        // The activity coefficients do not depend on pressure: V = V°.
            std::string const
        blocks = R"(
CALCULISTO_WATER_MODEL
    -eos iapws95
CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt Ca+2
)";
            instance
          dilute (database)
        , salty (database);
        check (
              dilute.run (blocks + solution (100, 100, 1e-6, 1e-6)) == 0
                && salty.run (blocks + solution (100, 100, 100, 1, 200)) == 0
            , "accepted"
        );
            double const
        V = vm (*salty, "Ca+2");
        check (std::fabs (V) > 1, "V of Ca+2 computed");
        check_abs (
              V
            , vm (*dilute, "Ca+2")
            , 1e-9
            , "V = V°, without " "ionic-strength terms"
        );
        check_abs (
              access::s_search (*salty, "Ca+2")->logk[vm_tc]
            , V
            , 1e-9
            , "volume of the model = VM"
        );
    }

        void
    test_warning (std::string const& database)
    {
        std::cout << "-- warning: volumes of charged species above 350 C, "
            "below 1000 bar\n";
            std::string const
        warning = "HKF: volumes of charged species above "
            "350 C below 1000 bar";
            instance
          a (database)
        , b (database);
        a.run (hkf_blocks + solution (400, 493.46, 1e-6, 1e-6));
        b.run (hkf_blocks + solution (300, 493.46, 1e-6, 1e-6));
        check (a.count (warning) == 1, "400 C, 500 bar: warning, once");
        check (b.count (warning) == 0, "300 C, 500 bar: no warning");
    }

    // PHREEQC's specific conductance (calc_SC) asks for volumes at 1 atm
    // (calc_vm0) at the temperature of the solution: at 350 C, there is no
    // liquid water at 1 atm, and the pressure is raised to the saturation
    // pressure.
        void
    test_conductance (std::string const& database)
    {
        std::cout << "-- volumes at 1 atm above 100 C (specific conductance)\n";
            instance
        i (database);
        check (
              i.run (hkf_blocks + solution (350, 1, 1, 1, 0)) == 0
            , "350 C: the specific conductance is computed"
        );
        check (
              std::isfinite (i.p->calc_SC ()) && i.p->calc_SC () > 0
            , "350 C: specific conductance positive"
        );
    }
} // namespace

    int
main (int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: test_hkf_volumes DATABASE_DIRECTORY\n";
        return 2;
    }
    try
    {
            std::string const
        directory = argv[1];
            std::string const
        phreeqc_dat = read_file (directory + "/phreeqc.dat");
        test_supcrt92 (phreeqc_dat);
        test_ionic_strength (phreeqc_dat);
        test_llnl (read_file (directory + "/llnl.dat"));
        test_warning (phreeqc_dat);
        test_conductance (phreeqc_dat);
    }
    catch (std::exception const& x)
    {
        std::cout << "FAILED: exception: " << x.what () << '\n';
        ++failures;
    }
    return report ();
}
