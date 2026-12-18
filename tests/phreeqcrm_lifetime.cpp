// The extension in PhreeqcRM when a database is loaded again (option
// PHREEQC_HKF_PHREEQCRM).
//
// PhreeqcRM::LoadDatabase loads the database in every instance (workers,
// initial and utility) through IPhreeqc::LoadDatabase, which calls
// UnLoadDatabase (clean_up destroys the extension, init sets its pointer to
// null), then read_database. A database loaded again must give the results
// of a new PhreeqcRM with that database, bit for bit:
// - hkf.dat, then phreeqc.dat: none of hkf.dat's CALCULISTO_ settings is
//   left;
// - hkf.dat twice: the second load works (its settings would replace those
//   of the first one even without the reset).
// init alone would leak the extension: LeakSanitizer checks that clean_up
// destroys it.
//
// Usage: test_phreeqcrm_lifetime HKF_DAT PHREEQC_DAT INPUT
//   INPUT  tests/phreeqcrm_input.pqi

#include <cstddef>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "PhreeqcRM.h"

namespace
{
        int
    failures = 0;

        void
    check (bool condition, std::string const& what)
    {
        std::cout << (condition ? "ok:     " : "FAILED: ") << what << '\n';
        if (not condition)
            ++failures;
    }

    // Two cells, one per thread.
        std::vector <double> const
    temperature { 300, 100 };
        std::vector <double> const
    pressure { 500, 100 };

    // Loads database, runs input on every instance, and runs the cells of
    // the solution 1 and the equilibrium phases 1; the selected output 1.
        std::vector <double>
    run (PhreeqcRM& rm, std::string const& database, std::string const& input)
    {
            int const
        cells = rm.GetGridCellCount ();
        rm.LoadDatabase (database);
        rm.RunFile (true, true, true, input);
        rm.FindComponents ();
        // The 7 kinds of initial conditions, cell by cell (-1: none).
            std::vector <int>
        initial (7 * static_cast <std::size_t> (cells), -1);
        for (int i = 0; i < cells; ++i)
        {
            initial[static_cast <std::size_t> (i)] = 1;
            initial[static_cast <std::size_t> (cells + i)] = 1;
        }
        rm.InitialPhreeqc2Module (initial);
        rm.SetTemperature (temperature);
        rm.SetPressure (pressure);
        rm.SetTime (0);
        rm.SetTimeStep (0);
        rm.RunCells ();
        rm.SetCurrentSelectedOutputUserNumber (1);
            std::vector <double>
        values;
        rm.GetSelectedOutput (values);
        return values;
    }

    // A PhreeqcRM with two threads, whose errors throw exceptions (their
    // messages go to the standard error).
        struct
    phreeqcrm_t : PhreeqcRM
    {
        phreeqcrm_t ()
            : PhreeqcRM (static_cast <int> (temperature.size ()), 2)
        {
            SetErrorHandlerMode (1);
            SetSelectedOutputOn (true);
        }
    };
} // namespace

    int
main (int argc, char* argv[])
{
    if (argc != 4)
    {
        std::cerr << "Usage: test_phreeqcrm_lifetime HKF_DAT PHREEQC_DAT "
            "INPUT\n";
        return 2;
    }
        std::string const
      hkf_dat = argv[1]
    , phreeqc_dat = argv[2]
    , input = argv[3];
    try
    {
            std::vector <double>
          hkf
        , phreeqc;
        {
                phreeqcrm_t
            rm;
            hkf = run (rm, hkf_dat, input);
        }
        {
                phreeqcrm_t
            rm;
            phreeqc = run (rm, phreeqc_dat, input);
        }
        check (
              not hkf.empty () and hkf.size () == phreeqc.size ()
            , "selected output of both databases"
        );
        check (hkf != phreeqc, "hkf.dat's results are not phreeqc.dat's");
        {
                phreeqcrm_t
            rm;
            run (rm, hkf_dat, input);
            check (
                  run (rm, phreeqc_dat, input) == phreeqc
                , "hkf.dat, then phreeqc.dat: phreeqc.dat's results"
            );
        }
        {
                phreeqcrm_t
            rm;
            run (rm, hkf_dat, input);
            check (
                  run (rm, hkf_dat, input) == hkf
                , "hkf.dat twice: hkf.dat's results"
            );
        }
    }
    catch (std::exception const& x)
    {
        std::cerr << "test_phreeqcrm_lifetime: " << x.what () << '\n';
        return 1;
    }
    std::cout << (failures ? "FAILED\n" : "PASSED\n");
    return failures ? 1 : 0;
}
