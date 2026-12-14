// HKF data of species and phases: unit conversions and SUPCRT92 lookups (see
// hkf_data.h).

#include "hkf_data.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <string_view>

#include <calculisto/hkf/database_supcrt92_prons.hpp>

    namespace
calculisto::phreeqc::hkf_data
{
namespace
{
        namespace
    prons = calculisto::thermodynamics::hkf::database;

        constexpr double
    joule_per_calorie = 4.184;
        constexpr double
    pascal_per_bar = 1e5;

    // SUPCRT92's markers of missing values (sup92d.f, XNULLM and XNULLA):
    // 999999 for minerals and gases, 999 for the a1-a4 of aqueous species
    // (whose scale factors are applied to the marker too).
        constexpr double
    null_mineral = 999999.;
        constexpr double
    null_aqueous = 999.;

        std::string
    count_message (std::size_t expected, std::size_t given, char const* what)
    {
        return "-parameters: " + std::to_string (expected)
            + " values expected (" + what + "), " + std::to_string (given)
            + " given.";
    }

        char const*
    kind_name (prons::species_type_t t)
    {
        switch (t)
        {
        case prons::species_type_t::mineral: return "a mineral";
        case prons::species_type_t::gas: return "a gas";
        case prons::species_type_t::aqueous_species:
            return "an aqueous species";
        }
        return "";
    }

    // The kind of a SUPCRT92 name; throws failure_e if it is unknown.
        prons::species_type_t
    supcrt92_kind (std::string const& name)
    {
            auto const&
        names = prons::supcrt92_prons_data::name_to_type;
            auto const
        it = names.find (name);
        if (it == names.end ())
            throw failure_e ("-supcrt: \"" + name + "\" is not in SUPCRT92's "
                "database (names are case sensitive, as in sprons92.dat).");
        return it->second;
    }

    // The elemental composition of a SUPCRT92 entry, from whichever of its
    // formula fields has the form Element(n)... (for aqueous species followed
    // by the charge, +(n) or -(n), ignored here): the fourth field for
    // minerals and aqueous species, the third for gases. Two quirks of
    // sprons92.dat are accepted: a stray ')' (albite: Si(3))O(8)), and a
    // count that is not a number, an unspecified number of waters that the
    // data exclude (amorphous silica: Si(1)O(2)H(2N)O(N)), whose terms are
    // ignored.
        composition
    supcrt92_composition (hkf::data_species_t const& d)
    {
        for (std::string_view const f
            : { d.chemical_formula_elemental, d.abbreviation })
        {
                composition
            c;
                std::size_t
            i = 0;
                bool
            ok = !f.empty ();
            while (ok && i < f.size () && f[i] != '+' && f[i] != '-')
            {
                if (f[i] == ')' && i > 0)
                {
                    ++i;
                    continue;
                }
                    std::size_t
                j = i;
                if (!std::isupper (static_cast <unsigned char> (f[j])))
                {
                    ok = false;
                    break;
                }
                ++j;
                while (j < f.size ()
                    && std::islower (static_cast <unsigned char> (f[j])))
                {
                    ++j;
                }
                    std::string const
                element (f.substr (i, j - i));
                if (j >= f.size () || f[j] != '(')
                {
                    ok = false;
                    break;
                }
                    std::size_t const
                k = f.find (')', j);
                if (k == std::string_view::npos)
                {
                    ok = false;
                    break;
                }
                    std::string const
                count (f.substr (j + 1, k - j - 1));
                    char*
                end = nullptr;
                    double const
                n = std::strtod (count.c_str (), &end);
                if (!count.empty () && *end == '\0')
                    c[element] += n;
                i = k + 1;
            }
            if (ok && !c.empty ())
                return c;
        }
        return {};
    }
} // namespace

    aqueous_species
aqueous_from_parameters (std::vector <double> const& v, units u)
{
    if (v.size () != aqueous_parameter_count)
    {
        throw failure_e (count_message (
              aqueous_parameter_count
            , v.size ()
            , "G H S a1 a2 a3 a4 c1 c2 omega"
        ));
    }
        aqueous_species
    r;
        auto&
    d = r.data;
    if (u == units::supcrt92)
    {
        // Printed values: cal, bar; a1 x 10, a2 x 1e-2, a4 x 1e-4,
        // c2 x 1e-4, omega x 1e-5 (sup92d.f, getaqs).
        d.DG = v[0];
        d.DH = v[1];
        d.S = v[2];
        d.a_1 = v[3] * 1e-1;
        d.a_2 = v[4] * 1e2;
        d.a_3 = v[5];
        d.a_4 = v[6] * 1e4;
        d.c_1 = v[7];
        d.c_2 = v[8] * 1e4;
        d.omega = v[9] * 1e5;
    }
    else
    {
        // SI: J/mol, J/(mol K), a1 J/(mol Pa), a2 J/mol, a3 J K/(mol Pa),
        // a4 J K/mol, c1 J/(mol K), c2 J K/mol, omega J/mol.
            double const
        cal = 1 / joule_per_calorie;
            double const
        cal_per_bar = pascal_per_bar / joule_per_calorie;
        d.DG = v[0] * cal;
        d.DH = v[1] * cal;
        d.S = v[2] * cal;
        d.a_1 = v[3] * cal_per_bar;
        d.a_2 = v[4] * cal;
        d.a_3 = v[5] * cal_per_bar;
        d.a_4 = v[6] * cal;
        d.c_1 = v[7] * cal;
        d.c_2 = v[8] * cal;
        d.omega = v[9] * cal;
    }
    d.charge = 0;
    r.charge_known = false;
    r.source = "parameters";
    return r;
}

    phase
phase_from_parameters (std::vector <double> const& v, units u)
{
    if (v.size () != phase_parameter_count
        && v.size () != phase_parameter_count + 1)
    {
        throw failure_e (count_message (
              phase_parameter_count
            , v.size ()
            , "G H S V a b c, and optionally Tmax"
        ));
    }
        hkf::data_mineral_t
    d {};
    if (u == units::supcrt92)
    {
        // Printed values: cal, cm3; Maier-Kelley b x 1e3, c x 1e-5
        // (sup92d.f, getmin).
        d.DG = v[0];
        d.DH = v[1];
        d.S = v[2];
        d.V = v[3];
        d.a[0] = v[4];
        d.b[0] = v[5] * 1e-3;
        d.c[0] = v[6] * 1e5;
    }
    else
    {
        // SI: J/mol, J/(mol K), m3/mol; Cp = a + b T + c / T^2 in
        // J/(mol K).
            double const
        cal = 1 / joule_per_calorie;
        d.DG = v[0] * cal;
        d.DH = v[1] * cal;
        d.S = v[2] * cal;
        d.V = v[3] * 1e6;
        d.a[0] = v[4] * cal;
        d.b[0] = v[5] * cal;
        d.c[0] = v[6] * cal;
    }
    // No phase transition; T[0] holds the maximum temperature of the heat
    // capacity, as in the hkf library's SUPCRT92 data.
    d.max_phase_transition_count = 0;
    d.T[0] = v.size () > phase_parameter_count
        ? v[phase_parameter_count]
        : std::numeric_limits <double>::infinity ();
    if (!(d.T[0] > 298.15))
        throw failure_e ("-parameters: Tmax must be above 298.15 K.");
    return { d, "parameters", {} };
}

    phase
gas_from_parameters (std::vector <double> const& v, units u)
{
    if (v.size () != gas_parameter_count
        && v.size () != gas_parameter_count + 1)
    {
        throw failure_e ("-gas_parameters: "
            + std::to_string (gas_parameter_count)
            + " values expected (G H S a b c, and "
            "optionally Tmax), " + std::to_string (v.size ()) + " given.");
    }
        hkf::data_gas_t
    d {};
    if (u == units::supcrt92)
    {
        // Printed values: cal; Maier-Kelley b x 1e3, c x 1e-5 (sup92d.f,
        // getgas).
        d.DG = v[0];
        d.DH = v[1];
        d.S = v[2];
        d.a = v[3];
        d.b = v[4] * 1e-3;
        d.c = v[5] * 1e5;
    }
    else
    {
        // SI: J/mol, J/(mol K); Cp = a + b T + c / T^2 in J/(mol K).
            double const
        cal = 1 / joule_per_calorie;
        d.DG = v[0] * cal;
        d.DH = v[1] * cal;
        d.S = v[2] * cal;
        d.a = v[3] * cal;
        d.b = v[4] * cal;
        d.c = v[5] * cal;
    }
    d.V = 0;
    d.T_max = v.size () > gas_parameter_count
        ? v[gas_parameter_count]
        : std::numeric_limits <double>::infinity ();
    if (!(d.T_max > 298.15))
        throw failure_e ("-gas_parameters: Tmax must be above 298.15 K.");
    return { d, "parameters", {} };
}

    water_reference
water_from_parameters (std::vector <double> const& v, units u)
{
    if (v.size () != water_parameter_count)
    {
        throw failure_e (count_message (
              water_parameter_count
            , v.size ()
            , "G H S of water at 25 C, 1 bar"
        ));
    }
    // Stored in SI.
        double const
    f = u == units::supcrt92 ? joule_per_calorie : 1.;
        water_reference
    r;
    r.supcrt92 = false;
    r.G = v[0] * f;
    r.H = v[1] * f;
    r.S = v[2] * f;
    r.source = "parameters";
    return r;
}

    water_reference
supcrt92_water (std::string const& name)
{
    if (name != "H2O")
    {
        throw failure_e ("-supcrt: the entry H2O takes the SUPCRT92 name "
            "H2O, not \"" + name + "\".");
    }
        water_reference
    r;
    r.supcrt92 = true;
    r.source = "SUPCRT92 H2O";
    return r;
}

    aqueous_species
supcrt92_aqueous_species (std::string const& name)
{
        prons::species_type_t const
    t = supcrt92_kind (name);
    if (t != prons::species_type_t::aqueous_species)
    {
        throw failure_e ("-supcrt: \"" + name + "\" is " + kind_name (t)
            + " in SUPCRT92, not an aqueous species.");
    }
    // get_aqueous_species replaces missing a1-a4 by 0, as SUPCRT92 does
    // (rep92d.f); the extension rejects such species, so the marker is
    // looked for in the raw data.
        auto const&
    names = prons::supcrt92_prons_data::aqueous_species_name_to_index;
        auto const
    index = static_cast <std::size_t> (names.at (name));
    if (prons::supcrt92_prons_data::aqueous_species.at (index).a_3
        == null_aqueous)
    {
        throw failure_e ("-supcrt: SUPCRT92 gives no equation-of-state "
            "parameters (a1-a4) for \"" + name + "\".");
    }
        aqueous_species
    r;
    r.data = prons::supcrt92_prons.get_aqueous_species (name);
    r.elements = supcrt92_composition (r.data);
    r.charge_known = true;
    r.source = "SUPCRT92 " + name;
    return r;
}

    phase
supcrt92_phase (std::string const& name)
{
        prons::species_type_t const
    t = supcrt92_kind (name);
    if (t == prons::species_type_t::aqueous_species)
    {
        throw failure_e ("-supcrt: \"" + name + "\" is an aqueous species "
            "in SUPCRT92, not a mineral or a gas.");
    }
        std::string const
    source = "SUPCRT92 " + name;
    if (t == prons::species_type_t::gas)
    {
            auto const
        d = prons::supcrt92_prons.get_gas (name);
        if (d.DG == null_mineral)
            throw failure_e ("-supcrt: SUPCRT92 gives no Gibbs energy "
                "for \"" + name + "\".");
        return { d, source, supcrt92_composition (d) };
    }
    // get_mineral replaces missing values by 0, as SUPCRT92 does for the
    // phase transitions (rep92d.f); a missing Gibbs energy is an error.
        auto const&
    names = prons::supcrt92_prons_data::mineral_name_to_index;
        auto const
    index = static_cast <std::size_t> (names.at (name));
    if (prons::supcrt92_prons_data::minerals.at (index).DG == null_mineral)
    {
        throw failure_e ("-supcrt: SUPCRT92 gives no Gibbs energy for \""
            + name + "\".");
    }
        auto const
    d = prons::supcrt92_prons.get_mineral (name);
    return { d, source, supcrt92_composition (d) };
}

    std::string
to_string (composition const& c)
{
        std::string
    s;
    for (auto const& [element, n] : c)
    {
            char
        buffer[32];
        std::snprintf (buffer, sizeof buffer, "%g", n);
        s += (s.empty () ? "" : " ") + element + buffer;
    }
    return s;
}
} // namespace calculisto::phreeqc::hkf_data
