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

    // HKF data of an aqueous species.
    struct aqueous_species
    {
        hkf::data_aqueous_species_t data {};
        // The charge comes from SUPCRT92 with -supcrt; with -parameters, it
        // is taken from the PHREEQC species when the data are used.
        bool charge_known = false;
        // Origin of the data, for messages: "SUPCRT92 NAME" or "parameters".
        std::string source;
    };

    // HKF data of a phase: a mineral (with up to three phase transitions
    // from SUPCRT92, none with -parameters) or a gas (from SUPCRT92).
    struct phase
    {
        std::variant<hkf::data_mineral_t, hkf::data_gas_t> data {};
        std::string source;
    };

    // Number of values of -parameters.
    constexpr std::size_t aqueous_parameter_count = 10;  // G H S a1 a2 a3 a4 c1 c2 omega
    constexpr std::size_t phase_parameter_count = 7;     // G H S V a b c [Tmax]

    // Data from the values of -parameters, converted from the given units.
    // Throws failure_e if the number of values is wrong.
    aqueous_species aqueous_from_parameters (const std::vector<double>& values,
        units u);
    phase phase_from_parameters (const std::vector<double>& values, units u);

    // Data from SUPCRT92 (sprons92.dat, as built into the hkf library).
    // Names are case sensitive. Throws failure_e if the name is unknown, is
    // not of the right kind, or has no usable data.
    aqueous_species supcrt92_aqueous_species (const std::string& name);
    phase supcrt92_phase (const std::string& name);
} // namespace calculisto::phreeqc::hkf_data

#endif
