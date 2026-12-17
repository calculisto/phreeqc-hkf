// Tests of the activity model helgeson_nacl (CALCULISTO_ACTIVITY_MODEL): the
// model of Helgeson, Kirkham and Flowers (1981), revised by Oelkers and
// Helgeson (1990), for NaCl-dominated solutions (doc/plan.md, "Activity
// model").
//
// - b_γ of NaCl against Table A-2 of Oelkers and Helgeson (1990), with the
//   dielectric constant of Johnson and Norton (1991) (as SUPCRT92), and å;
// - the mean activity coefficient of NaCl at 25 °C against Pitzer et al.
//   (1984);
// - the activity coefficients PHREEQC uses against the formula;
// - -model database restores PHREEQC's activity coefficients;
// - the warnings (on the composition: of the converged solution only; on
//   the starting point when a calculation fails to converge), and
//   the incompatibility with the Pitzer model.
//
// Usage: test_activity DATABASE_DIRECTORY HKF_DAT (database/hkf.dat)

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "access.h"
#include "harness.h"
#include "hkf_logk.h"
#include "water.h"

    using calculisto::phreeqc::access;
    using namespace calculisto::phreeqc::tests;
    namespace
water = calculisto::phreeqc::water;
    namespace
hkf_logk = calculisto::phreeqc::hkf_logk;

