// The extension object: one per Phreeqc instance, created when the first
// CALCULISTO_ keyword is read (see hooks.h). It holds the models selected with
// the CALCULISTO_ keywords; these settings persist across simulations and are
// reset when a database is loaded (doc/plan.md, "The extension object").

#pragma once

#include "hooks.h"

namespace calculisto::phreeqc
{
    // Equation of state of water (CALCULISTO_WATER_MODEL -eos).
    enum class water_eos
    {
        phreeqc,    // PHREEQC's own fit (calc_rho_0)
    };

    // Dielectric constant of water (CALCULISTO_WATER_MODEL -dielectric).
    enum class dielectric_model
    {
        phreeqc,    // PHREEQC's own fit (calc_dielectrics)
    };

    class extension
    {
    public:
        water_eos eos = water_eos::phreeqc;
        dielectric_model dielectric = dielectric_model::phreeqc;

        // True when every selected model is PHREEQC's own: the hooks then
        // leave all calculations to PHREEQC.
        bool
        all_phreeqc () const
        {
            return eos == water_eos::phreeqc
                && dielectric == dielectric_model::phreeqc;
        }
    };
} // namespace calculisto::phreeqc
