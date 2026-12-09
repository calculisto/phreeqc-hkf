// Phase 3 tests: reading HKF data (CALCULISTO_HKF_SPECIES and
// CALCULISTO_HKF_PHASES, doc/plan.md, "Keywords").
//
// The data stored by the extension are compared with the SUPCRT92 data built
// into the hkf library (an independent reference): taken directly with
// -supcrt, and given as SUPCRT92's printed values or in SI with -parameters.
// The input errors are tested by bad_input.py.
//
// Usage: test_hkf_input DATABASE

#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <variant>

#include "access.h"
#include "harness.h"

#include <calculisto/hkf/database_supcrt92_prons.hpp>

    using calculisto::phreeqc::access;
    using namespace calculisto::phreeqc::tests;
    namespace
hkf = calculisto::thermodynamics::hkf;
    namespace
hkf_data = calculisto::phreeqc::hkf_data;

namespace
{
        auto const&
    supcrt92 = hkf::database::supcrt92_prons;

    // Values of sprons92.dat (as printed, SUPCRT92's units and scale
    // factors), and the same in plain SI.
        constexpr double
    cal = 4.184;           // J
        constexpr double
    per_bar = 1e-5;        // 1/Pa

    // Ca+2: G H S, a1 a2 a3 a4, c1 c2 omega.
        std::string const
    ca_printed = "-132120. -129800. -13.500 "
        "-0.1947 -7.2520 5.2966 -2.4792 9.0000 -2.5220 1.2366";
        std::string
    ca_si ()
    {
            double const
        v[] = {
              -132120. * cal
            , -129800. * cal
            , -13.5 * cal
            , -0.1947e-1 * cal * per_bar
            , -7.2520e2 * cal
            , 5.2966 * cal * per_bar
            , -2.4792e4 * cal
            , 9.0 * cal
            , -2.5220e4 * cal
            , 1.2366e5 * cal
        };
            std::string
        s;
        for (double x : v)
        {
                char
            buffer[32];
            std::snprintf (buffer, sizeof buffer, "%.17g ", x);
            s += buffer;
        }
        return s;
    }

    // CALCITE: G H S V, a b c, Tmax.
        std::string const
    calcite_printed = "-269880.0 -288552.0 22.150 36.934 "
        "24.98 5.24 -6.2 1200";
        std::string
    calcite_si (bool with_tmax)
    {
            double const
        v[] = {
              -269880. * cal
            , -288552. * cal
            , 22.15 * cal
            , 36.934e-6
            , 24.98 * cal
            , 5.24e-3 * cal
            , -6.2e5 * cal
        };
            std::string
        s;
        for (double x : v)
        {
                char
            buffer[32];
            std::snprintf (buffer, sizeof buffer, "%.17g ", x);
            s += buffer;
        }
        return with_tmax ? s + "1200" : s;
    }

        bool
    close (double a, double b)
    {
        return std::fabs (a - b)
            <= 1e-12 * std::max (std::fabs (a), std::fabs (b));
    }

        bool
    same (
          hkf::data_aqueous_species_t const& a
        , hkf::data_aqueous_species_t const& b
    )
    {
        return close (a.DG, b.DG) && close (a.DH, b.DH) && close (a.S, b.S)
            && close (a.a_1, b.a_1) && close (a.a_2, b.a_2)
            && close (a.a_3, b.a_3) && close (a.a_4, b.a_4)
            && close (a.c_1, b.c_1) && close (a.c_2, b.c_2)
            && close (a.omega, b.omega);
    }

    // The fields of a mineral without phase transition.
        bool
    same (hkf::data_mineral_t const& a, hkf::data_mineral_t const& b)
    {
        return close (a.DG, b.DG) && close (a.DH, b.DH) && close (a.S, b.S)
            && close (a.V, b.V) && close (a.a[0], b.a[0])
            && close (a.b[0], b.b[0]) && close (a.c[0], b.c[0])
            && a.T[0] == b.T[0]
            && a.max_phase_transition_count == b.max_phase_transition_count;
    }

