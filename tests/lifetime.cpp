// Phase 1 test: lifetime of the extension (doc/plan.md, "The extension
// object").
//
// - null as long as no CALCULISTO_ keyword has been read;
// - created by a CALCULISTO_ keyword, in the database or in the input;
// - kept across simulations;
// - copied with the Phreeqc instance (copy constructor and operator=);
// - reset when a database is loaded, and by clean_up.
//
// Usage: test_lifetime DATABASE

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "access.h"

    using
calculisto::phreeqc::access;

namespace
{
        int
    failures = 0;

        void
    check (bool condition, std::string const& what)
    {
        std::cout << (condition ? "ok:     " : "FAILED: ") << what << '\n';
        if (!condition)
            ++failures;
    }

        std::string
    read_file (char const* path)
    {
            std::ifstream
        file (path);
            std::ostringstream
        text;
        text << file.rdbuf ();
        return text.str ();
    }

    // Discards PHREEQC's messages. PHRQ_io deletes the streams it is given
    // (when the instance is destroyed or assigned), so each call gives it a
    // new one.
        void
    silence (Phreeqc& p)
    {
            std::ostream*
        sink = new std::ostringstream;
        p.Get_phrq_io ()->Set_output_ostream (sink);
        p.Get_phrq_io ()->Set_error_ostream (sink);
        p.Get_phrq_io ()->Set_log_ostream (sink);
        p.Get_phrq_io ()->Set_screen_on (false);
    }

        int
    load_database (Phreeqc& p, std::string const& text)
    {
        p.Get_phrq_io ()->push_istream (new std::istringstream (text));
            int const
        errors = p.read_database ();
        p.Get_phrq_io ()->clear_istream ();
        return errors;
    }

        int
    run (Phreeqc& p, std::string const& input)
    {
        p.Get_phrq_io ()->push_istream (new std::istringstream (input));
            int const
        errors = p.run_simulations ();
        p.Get_phrq_io ()->clear_istream ();
        return errors;
    }

        std::string const
    blocks = "CALCULISTO_WATER_MODEL\n"
        "    -eos phreeqc\n";

        std::string const
    simulations = "SOLUTION 1\nEND\nSOLUTION 2\nEND\n";
} // namespace

    int
main (int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: test_lifetime DATABASE\n";
        return 2;
    }
        std::string const
    database = read_file (argv[1]);
    check (!database.empty (), "database read");

    // Without any CALCULISTO_ keyword.
    {
            Phreeqc
        p;
        silence (p);
        p.do_initialize ();
        check (load_database (p, database) == 0, "plain database loaded");
        check (
              access::ext (p) == nullptr
            , "no extension after a plain database"
        );
        check (run (p, simulations) == 0, "simulations run");
        check (
              access::ext (p) == nullptr
            , "no extension after plain simulations"
        );
            Phreeqc
        q (p);
        check (access::ext (q) == nullptr, "no extension in a copy");
    }

    // CALCULISTO_ keyword in the database.
    {
            Phreeqc
        p;
        silence (p);
        p.do_initialize ();
        check (
              load_database (p, blocks + database) == 0
            , "database with CALCULISTO_ blocks loaded"
        );
        check (
              access::ext (p) != nullptr
            , "extension created by the database"
        );

            Phreeqc
        q (p);
        check (
              access::ext (q) != nullptr && access::ext (q) != access::ext (p)
            , "copy constructor copies the extension"
        );
        silence (q);
        check (run (q, simulations) == 0, "simulations run in the copy");
        check (
              access::ext (q) != nullptr
            , "extension kept across simulations"
        );

            Phreeqc
        r;
        silence (r);
        r.do_initialize ();
        r = p;
        silence (r);
        check (
              access::ext (r) != nullptr && access::ext (r) != access::ext (p)
            , "operator= copies the extension"
        );

        check (load_database (p, database) == 0, "plain database reloaded");
        check (
              access::ext (p) == nullptr
            , "extension reset by a database load"
        );
    }

    // CALCULISTO_ keyword in the input.
    {
            Phreeqc
        p;
        silence (p);
        p.do_initialize ();
        check (load_database (p, database) == 0, "plain database loaded");
        check (
              run (p, blocks + "END\n" + simulations) == 0
            , "simulations with CALCULISTO_ blocks run"
        );
        check (access::ext (p) != nullptr, "extension created by the input");
        // operator= calls clean_up, then copies the (plain) source. clean_up
        // cannot be tested alone: PHREEQC requires the instance to be
        // reinitialized after it (it deletes user_print without resetting
        // the pointer, so the destructor would delete it again).
            Phreeqc
        plain;
        silence (plain);
        plain.do_initialize ();
        load_database (plain, database);
        p = plain;
        silence (p);
        check (
              access::ext (p) == nullptr
            , "extension destroyed by clean_up (through operator=)"
        );
    }

    // Invalid input.
    {
            Phreeqc
        p;
        silence (p);
        p.do_initialize ();
        check (load_database (p, database) == 0, "plain database loaded");
        check (
              run (p, "CALCULISTO_WATER_MODEL\n    -eos iapws97\nEND\n") != 0
            , "unknown model rejected"
        );
    }

    std::cout << (failures ? "FAILED\n" : "PASSED\n");
    return failures ? 1 : 0;
}
