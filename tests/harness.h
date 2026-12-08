// Helpers shared by the tests of the extension: checks with a report on
// standard output, and PHREEQC instances fed from strings.

#pragma once

#include <cmath>
#include <format>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#include "access.h"

namespace calculisto::phreeqc::tests
{
    inline int failures = 0;
    constexpr double atm = 101325.;

    // The shortest decimal text that reads back as x, for PHREEQC's input and
    // the reports: std::to_string keeps only 6 decimals before C++26, which
    // would pass PHREEQC a rounded value.
    inline std::string
    exact_to_string (double x)
    {
        return std::format ("{}", x);
    }

    inline void
    check (bool condition, const std::string& what)
    {
        std::cout << (condition ? "ok:     " : "FAILED: ") << what << '\n';
        if (!condition)
            ++failures;
    }

    // |a - b| <= tolerance * |b|
    inline void
    check_close (double a, double b, double tolerance, const std::string& what)
    {
        const bool ok = std::fabs (a - b) <= tolerance * std::fabs (b);
        std::ostringstream text;
        text.precision (10);
        text << what << " (" << a << " vs " << b << ", relative tolerance "
             << tolerance << ")";
        check (ok, text.str ());
    }

    inline std::string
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


    // Prints the result and returns the exit status of the test program.
    inline int
    report ()
    {
        std::cout << (failures ? "FAILED\n" : "PASSED\n");
        return failures ? 1 : 0;
    }
} // namespace calculisto::phreeqc::tests
