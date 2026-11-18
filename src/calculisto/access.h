// Access to the members of Phreeqc used by the extension.
//
// Phreeqc declares calculisto::phreeqc::access a friend (Phreeqc.h, marked
// "// calculisto"). Every member of Phreeqc that the extension reads or writes
// goes through this class, so that the dependencies on PHREEQC's internals
// are listed in one place.

#pragma once

#include "Phreeqc.h"
#include "extension.h"

namespace calculisto::phreeqc
{
    class access
    {
    public:
        // The extension held by p (null when no CALCULISTO_ keyword was read).
        static extension*&
        ext (Phreeqc& p)
        {
            return p.calculisto_extension;
        }

        static const extension*
        ext (const Phreeqc& p)
        {
            return p.calculisto_extension;
        }

        // Input.

        static int
        get_option (Phreeqc& p, const char** opt_list, int count_opt_list,
            const char** next_char)
        {
            return p.get_option (opt_list, count_opt_list, next_char);
        }

        // Reports an input error and counts it, as PHREEQC's readers do.
        static void
        input_error (Phreeqc& p, const std::string& message)
        {
            p.input_error++;
            p.error_msg (message.c_str (), false);
        }

        // Prints a further line about the error just reported, without
        // counting it again.
        static void
        error_detail (Phreeqc& p, const std::string& message)
        {
            p.error_msg (message.c_str (), false);
        }

        // The current input line, as read (for error messages).
        static const char*
        line_save (const Phreeqc& p)
        {
            return p.line_save;
        }
    };
} // namespace calculisto::phreeqc
