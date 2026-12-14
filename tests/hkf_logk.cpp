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
// within a simulation, and every other use of log K: the equilibrium, the
// printed saturation indices, the Basic functions SI, LK_PHASE, LK_SPECIES
// and DELTA_H_PHASE, the pe of redox couples, the solid-solution parameters
// and the saturation indices of inverse modeling; and the validity warnings
// of HKF. Input errors are tested by bad_input.py.
//
// Usage: test_hkf_logk DATABASE

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <numbers>
#include <regex>
#include <string>
#include <vector>

#include "access.h"
#include "extension.h"
#include "harness.h"
#include "hkf_data.h"
#include "hkf_logk.h"

    using
calculisto::phreeqc::access;
using namespace calculisto::phreeqc::tests;

namespace
{
    // HKF data from SUPCRT92 for phreeqc.dat's carbonate system, water,
    // O2 and H2, with SUPCRT92's convention for water.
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
        return "SOLUTION 1\n    -temp " + exact_to_string (T)
            + "\n    -pressure " + exact_to_string (P)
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
        struct
    reference
    {
            double
          T
        , P;
            double
          calcite
        , hco3
        , kw
        , co2
        , co2g
        , o2
        , h2;
    };
        std::vector <reference> const
    supcrt92 = {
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
        double const
    atm_per_bar = std::log10 (1.01325);

        void
    check_abs (double a, double b, double tolerance, std::string const& what)
    {
            std::ostringstream
        text;
        text.precision (12);
        text << what << " (" << a << " vs " << b << ", tolerance "
            << tolerance << ")";
        check (std::fabs (a - b) <= tolerance, text.str ());
    }

        void
    test_supcrt92 (std::string const& database)
    {
        std::cout << "-- log K against SUPCRT92\n";
            instance
        i (database);
        check (i.run (hkf_blocks + "END\n") == 0, "HKF data accepted");
        for (auto const& r : supcrt92)
        {
            // SUPCRT92 uses 1 bar at 25 C; the saturation pressure otherwise
            // (PHREEQC raises 1 atm to the saturation pressure of the
            // solution, nearly that of pure water).
                double const
            P = r.P == 0 ? 1. : r.P / 1.01325;
                std::string const
            at = " at " + std::to_string (int (r.T)) + " C, "
                + (r.P == 0 ? std::string ("saturation")
                    : std::to_string (int (r.P)) + " bar");
            if (i.run (solution (r.T, P)) != 0)
            {
                check (false, "solution" + at);
                continue;
            }
                Phreeqc&
            p = *i;
                double const
            tolerance = r.T <= 100 ? (r.P <= 1 ? 0.005 : 0.03)
                : r.T <= 300 ? 0.15 : 0.35;
            check_abs (
                  p.calc_logk_p ("Calcite")
                , r.calcite
                , tolerance
                , "Calcite" + at
            );
            check_abs (
                  -p.calc_logk_s ("HCO3-")
                , r.hco3
                , tolerance
                , "HCO3- = CO3-2 + H+" + at
            );
            check_abs (p.calc_logk_s ("OH-"), r.kw, tolerance, "Kw" + at);
            check_abs (
                  p.calc_logk_s ("HCO3-") - p.calc_logk_s ("CO2")
                , r.co2
                , tolerance
                , "CO2 + H2O = HCO3- + H+" + at
            );
            check_abs (
                  p.calc_logk_p ("CO2(g)")
                , r.co2g + atm_per_bar
                , tolerance
                , "CO2(g), standard state 1 atm" + at
            );
            check_abs (
                  p.calc_logk_s ("O2")
                , r.o2
                , tolerance
                , "2 H2O = O2 + 4 H+ + 4 e- (electron)" + at
            );
            check_abs (
                  p.calc_logk_s ("H2")
                , r.h2
                , tolerance
                , "2 H+ + 2 e- = H2 (electron)" + at
            );
        }
    }

        void
    test_water_reference (std::string const& database)
    {
        std::cout << "-- reference values of water\n";
        // Kw at 25 C with SUPCRT92's convention, CODATA's (the default), and
        // CODATA's given explicitly in SI and in SUPCRT92's units.
            auto const
        kw = [&] (std::string const& water) {
                instance
            i (database);
                std::string
            blocks = hkf_blocks;
            blocks.replace (
                  blocks.find ("H2O\n    -supcrt H2O\n")
                , std::string ("H2O\n    -supcrt H2O\n").size ()
                , water
            );
            check (i.run (blocks + solution (25, 1)) == 0, "accepted");
            return i.p->calc_logk_s ("OH-");
        };
            double const
        supcrt = kw ("H2O\n    -supcrt H2O\n");
            double const
        codata = kw ("");
            double const
        si = kw ("H2O\n    -parameters -237140 -285830 69.95\n");
            double const
        cal = kw ("H2O\n    -units supcrt92\n    -parameters "
            "-56677.82027 -68315.54493 16.718451\n");
        check_abs (supcrt, -13.995, 0.002, "Kw at 25 C, SUPCRT92's water");
        // G(H2O) of CODATA is 9.2 cal/mol above SUPCRT92's.
        check_abs (
              supcrt - codata
            , -9.2 * 4.184 / (8.3145 * 298.15 * std::numbers::ln10)
            , 3e-4
            , "Kw: CODATA against SUPCRT92's water"
        );
        check (codata == si, "CODATA by default, as given in SI");
        check_abs (cal, si, 1e-6, "-units supcrt92 for water: calories");
    }

        void
    test_fallback (std::string const& database)
    {
        std::cout << "-- reactions without HKF data\n";
        // At a pressure above the saturation pressure, so that both
        // instances are at the same T and P. The ionic strength, on which
        // PHREEQC's volume terms depend, differs slightly (by the speciation
        // of carbon): the tolerance, 1e-5, is well below the differences
        // between HKF's and PHREEQC's log K.
            instance
          hkf (database)
        , original (database);
        check (
              hkf.run (hkf_blocks + solution (150, 100)) == 0
              && original.run ("CALCULISTO_WATER_MODEL\n    -eos iapws95\n"
                  + solution (150, 100)) == 0
            , "accepted"
        );
        // CaHCO3+ has no SUPCRT92 data; CaCO3 (aq) neither.
        check_abs (
              hkf.p->calc_logk_s ("CaHCO3+")
            , original.p->calc_logk_s ("CaHCO3+")
            , 1e-5
            , "species without HKF data (CaHCO3+): PHREEQC's log K"
        );
        check_abs (
              hkf.p->calc_logk_s ("CaCO3")
            , original.p->calc_logk_s ("CaCO3")
            , 1e-5
            , "species without HKF data (CaCO3): PHREEQC's log K"
        );
        check_abs (
              hkf.p->calc_logk_p ("Aragonite")
            , original.p->calc_logk_p ("Aragonite")
            , 1e-5
            , "phase without HKF data: PHREEQC's log K"
        );
        check (
              std::fabs (hkf.p->calc_logk_p ("Calcite")
                  - original.p->calc_logk_p ("Calcite")) > 1e-3
            , "phase with HKF data: HKF's log K"
        );
    }

        void
    test_consistency (std::string const& database)
    {
        std::cout << "-- equilibrium and pressure\n";
            instance
        i (database);
        // Equilibrium with calcite at 200 C and 1000 atm, then the pressure
        // raised to 2000 atm within the same simulation (only the pressure
        // changes: log K must still be recomputed).
        check (
              i.run (hkf_blocks + "SOLUTION 1\n    -temp 200\n"
                  "    -pressure 1000\n    pH 7 charge\n    Ca 1\n    C 2\n"
                  "EQUILIBRIUM_PHASES 1\n    Calcite 0 10\nSAVE SOLUTION 2\n"
                  "END\nUSE SOLUTION 2\n"
                  "REACTION_PRESSURE 1\n    2000\nEND\n") == 0
            , "accepted"
        );
            Phreeqc&
        p = *i;
            LDBLE
          iap = 0
        , si = 0;
        p.saturation_index ("Calcite", &iap, &si);
        check_abs (access::patm_x (p), 2000, 1e-9, "pressure 2000 atm");
            instance
        fresh (database);
        check (fresh.run (hkf_blocks + solution (200, 2000)) == 0, "accepted");
        check_abs (
              p.calc_logk_s ("OH-")
            , fresh.p->calc_logk_s ("OH-")
            , 1e-12
            , "log K after a pressure change: as in a new simulation"
        );
        check_abs (
              p.calc_logk_p ("Calcite")
            , fresh.p->calc_logk_p ("Calcite")
            , 1e-12
            , "log K of a phase after a pressure change"
        );

            instance
        eq (database);
        check (
              eq.run (hkf_blocks + "SOLUTION 1\n    -temp 200\n"
                  "    -pressure 1000\n    pH 7 charge\n    Ca 1\n    C 2\n"
                  "EQUILIBRIUM_PHASES 1\n    Calcite 0 10\nEND\n") == 0
            , "accepted"
        );
        eq.p->saturation_index ("Calcite", &iap, &si);
        check_abs (
              si
            , 0
            , 1e-6
            , "equilibrium with calcite: SI = 0 with " "HKF's log K"
        );
        check_abs (
              iap
            , eq.p->calc_logk_p ("Calcite")
            , 1e-6
            , "equilibrium with calcite: IAP = K"
        );
    }

    // The numbers captured by pattern in the last match in text (empty if
    // none).
        std::vector <double>
    last_match (std::string const& text, std::string const& pattern)
    {
            std::regex const
        re (pattern);
            std::vector <double>
        values;
        for (auto it = std::sregex_iterator (text.begin (), text.end (), re);
             it != std::sregex_iterator (); ++it)
        {
            values.clear ();
            for (std::size_t k = 1; k < it->size (); ++k)
                values.push_back (std::stod ((*it)[k].str ()));
        }
        return values;
    }

        std::string const
    number = R"((-?[0-9.]+(?:e[-+]?[0-9]+)?))";
    // SI, log IAP and log K in a saturation-index table (two decimals).
        std::string const
    table_row
        = R"((-?[0-9]+\.[0-9][0-9])\s+(-?[0-9]+\.[0-9][0-9])\s+(-?[0-9]+\.[0-9][0-9])\s)";

    // The other uses of log K in PHREEQC, each through its own path to the
    // log K hook, compared with LK_PHASE and LK_SPECIES. The conditions,
    // 200 C and 100 atm, are such that HKF's log K differ clearly from
    // phreeqc.dat's (by 0.36 for calcite, 1.2 for rhodochrosite, 0.9 for
    // CH4), since PHREEQC prints some of them with two decimals only.
        void
    test_other_uses (std::string const& database)
    {
        std::cout << "-- other uses of log K\n";
            std::string const
        blocks = hkf_blocks + R"(
CALCULISTO_HKF_SPECIES
Mn+2
    -supcrt Mn+2
CH4
    -supcrt METHANE,AQ
CALCULISTO_HKF_PHASES
Rhodochrosite
    -supcrt RHODOCHROSITE
)";
        {
                instance
              i (database)
            , original (database);
                std::string const
            input = R"(SOLUTION 1
    -temp 200
    -pressure 100
    pH 7
    pe -2
    Ca 1
    Mn 0.1
    C(4) 2
    C(-4) 0.01
USER_PRINT
-start
10 PRINT "BASIC", SI("Calcite"), LK_PHASE("Calcite"), LK_SPECIES("CH4"), LA("CH4"), LA("CO3-2"), LA("H+"), LA("H2O")
-end
END
)";
            check (i.run (blocks + input) == 0, "accepted");
            check (
                  original.run ("CALCULISTO_WATER_MODEL\n    -eos iapws95\n"
                      + input) == 0
                , "accepted (phreeqc.dat's log K)"
            );
                Phreeqc&
            p = *i;
                double const
            lk = p.calc_logk_p ("Calcite");
            check (
                  std::fabs (lk - original.p->calc_logk_p ("Calcite")) > 0.3
                , "HKF's log K of calcite differs from phreeqc.dat's"
            );
                std::string const
            out = i.messages->str ();

            // Basic.
                auto const
            basic = last_match (
                  out
                , "BASIC" + std::string (R"(\s+)") + number + R"(\s+)" + number
                  + R"(\s+)" + number + R"(\s+)" + number
                  + R"(\s+)" + number + R"(\s+)" + number
                  + R"(\s+)" + number
            );
            check (basic.size () == 7, "Basic values printed");
            if (basic.size () == 7)
            {
                check_abs (basic[1], lk, 5e-4, "Basic LK_PHASE");
                    LDBLE
                  iap = 0
                , si = 0;
                p.saturation_index ("Calcite", &iap, &si);
                check_abs (basic[0], si, 5e-4, "Basic SI");
                check_abs (si, iap - lk, 1e-9, "SI = log IAP - log K");
                check_abs (
                      basic[2]
                    , p.calc_logk_s ("CH4")
                    , 5e-4
                    , "Basic LK_SPECIES"
                );

                // Redox couple C(-4)/C(4), from the working reaction trxn:
                // with CO3-2 + 10 H+ + 8 e- = CH4 + 3 H2O,
                // pe = -(la(CH4) - log K - la(CO3-2) - 10 la(H+) + 3 la(H2O))
                // / 8.
                    double const
                pe = -(basic[3] - basic[2] - basic[4]
                    - 10 * basic[5] + 3 * basic[6]) / 8;
                    auto const
                couple = last_match (out, R"(C\(-4\)/C\(4\)\s+)" + number);
                check (couple.size () == 1, "redox couple printed");
                if (couple.size () == 1)
                    check_abs (
                          couple[0]
                        , pe
                        , 2e-4
                        , "pe of the redox couple C(-4)/C(4)"
                    );
            }

            // Printed saturation indices: SI, log IAP, log K.
                auto const
            printed = last_match (out, R"(\n  Calcite\s+)" + table_row);
            check (printed.size () == 3, "saturation index printed");
            if (printed.size () == 3)
                check_abs (
                      printed[2]
                    , lk
                    , 0.006
                    , "printed log K of calcite (two decimals)"
                );
        }
        {
            // Inverse modeling: the saturation indices printed with the
            // phase mole transfers, against those of the solutions. At 80 C
            // (at 200 C, PHREEQC's inverse modeling fails on the C(-4)
            // balance, with or without HKF): there, HKF's log K of
            // rhodochrosite differs from phreeqc.dat's by 0.35.
                instance
            i (database);
            check (
                  i.run (blocks + R"(
CALCULISTO_HKF_PHASES
CO2(g)
    -supcrt CARBON-DIOXIDE
SOLUTION 1
    -temp 80
    pH 7 charge
    Ca 1
    Mn 0.1
    C(4) 2
SOLUTION 2
    -temp 80
    pH 7.2 charge
    Ca 1.5
    Mn 0.2
    C(4) 3
INVERSE_MODELING
    -solutions 1 2
    -phases
        Calcite
        Rhodochrosite
        CO2(g)
    -balances
        Ca
        Mn
        C
END
)") == 0
                , "inverse modeling accepted"
            );
                std::string const
            out = i.messages->str ();
            for (std::string const phase : { "Calcite", "Rhodochrosite" })
            {
                    auto const
                inverse = last_match (
                      out
                    , R"(\n\s+)" + phase
                      + R"(\s+\S+\s+\S+\s+\S+\s+\S+\s+\(\s*)" + number
                      + R"(,\s*)" + number + R"(\))"
                );
                // The saturation-index tables of the two solutions.
                    std::vector <double>
                table;
                    std::regex const
                re (R"(\n  )" + phase + R"(\s+)" + table_row);
                for (auto it
                        = std::sregex_iterator (out.begin (), out.end (), re);
                     it != std::sregex_iterator (); ++it)
                    table.push_back (std::stod ((*it)[1].str ()));
                check (
                      inverse.size () == 2 && table.size () == 2
                    , "inverse modeling: saturation indices of " + phase
                      + " printed"
                );
                if (inverse.size () == 2 && table.size () == 2)
                {
                    check_abs (
                          inverse[0]
                        , table[0]
                        , 1e-9
                        , "inverse modeling: " "SI of " + phase
                          + " in solution 1"
                    );
                    check_abs (
                          inverse[1]
                        , table[1]
                        , 1e-9
                        , "inverse modeling: " "SI of " + phase
                          + " in solution 2"
                    );
                }
            }
        }
        {
            // Solid solution given by a distribution coefficient q at a mole
            // fraction x of component 2: PHREEQC derives its Guggenheim
            // parameters from the ratio of the components' K at the given
            // temperature and 1 atm, A0 = ln (q / ratio) / (2 x - 1), A1 = 0.
            // With q = e ratio at x = 0, A0 = -1 if the ratio is HKF's (with
            // phreeqc.dat's, about -1.8). At 90 C, so that the solution is
            // at 1 atm (above the saturation pressure).
                instance
            i (database);
            check (i.run (blocks + solution (90, 1)) == 0, "accepted");
            check_abs (access::patm_x (*i), 1, 1e-12, "at 1 atm");
                double const
            ratio = std::pow (
                  10.
                , i.p->calc_logk_p ("Calcite")
                  - i.p->calc_logk_p ("Rhodochrosite")
            );
                char
            q[32];
            std::snprintf (q, sizeof q, "%.17g", std::exp (1.) * ratio);
            check (i.run (
              "SOLID_SOLUTIONS 1\n    Cc-Rh\n        -comp1 Calcite "
              "0.1\n        -comp2 Rhodochrosite 0.01\n        -tempk 363.15\n"
              "        -distribution_coefficients " + std::string (q) + " "
              + q + " 0 -1\nEND\n") == 0, "solid solution accepted");
                std::string const
            out = i.messages->str ();
                auto const
            a0 = last_match (out, R"(A0 \(dimensionless\):\s+)" + number);
                auto const
            a1 = last_match (out, R"(A1 \(dimensionless\):\s+)" + number);
            check (
                  a0.size () == 1 && a1.size () == 1
                , "solid solution: Guggenheim parameters printed"
            );
            if (a0.size () == 1 && a1.size () == 1)
            {
                check_abs (a0[0], -1, 1e-5, "solid solution: A0 from HKF's K");
                check_abs (a1[0], 0, 1e-9, "solid solution: A1 = 0");
            }
        }
        {
            // DELTA_H_PHASE (finite differences of log K at T +- 1 K) at
            // 25 C: the enthalpy of reaction consistent with HKF's G,
            // DG + T DS = -2622.9 cal/mol for calcite from SUPCRT92's data
            // (the Born terms are exact at 25 C, 1 bar). SUPCRT92's DH from
            // its enthalpies of formation, -2633 cal/mol, is not consistent
            // with its G and S: its data are inconsistent by 10 cal/mol here.
                instance
            i (database);
            check (
                  i.run (hkf_blocks + R"(SOLUTION 1
    -pressure 0.986923
    pe -2
    Ca 1e-3
    C 1e-3
USER_PRINT
-start
10 PRINT "DELTA_H", DELTA_H_PHASE("Calcite")
-end
END
)") == 0
                , "accepted"
            );
                auto const
            dh = last_match (i.messages->str (), R"(DELTA_H\s+)" + number);
            check (dh.size () == 1, "DELTA_H_PHASE printed");
            if (dh.size () == 1)
                check_abs (
                      dh[0]
                    , (-132120. - 126191. + 269880.
                          + 298.15 * (-13.5 - 11.95 - 22.15)) * 4.184e-3
                    , 0.003
                    , "DELTA_H_PHASE of calcite at 25 C (kJ/mol)"
                );
        }
    }

    // The validity warnings of HKF (question 12 of doc/TODO.md), each issued
    // once per simulation, and only where expected.
        void
    test_warnings (std::string const& database)
    {
        std::cout << "-- validity warnings\n";
            std::string const
        charged_density = "HKF: density of water below 0.35";
            std::string const
        charged_critical = "HKF: between 350 and 400 C";
            std::string const
        neutral_density = "HKF: density of water below 0.05";
            std::string const
        aqueous_range = "HKF: aqueous species beyond 1000 C";
            std::string const
        phase_pressure = "HKF: minerals and gases above 10 kbar";
            std::string const
        tmax = "above the maximum temperature of its heat "
            "capacity coefficients";
            struct
        case_t
        {
                double
              T
            , P;    // C, atm
                std::vector <std::string>
            expected;
        };
            std::vector <case_t> const
        cases = {
          { 25, 1, {} },
          { 200, 500, {} },
          { 380, 300, { charged_critical } },
          { 500, 500, { charged_density } },
          { 600, 100, { charged_density, neutral_density } },
          { 300, 6000, { aqueous_range } },
          { 300, 11000, { aqueous_range, phase_pressure } },
        };
            std::vector <std::string> const
        all = {
              charged_density
            , charged_critical
            , neutral_density
            , aqueous_range
            , phase_pressure
            , tmax
        };
        for (auto const& c : cases)
        {
                instance
            i (database);
            // The calculation may fail to converge at the most extreme
            // conditions (water vapor-like at 600 C, 100 atm): the warnings
            // are issued before.
            i.run (hkf_blocks + solution (c.T, c.P));
                std::string const
            at = " at " + std::to_string (int (c.T)) + " C, "
                + std::to_string (int (c.P)) + " atm";
            for (auto const& w : all)
            {
                    bool const
                expected = std::find (
                      c.expected.begin ()
                    , c.expected.end ()
                    , w
                ) != c.expected.end ();
                check (
                      i.count (w) == (expected ? 1 : 0)
                    , (expected ? "warning, once: \"" : "no warning: \"") + w
                      + "\"" + at
                );
            }
        }
        {
            // With Sverjensky et al. (2014), the reference state of aqueous
            // species is outside its validity range, even when the
            // calculation is within it (500 C, 5000 atm): one warning, and
            // none with the default dielectric model. The reaction CO2(g) =
            // CO2 involves an aqueous species and a phase only.
                std::string const
            reference = "the Born functions of the "
                "reference state of aqueous species (25 C, 1 bar) are "
                "computed with it";
                instance
              i (database)
            , r8 (database);
            i.run (hkf_blocks + "CALCULISTO_WATER_MODEL\n    -dielectric "
                "sverjensky_2014\n" + solution (500, 5000));
            r8.run (hkf_blocks + solution (500, 5000));
            check (
                  i.count (reference) == 1
                  && i.count ("should not be used "
                      "outside 100 to 1200 C") == 1
                , "sverjensky_2014 within its range: warning, once, for the "
                  "reference state of HKF"
            );
            check (
                  r8.count (reference) == 0
                , "default dielectric model: no warning for the reference state"
            );
        }
        {
            // Reactions that keep the database's log K (CaHCO3+, without
            // HKF data): a warning, once; another one outside 0-300 C.
                std::string const
            fallback = "some species or phases have no HKF "
                "data";
                std::string const
            fallback_range = "such expressions are usually "
                "fitted from 0 to 300 C";
                instance
              i25 (database)
            , i350 (database);
            i25.run (hkf_blocks + solution (25, 1));
            i350.run (hkf_blocks + solution (350, 1));
            check (
                  i25.count (fallback) == 1 && i25.count (fallback_range) == 0
                , "species without HKF data at 25 C: one warning"
            );
            check (
                  i350.count (fallback) == 1 && i350.count (fallback_range) == 1
                , "species without HKF data at 350 C: and the range warning"
            );
        }
        {
            // A phase given with -parameters and a maximum temperature of
            // 400 K, used at 150 C.
                instance
            i (database);
            i.run (hkf_blocks
              + "CALCULISTO_HKF_PHASES\nCalcite\n    -parameters "
              "-1129178 -1207301 92.68 36.934e-6 104.52 0.02192 -2594080 400\n"
              + solution (150, 10));
            check (
                  i.count ("HKF: Calcite " + tmax) == 1
                , "warning, once: Calcite above its Tmax"
            );
        }
    }

    // A gas given with -gas_parameters (SUPCRT92's printed values for CO2,g)
    // gives the log K of -supcrt CARBON-DIOXIDE, standard state 1 atm
    // included.
        void
    test_gas_parameters (std::string const& database)
    {
        std::cout << "-- gases given with -gas_parameters\n";
            instance
          supcrt (database)
        , given (database);
        check (
              supcrt.run (hkf_blocks + solution (200, 500)) == 0
              && given.run (hkf_blocks + "CALCULISTO_HKF_PHASES\n"
                  "    -units supcrt92\nCO2(g)\n    -gas_parameters -94254 "
                  "-94051 51.085 10.57 2.10 -2.06 2500\n"
                  + solution (200, 500)) == 0
            , "accepted"
        );
        check_abs (
              given.p->calc_logk_p ("CO2(g)")
            , supcrt.p->calc_logk_p ("CO2(g)")
            , 1e-9
            , "CO2(g): -gas_parameters as -supcrt"
        );
    }

        void
    test_hydration (std::string const& database)
    {
        // phreeqc.dat: SiO2 + 2 H2O = H4SiO4 (Quartz). With H4SiO4 = SiO2,aq
        // + 2 H2O, G(H2O) cancels: log K = (G(QUARTZ) - G(SiO2,aq)) / RT ln
        // 10, SUPCRT92's QUARTZ = SiO2,aq.
        std::cout << "-- waters of hydration (-hydration)\n";
            namespace
        hkf_data = calculisto::phreeqc::hkf_data;
            namespace
        hkf_logk = calculisto::phreeqc::hkf_logk;
            std::string const
        blocks = hkf_blocks + R"(
CALCULISTO_HKF_SPECIES
H4SiO4
    -hydration 2
    -supcrt SiO2,aq
CALCULISTO_HKF_PHASES
Quartz
    -supcrt QUARTZ
)";
        for (auto const& [T, P]
            : { std::pair { 25., 1. }, std::pair { 200., 500. } })
        {
                instance
            i (database);
            check (
                  i.run (blocks + "SOLUTION 1\n    -temp " + exact_to_string (T)
                      + "\n    -pressure " + exact_to_string (P)
                      + "\n    pe -2\n    Si 1e-4\nEND\n") == 0
                , "accepted"
            );
                Phreeqc&
            p = *i;
                double const
            logk = p.calc_logk_p ("Quartz");
            // The calculator is now at the state of that log K.
                auto&
            c = access::ext (p)->hkf;
                double const
            G_q = c.phase ("test QUARTZ", hkf_data::supcrt92_phase ("QUARTZ"));
                double const
            G_aq = c.species (
                  "test SiO2,aq"
                , hkf_data::supcrt92_aqueous_species ("SiO2,aq")
                , 0
            );
                double const
            RT_ln10 = hkf_logk::gas_constant * (T + 273.15)
                * std::numbers::ln10;
                std::string const
            at = " at " + std::to_string (int (T)) + " C";
            check_abs (
                  logk
                , (G_q - G_aq) / RT_ln10
                , 1e-9
                , "Quartz = SiO2,aq (G(H2O) cancels)" + at
            );
            if (T == 25)
            {
                // SUPCRT92: log K(QUARTZ = SiO2,aq) = -3.999 at 25 C, 1 bar.
                check_abs (logk, -3.999, 0.005, "Quartz, as SUPCRT92" + at);
            }
            // V(H4SiO4) = V(SiO2,aq) + 2 V(H2O).
                auto
            data = hkf_data::supcrt92_aqueous_species ("SiO2,aq");
                double const
            V_aq = c.volume ("test SiO2,aq", data, 0);
            data.hydration = 2;
                double const
            V_h = c.volume ("test H4SiO4", data, 0);
                double const
            V_w = 18.015268e-3 / p.calc_rho_0 (T, P) / 1e3;
            check_abs (
                  (V_h - V_aq) / V_w
                , 2
                , 1e-6
                , "V = V(SiO2,aq) + 2 V(H2O)" + at
            );
        }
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
            std::string const
        database = read_file (argv[1]);
        test_supcrt92 (database);
        test_water_reference (database);
        test_fallback (database);
        test_consistency (database);
        test_other_uses (database);
        test_gas_parameters (database);
        test_hydration (database);
        test_warnings (database);
    }
    catch (std::exception const& x)
    {
        std::cout << "FAILED: exception: " << x.what () << '\n';
        ++failures;
    }
    return report ();
}
