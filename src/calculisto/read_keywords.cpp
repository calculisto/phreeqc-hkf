// Parsers for the data blocks of the CALCULISTO_ keywords (doc/plan.md,
// "Keywords").
//
// Phase 1: only PHREEQC's own models can be selected; any other value, and
// any HKF data, is an input error.

#include <string>

#include "access.h"

namespace calculisto::phreeqc
{
namespace
{
    // The next token of an option line, in lower case.
    std::string
    next_token (const char*& next_char)
    {
        std::string token;
        Phreeqc::copy_token (token, &next_char);
        Phreeqc::str_tolower (token);
        return token;
    }

    // Reports a value that cannot be selected (yet).
    void
    bad_value (Phreeqc& p, const std::string& keyword, const std::string& option,
        const std::string& value, const std::string& available)
    {
        access::input_error (p, keyword + ": " + option + ": unknown value \""
            + value + "\" (available: " + available + ").");
    }

    // Reports a line that the keyword does not accept.
    void
    bad_line (Phreeqc& p, const std::string& keyword)
    {
        access::input_error (p, "Unknown input in " + keyword + " keyword.");
        access::error_detail (p, access::line_save (p));
    }

    // CALCULISTO_WATER_MODEL
    //     -eos         phreeqc
    //     -dielectric  phreeqc
    void
    read_water_model (Phreeqc& p, extension& e)
    {
        const std::string keyword = "CALCULISTO_WATER_MODEL";
        const char* opt_list[] = {
            "eos",          // 0
            "dielectric",   // 1
        };
        const int count_opt_list = 2;
        for (;;)
        {
            const char* next_char = nullptr;
            switch (access::get_option (p, opt_list, count_opt_list, &next_char))
            {
            case OPTION_EOF:
            case OPTION_KEYWORD:
                return;
            case 0:
            {
                const std::string value = next_token (next_char);
                if (value == "phreeqc")
                    e.eos = water_eos::phreeqc;
                else
                    bad_value (p, keyword, "-eos", value, "phreeqc");
                break;
            }
            case 1:
            {
                const std::string value = next_token (next_char);
                if (value == "phreeqc")
                    e.dielectric = dielectric_model::phreeqc;
                else
                    bad_value (p, keyword, "-dielectric", value, "phreeqc");
                break;
            }
            default:
                bad_line (p, keyword);
                break;
            }
        }
    }

    // CALCULISTO_HKF_SPECIES and CALCULISTO_HKF_PHASES: HKF data are not
    // supported yet; an empty block is accepted.
    void
    read_hkf_data (Phreeqc& p, const std::string& keyword)
    {
        for (;;)
        {
            const char* next_char = nullptr;
            switch (access::get_option (p, nullptr, 0, &next_char))
            {
            case OPTION_EOF:
            case OPTION_KEYWORD:
                return;
            default:
                access::input_error (p, keyword
                    + ": HKF data are not supported yet.");
                access::error_detail (p, access::line_save (p));
                break;
            }
        }
    }
} // namespace

    void
    read_keyword (Phreeqc& p, int key)
    {
        extension*& e = access::ext (p);
        if (!e)
            e = new extension;
        switch (key)
        {
        case Keywords::KEY_CALCULISTO_WATER_MODEL:
            read_water_model (p, *e);
            break;
        case Keywords::KEY_CALCULISTO_HKF_SPECIES:
            read_hkf_data (p, "CALCULISTO_HKF_SPECIES");
            break;
        case Keywords::KEY_CALCULISTO_HKF_PHASES:
            read_hkf_data (p, "CALCULISTO_HKF_PHASES");
            break;
        default:
            break;
        }
    }
} // namespace calculisto::phreeqc
