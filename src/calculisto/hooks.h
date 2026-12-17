// Interface between PHREEQC and the calculisto extension.
//
// This header is included by PHREEQC's own sources (through Phreeqc.h): it
// must not include any calculisto header, whose names would meet PHREEQC's
// macros (such as pi). The extension is a separate library (see
// src/calculisto/CMakeLists.txt); both are compiled in C++23 (see the
// top-level CMakeLists.txt).
//
// PHREEQC holds the extension through an opaque pointer, which is null as long
// as no CALCULISTO_ keyword has been read: PHREEQC then behaves exactly as the
// original. Every hook below is only called when that pointer is not null, and
// returns false when the extension leaves the calculation to PHREEQC.
//
// Every line of PHREEQC that calls into this header is marked "// calculisto"
// and listed in PATCHES.md.

#pragma once

#include <cstddef>
#include "phrqtype.h"

    class
Phreeqc;
    class
CReaction;
    class
reaction_temp;
    class
species;

    namespace
calculisto::phreeqc
{
// The extension: the models selected with the CALCULISTO_ keywords, and their
// data. Defined in extension.h, never complete in PHREEQC's sources.
    class
extension;

// Declared friend by Phreeqc, defined in access.h: the only way for the
// extension to reach PHREEQC's protected members, which it lists explicitly.
    class
access;

// Lifetime.

// Returns a copy of src (null if src is null).
    extension*
copy (extension const* src);
// Destroys ext (nothing if ext is null).
    void
destroy (extension* ext);

// Input.

// Reads the data block of a CALCULISTO_ keyword (key is a Keywords::KEYWORDS
// value), creating the extension if needed.
    void
read_keyword (Phreeqc& p, int key);

// Water properties, called at the start of Phreeqc::calc_rho_0 and
// Phreeqc::calc_dielectrics (before the LLNL early return). When true is
// returned, the hook has done everything the original function does (see
// "Side effects of the hooked functions" in doc/plan.md), and result is its
// return value.
    bool
calc_rho_0 (Phreeqc& p, LDBLE tc, LDBLE pa, LDBLE& result);
    bool
calc_dielectrics (Phreeqc& p, LDBLE tc, LDBLE pa, LDBLE& result);

// True when a water model other than PHREEQC's own is selected
// (CALCULISTO_WATER_MODEL): Phreeqc::calc_rho_0 and Phreeqc::calc_dielectrics
// then skip their LLNL early return, so that the selected models take effect
// with LLNL-type databases too.
    bool
water_model_selected (Phreeqc const& p);

// The pressure limit (atm) that replaces PHREEQC's limit for databases that
// are not LLNL-type (phreeqc_max, MAX_P_NONLLNL, 1500 atm), applied to the
// pressure of a fixed-volume gas phase: phreeqc_max with PHREEQC's own water,
// whose fits it protects; with another equation of state for water, 6 GPa
// (59215 atm), the upper limit of the widest-ranging model available. It is
// not a validity limit (the models' own warnings report those): it bounds the
// transient pressures of the iterations, which the Peng-Robinson equation can
// send far beyond any meaningful value.
    LDBLE
max_pressure (Phreeqc const& p, LDBLE phreeqc_max);

// Temperature (C) at which the LLNL_AQUEOUS_MODEL_PARAMETERS tables are read
// in Phreeqc::gammas: tc itself, or, outside the tables, the nearest end of
// the tables, with a warning (PHREEQC stops with an error there).
    LDBLE
llnl_temperature (Phreeqc& p, LDBLE tc);

// Activity coefficients, called at the end of Phreeqc::gammas (not with the
// Pitzer or SIT models): replaces the log gamma (lg) and the d(ln gamma)/d(mu)
// times moles (dg) of the aqueous species when an activity model is selected
// with CALCULISTO_ACTIVITY_MODEL.
    void
gammas (Phreeqc& p, LDBLE mu);

// Called by Phreeqc::set when it starts a calculation (after resetting the
// activity coefficients, not with the Pitzer or SIT models): resets the state
// the activity model carries between the iterations of a calculation, so that
// its results don't depend on the calculations made before.
    void
calculation_started (Phreeqc& p);

// Called by Phreeqc::model when it has converged (before it returns OK):
// checks of the converged solution (the limits of the activity model on its
// composition).
    void
model_converged (Phreeqc& p);

// Called by Phreeqc::set_and_run_wrapper when a calculation has failed with
// every set of convergence parameters (before PHREEQC's error): a warning on
// the cause and the remedy when the activity model can make the iterations
// fail from a poor starting point.
    void
convergence_failed (Phreeqc& p);

// Molar volumes, called at the start of Phreeqc::calc_vm and
// Phreeqc::calc_vm0 (before the LLNL early return), with the same contract.
    bool
calc_vm (Phreeqc& p, LDBLE tc, LDBLE pa);
    bool
calc_vm0 (
      Phreeqc& p
    , char const* species_name
    , LDBLE tc
    , LDBLE pa
    , LDBLE mu
    , LDBLE& result
);

// Log K of a reaction at tempk (K) and presPa (Pa), called by the
// reaction-based variants of Phreeqc::k_calc. When false is returned, PHREEQC
// computes log K from its own log K array.
    bool
k_calc (
      Phreeqc& p
    , CReaction const& rxn
    , LDBLE tempk
    , LDBLE presPa
    , LDBLE& logk
);
// The same for PHREEQC's working reaction (trxn), whose first count tokens
// are used.
    bool
k_calc (
      Phreeqc& p
    , reaction_temp const& rxn
    , std::size_t count
    , LDBLE tempk
    , LDBLE presPa
    , LDBLE& logk
);

// The molar volume of species s that PHREEQC's own pressure correction of log
// K uses (Phreeqc::calc_delta_v): PHREEQC's volume, also for the species
// whose volume (logk[vm_tc]) the extension replaced with HKF's, so that the
// reactions that keep PHREEQC's log K stay PHREEQC's.
    LDBLE
delta_v_volume (Phreeqc const& p, species const* s);

// True when log K depends on pressure even for a reaction whose delta V is 0,
// so that Phreeqc::k_temp must not skip it on a pressure-only change.
    bool
logk_depends_on_pressure (Phreeqc const& p);
} // namespace calculisto::phreeqc
