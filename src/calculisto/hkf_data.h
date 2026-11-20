// HKF data of species and phases, as read from the CALCULISTO_HKF_SPECIES and
// CALCULISTO_HKF_PHASES blocks (doc/plan.md, "Keywords").
//
// The data are stored as the hkf library expects them: SUPCRT92's units
// (calorie, bar, cm3) without its printed scale factors. Input values are
// converted from the units selected with -units: plain SI (the default) or
// SUPCRT92's printed values.
//
// This file does not include Phreeqc.h (whose pi macro clashes with
// std::numbers::pi).

#ifndef CALCULISTO_PHREEQC_HKF_DATA_H
#define CALCULISTO_PHREEQC_HKF_DATA_H

#include <map>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include <calculisto/hkf/database.hpp>

namespace calculisto::phreeqc::hkf_data
{
    namespace hkf = calculisto::thermodynamics::hkf;

    // Errors in the HKF data (unknown SUPCRT92 name, missing values, ...).
    struct failure_e : std::runtime_error
    {
        using std::runtime_error::runtime_error;
    };

    // Units of the values given with -parameters.
    enum class units
    {
        si,         // J, Pa, m3, K; no scale factors
        supcrt92,   // SUPCRT92's printed values: cal, bar, cm3, K, with its
                    // scale factors
    };

    // Elemental composition of a SUPCRT92 entry (its elemental formula, for
    // example Ca(1)C(1)O(3)), to check it against the PHREEQC species or
    // phase it is given to. Empty for data given with -parameters.
    using composition = std::map<std::string, double>;

    // HKF data of an aqueous species.
    struct aqueous_species
    {
        hkf::data_aqueous_species_t data {};
        // The charge comes from SUPCRT92 with -supcrt; with -parameters, it
        // is taken from the PHREEQC species when the data are used.
        bool charge_known = false;
        // Origin of the data, for messages: "SUPCRT92 NAME" or "parameters".
        std::string source;
        composition elements;
        // Waters of hydration (-hydration n): the PHREEQC species is the
        // species of the data plus n H2O (H4SiO4 = SiO2,aq + 2 H2O), by the
        // convention that waters of hydration are part of the solvent:
        // G = G(data) + n G(H2O) and V = V(data) + n V(H2O), at any T and P.
        double hydration = 0;
    };

    // HKF data of a phase: a mineral (with up to three phase transitions
    // from SUPCRT92, none with -parameters) or a gas (from SUPCRT92 or
    // -gas_parameters).
    struct phase
    {
        std::variant<hkf::data_mineral_t, hkf::data_gas_t> data {};
        std::string source;
        composition elements;
    };

    // Reference values of water, which anchor its Gibbs energy at T and P
    // (computed from IAPWS-95) to the convention of the species data: given
    // with the entry H2O of CALCULISTO_HKF_SPECIES. The default is CODATA's
    // (Cox et al., 1989), on which hkf's water was built and which Thermoddem
    // uses; SUPCRT92's data were fitted with Helgeson and Kirkham's (1974),
    // about 9 cal/mol lower in G at 25 C.
    struct water_reference
    {
        // SUPCRT92's convention: its triple point values (h2o92d.f, tpset
        // and triple) applied to IAPWS-95's enthalpy and entropy, which have
        // the same zero (the liquid at the triple point).
        bool supcrt92 = false;
        // Otherwise G, H (J/mol) and S (J/mol/K) at 25 C, 1 bar.
        double G = -237140., H = -285830., S = 69.95;
        std::string source = "CODATA (default)";

        bool operator== (const water_reference&) const = default;
    };

    // Number of values of -parameters.
    constexpr std::size_t aqueous_parameter_count = 10;  // G H S a1 a2 a3 a4 c1 c2 omega
    constexpr std::size_t phase_parameter_count = 7;     // G H S V a b c [Tmax]
    constexpr std::size_t gas_parameter_count = 6;       // G H S a b c [Tmax]
    constexpr std::size_t water_parameter_count = 3;     // G H S

    // Data from the values of -parameters, converted from the given units.
    // Throws failure_e if the number of values is wrong.
    aqueous_species aqueous_from_parameters (const std::vector<double>& values,
        units u);
    phase phase_from_parameters (const std::vector<double>& values, units u);
    // A gas: no volume (V = 0), standard state the ideal gas at 1 bar.
    phase gas_from_parameters (const std::vector<double>& values, units u);
    water_reference water_from_parameters (const std::vector<double>& values,
        units u);

    // Data from SUPCRT92 (sprons92.dat, as built into the hkf library).
    // Names are case sensitive. Throws failure_e if the name is unknown, is
    // not of the right kind, or has no usable data.
    aqueous_species supcrt92_aqueous_species (const std::string& name);
    phase supcrt92_phase (const std::string& name);
    // A composition as a formula, for messages ("C1 O3").
    std::string to_string (const composition& c);

    // SUPCRT92's convention for water: name must be "H2O".
    water_reference supcrt92_water (const std::string& name);
} // namespace calculisto::phreeqc::hkf_data

#endif
