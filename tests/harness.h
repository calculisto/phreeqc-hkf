// Helpers shared by the tests of the extension: checks with a report on
// standard output, and PHREEQC instances fed from strings.

#pragma once

#include <cmath>
#include <format>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>

#include "access.h"

    namespace
calculisto::phreeqc::tests
{
    inline int
failures = 0;
    inline constexpr double
atm = 101325.;

// The shortest decimal text that reads back as x, for PHREEQC's input and the
// reports: std::to_string keeps only 6 decimals before C++26, which would
// pass PHREEQC a rounded value.
    inline std::string
exact_to_string (double x)
{
    return std::format ("{}", x);
}

    inline void
check (bool condition, std::string const& what)
{
    std::cout << (condition ? "ok:     " : "FAILED: ") << what << '\n';
    if (!condition)
        ++failures;
}

// The report of a comparison: both values with all their digits, and the
// tolerance.
    inline std::string
compared (
      std::string const& what
    , double a
    , double b
    , char const* kind
    , double tolerance
){
        std::ostringstream
    text;
    text.precision (std::numeric_limits <double>::max_digits10);
    text << what << " (" << a << " vs " << b << ", " << kind << " "
        << tolerance << ")";
    return text.str ();
}

// |a - b| <= tolerance
    inline void
check_abs (double a, double b, double tolerance, std::string const& what)
{
    check (
          std::fabs (a - b) <= tolerance
        , compared (what, a, b, "tolerance", tolerance)
    );
}

// |a - b| <= tolerance * max (|a|, |b|): symmetric in a and b.
    inline void
check_close (double a, double b, double tolerance, std::string const& what)
{
    check (
          std::fabs (a - b)
              <= tolerance * std::fmax (std::fabs (a), std::fabs (b))
        , compared (what, a, b, "relative tolerance", tolerance)
    );
}

    inline std::string
read_file (std::string const& path)
{
        std::ifstream
    file (path);
        std::ostringstream
    text;
    text << file.rdbuf ();
    return text.str ();
}

// A Phreeqc instance with a database loaded, whose messages are kept in
// messages (PHRQ_io deletes the stream it is given).
    struct
instance
{
        std::unique_ptr <Phreeqc>
    p = std::make_unique <Phreeqc> ();
        std::ostringstream*
    messages = new std::ostringstream;

        explicit
    instance (std::string const& database)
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
    run (std::string const& input)
    {
        messages->str ("");
        p->Get_phrq_io ()->push_istream (new std::istringstream (input));
            int const
        errors = p->run_simulations ();
        p->Get_phrq_io ()->clear_istream ();
        return errors;
    }

        int
    count (std::string const& text) const
    {
            std::string const
        s = messages->str ();
            int
        n = 0;
        for (auto i = s.find (text); i != std::string::npos;
             i = s.find (text, i + 1))
            ++n;
        return n;
    }

        Phreeqc&
    operator * () { return *p; }
};


// Prints the result and returns the exit status of the test program.
    inline int
report ()
{
    std::cout << (failures ? "FAILED\n" : "PASSED\n");
    return failures ? 1 : 0;
}
} // namespace calculisto::phreeqc::tests
