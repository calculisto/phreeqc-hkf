// Standard Gibbs energies of species and phases from their HKF data, for the
// log K of PHREEQC's reactions (doc/plan.md, "Computing log K with HKF").
//
// Like water.h, this interface does not depend on PHREEQC: hkf_logk.cpp
// includes the hkf library but not Phreeqc.h (whose pi macro clashes with
// std::numbers::pi). SI units: K, Pa, kg/m3, J/mol.
//
// The Gibbs energies are apparent Gibbs energies of formation (Benson-Helgeson
// convention, as in SUPCRT92), at the temperature and pressure of the state:
// the log K of a reaction is -sum (nu_i G_i) / (R T ln 10).

#pragma once

#include <memory>
#include <string>
#include <utility>

#include "hkf_data.h"

namespace calculisto::phreeqc::hkf_logk
{
    // Dielectric model of the Born functions.
    enum class dielectric
    {
        iapws_r8_97,
        sverjensky_2014,
        johnson_norton_1991,
        uematsu_franck_1980,
    };

    // Gas constant (SUPCRT92's, 1.9872 cal/mol/K), J/mol/K.
    extern const double gas_constant;

    // Gibbs energies at one state of water (T, P, density), cached until the
    // state or the dielectric model changes, or clear () is called.
    class calculator
    {
    public:
        calculator ();
        ~calculator ();
        calculator (const calculator&);
        calculator& operator= (const calculator&);

        // Temperature (K), pressure (Pa) and density of water (kg/m3, which
        // may be that of metastable liquid water), and the dielectric model.
        void set_state (double T, double P, double rho, dielectric model);

        // The reference values of water (see hkf_data::water_reference).
        void set_water_reference (const hkf_data::water_reference& reference);

        // Forgets the cached Gibbs energies (after the data changed).
        void clear ();

        // Water: from IAPWS-95's enthalpy and entropy, anchored by the
        // reference values.
        double water ();
        // The electron, with the standard hydrogen electrode convention:
        // G(e-) = 1/2 G(H2,g) - G(H+), with G(H+) = 0 and the H2 gas of
        // SUPCRT92 (standard state 1 bar).
        double electron ();
        // An aqueous species, with the given charge (used for its Born
        // coefficient), and its waters of hydration if any. name is the key
        // of the cache.
        double species (const std::string& name,
            const hkf_data::aqueous_species& data, double charge);
        // The standard molal volume of an aqueous species, m3/mol (with its
        // waters of hydration).
        double volume (const std::string& name,
            const hkf_data::aqueous_species& data, double charge);
        // A phase. The standard state of gases is converted to 1 atm, the
        // unit of partial pressures in PHREEQC (SUPCRT92's is 1 bar).
        double phase (const std::string& name, const hkf_data::phase& data);

        // Parameters of the activity model of Helgeson, Kirkham and Flowers
        // (1981), revised by Oelkers and Helgeson (1990), for NaCl-dominated
        // solutions, at the state of water (see activity_nacl in
        // hkf_logk.cpp).
        struct nacl_activity_t
        {
            double b_gamma;     // extended term parameter b_γ of NaCl, kg/mol
            double ion_size;    // å = rₑ(Na+) + rₑ(Cl-), Å
        };
        nacl_activity_t nacl_activity ();

    private:
        // G and V of an aqueous species (cached together).
        std::pair<double, double> species_properties (const std::string& name,
            const hkf_data::aqueous_species& data, double charge);
        struct impl;
        std::unique_ptr<impl> d;
    };
} // namespace calculisto::phreeqc::hkf_logk
