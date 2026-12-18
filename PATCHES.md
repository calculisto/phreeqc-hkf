# Changes to PHREEQC's sources

Every change made inside `phreeqc3/` (the PHREEQC subtree) is listed here. All
other code is in `src/calculisto/` (see [doc/plan.md](doc/plan.md), "Architecture").

The changes are 118 lines in 15 files, all added or modified (no line of
PHREEQC was deleted without replacement). Each one carries a `// calculisto`
comment, at its end (with a note after a colon where useful), or at its start
for the two comment lines that introduce the added `k_calc` variants, so that
the changes can be found after a `git subtree pull`:

```
grep -rn '// calculisto' phreeqc3/src
```

Each of the 15 files also begins with a comment, starting with
`// calculisto:`, that says who modified it and when, and points to the marked
lines and this file, as PHREEQC's user rights notice
(`phreeqc3/doc/NOTICE.TXT`) requires.

When no `CALCULISTO_` keyword is used, the extension pointer is null and none of
these changes has any effect: the outputs of PHREEQC's test cases are identical to
the original's (`tools/regression/regression.sh`, see
[doc/documentation.md](doc/documentation.md)).

PHREEQC's own `CMakeLists.txt` is not changed: the top-level `CMakeLists.txt` adds
the include directory of `hooks.h` to the `phreeqc` target and links it with the
extension (`src/calculisto/CMakeLists.txt`). As a consequence, the patched
`phreeqc3/` no longer builds on its own. PHREEQC's installation rules are not
used: the top-level `CMakeLists.txt` defines the installation.

## The extension object

| File | Function | Change |
|---|---|---|
| `Phreeqc.h` | (includes) | includes `calculisto/hooks.h` |
| `Phreeqc.h` | class `Phreeqc` | member `calculisto_extension` (opaque pointer to the extension); `friend class calculisto::phreeqc::access` |
| `Phreeqc.cpp` | `init` | sets the pointer to null (called by every constructor, and after `clean_up` by `operator=`) |
| `Phreeqc.cpp` | `InternalCopy` | destroys the instance's extension, then copies the source's (copy constructor and `operator=`) |
| `structures.cpp` | `clean_up` | destroys the extension (also called by the destructor and `operator=`) |
| `mainsubs.cpp` | `read_database` | destroys the extension: the settings are reset when a database is loaded |

## Keywords

| File | Function | Change |
|---|---|---|
| `PhreeqcKeywords/Keywords.h` | enum `KEYWORDS` | `KEY_CALCULISTO_WATER_MODEL`, `KEY_CALCULISTO_HKF_SPECIES`, `KEY_CALCULISTO_HKF_PHASES`, `KEY_CALCULISTO_ACTIVITY_MODEL`, before `KEY_COUNT_KEYWORDS` |
| `PhreeqcKeywords/Keywords.cpp` | `temp_keywords`, `temp_keyword_names` | the names of the four keywords (and a comma added to the previous last entry of each table) |
| `read.cpp` | `read_input` | one `case` for the four keywords, which calls `calculisto::phreeqc::read_keyword` |

## Water properties and volumes

Each hook is called first, before the early return taken with
`LLNL_AQUEOUS_MODEL_PARAMETERS` databases (see "LLNL-type databases" in
[doc/plan.md](doc/plan.md)). When the hook returns true, it has done the
function's work and its result is returned.

