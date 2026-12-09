// Parsers for the data blocks of the CALCULISTO_ keywords (doc/plan.md,
// "Keywords").

#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include "access.h"

    namespace
calculisto::phreeqc
{
namespace
{
    // The next token of an option line, in lower case.
        std::string
    next_token (char const*& next_char)
    {
            std::string
        token;
        Phreeqc::copy_token (token, &next_char);
        Phreeqc::str_tolower (token);
        return token;
    }

    // Reports a value that cannot be selected (yet).
        void
    bad_value (
          Phreeqc& p
        , std::string const& keyword
        , std::string const& option
        , std::string const& value
        , std::string const& available
    ){
        access::input_error (
              p
            , keyword + ": " + option + ": unknown value \"" + value
              + "\" (available: " + available + ")."
        );
    }

    // Reports a line that the keyword does not accept.
        void
    bad_line (Phreeqc& p, std::string const& keyword)
    {
        access::input_error (p, "Unknown input in " + keyword + " keyword.");
        access::error_detail (p, access::line_save (p));
    }

    // CALCULISTO_WATER_MODEL
    //     -eos         phreeqc | iapws95
    //     -dielectric  phreeqc | iapws | sverjensky_2014 | johnson_norton_1991
    //                  | uematsu_franck_1980
    //
    // The dielectric model follows the equation of state (default_dielectric)
    // unless -dielectric is given in the same block, whatever the order of
    // the options. Only -dielectric phreeqc is allowed with -eos phreeqc.
        void
    read_water_model (Phreeqc& p, extension& e)
    {
            std::string const
        keyword = "CALCULISTO_WATER_MODEL";
            char const*
        opt_list[] = {
            "eos",          // 0
            "dielectric",   // 1
        };
            int const
        count_opt_list = 2;
            water_eos const
        old_eos = e.eos;
            dielectric_model const
        old_dielectric = e.dielectric;
            bool
          eos_given = false
        , dielectric_given = false;
        for (bool done = false; !done;)
        {
                char const*
            next_char = nullptr;
            switch (access::get_option (
                  p
                , opt_list
                , count_opt_list
                , &next_char
            ))
            {
            case OPTION_EOF:
            case OPTION_KEYWORD:
                done = true;
                break;
            case 0:
            {
                    std::string const
                value = next_token (next_char);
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
                    std::string const
                value = next_token (next_char);
                if (value == "phreeqc")
                    e.dielectric = dielectric_model::phreeqc;
                else if (value == "iapws")
                    e.dielectric = dielectric_model::iapws;
                else if (value == "sverjensky_2014")
                    e.dielectric = dielectric_model::sverjensky_2014;
                else if (value == "johnson_norton_1991")
                    e.dielectric = dielectric_model::johnson_norton_1991;
                else if (value == "uematsu_franck_1980")
                    e.dielectric = dielectric_model::uematsu_franck_1980;
                else
                {
                    bad_value (
                          p
                        , keyword
                        , "-dielectric"
                        , value
                        , "phreeqc, iapws, sverjensky_2014, "
                          "johnson_norton_1991, uematsu_franck_1980"
                    );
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
            access::input_error (
                  p
                , keyword + ": the dielectric models iapws, sverjensky_2014, "
                  "johnson_norton_1991 and uematsu_franck_1980 require -eos "
                  "iapws95 (they depend on the density of water)."
            );
            e.eos = old_eos;
            e.dielectric = old_dielectric;
            return;
        }
        // A change of model invalidates PHREEQC's cache of the water
        // properties and log K (Phreeqc::k_temp).
        if (e.eos != old_eos || e.dielectric != old_dielectric)
            access::invalidate_k_temp (p);
    }

    // CALCULISTO_ACTIVITY_MODEL
    //     -model  database | helgeson_nacl
    //
    // helgeson_nacl: the model of Helgeson, Kirkham and Flowers (1981),
    // revised by Oelkers and Helgeson (1990), for NaCl-dominated solutions
    // (doc/plan.md, "Activity model"). It replaces the activity coefficients
    // of the aqueous species computed by PHREEQC, and so cannot be used with
    // the Pitzer or SIT models.
        void
    read_activity_model (Phreeqc& p, extension& e)
    {
            std::string const
        keyword = "CALCULISTO_ACTIVITY_MODEL";
            char const*
        opt_list[] = {
            "model",        // 0
        };
            int const
        count_opt_list = 1;
        for (bool done = false; !done;)
        {
                char const*
            next_char = nullptr;
            switch (access::get_option (
                  p
                , opt_list
                , count_opt_list
                , &next_char
            ))
            {
            case OPTION_EOF:
            case OPTION_KEYWORD:
                done = true;
                break;
            case 0:
            {
                    std::string const
                value = next_token (next_char);
                if (value == "database")
                    e.activity = activity_model::database;
                else if (value == "helgeson_nacl")
                {
                    if (access::pitzer_model (p) || access::sit_model (p))
                    {
                        access::input_error (
                              p
                            , keyword + ": -model helgeson_nacl cannot be used "
                              "with the Pitzer or SIT models of the database."
                        );
                        access::error_detail (p, access::line_save (p));
                        break;
                    }
                    e.activity = activity_model::helgeson_nacl;
                }
                else
                    bad_value (
                          p
                        , keyword
                        , "-model"
                        , value
                        , "database, helgeson_nacl"
                    );
                break;
            }
            case OPTION_ERROR:
                break;
            default:
                bad_line (p, keyword);
                break;
            }
        }
        // The activity coefficients change with the model.
        access::invalidate_k_temp (p);
    }

    // The values of an option line (numbers only). Returns false, after
    // reporting the error, if a token is not a number.
        bool
    read_numbers (
          Phreeqc& p
        , std::string const& context
        , char const* next_char
        , std::vector <double>& values
    ){
        values.clear ();
        for (std::string token;
            Phreeqc::copy_token (token, &next_char) != EMPTY;)
        {
                char*
            end = nullptr;
                double const
            value = std::strtod (token.c_str (), &end);
            if (end == token.c_str () || *end != '\0')
            {
                access::input_error (
                      p
                    , context + ": \"" + token + "\" is not a number."
                );
                access::error_detail (p, access::line_save (p));
                return false;
            }
            values.push_back (value);
        }
        return true;
    }

    // CALCULISTO_HKF_SPECIES and CALCULISTO_HKF_PHASES
    //     -units  si | supcrt92     # for the -parameters lines that follow
    // NAME                          # PHREEQC species or phase
    //     -supcrt          SUPCRT92_NAME
    //     -parameters      values...
    //     -gas_parameters  values...  # phases only: a gas
    //     -hydration       n          # species only: NAME = data + n H2O
    //
    // Each entry takes its data either from SUPCRT92 or from -parameters
    // (or -gas_parameters) (doc/plan.md, "Keywords"); -hydration may come
    // before or after them. The units go back to SI at the start of each
    // block.
        void
    read_hkf_data (Phreeqc& p, extension& e, bool phases)
    {
            std::string const
        keyword = phases ? "CALCULISTO_HKF_PHASES"
                         : "CALCULISTO_HKF_SPECIES";
            char const*
        opt_list[] = {
            "units",        // 0
            "supcrt",       // 1
            "parameters",   // 2
            "gas_parameters", // 3
            "hydration",    // 4
        };
            int const
        count_opt_list = 5;
            hkf_data::units
        units = hkf_data::units::si;
            std::string
        name;           // current entry
            bool
        has_data = false;
            std::optional <double>
        hydration;    // of the current entry
            std::vector <double>
        values;

        // An entry without data is an error; -hydration applies to the data
        // of the entry, given before or after it.
            auto const
        finish_entry = [&] {
            if (!name.empty () && !has_data)
                access::input_error (
                      p
                    , keyword + ": " + name
                      + ": no data (-supcrt or -parameters)."
                );
            else if (has_data && hydration)
                e.hkf_species[name].hydration = *hydration;
            hydration.reset ();
        };
        // An option that needs an entry, and at most one source of data.
            auto const
        check_entry = [&] (std::string const& option) {
            if (name.empty ())
            {
                access::input_error (
                      p
                    , keyword + ": " + option + " before the name of a "
                      + (phases ? "phase." : "species.")
                );
                access::error_detail (p, access::line_save (p));
                return false;
            }
            if (has_data)
            {
                access::input_error (
                      p
                    , keyword + ": " + name + ": data given twice "
                      "(use either -supcrt or -parameters)."
                );
                access::error_detail (p, access::line_save (p));
                return false;
            }
            return true;
        };
            auto const
        report = [&] (hkf_data::failure_e const& error) {
            access::input_error (
                  p
                , keyword + ": " + name + ": " + error.what ()
            );
            access::error_detail (p, access::line_save (p));
        };

        for (bool done = false; !done;)
        {
                char const*
            next_char = nullptr;
            switch (access::get_option (
                  p
                , opt_list
                , count_opt_list
                , &next_char
            ))
            {
            case OPTION_EOF:
            case OPTION_KEYWORD:
                finish_entry ();
                done = true;
                break;
            case OPTION_ERROR:
                break;
            case OPTION_DEFAULT:
            {
                // A new entry: the name of a species or phase.
                finish_entry ();
                    std::string
                token;
                Phreeqc::copy_token (name, &next_char);
                has_data = false;
                if (Phreeqc::copy_token (token, &next_char) != EMPTY)
                {
                    access::input_error (
                          p
                        , keyword + ": " + name + ": unexpected \"" + token
                          + "\" after the name."
                    );
                    access::error_detail (p, access::line_save (p));
                }
                break;
            }
            case 0:
            {
                    std::string const
                value = next_token (next_char);
                if (value == "si")
                    units = hkf_data::units::si;
                else if (value == "supcrt92")
                    units = hkf_data::units::supcrt92;
                else
                    bad_value (p, keyword, "-units", value, "si, supcrt92");
                break;
            }
            case 1:
            {
                if (!check_entry ("-supcrt"))
                {
                    break;
                }
                    std::string
                  supcrt_name
                , extra;
                Phreeqc::copy_token (supcrt_name, &next_char);
                if (supcrt_name.empty ()
                    || Phreeqc::copy_token (extra, &next_char) != EMPTY)
                {
                    access::input_error (
                          p
                        , keyword + ": " + name
                          + ": -supcrt takes one SUPCRT92 name."
                    );
                    access::error_detail (p, access::line_save (p));
                    break;
                }
                try
                {
                    if (phases)
                        e.hkf_phases[name]
                            = hkf_data::supcrt92_phase (supcrt_name);
                    else if (name == "H2O")
                        e.hkf_water = hkf_data::supcrt92_water (supcrt_name);
                    else
                        e.hkf_species[name]
                            = hkf_data::supcrt92_aqueous_species (supcrt_name);
                    has_data = true;
                }
                catch (hkf_data::failure_e const& error)
                {
                    report (error);
                }
                break;
            }
            case 3:
                if (!phases)
                {
                    access::input_error (
                          p
                        , keyword + ": -gas_parameters is for phases "
                          "(CALCULISTO_HKF_PHASES)."
                    );
                    access::error_detail (p, access::line_save (p));
                    break;
                }
                if (!check_entry ("-gas_parameters"))
                    break;
                if (!read_numbers (
                      p
                    , keyword + ": " + name + ": -gas_parameters"
                    , next_char
                    , values
                ))
                    break;
                try
                {
                    e.hkf_phases[name]
                        = hkf_data::gas_from_parameters (values, units);
                    has_data = true;
                }
                catch (hkf_data::failure_e const& error)
                {
                    report (error);
                }
                break;
            case 4:
            {
                    std::string const
                context = keyword + ": " + name + ": -hydration";
                if (phases || name == "H2O")
                {
                    access::input_error (
                          p
                        , keyword + ": -hydration is for aqueous species "
                          "(a hydrated mineral is a different phase)."
                    );
                    access::error_detail (p, access::line_save (p));
                    break;
                }
                if (name.empty ())
                {
                    access::input_error (
                          p
                        , keyword + ": -hydration before the name of a species."
                    );
                    access::error_detail (p, access::line_save (p));
                    break;
                }
                if (hydration)
                {
                    access::input_error (p, context + " given twice.");
                    access::error_detail (p, access::line_save (p));
                    break;
                }
                if (!read_numbers (p, context, next_char, values))
                    break;
                if (values.size () != 1)
                {
                    access::input_error (
                          p
                        , context + " takes one number "
                          "(the waters of hydration)."
                    );
                    access::error_detail (p, access::line_save (p));
                    break;
                }
                hydration = values[0];
                break;
            }
            case 2:
            {
                if (!check_entry ("-parameters"))
                    break;
                if (!read_numbers (
                      p
                    , keyword + ": " + name + ": -parameters"
                    , next_char
                    , values
                ))
                    break;
                try
                {
                    if (phases)
                        e.hkf_phases[name]
                            = hkf_data::phase_from_parameters (values, units);
                    else if (name == "H2O")
                        e.hkf_water
                            = hkf_data::water_from_parameters (values, units);
                    else
                        e.hkf_species[name]
                            = hkf_data::aqueous_from_parameters (values, units);
                    has_data = true;
                }
                catch (hkf_data::failure_e const& error)
                {
                    report (error);
                }
                break;
            }
            }
        }
    }
} // namespace

    void
read_keyword (Phreeqc& p, int key)
{
        extension*&
    e = access::ext (p);
    if (!e)
        e = new extension;
    switch (key)
    {
    case Keywords::KEY_CALCULISTO_WATER_MODEL:
        read_water_model (p, *e);
        break;
    case Keywords::KEY_CALCULISTO_HKF_SPECIES:
    case Keywords::KEY_CALCULISTO_HKF_PHASES:
        read_hkf_data (p, *e, key == Keywords::KEY_CALCULISTO_HKF_PHASES);
        // The log K change with the data.
        e->hkf.clear ();
        e->formulas_checked.clear ();
        access::invalidate_k_temp (p);
        break;
    case Keywords::KEY_CALCULISTO_ACTIVITY_MODEL:
        read_activity_model (p, *e);
        break;
    default:
        break;
    }
}
} // namespace calculisto::phreeqc