        hkf_data::aqueous_species const*
    species (Phreeqc& p, std::string const& name)
    {
            auto const*
        e = access::ext (p);
        if (!e)
        {
            return nullptr;
        }
            auto const
        it = e->hkf_species.find (name);
        return it == e->hkf_species.end () ? nullptr : &it->second;
    }

        hkf::data_mineral_t const*
    mineral (Phreeqc& p, std::string const& name)
    {
            auto const*
        e = access::ext (p);
        if (!e)
        {
            return nullptr;
        }
            auto const
        it = e->hkf_phases.find (name);
        if (it == e->hkf_phases.end ())
            return nullptr;
        return std::get_if <hkf::data_mineral_t> (&it->second.data);
    }

        void
    test_species (std::string const& database)
    {
        std::cout << "-- CALCULISTO_HKF_SPECIES\n";
            auto const
        reference = supcrt92.get_aqueous_species ("Ca+2");
        {
                instance
            i (database);
            check (
                  i.run (
                      "CALCULISTO_HKF_SPECIES\nCa+2\n    -supcrt Ca+2\nEND\n"
                  ) == 0
                , "-supcrt: accepted"
            );
                auto const*
            s = species (*i, "Ca+2");
            check (
                  s && same (s->data, reference) && s->data.charge == 2
                  && s->charge_known && s->source == "SUPCRT92 Ca+2"
                , "-supcrt Ca+2: SUPCRT92's data, with the charge"
            );
        }
        {
                instance
            i (database);
            check (
                  i.run (
                      "CALCULISTO_HKF_SPECIES\n    -units supcrt92\nCa+2\n"
                      "    -parameters " + ca_printed + "\nEND\n"
                  ) == 0
                , "-units supcrt92 -parameters: accepted"
            );
                auto const*
            s = species (*i, "Ca+2");
            check (
                  s && same (s->data, reference) && !s->charge_known
                  && s->source == "parameters"
                , "-units supcrt92: printed values converted as SUPCRT92 does"
            );
        }
        {
                instance
            i (database);
            check (
                  i.run (
                      "CALCULISTO_HKF_SPECIES\nCa+2\n    -parameters "
                          + ca_si () + "\nEND\n"
                  ) == 0
                , "SI -parameters: accepted"
            );
                auto const*
            s = species (*i, "Ca+2");
            check (
                  s && same (s->data, reference)
                , "SI by default: values converted to SUPCRT92's units"
            );
        }
        {
            // -units applies to the entries that follow it, within the block;
            // abbreviated options are accepted, as in PHREEQC.
                instance
            i (database);
            check (
                  i.run (
                      "CALCULISTO_HKF_SPECIES\nCa+2\n    -p " + ca_si ()
                          + "\n    -u supcrt92\nCaX+2\n    -p " + ca_printed
                          + "\nNa+\n    -s Na+\nEND\n"
                  ) == 0
                , "-units within a block, abbreviated options: accepted"
            );
                auto const*
            a = species (*i, "Ca+2");
                auto const*
            b = species (*i, "CaX+2");
                auto const*
            c = species (*i, "Na+");
            check (
                  a && b && c && same (a->data, reference)
                  && same (b->data, reference)
                  && same (c->data, supcrt92.get_aqueous_species ("Na+"))
                , "-units within a block: applies to the following entries"
            );
        }
        {
            // The units go back to SI in each block, and a later block
            // redefines an entry; the data persist across simulations.
                instance
            i (database);
            check (
                  i.run (
                      "CALCULISTO_HKF_SPECIES\n    -units supcrt92\nCa+2\n"
                      "    -supcrt Ca+2\nEND\nCALCULISTO_HKF_SPECIES\nCa+2\n"
                      "    -parameters " + ca_si () + "\nEND\n"
                  ) == 0
                , "two blocks: accepted"
            );
                auto const*
            s = species (*i, "Ca+2");
            check (
                  s && same (s->data, reference) && s->source == "parameters"
                , "units reset to SI in each block; the later block redefines"
            );
            check (
                  i.run ("SOLUTION 1\nEND\n") == 0 && species (*i, "Ca+2")
                , "data persist across simulations"
            );
            // A new database removes them.
            i.p->Get_phrq_io ()->push_istream (
                new std::istringstream (database)
            );
            i.p->read_database ();
            i.p->Get_phrq_io ()->clear_istream ();
            check (
                  !species (*i, "Ca+2")
                , "data removed when a database is loaded"
            );
        }
    }

