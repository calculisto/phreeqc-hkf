// Parsers for the data blocks of the CALCULISTO_ keywords (doc/plan.md,
// "Keywords").
//
// HKF data are not supported yet (Phase 3): they are an input error.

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
    //     -eos         phreeqc | iapws95
    //     -dielectric  phreeqc | iapws | sverjensky_2014 | uematsu_1980
    //
    // The dielectric model follows the equation of state (default_dielectric)
    // unless -dielectric is given in the same block, whatever the order of
    // the options. Only -dielectric phreeqc is allowed with -eos phreeqc.
    void
    read_water_model (Phreeqc& p, extension& e)
    {
        const std::string keyword = "CALCULISTO_WATER_MODEL";
        const char* opt_list[] = {
            "eos",          // 0
            "dielectric",   // 1
        };
        const int count_opt_list = 2;
        const water_eos old_eos = e.eos;
        const dielectric_model old_dielectric = e.dielectric;
        bool eos_given = false, dielectric_given = false;
        for (bool done = false; !done;)
        {
            const char* next_char = nullptr;
            switch (access::get_option (p, opt_list, count_opt_list, &next_char))
            {
            case OPTION_EOF:
            case OPTION_KEYWORD:
                done = true;
                break;
            case 0:
            {
                const std::string value = next_token (next_char);
                if (value == "phreeqc")
                    e.eos = water_eos::phreeqc;
                else if (value == "iapws95")
                    e.eos = water_eos::iapws95;
                else
                {
                    bad_value (p, keyword, "-eos", value, "phreeqc, iapws95");
                    break;
                }
                eos_given = true;
                break;
            }
            case 1:
            {
                const std::string value = next_token (next_char);
                if (value == "phreeqc")
                    e.dielectric = dielectric_model::phreeqc;
                else if (value == "iapws")
                    e.dielectric = dielectric_model::iapws;
                else if (value == "sverjensky_2014")
                    e.dielectric = dielectric_model::sverjensky_2014;
                else if (value == "uematsu_1980")
                    e.dielectric = dielectric_model::uematsu_1980;
                else
                {
                    bad_value (p, keyword, "-dielectric", value,
                        "phreeqc, iapws, sverjensky_2014, uematsu_1980");
                    break;
                }
                dielectric_given = true;
                break;
            }
            default:
                bad_line (p, keyword);
                break;
            }
        }
        if (eos_given && !dielectric_given)
            e.dielectric = default_dielectric (e.eos);
        // The density-based dielectric models need the IAPWS-95 density
        // (doc/plan.md, "Keywords"). The check is made on the resulting
        // settings, since they persist from one block to the next.
        if (e.eos == water_eos::phreeqc
            && e.dielectric != dielectric_model::phreeqc)
        {
            access::input_error (p, keyword + ": the dielectric models "
                "iapws, sverjensky_2014 and uematsu_1980 require -eos "
                "iapws95 (they depend on the density of water).");
            e.eos = old_eos;
            e.dielectric = old_dielectric;
            return;
        }
        // A change of model invalidates PHREEQC's cache of the water
        // properties and log K (Phreeqc::k_temp).
        if (e.eos != old_eos || e.dielectric != old_dielectric)
            access::invalidate_k_temp (p);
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