namespace
{
        std::string const
    blocks = R"(
CALCULISTO_WATER_MODEL
    -eos iapws95
CALCULISTO_ACTIVITY_MODEL
    -model helgeson_nacl
)";

    // A solution of NaCl (or other salts), in mol/kgw.
        std::string
    solution (std::string const& composition, double T = 25, double P = 1)
    {
        return "SOLUTION 1\n    -units mol/kgw\n    -temp "
            + exact_to_string (T) + "\n    -pressure " + exact_to_string (P)
            + "\n    pH 7\n    pe -2\n" + composition + "END\n";
    }

        species*
    find (Phreeqc& p, char const* name)
    {
        return access::s_search (p, name);
    }

        void
    test_b_gamma ()
    {
        std::cout << "-- b_γ of NaCl against Oelkers and Helgeson (1990), "
            "Table A-2\n";
        // T (C), P (bar; 0: saturation, 1 bar below 100 C), b_γ (kg/mol).
            struct
        point
        {
                double
              T
            , P
            , b;
        };
            std::vector <point> const
        table = {
              { 0, 0, .041 }
            , { 25, 0, .064 }
            , { 100, 0, .076 }
            , { 200, 0, .046 }
            , { 300, 0, -.029 }
            , { 25, 5000, .100 }
            , { 100, 2000, .089 }
            , { 200, 500, .056 }
            , { 300, 1000, .028 }
            , { 300, 5000, .088 }
            , { 400, 1000, -.027 }
            , { 400, 2000, .020 }
            , { 500, 2000, -.027 }
            , { 500, 5000, .053 }
            , { 600, 2000, -.078 }
            , { 700, 4000, -.013 }
            , { 800, 5000, -.002 }
            , { 1000, 5000, -.048 },
        };
            hkf_logk::calculator
        c;
        for (auto const& t : table)
        {
                double const
            T = t.T + 273.15;
                bool const
            subcritical = T < water::critical_temperature;
                water::saturation_t
            sat {};
            if (subcritical)
            {
                sat = water::saturation (T);
            }
                double const
            P = t.P > 0 ? t.P * 1e5
                : t.T < 100 ? 1e5 : sat.pressure * 1.0001;
                double const
            rho = water::density (T, P, subcritical ? &sat : nullptr);
            c.set_state (T, P, rho, hkf_logk::dielectric::johnson_norton_1991);
            // The water models differ (IAPWS-95 here, Haar, Gallagher and
            // Kell there), most at high temperature and low density.
                double const
            tolerance = t.T <= 300 ? 0.005 : t.T < 1000 ? 0.01 : 0.03;
            check_abs (
                  c.nacl_activity ().b_gamma
                , t.b
                , tolerance
                , "b_γ at " + std::to_string (int (t.T)) + " C, "
                  + (t.P > 0
                      ? std::to_string (int (t.P)) + " bar"
                      : std::string ("P_sat"))
            );
        }
        c.set_state (
              298.15
            , 1e5
            , water::density (298.15, 1e5, nullptr)
            , hkf_logk::dielectric::iapws_r8_97
        );
        check_abs (
              c.nacl_activity ().ion_size
            , 3.72
            , 0.005
            , "å = rₑ(Na+) + rₑ(Cl-) at 25 C, 1 bar"
        );
    }

        void
    test_pitzer_1984 (std::string const& database)
    {
        std::cout << "-- mean activity coefficient of NaCl at 25 C against "
            "Pitzer et al. (1984)\n";
            struct
        point
        {
                double
              m
            , gamma;
        };
        for (auto const [m, gamma] : {
              point { 0.1, 0.778 }
            , point { 0.5, 0.681 }
            , point { 1, 0.657 }
            , point { 2, 0.668 }
            , point { 3, 0.714 }
            , point { 4, 0.783 }
            , point { 6, 0.986 }
        })
        {
                instance
            i (database);
                std::string const
            c = exact_to_string (m);
            check (
                  i.run (
                      blocks + solution ("    Na " + c + "\n    Cl " + c + "\n")
                  ) == 0
                , "accepted"
            );
                double const
            g = std::pow (
                  10.
                , (find (*i, "Na+")->lg + find (*i, "Cl-")->lg) / 2
            );
            check_abs (g, gamma, 0.03 * gamma, "γ± NaCl at " + c + " mol/kgw");
        }
    }

        void
    test_formula (std::string const& database)
    {
        std::cout << "-- the activity coefficients PHREEQC uses\n";
            instance
        i (database);
        check (
              i.run (
                  blocks + solution (
                        "    Na 1\n    Cl 1\n    C(4) 0.01\n"
                      , 200
                      , 500
                  )
              ) == 0
            , "accepted"
        );
            Phreeqc&
        p = *i;
            auto&
        e = *access::ext (p);
            auto const
        nacl = e.hkf.nacl_activity ();
            double const
          A = access::DH_A (p)
        , B = access::DH_B (p);
            double const
        I = access::mu_x (p);
            double
        moles = 0;
        for (species const* s : access::s_x (p))
        {
            if (s->type == AQ || s->type == HPLUS)
                moles += s->moles;
        }
            double const
        Gamma = -std::log10 (
            1 + 0.0180153 * moles / access::mass_water_aq_x (p)
        );
        for (char const* name : { "Na+", "Cl-", "HCO3-", "CO3-2", "H+" })
        {
                species const*
            s = find (p, name);
                double const
            z2 = s->z * s->z;
            check_abs (
                  s->lg
                , -A * z2 * std::sqrt (I)
                  / (1 + nacl.ion_size * B * std::sqrt (I))
                  + Gamma + nacl.b_gamma * I
                , 1e-7
                , std::string ("log γ of ") + name
            );
        }
        // (The species' moles change slightly after the last call of
        // gammas, hence the tolerances.)
        check_abs (find (p, "CO2")->lg, Gamma, 1e-7, "log γ of CO2 = Γ");
        check (Gamma < -0.01, "Γ significant at 1 mol/kgw");

        // -model database: PHREEQC's activity coefficients again.
            instance
        original (database);
        check (
              i.run (
                  "CALCULISTO_ACTIVITY_MODEL\n    -model database\n"
                      + solution ("    Na 1\n    Cl 1\n", 200, 500)
              ) == 0
                && original.run (
                    "CALCULISTO_WATER_MODEL\n    -eos iapws95\n"
                        + solution ("    Na 1\n    Cl 1\n", 200, 500)
                ) == 0
            , "accepted"
        );
        check (
              find (*i, "Na+")->lg == find (*original, "Na+")->lg
            , "-model database: PHREEQC's activity coefficients"
        );
    }

        void
    test_warnings (
          std::string const& phreeqc_dat
        , std::string const& pitzer_dat
        , std::string const& hkf_dat
    )
    {
        std::cout << "-- warnings\n";
            std::string const
        nacl = "NaCl-dominated solutions";
            std::string const
        ionic = "up to 6 mol/kg only";
            std::string const
        range = "beyond 1000 C or 5 kb";
        {
                instance
            i (phreeqc_dat);
            i.run (blocks + solution ("    Na 1\n    Cl 1\n"));
            check (
                  i.count (nacl) == 0 && i.count (ionic) == 0
                  && i.count (range) == 0
                , "NaCl 1 mol/kgw at 25 C: no warning"
            );
        }
        {
                instance
            i (phreeqc_dat);
            i.run (blocks + solution ("    Ca 1\n    Cl 2\n"));
            check (i.count (nacl) == 1, "CaCl2: warning, once");
        }
        {
                instance
            i (phreeqc_dat);
            i.run (blocks + solution ("    Na 7\n    Cl 7\n"));
            check (i.count (ionic) == 1, "7 mol/kgw: warning, once");
        }
        {
                instance
            i (phreeqc_dat);
            i.run (blocks + solution ("    Na 1\n    Cl 1\n", 300, 6000));
            check (i.count (range) == 1, "6000 atm: warning, once");
        }
        {
            // A 1 mol/kgw NaCl brine with calcite and quartz, heated at
            // 500 atm with hkf.dat (which selects helgeson_nacl): during
            // PHREEQC's iterations, the ionic strength and the species can
            // be far from the solution's, but the warnings on the
            // composition concern the converged solution only.
                instance
            i (hkf_dat);
            check (
                  i.run ("SOLUTION 1\n    -units mol/kgw\n    -pressure 500\n"
                      "    pH 8.3\n    Na 1.01\n    Cl 1\n    C(4) 0.01\n"
                      "EQUILIBRIUM_PHASES 1\n    Calcite 0 1\n    Quartz 0 1\n"
                      "REACTION_TEMPERATURE 1\n"
                      "    25 100 150 200 250 300 350 400\n"
                      "REACTION_PRESSURE 1\n    500\nEND\n") == 0
                  && i.count (nacl) == 0 && i.count (ionic) == 0
                , "NaCl brine heated to 400 C (hkf.dat): no warning on the "
                  "composition"
            );
        }
        {
            // Much neutral solute: CO2 added to water in a fixed-volume gas
            // phase at 25 C (PHREEQC's example 22), with hkf.dat. Γ depends
            // on the molality of CO2, which PHREEQC's Jacobian ignores: it
            // is relaxed in the iterations (without it, the calculation
            // diverged at 174 atm, about 22 mol of CO2).
                instance
            i (hkf_dat);
                bool const
            ok = i.run (
                "SOLUTION 1\nGAS_PHASE 1\n"
                "    -fixed_volume\n    CO2(g) 0\n    H2O(g) 0\nREACTION 1\n"
                "    CO2 1\n    0 27*1\nINCREMENTAL_REACTIONS true\nEND\n"
            ) == 0;
                double const
            P = access::patm_x (*i);
            check (
                  ok && P > 300 && i.count ("Gamma of the converged") == 0
                , "CO2 at high pressure (hkf.dat): converges, Γ consistent ("
                  + exact_to_string (P) + " atm)"
            );
        }
        {
            // Pure water heated to 800 C at 5 kb with hkf.dat. Each
            // reaction step starts from the initial solution (pH 7, pe 4 at
            // 25 C), where HO2- is absurdly abundant at high temperature;
            // helgeson_nacl does not recover from there once b_gamma of NaCl
            // is negative (from about 740 C at 5 kb): the failure is
            // explained by a warning. With INCREMENTAL_REACTIONS, each step
            // starts from the previous one, and the calculation converges.
                std::string const
            heating = "SOLUTION 1\nEND\nUSE solution 1\n"
                "REACTION_TEMPERATURE 1\n    100 200 300 400 500 600 700 800\n"
                "REACTION_PRESSURE 1\n    4935\nEND\n";
                std::string const
            remedy = "Reach these conditions in steps";
                instance
            i (hkf_dat);
            check (
                  i.run (heating) > 0 && i.count (remedy) == 1
                  && i.count ("b_gamma of NaCl is negative") == 1
                , "pure water heated to 800 C at 5 kb (hkf.dat): fails, with "
                  "the warning on the starting point, once"
            );
            // A new instance: PHREEQC's error stops every later run of the
            // same instance.
                instance
            j (hkf_dat);
            check (
                  j.run ("INCREMENTAL_REACTIONS true\n" + heating) == 0
                  && j.count (remedy) == 0
                , "the same with INCREMENTAL_REACTIONS true: converges"
            );
        }
        {
            // Pitzer's model computes its own activity coefficients.
                instance
            i (pitzer_dat);
            check (
                  i.run (blocks) > 0
                  && i.count (
                      "cannot be used with the "
                      "Pitzer or SIT models"
                  ) == 1
                , "Pitzer database: input error"
            );
        }
    }

    // A calculation doesn't depend on the calculations made before in the
    // same instance (in PhreeqcRM, on the cells a worker computed before,
    // hence on the number of threads): Γ's relaxation starts afresh at each
    // calculation (calculation_started), the same way as in a new instance.
        void
    test_history (std::string const& database)
    {
        std::cout << "-- results independent of the calculations made "
            "before\n";
            std::string const
        a = solution ("    Na 1\n    Cl 1\n    C(4) 0.5\n", 300, 500)
      , b = solution ("    Na 3\n    Cl 3\n", 100, 200);
            instance
          fresh (database)
        , after (database);
        check (
              fresh.run (blocks + a) == 0
                && after.run (blocks + b) == 0
                && after.run (a) == 0
            , "accepted"
        );
        for (char const* name : { "H+", "Na+", "HCO3-", "CO2" })
        {
                species const*
            f = find (*fresh, name);
                species const*
            s = find (*after, name);
            check (
                  f->lm == s->lm
                , compared (
                      std::string ("log molality of ") + name
                    , f->lm
                    , s->lm
                    , "tolerance"
                    , 0
                  )
            );
            check (
                  f->lg == s->lg
                , compared (
                      std::string ("log γ of ") + name
                    , f->lg
                    , s->lg
                    , "tolerance"
                    , 0
                  )
            );
        }
    }
} // namespace

    int
main (int argc, char* argv[])
{
    if (argc != 3)
    {
        std::cerr << "Usage: test_activity DATABASE_DIRECTORY HKF_DAT\n";
        return 2;
    }
    try
    {
            std::string const
        directory = argv[1];
            std::string const
        phreeqc_dat = read_file (directory + "/phreeqc.dat");
        test_b_gamma ();
        test_pitzer_1984 (phreeqc_dat);
        test_formula (phreeqc_dat);
        test_history (phreeqc_dat);
        test_warnings (
              phreeqc_dat
            , read_file (directory + "/pitzer.dat")
            , read_file (argv[2])
        );
    }
    catch (std::exception const& x)
    {
        std::cout << "FAILED: exception: " << x.what () << '\n';
        ++failures;
    }
    return report ();
}
