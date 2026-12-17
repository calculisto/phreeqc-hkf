// The extension object: one per Phreeqc instance, created when the first
// CALCULISTO_ keyword is read (see hooks.h). It holds the models selected with
// the CALCULISTO_ keywords; these settings persist across simulations and are
// reset when a database is loaded (doc/plan.md, "The extension object").

#pragma once

#include <map>
#include <limits>
#include <set>
#include <string>
#include <unordered_map>

#include "hooks.h"
#include "hkf_data.h"
#include "hkf_logk.h"
#include "water.h"

    namespace
calculisto::phreeqc
{
// Equation of state of water (CALCULISTO_WATER_MODEL -eos).
    enum class
water_eos
{
    phreeqc,    // PHREEQC's own fit (calc_rho_0)
    iapws95,    // IAPWS R6-95
};

// Dielectric constant of water (CALCULISTO_WATER_MODEL -dielectric).
    enum class
dielectric_model
{
    phreeqc,            // PHREEQC's own fit (Bradley and Pitzer 1979)
    iapws,              // IAPWS R8-97
    sverjensky_2014,    // Sverjensky et al. 2014
    johnson_norton_1991,    // Johnson and Norton 1991 (SUPCRT92's)
    uematsu_franck_1980,    // Uematsu and Franck 1980
};

// Activity model of the aqueous species (CALCULISTO_ACTIVITY_MODEL -model).
    enum class
activity_model
{
    database,       // the database's own (PHREEQC's gammas)
    helgeson_nacl,  // Helgeson et al. (1981), revised by Oelkers and
                    // Helgeson (1990), NaCl-dominated solutions
};

// The dielectric model that goes with an equation of state, unless
// -dielectric is given explicitly.
    inline dielectric_model
default_dielectric (water_eos eos)
{
    return eos == water_eos::iapws95 ? dielectric_model::iapws
                                     : dielectric_model::phreeqc;
}

    class
extension
{
public:
        water_eos
    eos = water_eos::phreeqc;
        dielectric_model
    dielectric = dielectric_model::phreeqc;
        activity_model
    activity = activity_model::database;

    // True when every selected model is PHREEQC's own: the hooks then leave
    // all calculations to PHREEQC, without any warning.
        bool
    all_phreeqc () const
    {
        return eos == water_eos::phreeqc
            && dielectric == dielectric_model::phreeqc;
    }

    // HKF data read from CALCULISTO_HKF_SPECIES and CALCULISTO_HKF_PHASES,
    // by PHREEQC name (species or phase). Like PHREEQC's own species data,
    // they persist until another block redefines them or a new database is
    // loaded.
        std::map <std::string, hkf_data::aqueous_species>
    hkf_species;
        std::map <std::string, hkf_data::phase>
    hkf_phases;
    // Reference values of water (entry H2O of CALCULISTO_HKF_SPECIES).
        hkf_data::water_reference
    hkf_water;
    // Entries whose SUPCRT92 formula was checked against the PHREEQC species
    // or phase ("s:NAME" or "p:NAME"); cleared when the data change.
        std::set <std::string>
    formulas_checked;

    // Gibbs energies from the HKF data at the last state of water used (a
    // cache, cleared when the data change).
        hkf_logk::calculator
    hkf;

    // True when HKF data have been read.
        bool
    has_hkf_data () const
    {
        return !hkf_species.empty () || !hkf_phases.empty ();
    }

    // Caches (not settings) of the last values computed: the IAPWS-95
    // calculations are iterative, and the hooks are called at every
    // iteration of PHREEQC's solver with the same arguments.
        struct
        {
                double
            T = -1;
                water::saturation_t
            value {};
        }
    saturation_cache;

        struct
        {
                double
              T = -1
            , aw = -1;
                double
            pressure = 0;    // Pa, saturation pressure of the solution
        }
    solution_saturation_cache;

        struct
        {
                double
              T = -1
            , P = -1;
                double
            rho = 0;         // kg/m3
                double
            d_rho_d_P_at_T = 0;   // kg/m3/Pa
        }
    density_cache;

    // True while PHREEQC's own calc_vm runs, called by the calc_vm hook.
        bool
    in_calc_vm = false;
    // The term Γ of the activity model helgeson_nacl in the current
    // calculation (see gammas in extension.cpp); NaN until its first use in
    // the calculation (reset by calculation_started).
        double
    activity_gamma = std::numeric_limits <double>::quiet_NaN ();
    // PHREEQC's molar volumes of the species whose volume was replaced with
    // HKF's by the last calc_vm, by name (see delta_v_volume).
        std::unordered_map <std::string, double>
    phreeqc_volumes;

    // Warnings already issued: key -> simulation number. A warning is issued
    // once per simulation (doc/plan.md, "Validity ranges").
        std::map <std::string, int>
    warned;
};
} // namespace calculisto::phreeqc