| File | Function | Change |
|---|---|---|
| `utilities.cpp` | `calc_rho_0` | hook `calculisto::phreeqc::calc_rho_0`; the LLNL early return is skipped when `calculisto::phreeqc::water_model_selected` (a water model other than PHREEQC's own is selected) |
| `utilities.cpp` | `calc_dielectrics` | hook `calculisto::phreeqc::calc_dielectrics`; the same condition on the LLNL early return |
| `prep.cpp` | `calc_vm` | hook `calculisto::phreeqc::calc_vm` |
| `prep.cpp` | `calc_vm0` | hook `calculisto::phreeqc::calc_vm0` |
| `utilities.cpp` | `calc_delta_v` | the volume of each species is `calculisto::phreeqc::delta_v_volume` when the extension exists: PHREEQC's volume, also for the species whose volume was replaced with HKF's, so that the pressure correction of the log K that PHREEQC computes stays PHREEQC's (2 lines) |

## Activity model

| File | Function | Change |
|---|---|---|
| `model.cpp` | `gammas` | the `LLNL_AQUEOUS_MODEL_PARAMETERS` tables are read at `tc_llnl`, given by `calculisto::phreeqc::llnl_temperature` when the extension exists: outside the tables, their nearest end, with a warning, instead of PHREEQC's error (which is kept without the extension) |
| `model.cpp` | `gammas` | at the end (not reached with the Pitzer and SIT models), hook `calculisto::phreeqc::gammas`, which replaces the activity coefficients of the aqueous species when an activity model is selected with `CALCULISTO_ACTIVITY_MODEL` |
| `model.cpp` | `set` | after resetting the activity coefficients (not reached with the Pitzer and SIT models), hook `calculisto::phreeqc::calculation_started`, which resets the state the activity model carries between the iterations of a calculation (Γ of `helgeson_nacl`), so that the results don't depend on the calculations made before (2 lines) |
| `model.cpp` | `model` | before returning `OK` (the model has converged), hook `calculisto::phreeqc::model_converged`, which checks the converged solution: the limits of the activity model on its composition (2 lines) |
| `kinetics.cpp` | `set_and_run_wrapper` | when every set of convergence parameters has failed, before PHREEQC's error, hook `calculisto::phreeqc::convergence_failed`, which explains the failure with `helgeson_nacl` (the starting point of reaction steps) and gives the remedy (2 lines) |

## Pressure limit

PHREEQC limits the pressure of a fixed-volume gas phase to 1500 atm
(`MAX_P_NONLLNL`) when the database is not LLNL-type. With the extension, the
limit is `calculisto::phreeqc::max_pressure`: PHREEQC's 1500 atm with its own
water model, 6 GPa with another equation of state for water (see "Pressure
limit" in [doc/plan.md](doc/plan.md)). Each place takes the limit in a local
variable `max_p` (one added line) and uses it instead of `MAX_P_NONLLNL`.

| File | Function | Change |
|---|---|---|
| `model.cpp` | `calc_gas_pressures` | the gas phase without Peng-Robinson is scaled down to `max_p` (4 lines) |
| `model.cpp` | `reset` | the pressure used for log K (`patm_x`), taken from a fixed-volume gas phase, is limited to `max_p` (3 lines) |
| `print.cpp` | `print_gas_phase` | "WARNING: Program limit." when the gas phase is at `max_p` (2 lines) |

## Log K

Three reaction-based variants of `k_calc` are added (`Phreeqc.h`, `prep.cpp`,
after the original `k_calc`). Each one first asks the extension
(`calculisto::phreeqc::k_calc`), and otherwise calls the original, array-based
`k_calc`:

- `k_calc(CReaction& rxn, LDBLE* logk, tempk, presPa)`: the log K array is given
  separately, for the call sites that build it (`-add_logk`, `-add_constant`);
- `k_calc(CReaction& rxn, tempk, presPa)`: the reaction's own log K array;
- `k_calc(reaction_temp& rxn, size_t count, tempk, presPa)`: PHREEQC's working
  reaction `trxn`, with its first `count` tokens.

The calls of `k_calc` on the reaction of a species or a phase use them:

| File | Function | Reaction |
|---|---|---|
| `prep.cpp` | `calc_lk_phase` (2 calls) | the phase's `rxn_x` or `rxn_s` |
| `prep.cpp` | `k_temp` | each species' `rxn_x`; each phase's `rxn_x` |
| `print.cpp` | `print_eh` | the redox couple being printed (`trxn`) |
| `print.cpp` | `print_saturation_indices` | the default pe (`pe_x`); each phase's `rxn` or `rxn_s` |
| `print.cpp` | `print_pp_assemblage` | each phase's `rxn` |
| `basicsubs.cpp` | `calc_logk_p`, `calc_deltah_p` | the phase's `rxn` or `rxn_s`, with its `-add_logk` terms |
| `basicsubs.cpp` | `calc_logk_s`, `calc_deltah_s` | the species' `rxn`, with its `-add_logk` terms |
| `tidy.cpp` | `ss_calc_a0_a1`, `ss_prep` | the two components' `rxn` |
| `inverse.cpp` | `print_model` | each phase's `rxn_s` |

Not changed: `calc_logk_n` (`basicsubs.cpp`), whose log K comes from a
`NAMED_EXPRESSIONS` entry, not from a reaction.

In `k_temp` (`prep.cpp`), a species whose reaction has no volume change is not
recomputed when only the pressure changed. The condition also asks
`calculisto::phreeqc::logk_depends_on_pressure`, since with HKF log K depends on
pressure through the Gibbs energies.

## PhreeqcRM

`phreeqcrm/` holds PhreeqcRM's sources (git subtree, tag v3.9.0), which embed
IPhreeqc, which embeds PHREEQC. Neither PhreeqcRM nor IPhreeqc is changed.
Their copy of PHREEQC, `phreeqcrm/src/IPhreeqcPhast/IPhreeqc/phreeqcpp/`, is
deleted: it was identical to `phreeqc3/src` before our changes (PHREEQC
v3.9.0), and PhreeqcRM is built with the patched `phreeqc3/src` instead
(`cmake/phreeqcrm.cmake`), so that the changes and the extension exist in one
copy.

To update, pull both subtrees to releases that embed the same version of
PHREEQC, and check, in PhreeqcRM's release, that its copy is identical to
PHREEQC's release (for example, compare their trees with `git rev-parse`).
Where the copy changed upstream, the pull of `phreeqcrm/` reports
modify/delete conflicts on it: delete it again.

```
git subtree pull --prefix=phreeqc3 \
    https://github.com/phreeqc-dev/phreeqc3 TAG --squash
git subtree pull --prefix=phreeqcrm \
    https://github.com/usgs-coupled/phreeqcrm TAG --squash
git rm -r phreeqcrm/src/IPhreeqcPhast/IPhreeqc/phreeqcpp
```