        void
    test_phases (std::string const& database)
    {
        std::cout << "-- CALCULISTO_HKF_PHASES\n";
            auto const
        reference = supcrt92.get_mineral ("CALCITE");
        {
                instance
            i (database);
            check (
                  i.run ("CALCULISTO_HKF_PHASES\nCalcite\n    -supcrt CALCITE\n"
                      "Quartz\n    -supcrt QUARTZ\n"
                      "CO2(g)\n    -supcrt CARBON-DIOXIDE\nEND\n") == 0
                , "-supcrt: accepted"
            );
                auto const*
            m = mineral (*i, "Calcite");
            check (
                  m && same (*m, reference)
                , "-supcrt CALCITE: SUPCRT92's data"
            );
                auto const*
            q = mineral (*i, "Quartz");
            check (
                  q && q->max_phase_transition_count == 1
                  && q->T[0] == supcrt92.get_mineral ("QUARTZ").T[0]
                , "-supcrt QUARTZ: with its phase transition"
            );
                auto const&
            phases = access::ext (*i)->hkf_phases;
                auto const
            it = phases.find ("CO2(g)");
                auto const*
            g = it == phases.end () ? nullptr
                : std::get_if <hkf::data_gas_t> (&it->second.data);
                auto const
            gas = supcrt92.get_gas ("CARBON-DIOXIDE");
            check (
                  g && close (g->DG, gas.DG) && close (g->S, gas.S)
                  && close (g->a, gas.a) && close (g->c, gas.c)
                , "-supcrt CARBON-DIOXIDE: a gas"
            );
        }
        {
                instance
            i (database);
            check (
                  i.run (
                      "CALCULISTO_HKF_PHASES\n    -units supcrt92\nCalcite\n"
                      "    -parameters " + calcite_printed + "\nEND\n"
                  ) == 0
                , "-units supcrt92 -parameters: accepted"
            );
                auto const*
            m = mineral (*i, "Calcite");
            check (
                  m && same (*m, reference)
                , "-units supcrt92: printed values converted as SUPCRT92 does"
            );
        }
        {
                instance
            i (database);
            check (
                  i.run (
                      "CALCULISTO_HKF_PHASES\nCalcite\n    -parameters "
                          + calcite_si (true) + "\nCalcite2\n    -parameters "
                          + calcite_si (false) + "\nEND\n"
                  ) == 0
                , "SI -parameters: accepted"
            );
                auto const*
            m = mineral (*i, "Calcite");
            check (
                  m && same (*m, reference)
                , "SI by default: values converted to SUPCRT92's units"
            );
                auto const*
            n = mineral (*i, "Calcite2");
            check (
                  n && n->T[0] == std::numeric_limits <double>::infinity ()
                , "no Tmax: no maximum temperature"
            );
        }
    }
} // namespace

    int
main (int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: test_hkf_input DATABASE\n";
        return 2;
    }
    try
    {
            std::string const
        database = read_file (argv[1]);
        test_species (database);
        test_phases (database);
    }
    catch (std::exception const& x)
    {
        std::cout << "FAILED: exception: " << x.what () << '\n';
        ++failures;
    }
    return report ();
}
