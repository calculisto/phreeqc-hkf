// Runs PhreeqcRM on cells made of the solution 1 and the equilibrium phases 1
// of an input file, each at its own temperature and pressure, and prints the
// selected output 1 of each cell, one line per cell, with all the digits of
// its values (its headings go to the standard error).
//
// Usage: phreeqcrm_run DATABASE INPUT THREADS T P [T P ...]
//   THREADS    the number of threads of PhreeqcRM (1 without OpenMP)
//   T P        the temperature (C) and pressure (atm) of a cell
//
// Built in the build tree (tests/CMakeLists.txt), and against the installed
// library by the consumer test (tests/phreeqcrm_consumer).

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>
#include <vector>

#include "PhreeqcRM.h"

    int
main (int argc, char* argv[])
{
    if (argc < 6 or argc % 2 != 0)
    {
        std::fprintf (stderr, "Usage: phreeqcrm_run DATABASE INPUT THREADS "
            "T P [T P ...]\n");
        return 2;
    }
        std::vector <double>
      temperature
    , pressure;
    for (int i = 4; i + 1 < argc; i += 2)
    {
        temperature.push_back (std::atof (argv[i]));
        pressure.push_back (std::atof (argv[i + 1]));
    }
        std::size_t const
    cells = temperature.size ();
    try
    {
            PhreeqcRM
        rm (static_cast <int> (cells), std::atoi (argv[3]));
        // Errors throw exceptions.
        rm.SetErrorHandlerMode (1);
        rm.SetSelectedOutputOn (true);
        // Concentrations in mol/L.
        rm.SetUnitsSolution (2);
        if (rm.LoadDatabase (argv[1]) != IRM_OK
            or rm.RunFile (true, true, true, argv[2]) != IRM_OK)
        {
            std::fprintf (stderr, "%s\n", rm.GetErrorString ().c_str ());
            return 1;
        }
        rm.FindComponents ();
        // Each cell: the solution 1 and the equilibrium phases 1 (the
        // 7 kinds of initial conditions, cell by cell; -1: none).
            std::vector <int>
        initial (7 * cells, -1);
        for (std::size_t i = 0; i < cells; ++i)
        {
            initial[i] = 1;
            initial[cells + i] = 1;
        }
        rm.InitialPhreeqc2Module (initial);
        rm.SetTemperature (temperature);
        rm.SetPressure (pressure);
        rm.SetTime (0);
        rm.SetTimeStep (0);
        if (rm.RunCells () != IRM_OK)
        {
            std::fprintf (stderr, "%s\n", rm.GetErrorString ().c_str ());
            return 1;
        }
        rm.SetCurrentSelectedOutputUserNumber (1);
            std::vector <double>
        values;
        rm.GetSelectedOutput (values);
            std::size_t const
        columns = static_cast <std::size_t> (
            rm.GetSelectedOutputColumnCount ()
        );
        for (std::size_t j = 0; j < columns; ++j)
        {
                std::string
            heading;
            rm.GetSelectedOutputHeading (static_cast <int> (j), heading);
            std::fprintf (stderr, " %s", heading.c_str ());
        }
        std::fprintf (stderr, "\n");
        // The values are stored column by column.
        for (std::size_t i = 0; i < cells; ++i)
        {
            for (std::size_t j = 0; j < columns; ++j)
            {
                std::printf (" %.17g", values[j * cells + i]);
            }
            std::printf ("\n");
        }
    }
    catch (std::exception const& x)
    {
        std::fprintf (stderr, "phreeqcrm_run: %s\n", x.what ());
        return 1;
    }
    return 0;
}
