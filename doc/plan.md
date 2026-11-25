# Plan: IAPWS water and HKF species properties in PHREEQC

## Goals

- Let users choose the IAPWS formulations as the equation of state of water
  (density, compressibility, dielectric constant and derived quantities).
- Let users compute the properties of aqueous species, minerals and gases with the
  HKF model (Gibbs energy, hence log K, plus volume, enthalpy, entropy and heat
  capacity), using a standalone HKF database.
- Keep PHREEQC's original models available and unchanged when the new keywords
  are not used.
- Change the PHREEQC source code (`phreeqc3/`) as little as possible; all new
  code lives outside it.

## Decisions

| Topic | Decision |
|---|---|
| Scope of HKF | Everything: aqueous species, minerals and gases. |
| Database model | Standalone HKF database, in which every aqueous species and phase uses HKF. |
| Electron convention | Standard hydrogen electrode: G(e⁻) = ½·G(H₂,g) − G(H⁺) at T and P, with G(H⁺) = 0. |
| Keyword names | Common prefix `CALCULISTO_`. |
| Entries without HKF or Cp data (Thermoddem) | Use the database's log K polynomial, with warnings. |
| Source databases | Kept for reference in `assets/` (Thermoddem XML, SUPCRT92 `sprons92.dat`). |
| Lifetime of the `CALCULISTO_` settings | They persist across simulations until changed by another `CALCULISTO_` block; reset when a new database is loaded. |
| Log K with HKF | From the HKF Gibbs energies at T and P only: no V·dP correction, no ionic-strength ΔV term. |
| Molar volumes with HKF | V°(HKF) + ½·z²·A_v·√I, with PHREEQC's `b_Av` and `vmi1`…`vmi4` terms kept, defaulting to 0; V°(HKF) alone with B-dot and tabulated A and B (activity coefficients independent of pressure). Used for density, `V_solutes` and `VM()`, not for log K. |
| Pitzer's A_φ with IAPWS | The database's `APHI` fit when it defines one; otherwise computed from the selected water model. |
| Log K of `H2O(g)` with IAPWS | Computed from IAPWS through the log K hook, whatever the database gives. |
| Beyond the metastable liquid | Error when the saturation pressure of the solution falls beyond IAPWS-95's liquid branch. |
| Validity ranges | Calculations outside a model's validity range are allowed, with a warning (once per model, limit and simulation); errors only when nothing can be computed. Metastable liquid water also gets a warning. |
| `-eos` and `-dielectric` | The dielectric model follows the equation of state (`iapws95` → `iapws`, `phreeqc` → `phreeqc`) unless `-dielectric` is given. `-eos iapws95` accepts every dielectric model; `-eos phreeqc` only `phreeqc` (the density-based models require IAPWS-95). |
| Position of the hooks | Before the LLNL early return, in `calc_rho_0`, `calc_dielectrics`, `calc_vm` and `calc_vm0` (see "LLNL-type databases"). |
| Water model of HKF | IAPWS-95 and a density-based dielectric model only: a log K computed with HKF data while `-eos phreeqc` or `-dielectric phreeqc` is selected is an error. The HKF databases select `-eos iapws95` themselves. |
| Dielectric constant of HKF | The one selected by `-dielectric` (`iapws`, `sverjensky_2014`, `johnson_norton_1991` or `uematsu_franck_1980`), for the Born functions as for PHREEQC's Debye-Hückel parameters. |
| Default pressure with HKF | PHREEQC's: 1 atm, raised to the saturation pressure of the solution when lower (not SUPCRT92's 1 bar). |
| Reference values of water with HKF | Per database: entry `H2O` of `CALCULISTO_HKF_SPECIES` (`-supcrt H2O` for SUPCRT92's convention, `-parameters G H S` otherwise); CODATA's by default. |
| Standard state of gases with HKF | 1 atm, as PHREEQC's partial pressures: SUPCRT92's G (1 bar) + RT·ln(1.01325). |
| Activity model of the HKF databases | Helgeson, Kirkham and Flowers (1981), revised by Oelkers and Helgeson (1990), for NaCl-dominated solutions (`CALCULISTO_ACTIVITY_MODEL -model helgeson_nacl`, see "Activity model"); chosen by the expert. More complex brines: future work. |
| Units of inline HKF data | `-units si` (plain SI, the default) or `-units supcrt92` (SUPCRT92's printed values: cal, bar, cm³, with its scale factors); `thermoddem.dat` writes SI; `hkf.dat` needs neither (all its entries use `-supcrt`). |

Exchange and surface species are not covered by HKF and keep PHREEQC's log K.

## Relevant PHREEQC code (v3.9.0)

Line numbers are those of the patched files in `phreeqc3/src`.

### Water properties

- `phreeqc3/src/utilities.cpp:165`, `calc_rho_0(tc, pa)`: density of pure water (fit
  valid from 0 to 350 °C), compressibility, saturation pressure.
- `phreeqc3/src/utilities.cpp:81`, `calc_dielectrics(tc, pa)`: relative dielectric
  constant and the quantities derived from it.
- Everything these functions write is listed in "Side effects of the hooked
  functions" below.
- Both functions, `calc_vm` and `calc_vm0` return immediately when the database
  defines `LLNL_AQUEOUS_MODEL_PARAMETERS`, unless `-use_phreeqc_dha_dhb true` is
  set (`if (llnl_temp.size() > 0 && !use_phreeqc_dha_dhb) return OK;`); see
  "LLNL-type databases" below.
- All aqueous models call `calc_rho_0` and `calc_dielectrics`: ion association
  through `k_temp` (`prep.cpp:5489`), Pitzer (`pitzer.cpp:747`), SIT
  (`sit.cpp:1621`), and the Peng-Robinson gas calculation (`prep.cpp:4021`).
- The viscosity of water (`transport.cpp:6000`, `viscosity`) already uses the IAPWS
  2008 formulation (Huber et al. 2009) with `rho_0`, so it follows the IAPWS density
  without any change.

### Log K and volumes

- `phreeqc3/src/prep.cpp:5466`, `k_temp`: log K of all species and phases at T and P,
  through `k_calc`. It returns early when T, P and ionic strength have not changed.
- `phreeqc3/src/prep.cpp:5548`, `k_calc(logk, T, P)`: evaluates a reaction's
  coefficient array (`logk`): temperature fit + ΔV·ΔP correction, applied only above
  1 atm. It knows nothing about the reaction itself.
- `k_calc` is also called directly, on a reaction's array, by:
  - `prep.cpp:5229`, `calc_lk_phase` (and `prep.cpp:5321`);
  - `print.cpp:447, 1243` (pe of redox couples), `print.cpp:1285, 1389` (printed
    saturation indices);
  - `basicsubs.cpp:760, 789` (Basic `SI`, `LK_PHASE`…), `basicsubs.cpp:869–870,
    898–899` (`DELTA_H_PHASE`…, finite differences at T ± 1 K);
  - `tidy.cpp:4439–4440, 5059–5061` (solid-solution miscibility gaps, at the
    reference pressure);
  - `inverse.cpp:1964` (inverse modeling).
- `basicsubs.cpp:719` calls `k_calc` on a log K built only from
  `NAMED_EXPRESSIONS`; it is not tied to a species or phase.
- Reactions are stored with the defined species first, with coefficient −1, and
  the reactants with positive coefficients (`parse.cpp:193`).
- `phreeqc3/src/prep.cpp:5326`, `calc_vm`: molar volumes of aqueous species
  (solution density, pressure effect); `prep.cpp:5414`, `calc_vm0`: volume of one
  species (Basic `VM()`, `basicsubs.cpp:497`); `utilities.cpp:53`, `calc_delta_v`:
  ΔV of a reaction.

### Input and object structure

- `phreeqc3/src/PhreeqcKeywords/Keywords.{h,cpp}` and `phreeqc3/src/read.cpp`:
  keyword registration and dispatch.
- The PHREEQC state is `protected`; `PBasic` reaches it through a `friend`
  declaration (`Phreeqc.h:1846`).
- `Phreeqc.cpp`: constructor (`:437`), destructor (`:62`), copy constructor
  (`:1156`), `InternalCopy` (`:1170`), `operator=` (`:2023`).

## Side effects of the hooked functions

Principle: hook as close as possible to the point where a value is evaluated, so
that the surrounding PHREEQC code keeps running with all its side effects. Log K
is therefore substituted inside the reaction-based `k_calc`: `k_temp`,
`calc_lk_phase`, the printing and Basic routines run unchanged. Only the four
functions below are actually bypassed, and the replacement must reproduce
everything they write. Units are PHREEQC's (°C, atm).

### `calc_rho_0(tc, pa)` (`utilities.cpp:165`)

| Written | Value | Read by |
|---|---|---|
| return value | density of pure water, g/cm³ | callers assign it to `rho_0` (`k_temp`, `pitzer.cpp:747`, `sit.cpp:1621` also to `DW0`, `prep.cpp:4021`) |
| `rho_0` | the same density, but in **kg/m³** | overwritten by the callers above; see the note below |
| `rho_0_sat` | density at saturation, kg/m³ | nothing else |
| `p_sat` | saturation pressure (atm), × `ah2o_x` when `ah2o_x` ≤ 1 | nothing else (only commented-out code in `model.cpp`) |
| `patm_x` | the pressure, raised to `p_sat` if lower than it, or if the solution's own pressure is lower than it; not set when a gas phase is in use | everything that uses the current pressure |
| `kappa_0` | compressibility of water, 1/atm | `calc_dielectrics` (`DH_Av`), Basic `KAPPA` |
| `need_temp_msg` | incremented after the "above 350 °C" warning, so that it is issued once per run | itself |

Behavior to reproduce: early return (no change at all) for LLNL-type databases
without `-use_phreeqc_dha_dhb true`, only when IAPWS is not selected (the hook
comes before it, see "LLNL-type databases"); temperature clamped to 350 °C with a single
warning (replaced by the IAPWS validity warnings); `rho_0` limited to at least
0.01 (kg/m³).

Note: `calc_lk_phase` (`prep.cpp:5263`) calls `calc_rho_0` without assigning the
result, which leaves `rho_0` in kg/m³ until the next assignment. It only happens
for a phase with a molar volume whose reaction contains H₂O, during the initial
Peng-Robinson calculations (`prep.cpp:4023`). The replacement keeps the same
contract (member in kg/m³, return value in g/cm³), so that behavior is identical;
the quirk should be reported upstream.

### `calc_dielectrics(tc, pa)` (`utilities.cpp:81`)

Must be called after `calc_rho_0`: it reads `rho_0` (g/cm³) and `kappa_0`.

| Written | Value | Read by |
|---|---|---|
| `eps_r` | relative dielectric constant | surface double layer (`integrate.cpp`), diffusion coefficients (`basicsubs.cpp`), `transport.cpp`, Basic `EPS_R` |
| `DH_A` | Debye-Hückel A, (mol/kg)^-½ | activity coefficients (`model.cpp`, `basicsubs.cpp`), Basic `DH_A` |
| `DH_B` | Debye-Hückel B, Å⁻¹(mol/kg)^-½ (computed per cm, then divided by 10⁸) | activity coefficients, diffusion, volumes, Basic `DH_B` |
| `DH_Av` | Debye-Hückel limiting slope of the volume, (cm³/mol)(mol/kg)^-½ | molar volumes (`prep.cpp`, `transport.cpp`), Basic `DH_Av` |
| `A0` | Pitzer/SIT Debye-Hückel parameter (only when `pitzer_model` or `sit_model`); when the Pitzer database defines `APHI`, taken from it through `calc_pitz_param`, which also sets `aphi->p` | `pitzer.cpp`, `sit.cpp` |
| `a_llnl`, `b_llnl` | copies of `DH_A` and `DH_B` | the LLNL (B-dot) activity model; `model.cpp:619` sets them from the tables instead when `-use_phreeqc_dha_dhb` is false |
| `ZBrn` | Born function (1 − 1/ε) × 41.84004 | only commented-out code |
| `QBrn` | Born function Q × 41.84004, cm³/mol | molar volumes (`prep.cpp`, `transport.cpp:6331`), Basic `QBRN` |
| `dgdP` | set to 0 | only commented-out code |

Behavior to reproduce: early return for LLNL-type databases without
`-use_phreeqc_dha_dhb true` (`model.cpp:615` calls it explicitly when that option
is true), only when IAPWS is not selected; temperature clamped to 350 °C; warning and `eps_r` = 10 when the fit gives
a negative value.

### `calc_vm(tc, pa)` (`prep.cpp:5326`)

Early return for LLNL-type databases without `-use_phreeqc_dha_dhb true`, which
the extension does not bypass (unlike those of `calc_rho_0` and
`calc_dielectrics`): there, the volumes are not computed, except those of the
species with HKF data, which the hook sets after PHREEQC's `calc_vm` returns
(see "LLNL-type databases"). Otherwise, for each species of `s_x`:

| Written | Value |
|---|---|
| `s_h2o->logk[vm_tc]` | 18.016 / `rho_0` (`rxn_x.logk[vm_tc]` is not set for H₂O) |
| `s_x[i]->rxn_x.logk[vm_tc]` and `s_x[i]->logk[vm_tc]` | molar volume at T, P and ionic strength: V° (SUPCRT parameters or Millero) + ½·z²·`DH_Av`·√I (or its extended form with `b_Av`·`DH_B`) + the ionic-strength terms `vmi1`…`vmi4` |

With HKF, V° comes from HKF at T and P, and the ionic-strength terms are kept
unchanged: the limiting law, plus the `b_Av` and `vmi` terms, which default to 0
when the database does not give them (see "Decisions"). Exception: for
LLNL-type databases without `-use_phreeqc_dha_dhb true`, A and B come from
tables and the activity coefficients do not depend on pressure, so the
ionic-strength terms are 0 and V = V°(HKF).

Species without volume parameters are left untouched (they keep their previous
values).

Implementation (Phase 4, `extension.cpp`): the hook calls PHREEQC's own
`calc_vm` first (re-entrantly: the hook then returns false to it), so that
every species without HKF data, and every side effect, is as in PHREEQC; it
then replaces the volume of the species with HKF data. Their ionic-strength
terms are those of the decision (the limiting law, the extended form with
`b_Av`, the `vmi` terms), not Millero's. PHREEQC's volume of each replaced
species is kept, and `calc_delta_v` uses it (`delta_v_volume`): the pressure
correction of the log K that PHREEQC still computes (reactions with a species
without HKF data) stays exactly PHREEQC's, as the HKF volumes are not for
log K. Charged species get a warning above 350 °C below 1000 bar, where
SUPCRT92 computes only their Gibbs energy (the derivatives of g are too
uncertain). These volumes are read by `calc_delta_v` (ΔV of reactions, hence
`mu_terms_in_logk` and the pressure correction in `k_temp`), by the solution
density and by `V_solutes`.

### `calc_vm0(name, tc, pa, mu)` (`prep.cpp:5414`)

No side effects: returns the molar volume of one species (or `OK`, that is 1,
through the LLNL early return). It uses the current
`DH_Av`, `DH_B` and `QBrn` (computed for the current T and P, not for the `tc` and
`pa` arguments). Its HKF replacement computes V° at the given T and P.

### LLNL-type databases

`calc_rho_0`, `calc_dielectrics`, `calc_vm` and `calc_vm0` return immediately when
the database defines `LLNL_AQUEOUS_MODEL_PARAMETERS` (the B-dot setup used by
Thermoddem), unless `-use_phreeqc_dha_dhb true` is set. The LLNL activity model
takes A, B and Ḃ from tables in temperature (along the saturation curve) and log K
from fits without volumes, so it needs neither the water properties nor the
species volumes: the early returns reproduce an EQ3/6-like model without pressure
effects. The rest of PHREEQC still reads these variables, and gets placeholder
values:

| Variable | Value in LLNL mode | Consequence |
|---|---|---|
| `rho_0` | 1 g/cm³, by accident: the early return returns `OK` (= 1), which `k_temp` assigns to `rho_0` | water density fixed at 1 at every T and P |
| species volumes (`vm_tc`) | 0 | solutes take no volume: density = (1000 + solute mass per kg of water) / 1000; reaction ΔV = 0, so no pressure dependence of log K |
| `eps_r` | 78.5 (constructor constant) | surface double layer (`integrate.cpp`) uses the 25 °C value at every T |
| `DH_A`, `DH_B`, `DH_Av`, `kappa_0` | 0 | the `DH_B` terms of diffusion coefficients and specific conductance vanish (`basicsubs.cpp:343`); viscosity computed with `rho_0` = 1 |

`model.cpp:613–620` sets the activity model's A and B (`a_llnl`, `b_llnl`) from the
tables at every iteration, unless `-use_phreeqc_dha_dhb true` is set, in which case
it calls `calc_dielectrics`.

Decision (confirmed by an expert): the hooks are placed **before** the early
return. Selecting IAPWS or HKF therefore always takes effect: `rho_0`, `eps_r`,
`kappa_0`, `DH_Av` and the HKF volumes get physical values, so density,
conductance, double layer and pressure effects become meaningful. For the
volumes, this holds for the species with HKF data only: the `calc_vm` hook
calls PHREEQC's `calc_vm` first, which still returns early, so the species
without HKF data keep a volume of 0 (`llnl.dat` and our databases give no
volume parameters for aqueous species anyway). The activity
coefficients still use the tabulated A and B unless `-use_phreeqc_dha_dhb true` is
set, because `model.cpp` overwrites `a_llnl` and `b_llnl` from the tables after the
hook: the choice of A and B for B-dot stays separate and explicit. Without any
`CALCULISTO_` keyword, the early returns are unchanged. Nothing in the LLNL /
EQ3/6 tradition requires the water properties to stay "switched off" when a water
model is explicitly chosen: the calculated water properties can be used (expert
opinion). (Placing the hooks after
the early return would have made IAPWS silently ineffective with such databases
unless `-use_phreeqc_dha_dhb true` was also set.)

### Functions that are not bypassed

- `k_calc` has no side effects.
- `calc_lk_phase` writes `rxn.logk[delta_v]` and calls `calc_rho_0`; it keeps
  running, only its final `k_calc` call is switched to the reaction-based variant.
- `k_temp` writes `rho_0`, `patm_x` (through `calc_rho_0`), `s_x[i]->lk`,
  `phases[i]->lk`, the `delta_v` of every reaction, `mu_terms_in_logk`, the cache
  `current_tc`/`current_pa`/`current_mu`, and updates the solid solutions
  (`ss_prep`); it keeps running. One change is needed: it skips recomputing a
  species' log K when only the pressure changed and the reaction's ΔV is 0
  (`prep.cpp:5502`); with HKF, log K depends on pressure through G, so this skip
  must be disabled when HKF is active.
- `calc_vm_Cl` (`transport.cpp:6303`) computes the volume of Cl⁻ from its SUPCRT
  parameters for the viscosity calculation; with HKF it should use the HKF volume
  of Cl⁻ (low priority).

## Relevant calculisto code

- `hkf::compute_properties(data, T, P[, h2o])`: standard molal properties of a
  mineral, gas or aqueous species, in SI units (K, Pa, J/mol, m³/mol). Its input
  data are SUPCRT's unscaled calorie values (a₁ = printed value × 0.1, a₂ × 10²,
  a₄ and c₂ × 10⁴, ω × 10⁵).
- `hkf::iapws_eos_t`: water properties from IAPWS R6-95 (thermodynamics) and R8-97
  (dielectric constant), with Born functions and the HKF g-function.
- `hkf::database_t`: abstract database interface; `hkf::supcrt92_prons` is the
  built-in SUPCRT92 data.
- `iapws`: R6-95, R7-97 (including saturation), R8-97, R12-08 (viscosity) and others.

## Architecture

```
phreeqc3/src/              ← subtree: small hook patches only (116 lines, PATCHES.md)
src/calculisto/            ← all new code (C++26)
   hooks.h                 ← small header included by PHREEQC, compatible with its C++ standard
   access.h                ← the only access to Phreeqc's protected members (friend class)
   extension.{h,cpp}       ← one object per Phreeqc instance, holds the selected models
   water.{h,cpp}           ← IAPWS water and the dielectric models (the hooks of
                             calc_rho_0 and calc_dielectrics are in extension.cpp)
   hkf_data.{h,cpp}        ← HKF data read from the input: units, SUPCRT92 lookups
   hkf_logk.{h,cpp}        ← Gibbs energies and molar volumes from the HKF data,
                             cached per state of water, and the parameters of the
                             activity model (the log K, calc_vm, calc_vm0 and
                             gammas hooks are in extension.cpp)
   read_keywords.cpp       ← parsers for the CALCULISTO_ keyword blocks
database/hkf.dat           ← standalone HKF database built from SUPCRT92 (generated)
database/thermoddem.dat    ← standalone HKF database built from Thermoddem (generated,
                             not in git, see TODO.md, question 3)
assets/                    ← the source databases: sprons92.dat, Thermoddem's XML
tools/supcrt92/            ← generator of hkf.dat (supcrt92_to_dat.py, sprons92.py)
tools/thermoddem/          ← converter of thermoddem.dat (thermoddem_to_dat.py,
                             thermoddem.py), report thermoddem_fixme.md
tools/databases/           ← report missing_data.md
tools/regression/          ← comparison of PHREEQC's outputs with the original
tools/water_comparison/    ← comparison of the water models (water_comparison.md)
tests/                     ← tests of the extension (ctest -L calculisto)
CMakeLists.txt             ← our own build: PHREEQC sources + extension
PATCHES.md                 ← list of every change made inside phreeqc3/
```

### The extension object

PHREEQC holds the extension through an opaque pointer. `hooks.h` declares only that
pointer type and free functions (`copy`, `destroy`, `read_keyword`, and the hooks
below), so PHREEQC's files never include C++26 code and the type does not need to
be complete where PHREEQC copies or destroys it. The extension is a separate static
library compiled in C++26, with the `phreeqc` target's include directories and
compile definitions (which determine the layout of the `Phreeqc` class); PHREEQC's
own sources keep their C++ standard and flags. `Phreeqc` declares one friend,
`calculisto::phreeqc::access` (`access.h`), through which the extension reaches
PHREEQC's protected members, each one listed explicitly.

Lifetime:

- created when the first `CALCULISTO_` keyword is read; null otherwise;
- copied by the copy constructor, `operator=` and `InternalCopy`; destroyed by the
  destructor;
- settings persist across simulations: a setting given in one simulation (or in
  the database file) stays in effect for all the following simulations of the run,
  until another `CALCULISTO_` block changes it, as for `KNOBS`;
- reset when a new database is loaded (`read_database`; IPhreeqc's
  `LoadDatabase` would go through it too, but IPhreeqc is not built, see "Out
  of scope for now").

### Patches to PHREEQC

| File | Change |
|---|---|
| `Phreeqc.h` | include `hooks.h`; `friend` declaration; one opaque pointer member; the reaction-based `k_calc` variants |
| `Phreeqc.cpp`, `structures.cpp`, `mainsubs.cpp` | null pointer in `init` (every constructor), copy in `InternalCopy` (copy constructor and `operator=`), destruction in `clean_up` (destructor and `operator=`) and in `read_database` (reset when a database is loaded) |
| `Keywords.h/.cpp` | new enum values and map entries for the `CALCULISTO_` keywords |
| `read.cpp` | one `case` per new keyword, forwarding to the extension's parsers |
| `utilities.cpp` | hooks in `calc_rho_0` and `calc_dielectrics`, before the LLNL early return; in `calc_delta_v`, PHREEQC's volumes for the species whose volume HKF replaced |
| `prep.cpp` | a `k_calc` variant taking the reaction itself; hooks in `calc_vm` and `calc_vm0`, before the LLNL early return; in `k_temp`, no skipping of species log K on pressure-only changes when HKF is active |
| `model.cpp` | in `gammas`, outside the B-dot table's temperatures: a hook replaces the error by a warning and the nearest end of the table when the extension is active (Phase 2); at the end of `gammas`, a hook for the activity model of `CALCULISTO_ACTIVITY_MODEL`; at the end of `model`, once converged, a hook that checks the converged solution (`model_converged`) |
| `kinetics.cpp` | in `set_and_run_wrapper`, when every set of convergence parameters has failed, a hook that explains the failure with `helgeson_nacl` (`convergence_failed`) |
| `prep.cpp`, `print.cpp`, `basicsubs.cpp`, `tidy.cpp`, `inverse.cpp` | the 19 calls of `k_calc` on a species' or phase's reaction switched to the reaction-based variant (see the list above) |

The reaction-based `k_calc` asks the extension first: if HKF data are available
for every species of the reaction, it returns the HKF log K at the requested T and
P; otherwise it falls back to PHREEQC's array-based calculation. The HKF log K
replaces the whole log K of the reaction: the contributions of `-add_logk` and
`-add_constant`, which PHREEQC adds to the reaction's array before calling it,
are then ignored. Log K values of `NAMED_EXPRESSIONS` (`calc_logk_n`) remain
array-based.

When no `CALCULISTO_` keyword is used, the extension pointer is null and PHREEQC
behaves exactly as before. Every patched line carries a `// calculisto` marker and
is listed in `PATCHES.md` (116 lines in 15 files), to keep `git subtree pull`
merges manageable. PHREEQC's own `CMakeLists.txt` is not modified.

## Keywords

```
DATABASE hkf.dat                    # standalone HKF database

CALCULISTO_WATER_MODEL
    -eos         iapws95            # or phreeqc (default)
    -dielectric  iapws              # or phreeqc, sverjensky_2014,
                                    # johnson_norton_1991, uematsu_franck_1980
```

- `-eos`: `phreeqc` (PHREEQC's fit, the default) or `iapws95` (IAPWS R6-95).
- `-dielectric`: `phreeqc` (PHREEQC's fit, Bradley and Pitzer 1979), `iapws`
  (IAPWS R8-97), `sverjensky_2014`, `johnson_norton_1991` (Johnson and
  Norton, 1991, the dielectric constant of SUPCRT92) or `uematsu_franck_1980`
  (Uematsu and Franck, 1980). Its default follows the equation of state: `iapws` with
  `-eos iapws95`, `phreeqc` with `-eos phreeqc`.
  Within a `CALCULISTO_WATER_MODEL` block, an explicit `-dielectric` takes
  precedence over that default, whatever the order of the two options; a block
  that gives `-eos` without `-dielectric` resets the dielectric model to the
  default of that equation of state.
- With `-eos iapws95`, every dielectric model is allowed; one that differs
  from the default (for example PHREEQC's dielectric constant) must be
  requested explicitly. PHREEQC's dielectric fit depends on T and P only; the
  other dielectric models depend on the density, which comes from IAPWS-95.
- With `-eos phreeqc`, only `-dielectric phreeqc` is allowed: the
  density-based models (`iapws`, `sverjensky_2014`, `johnson_norton_1991`, `uematsu_franck_1980`) require
  `-eos iapws95`, and any other choice is an input error. The check is made on
  the settings that result from the block, since they persist from one block
  to the next: `-dielectric iapws` alone, after PHREEQC's equation of state was
  selected (or by default), is an error too. This combination was allowed in
  Phase 2 and removed afterwards: PHREEQC's density fit is held at its 350 °C
  value above 350 °C, the saturation pressure stayed PHREEQC's (Raoult's
  law), these dielectric models were fitted with other densities, and it
  would have needed another error case with HKF; `-eos iapws95` with the same
  dielectric model gives nearly the same result within PHREEQC's range (see
  [water_comparison.md](water_comparison.md)).

The database file contains the usual `SOLUTION_MASTER_SPECIES`, `SOLUTION_SPECIES`
and `PHASES` blocks (reactions only; their log K are not used), plus the HKF data:

```
CALCULISTO_HKF_SPECIES
    -units       supcrt92                           # or si (the default)
H2O
    -supcrt      H2O                                # SUPCRT92's water, or
                                                    # -parameters G H S
Ca+2
    -supcrt      Ca+2                               # take data from SUPCRT92
CaHCO3+
    -parameters  G H S a1 a2 a3 a4 c1 c2 omega      # or give it inline

CALCULISTO_HKF_PHASES
Calcite
    -supcrt      CALCITE
Magnesite
    -parameters  G H S V a b c Tmax                 # Tmax is optional
CO2(g)
    -supcrt      CARBON-DIOXIDE
```

- Each entry is a PHREEQC species or phase name, followed by its data:
  `-supcrt NAME` (SUPCRT92's `sprons92.dat`, as built into `hkf`; names are
  case sensitive) or `-parameters`. A later block redefines an entry; the data
  persist across simulations and are removed when a database is loaded.
- `-supcrt` checks the kind of the SUPCRT92 entry (aqueous species in
  `CALCULISTO_HKF_SPECIES`, mineral or gas in `CALCULISTO_HKF_PHASES`), and
  rejects entries without usable data: SUPCRT92's markers of missing values
  (999999 for the Gibbs energy of minerals and gases, 999 for a1–a4 (tested on a3) of
  aqueous species) are errors. Missing phase-transition values are taken as 0,
  as SUPCRT92 does (`rep92d.f`). The first time a log K uses the entry, its
  elemental composition (SUPCRT92's elemental formula) is compared with that
  of the PHREEQC species or phase: a difference is an error (a species
  written differently, as `H4SiO4` and `SiO2,aq`, would otherwise give a
  wrong log K silently). When an aqueous species differs by n H₂O, the
  message suggests `-hydration`.
- `-hydration n` (aqueous species only, before or after the data): the
  PHREEQC species is the species of the data plus n H₂O, by the convention
  that waters of hydration are part of the solvent: G = G(data) + n G(H₂O)
  and V = V(data) + n V(H₂O) at any T and P, with G(H₂O) from the reference
  values of the database. For example `H4SiO4` with `-supcrt SiO2,aq` and
  `-hydration 2`, or `H3SiO4-` with `HSiO3-` and `-hydration 1`; n may be
  negative. The formula check then includes the n H₂O. It is refused for
  phases: a hydrated mineral (gypsum) is a different phase from the
  anhydrous one (anhydrite), not the same phase written differently.
- `-parameters` of a phase describes a mineral without phase transition;
  minerals with phase transitions come from `-supcrt`. A gas is given with
  `-gas_parameters G H S a b c [Tmax]` (no volume; standard state the ideal
  gas at 1 bar, converted to 1 atm like SUPCRT92's gases; in the units of
  `-units`, with SUPCRT92's scale factors b × 10³ and c × 10⁻⁵ for
  `supcrt92`). Tmax must be above 298.15 K (an input error otherwise).
  Without Tmax, the heat capacity has no maximum
  temperature. The charge of an aqueous species given with `-parameters` is
  taken from the PHREEQC species.
- `-units` applies to the `-parameters` lines that follow it in the block, and
  goes back to `si` at the start of each block:
  - `si` (the default): plain SI, without scale factors: G, H in J/mol;
    S in J/(mol·K); V in m³/mol; a1 in J/(mol·Pa), a2 in J/mol, a3 in
    J·K/(mol·Pa), a4 in J·K/mol, c1 in J/(mol·K), c2 in J·K/mol, ω in J/mol;
    Maier-Kelley Cp = a + b·T + c/T² with a in J/(mol·K), b in J/(mol·K²),
    c in J·K/mol; Tmax in K.
  - `supcrt92`: SUPCRT92's printed values, as in `sprons92.dat` and the
    published tables: thermochemical calorie (4.184 J), bar, cm³, K, with its
    scale factors (a1 ×10, a2 ×10⁻², a4 ×10⁻⁴, c2 ×10⁻⁴, ω ×10⁻⁵,
    Maier-Kelley b ×10³ and c ×10⁻⁵; `sup92d.f`, `getaqs` and `getmin`).
    These are not CGS units (whose energy unit is the erg).
  SI is the default to encourage it over the legacy units; `thermoddem.dat`
  writes SI; `hkf.dat` takes all its data from `-supcrt` and needs no units.
- The data are stored as `hkf` expects them (`src/calculisto/hkf_data.{h,cpp}`):
  SUPCRT92's units without the scale factors.
- The entry `H2O` gives the reference values of water, which anchor its
  Gibbs energy (from IAPWS-95) to the convention of the species data (see
  "Computing log K with HKF"): `-supcrt H2O` for SUPCRT92's, or
  `-parameters G H S` (at 25 °C, 1 bar, in the units of `-units`; G and S
  anchor IAPWS-95's enthalpy and entropy, H is read for completeness but not
  used). Without
  it, CODATA's values (Cox et al., 1989) are used. `hkf.dat` gives
  `-supcrt H2O`.

HKF data require `-eos iapws95` and a density-based dielectric model (see
"Computing log K with HKF"): the HKF databases contain a
`CALCULISTO_WATER_MODEL` block that selects them.

`CALCULISTO_WATER_MODEL` can also be used on its own with PHREEQC's original
databases (for example `phreeqc.dat`), to get IAPWS water with the original species
models.

## Activity model

```
CALCULISTO_ACTIVITY_MODEL
    -model  helgeson_nacl           # or database (the default)
```

- `database` (the default): the activity model of the database, computed by
  PHREEQC (Davies, WATEQ, B-dot of `LLNL_AQUEOUS_MODEL_PARAMETERS`…).
- `helgeson_nacl`: the model of Helgeson, Kirkham and Flowers (1981), revised
  with the equations of Tanger and Helgeson (1988) by Oelkers and Helgeson
  (1990, appendix B), for NaCl-dominated solutions, chosen by the expert for
  the HKF databases (see "Activity model of the HKF databases" in `TODO.md`):
  - charged species: log γⱼ = −A_γ zⱼ² √Ī / (1 + å B_γ √Ī) + Γ_γ + b_γ Ī;
  - neutral species: log γ = Γ_γ (γ = 1 on the mole fraction scale);
  - A_γ and B_γ: PHREEQC's Debye-Hückel parameters from the selected water
    model; Ī: PHREEQC's ionic strength; Γ_γ = −log(1 + 0.0180153 m*), m* the
    sum of the molalities of the solute species;
  - b_γ: the extended term parameter of NaCl at T and P, from eq. B-12 of
    Oelkers and Helgeson with the Born functions of the selected water
    model, corrected as described in `TODO.md` (`hkf_logk.cpp`,
    `nacl_activity`);
  - å = rₑ(Na⁺) + rₑ(Cl⁻) at T and P (rₑ = rₑ,ref + |z| g; 3.72 Å at 25 °C).
- It requires `-eos iapws95` and a density-based dielectric model (an error
  otherwise, when the activity coefficients are computed), and cannot be
  used with the Pitzer or SIT models (an input error).
- Implementation: a hook at the end of `Phreeqc::gammas` replaces the
  activity coefficient (`lg`) and its derivative with respect to the ionic
  strength (`dg`, for the Jacobian) of the aqueous species. The water
  activity is still PHREEQC's. Γ depends on the molalities of all the
  solute species, neutral ones included, which PHREEQC's Jacobian ignores:
  with much neutral solute (CO₂ in a gas phase at high pressure, example 4)
  the iterations diverged. Γ is therefore relaxed: each iteration moves it
  halfway to its value for the current composition, and it is kept while
  PHREEQC computes derivatives numerically (`calculating_deriv`); at
  convergence, `model_converged` checks that it agrees with the composition
  (a warning otherwise).
- Warnings: beyond 1000 °C or 5 kb (the range of b_γ); above an ionic
  strength of 6 mol/kgw (the range of the comparison with Pitzer et al.,
  1984); when Na⁺ and Cl⁻ make less than half of the ionic strength (above
  an ionic strength of 0.1 mol/kgw). The last two concern the composition of
  the solution, and are checked once PHREEQC's model has converged (a hook
  in `Phreeqc::model`, `model_converged`): during the iterations, the ionic
  strength and the species can be far from the solution's (spurious
  warnings were issued while heating a 1 mol/kgw NaCl brine with calcite and
  quartz to 400 °C).
- Convergence and the starting point. Unless `INCREMENTAL_REACTIONS` is
  true, PHREEQC starts each reaction step from the initial state of its
  reactants: the pH and pe of the solution, at the solution's own
  temperature (`copy_use` in `run_simulations`, then `set` takes its guesses
  from the solution). Far from that state, the first iterations can reach
  absurd molalities: pure water at pH 7 and pe 4 heated to 740 °C at 5 kb
  gives HO₂⁻ (`2 H2O = HO2- + 3 H+ + 2 e-`, in `hkf.dat`) an activity of
  about 10⁵, and the ionic strength reaches about 500 mol/kgw. PHREEQC's
  activity models recover through huge activity coefficients there
  (Davies' −0.3 I term gives log γ ≈ +198), which make the molalities
  computed from the absurd activities tiny. `helgeson_nacl` stays physical
  (log γ ≈ −2.5), and recovers only while b_γ of NaCl is positive, the
  b_γ I term then playing the part of Davies' term: with `hkf.dat`, pure
  water heated by steps of `REACTION_TEMPERATURE` fails from 740 °C at
  5 kb, where b_γ changes sign. Capping the ionic strength, adding a
  restoring term above 50 mol/kgw, or capping the molality in Γ did not
  help: the cause is the starting point, not the model. The remedy is to
  reach such conditions in steps that each start from the previous one:
  `INCREMENTAL_REACTIONS true` (the temperatures and pressures stay
  absolute; for a closed system, the results are those of SAVE and USE
  between simulations, identical at every step in example 5), or SAVE and
  USE. `INCREMENTAL_REACTIONS` is not made the default with
  `helgeson_nacl`: it changes the meaning of reaction amounts and kinetic
  time steps, so that the same input would describe different systems
  with different activity models. When a calculation fails with
  `helgeson_nacl`, a hook in `set_and_run_wrapper`
  (`convergence_failed`) adds a warning, before PHREEQC's error, that
  explains the cause and gives the remedy (with b_γ of NaCl at T and P).
- Tests (`tests/activity.cpp`): b_γ against Oelkers and Helgeson's Table A-2
  (tolerances 0.005 up to 300 °C and 5 kb, 0.01 below 1000 °C, 0.03 at
  1000 °C, with Johnson and Norton's dielectric constant); the mean activity
  coefficient of NaCl at 25 °C against Pitzer et al. (1984) (within 2.5 %
  from 0.1 to 6 mol/kg; tolerance 3 %); the activity coefficients PHREEQC
  uses against the formula; `-model database` restores PHREEQC's; the
  warnings, including the one on the starting point (pure water heated to
  800 °C at 5 kb with `hkf.dat` fails with it, and converges with
  `INCREMENTAL_REACTIONS true`).

## IAPWS water

The hook replaces the calculations of `calc_rho_0` and `calc_dielectrics` and
writes everything they write, with the same units (see "Side effects of the hooked
functions"): density, compressibility, saturation pressure and pressure,
dielectric constant, Debye-Hückel parameters, Born functions, Pitzer's A0 and the
LLNL A and B.

- The saturation pressure `p_sat` is the liquid-vapor limit of the solution,
  from the equality of the chemical potentials of water in the solution and in
  the vapor, μ_l(T, P) + RT·ln a_w = μ_v(T, P), both from IAPWS-95 (expert
  opinion; see question 1 of `TODO.md`). It replaces PHREEQC's Raoult-law
  approximation (pure-water saturation pressure × `ah2o_x`), which is its limit
  for an ideal vapor and an incompressible liquid. Below the saturation pressure
  of pure water, the water properties are those of metastable liquid water.
- Beyond IAPWS-95's liquid branch (the liquid spinodal, near the critical
  point), the calculation stops with an error.
- The log K of `H2O(g)` is computed from IAPWS (through the log K hook) when
  IAPWS is selected, whatever the database gives: otherwise PHREEQC's equilibrium
  vapor pressure and IAPWS's would disagree.
- Pitzer's A0: the database's `APHI` fit when it defines one (its interaction
  parameters were fitted with it), otherwise computed from the selected water
  model as PHREEQC does from its own.
- The water viscosity needs no hook (see above).
- With IAPWS, PHREEQC's internal limit of 350 °C in these two functions no longer
  applies; the validity ranges of the IAPWS formulations are checked instead (see
  "Validity ranges"). With `-dielectric phreeqc` (allowed with `-eos iapws95`),
  PHREEQC's dielectric constant is still evaluated at 350 °C at most, with a
  warning above.

Implementation notes (checked with the libraries before Phase 2):

- `iapws::r6_inverse::density_pt (P, T)` takes its starting point from IF-97,
  whose region selection gives vapor below the saturation pressure. The liquid
  (metastable below the saturation pressure) requires an explicit liquid
  starting point, for example `iapws::r7::r1::density_pt` at the saturation
  pressure. `hkf::iapws_eos_t::compute_properties_tp (T, P)` calls
  `density_pt` without one; `hkf::iapws_eos_t::compute_properties_dt (D, T)`
  takes the density instead (added before Phase 3), and the extension passes
  it the density it computes for the solution.
- The libraries' iteration failures must be turned into PHREEQC error messages.
- The extension needs the include directories of the six submodules and Eigen 3.
- Results are cached per (T, P, a_w): the density inversion is iterative.

## Computing log K with HKF

For a reaction, log K = −ΔrG°/(RT·ln 10), where ΔrG° = Σ G(products) − Σ G(reactants)
at T and P, with SUPCRT92's gas constant (1.9872 cal/mol/K). PHREEQC stores a
reaction with the defined species or phase first (token 0) and coefficients cᵢ
for the others, such that log a₀ = log K + Σ cᵢ·log aᵢ for a species
(association) and log K = Σ cᵢ·log aᵢ for a phase (dissociation). Hence
log K = (Σ cᵢ·Gᵢ − G₀)/(RT·ln 10) for a species and (G₀ − Σ cᵢ·Gᵢ)/(RT·ln 10)
for a phase (`extension.cpp`, `hkf_log_k`). The sum runs over the species of the
reaction as rewritten by PHREEQC in terms of the master species of the current
model.

- HKF's log K is used when every species and phase of the reaction has HKF
  data, H₂O, H⁺ and e⁻ having theirs implicitly, and at least one has explicit
  data; otherwise PHREEQC's log K is used. Exchange and surface species never
  have HKF data, so their reactions keep PHREEQC's log K.
- The Gibbs energies are computed in `hkf_logk.{h,cpp}` (which does not
  include `Phreeqc.h`) and cached per state of water (T, P, density) and
  dielectric model.
- Water: G = M·(h − T·(s + s₀)) + c, with h and s from IAPWS-95 (zero for the
  liquid at the triple point) and s₀, c from the reference values of water
  (entry `H2O`). With SUPCRT92's convention, its triple-point values
  (Helgeson and Kirkham, 1974; `h2o92d.f`, `tpset` and `triple`) and molar mass
  are applied to IAPWS-95's h and s, which have the same zero. With given
  values (CODATA by default), G and S at 25 °C, 1 bar are those given. The
  choice matters: CODATA's G is 9.2 cal/mol above SUPCRT92's at 25 °C, which
  shifts log K by 0.0067 per H₂O in the reaction (Kw: −13.988 instead of
  −13.995); SUPCRT92's species data were fitted with its own values,
  Thermoddem's with CODATA's. `hkf`'s own G of water (`iapws_eos_t`) is
  CODATA's and is not used.
- The charge used for the Born coefficient ω is SUPCRT92's with `-supcrt` (an
  error if it differs from the PHREEQC species' charge) and the PHREEQC
  species' with `-parameters`.
- Gases: SUPCRT92's standard state is the ideal gas at 1 bar, PHREEQC's
  partial pressures are in atm: G is converted to 1 atm, adding
  RT·ln(1.01325) (0.0057 in log K, as for `H2O(g)` in Phase 2). Phases given
  with `-parameters` are treated as minerals, without this conversion.

- H₂O comes from IAPWS through `hkf`: `iapws_eos_t::compute_properties_dt`
  with the density of the solution's water computed by the extension (Phase 2),
  which may be metastable liquid, and with the dielectric model selected by
  `-dielectric`, passed to the constructor of `iapws_eos_t`
  (`hkf::dielectric_model_t`: `iapws_r8_97`, `sverjensky_2014`,
  `johnson_norton_1991`, `uematsu_franck_1980`; added in `hkf` before
  Phase 3).
- HKF requires `-eos iapws95` and a density-based dielectric model: with
  `-eos phreeqc` or `-dielectric phreeqc`, computing a log K with HKF data is
  an error (raised then, not when the data are read, since the settings may
  change between simulations).
- e⁻ uses the standard hydrogen electrode convention (see Decisions): G(e⁻) =
  ½·G(H₂,g) at T and P, with SUPCRT92's `HYDROGEN` gas (standard state 1 bar,
  as in SUPCRT92).
- HKF's G already includes pressure, so the ΔV·ΔP correction of `k_calc` is not
  applied, including its ionic-strength terms: the pressure dependence of the
  activity coefficients is accounted for by the activity model, through the mass
  action law (confirmed by an expert; see question 7 of `TODO.md`).
- Pressure: PHREEQC works in atm, HKF in Pa with a reference pressure of 1 bar.
  The pressure passed to HKF is the solution pressure (at least `p_sat`), converted
  exactly; PHREEQC's rule of applying pressure corrections only above 1 atm does
  not apply. The default pressure stays PHREEQC's 1 atm below 100 °C (SUPCRT92
  uses 1 bar; the effect on log K is below 10⁻³).
- Results are cached per (T, P) in each instance: `k_temp` is called inside
  iteration loops and for every transport cell, and IAPWS requires an iterative
  density inversion.
- A species or phase without HKF (or Maier-Kelley) data uses a log K polynomial
  instead; this is the case for some Thermoddem entries. Using one triggers a
  warning, and another one outside 0–300 °C or above the saturation pressure.
  A species or phase with neither keeps the database's `log_k` and `delta_h`
  (van 't Hoff); no entry of our databases is in that case.

## Validity ranges

Principle: users may run calculations outside the validity range of any model,
but every time a calculation leaves the range of one of the models in use, a
warning says so. Nothing is refused because it is outside a validity range; the
only errors are calculations that cannot be done at all (for example, no liquid
water beyond IAPWS-95's liquid spinodal, see "IAPWS water").

The limits are compared with a relative tolerance of 10⁻⁹ (`above` and
`below` in `extension.cpp`): a limit given in bar or °C is reached from an
input in atm or K only within rounding (5000 bar is 4934.62 atm).

Warnings are issued for:

- the IAPWS formulations: R6-95 (equation of state), R8-97 (dielectric
  constant);
- the other dielectric models (Sverjensky et al. 2014, Johnson and Norton
  1991, Uematsu and Franck 1980), and PHREEQC's dielectric constant fit (above 350 °C) when it is combined
  with IAPWS-95 (`-eos iapws95 -dielectric phreeqc`, see "Keywords");
- the HKF equations and data (see "Validity warnings of HKF" in `TODO.md`):
  charged species below a water density of 0.35 g/cm³ (the range of the
  g function) and between 350 and 400 °C below 500 bar (near the critical
  point); neutral species below 0.05 g/cm³; aqueous species beyond 1000 °C or
  5 kbar; minerals and gases above 10 kbar, and each phase above the maximum
  temperature of its heat capacity coefficients; and, with Sverjensky et al.
  (2014), the reference state of aqueous species (25 °C, 1 bar), which is
  outside that model's range whatever the conditions;
- the activity model: B-dot parameters tabulated over a limited temperature
  range (0–300 °C for Thermoddem and `llnl.dat`), see below;
- the log K polynomials used as fallback (0–300 °C, saturation pressure):
  when HKF data are present, a reaction that keeps the database's log K
  expression (one of its species or phases has no HKF data) gives a warning,
  and another one outside 0–300 °C or above the saturation pressure
  (`warn_fallback` in `extension.cpp`);
- Thermoddem's per-mineral `Tmax` and the temperature range of the
  Maier-Kelley heat capacities;
- the volumes of charged species with HKF above 350 °C below 1000 bar
  (`hkf_volume`: the derivatives of the g function are too uncertain there,
  and SUPCRT92 computes only their Gibbs energy);
- temperatures above the critical temperature of water, where the pressure
  is not raised to a saturation pressure.

The exact limits of each formulation are taken from its release or publication
when it is implemented, and listed in the user documentation with the text of
the corresponding warning.

Frequency: a warning is issued for each model and each limit exceeded, the first
time it is exceeded in a simulation, with the conditions (T and P, and the
density of water for the HKF and density-based dielectric models) at that
point; it is issued again in the next simulation if the limit is still exceeded.
`k_temp` and the hooks run at every iteration, so one warning per evaluation
would flood the output.

B-dot beyond its table: PHREEQC stops with an error ("Temperature out of range of
LLNL_AQUEOUS_MODEL parameters", `model.cpp`, function `gammas`) outside the
tabulated temperatures. When the extension is active, this error becomes a
warning, and the parameters still taken from the table (Ḃ, and A and B unless
`-use_phreeqc_dha_dhb true`) keep their value at the nearest end of the table.
Without any `CALCULISTO_` keyword, PHREEQC's behavior is unchanged (error).

Metastable regions: when the water properties are those of metastable liquid
water (below the saturation pressure of pure water, which happens when the water
activity lowers the saturation pressure of the solution), a warning tells the
user so, with the same mechanism and frequency as the other warnings. IAPWS-95
describes metastable liquid, and its use there was requested (see "IAPWS
water"), but the result relies on it. The solution itself is not metastable (it
is above its own saturation pressure): the warning says that only the water
properties are those of metastable liquid water, for example:

```
WARNING: Water properties are those of metastable liquid water
(P = 3.2 atm, below the saturation pressure of pure water, 4.7 atm, at 150 °C).
```

Supercooled water (below the melting temperature) is metastable too, and also
outside R6-95's validity range: it gets a warning as well.

Without any `CALCULISTO_` keyword, no new warning is issued (the outputs stay
identical to the original PHREEQC).

## The HKF database

`database/hkf.dat` is generated by `tools/supcrt92/supcrt92_to_dat.py`
(`make -C tools/supcrt92`) from SUPCRT92's `sprons92.dat` (`assets/`, the
data built into `hkf`) and Thermoddem's XML file, for its conventions (see
"Conventions of `hkf.dat`" in `TODO.md`). It is not edited by hand: the test
checks that it is what the generator makes.

- Entries: SUPCRT92's 293 aqueous species with data, less its organic
  species (Shock and Helgeson, 1990, and the acetate complexes; methane is
  kept, as carbon(−4)): 201 aqueous species; 131 minerals (those with a
  Gibbs energy, and whose elements have aqueous species: rutile and
  titanite are left out); 16 gases.
- Names: Thermoddem's for the same species (same composition and charge),
  or for the same species with other waters of hydration, given by
  `-hydration` (`B(OH)4-` from `BO2-`, `H3SiO4-` from `HSiO3-`, `H2SO3`
  from `SO2,aq`, `H4SiO4` from `SiO2,aq`); SUPCRT92's otherwise, without
  `,aq` (`Ca(HCO3)+`). Minerals: Thermoddem's name when it is SUPCRT92's
  with the variant in parentheses (`ALBITE,LOW` is `Albite(low)`), else
  that form of SUPCRT92's (`Quartz`); gases: Thermoddem's (`CO2(g)`).
- Master species: Thermoddem's for every element (all are in SUPCRT92, up
  to hydration), with its alkalinities and gram formula weights, and its
  valence states where SUPCRT92 has the species (`Fe(3)`, `S(-2)`, ...).
- Reactions: each species and phase from the master species, H⁺, H₂O and
  e⁻, from its elemental formula (`log_k` at 25 °C, 1 bar, from SUPCRT92's
  Gibbs energies, for information: the log K always come from the HKF
  data). Mineral formulas are SUPCRT92's with PHREEQC's notation of waters
  of hydration (`:` for `*`) and its typos fixed (`H20`), or, when they do
  not have the composition of the data, written from it (amorphous silica,
  `SiO2*NH2O`, whose data exclude the waters, is `SiO2`).
- The extension's blocks: IAPWS-95 water (default dielectric model R8-97;
  the header says that `-dielectric johnson_norton_1991` reproduces
  SUPCRT92), `helgeson_nacl`, SUPCRT92's reference values of water
  (`-supcrt H2O`), and `-supcrt` (and `-hydration`) for every entry but
  `H2O(g)`, whose log K comes from IAPWS-95. No ion sizes: `-model
  database` gives PHREEQC's Davies equation. Gases that Thermoddem also has
  (8 of 16) get its critical constants (Peng-Robinson), and the pairs of
  gases get `phreeqc.dat`'s binary interaction parameters
  (`GAS_BINARY_PARAMETERS`, see "Gas binary parameters" in `TODO.md`).
- Validation (`tests/hkf_dat.py`): the file is up to date; the log K of
  every reaction at 25 °C, 1 bar against SUPCRT92's Gibbs energies (280
  reactions, within 4·10⁻¹⁰); 22 reactions against SUPCRT92 itself, with
  `-dielectric johnson_norton_1991`, from 25 to 600 °C up to 5 kb (within
  0.018 up to 2 kb, 0.096 at 5 kb, where the water models differ most).

## The Thermoddem database

A second standalone database is built from Thermoddem V1.10 (BRGM), kept in
`assets/xml_thermoddem_lvl2_no-org_10jul26.xml`. The original SUPCRT92 database is
kept next to it, in `assets/sprons92.dat`.

- `tools/thermoddem/thermoddem_to_dat.py` (with the XML reader of
  `tools/thermoddem/thermoddem.py`) converts the XML into
  `database/thermoddem.dat`, in the same `CALCULISTO_` syntax as
  `database/hkf.dat`. PHREEQC never parses XML.
- The database selects `-eos iapws95` (hence R8-97, the default dielectric
  model, see "Dielectric model of the HKF databases" in `TODO.md`), with
  which Thermoddem's published log K were computed, and the activity model
  `helgeson_nacl`.
- Names already follow PHREEQC conventions (`Ca+2`, `CO2(g)`, `Calcite`), and the
  file provides the elements and gram formula weights needed for
  `SOLUTION_MASTER_SPECIES`. Primary species appear twice (element master species
  and valence-state master species, for example `Fe` and `Fe(2)`).
- Some names are used both by an aqueous species and by a mineral (`AlF3`, `FeO`, …).
  PHREEQC keeps species and phases apart, but the converter must look up reaction
  components among aqueous species only.
- Units: energies are in J (ΔfG and ΔfH in J/mol, S in J/mol/K). The HKF
  parameters are SUPCRT's calorie-based values multiplied by 4.184 (`Cal_Joules`),
  with SUPCRT's scale factors and the bar; the converter writes them in plain SI
  (`-units si`, see "Keywords").
  The Maier-Kelley Cp is A + B·10⁻³·T + C·10⁵/T², in J, with a single temperature
  segment (polymorphs are separate minerals; 242 minerals have a `Tmax`).
- Reaction conventions: formation reactions for aqueous species, dissolution
  reactions for minerals and gases. Redox reactions are written with O₂(aq),
  and O₂ itself with e⁻ (`2 H2O = O2 + 4 H+ + 4 e-`): the converter keeps
  them as they are, as the conversion shipped with PHREEQC does. PHREEQC
  rewrites each reaction in terms of the master species (O₂ replaced by
  H₂O, H⁺ and e⁻, and the `-analytic` coefficients summed accordingly), and
  the log K hook works on the rewritten reaction, where HKF's Gibbs
  energies add up the same way.
- Thermoddem's polynomial A + B·T + C/T + D·log₁₀T + E/T² has exactly the
  form of PHREEQC's `-analytic` option: the converter writes it for every
  entry that has one, also those with HKF or Maier-Kelley data, since a
  reaction falls back to it when any of its species lacks HKF data. Entries
  without HKF or Maier-Kelley data are ordinary `-analytic` entries, for
  which the extension issues the warnings. These entries have no molar
  volume, hence no pressure correction.
- Thermoddem specifies the B-dot activity model (A, B and Ḃ tables from 0 to
  300 °C, ion size per species). The database uses `helgeson_nacl` (see
  "Activity model"), but keeps Thermoddem's B-dot setup
  (`LLNL_AQUEOUS_MODEL_PARAMETERS`, `-llnl_gamma`), which `-model database`
  restores.
- Missing and inconsistent entries are listed in `thermoddem_fixme.md`, generated by
  `tools/thermoddem/`.
- Details of the conversion:
  - master species: the primary species give the element and valence-state
    lines (`Fe` and `Fe(2)`, with Thermoddem's alkalinity and gram formula
    weights), the secondary species the other valence states (`Fe(3)`);
  - HKF data: aqueous species with ΔfG, ΔfH, S° and HKF parameters;
    minerals and gases with ΔfG, ΔfH, S° and Maier-Kelley coefficients
    (`-parameters` and `-gas_parameters`); a mineral without molar volume
    gets V = 0 (no pressure dependence of its G). `H2O(g)` is left out: its
    log K comes from IAPWS-95. Water's reference values are Thermoddem's
    (CODATA's);
  - `Tmax` is in kelvin; the values at or below 298.15 K, which cannot be
    kelvin (section 1.5 of `thermoddem_fixme.md`), are left out;
  - names: PHREEQC's name of each aqueous species keys its HKF data (a
    charge of 1 is written as its sign alone: `BeF3-1` is `BeF3-`); spaces
    in phase names become underscores (`Berthierine_ISGS`);
  - `-Vm` (minerals) and `-T_c`, `-P_c` (converted from bar to atm),
    `-Omega` (gases) for PHREEQC's own uses (pressure correction of the
    polynomials, Peng-Robinson), and `phreeqc.dat`'s binary interaction
    parameters for the pairs of gases (`GAS_BINARY_PARAMETERS`, see "Gas
    binary parameters" in `TODO.md`); numbers are written with 15 significant
    digits (reactions with coefficients such as 4/3 must balance);
  - not converted: the diffusion coefficients and viscosity parameters
    (`Dw`, `Visc`), which PHREEQC's `-dw` and `-viscosity` options would
    take with other conventions.
- The converted file is not in git until Thermoddem's redistribution terms
  are checked (question 3 of `TODO.md`): `make -C tools/thermoddem` makes it.
- Validation (`tests/thermoddem.py`, `ctest -L calculisto`, skipped without
  the XML file): the converted file, if made, is what the converter makes of
  the XML; every log K at Thermoddem's
  log K points (0 to 300 °C, 1 bar or the saturation pressure) against the
  points when it comes from HKF data (10776 values: 99 % within 0.015 up to
  250 °C, 0.03 at 300 °C; the tolerances are 0.025 up to 200 °C and 0.035
  above, with the documented exceptions, up to 0.13 for connellite), and
  against Thermoddem's polynomial otherwise
  (within 0.001, 0 to 100 °C).

## Phases

Each phase ends with tests, and the outputs of the original models are checked
against a reference after every phase. Each phase that changes the models also
regenerates the examples' results (`cmake --build ... --target examples`, see
[examples/README.md](../examples/README.md)), adding the new models as variants
when relevant, and commits them with the code, so that the figures always
match the code.

0. **Build and baseline:** our CMake builds PHREEQC from the subtree. Record the
   outputs of `phreeqc3/examples` and `phreeqc3/mytest` as the reference.
   Done: the top-level `CMakeLists.txt` uses `add_subdirectory(phreeqc3)`;
   `tools/regression/regression.sh` builds the reference from the tree of the latest
   subtree squash commit (not committed: about 150 MB of outputs) and compares the
   outputs of both builds. Run-time lines and the `.log` screen outputs are
   excluded; three reference runs are identical (see `documentation.md`).
1. **Scaffolding and hooks, no behavior change:** the reference outputs must stay
   byte-identical.
   Done: the extension (`src/calculisto/`: `hooks.h`, `access.h`,
   `extension.{h,cpp}`, `read_keywords.cpp`) and the patches listed in
   `PATCHES.md`. The `CALCULISTO_` keywords are recognized, but accept only
   PHREEQC's own models (`-eos phreeqc`, `-dielectric phreeqc`, empty HKF
   blocks); anything else is an input error. Tests: the regression check (508
   cases identical), and `ctest -L calculisto` (see `documentation.md`).
2. **IAPWS water (`CALCULISTO_WATER_MODEL`):** compare with PHREEQC's fit within
   its range (0–350 °C at saturation, 0–300 °C up to 1000 atm), then extend beyond
   it; quantify the effect of PHREEQC's density on the density-based dielectric
   models (`-eos phreeqc` with `-dielectric iapws`). Below the saturation
   pressure, clamp to saturation as PHREEQC does now, with the saturation
   pressure of the solution from the equality of the chemical potentials of
   water (see "IAPWS water").
   Check the consistency of `p_sat` and of the `H2O(g)` log K.
   Done: `src/calculisto/water.{h,cpp}` (IAPWS-95, R8-97, Sverjensky 2014,
   Johnson and Norton 1991 (named after Uematsu and Franck 1980 until renamed;
   Uematsu and Franck's own model was added then, `uematsu_franck_1980`),
   saturation pressure of solutions, log K of
   `H2O(g)`), the hooks in `extension.cpp`, and two more patches (`PATCHES.md`):
   the LLNL early returns of `calc_rho_0` and `calc_dielectrics` are skipped
   when a water model is selected, and the B-dot tables are read at their
   nearest end beyond their temperatures. The metastable warning is issued
   when the pressure is more than 0.1 % below the saturation pressure of pure
   water (every solution is slightly below it). Tests: `tests/water.cpp`
   (`ctest -L calculisto`), and the regression check (508 cases identical).
   Against PHREEQC's fits, within their range: density within 0.1 %
   (6·10⁻⁴ at 300 °C and 500 atm), dielectric constant and Debye-Hückel A
   within 1 % along the saturation curve, up to 1.2 % and 1.8 % at 100 to
   1000 atm (`water_comparison.md`), log K of `H2O(g)` within 0.02.

3. **HKF log K:** aqueous species, then minerals and gases. Check against the
   SUPCRT92 reference values in `external/calculisto/hkf/tests/supcrt_results.hpp`,
   with tolerances that allow for the different water model (SUPCRT92 uses
   Haar-Gallagher-Kell, `hkf` uses IAPWS-95). Check that the equilibrium, the
   printed saturation indices, the Basic `SI()` and `LK_PHASE()` functions, and the
   solid-solution calculations all use the same log K.
   Prerequisites in `hkf`, done: `iapws_eos_t::compute_properties_dt` (metastable
   liquid water) and the choice of dielectric model in `iapws_eos_t`.
   Test inputs: `database/hkf.dat` is only written in Phase 5, so the tests use
   `phreeqc.dat`'s reactions with `CALCULISTO_HKF_SPECIES` and
   `CALCULISTO_HKF_PHASES` blocks taking their data from SUPCRT92 (`-supcrt`);
   reactions with a species without HKF data keep PHREEQC's log K.
   Step 1, done: reading the HKF data (`hkf_data.{h,cpp}`, `tests/hkf_input.cpp`).
   Step 2, done: the log K hook (`hkf_logk.{h,cpp}`, `extension.cpp`), with
   the reference values of water, the electron and the standard state of
   gases; `k_temp` no longer skips species on a pressure-only change when HKF
   data are present. Tests (`tests/hkf_logk.cpp`): seven reactions against
   SUPCRT92 from 25 to 500 °C and up to 2000 bar (observed: within 0.005 at
   25–100 °C and low pressure, 0.11 up to 300 °C, 0.28 at 400–500 °C, with
   the default dielectric model, R8-97; tolerances 0.005, 0.15 and 0.35:
   the differences of the water models), the reference values of water, the fallback to
   PHREEQC's log K, log K after a pressure change, and the equilibrium with a
   mineral.
   Step 3, done: consistency of every use of log K (`tests/hkf_logk.cpp`),
   at conditions where HKF's log K differ clearly from phreeqc.dat's: the
   Basic `SI`, `LK_PHASE`, `LK_SPECIES` and `DELTA_H_PHASE` (against
   ΔG + T·ΔS from SUPCRT92's data), the printed saturation indices, the pe
   of a redox couple (from PHREEQC's working reaction, `print_eh`), the
   Guggenheim parameters of a solid solution derived from a distribution
   coefficient (from the components' K at 1 atm, `ss_calc_a0_a1`), and the
   saturation indices printed by inverse modeling. No code change was needed.
   Step 4, done: the validity warnings of HKF (`extension.cpp`, `check_hkf`;
   question 12 of `TODO.md`), tested in `tests/hkf_logk.cpp`.
4. **HKF volumes in `calc_vm` and `calc_vm0`** (solution density, pressure effect,
   Basic `VM()`).
   Done: the hooks in `extension.cpp` (see "`calc_vm`" above) and a patch to
   `calc_delta_v` (`PATCHES.md`). Tests (`tests/hkf_volumes.cpp`): V° of four
   species against SUPCRT92 from 25 to 500 °C and up to 2000 bar (within
   1 cm³/mol + 6 %, the difference of the water models, mostly through the
   Born function Q; 0.1 cm³/mol for CO₂), the ionic-strength terms, the
   volumes of the model (density) against Basic `VM()`, LLNL-type databases
   (V = V°), species without HKF data, and the warning.
5. **Standalone databases:** prerequisites done: the activity model
   (`CALCULISTO_ACTIVITY_MODEL`, see "Activity model"), `-gas_parameters`,
   `-hydration`, the formula check of `-supcrt`, and the warnings for
   entries without HKF data.
   Step 1, done: `database/thermoddem.dat`, converted by
   `tools/thermoddem/thermoddem_to_dat.py` and validated by
   `tests/thermoddem.py` (see "The Thermoddem database").
   Step 2, done: `database/hkf.dat`, generated by
   `tools/supcrt92/supcrt92_to_dat.py` and validated by `tests/hkf_dat.py`
   (see "The HKF database"). Along the way, two fixes to the extension: the
   formula check reads `sprons92.dat`'s quirks (a stray parenthesis, an
   unspecified number of waters), and the limits of the validity ranges
   are compared with a relative tolerance of 10⁻⁹ (5000 bar given as
   4934.62 atm is not beyond 5000 bar).
   Step 3, done: the report of the data missing from both databases,
   `doc/missing_data.md` (`tools/databases/missing_data.py`), against
   phreeqc.dat's species and phases; findings in `TODO.md`.
   Generator for `database/hkf.dat` (validated against
   SUPCRT92 for a set of reactions) and converter for `database/thermoddem.dat`
   (validated against Thermoddem's log K points from 0 to 300 °C, at the pressures
   given with the points).
6. **Optional:** expose H, S, Cp and V of species and reactions through new Basic
   functions. This requires a patch to `PBasic`, the only larger change.
   Skipped for now (November 2026), reserved for the future: see "Out of
   scope for now".
7. **Documentation and examples.**
   Step 1, done: the tutorials (`tutorials/`, `cmake --build ... --target
   tutorials`): one calculation, a 1 mol/kgw NaCl brine with calcite and
   quartz heated from 25 to 400 °C at 500 atm, run with PHREEQC alone, then
   with IAPWS water, HKF data inline, the dielectric model of SUPCRT92 (a
   side step), the activity model, and the two standalone databases. Each
   step's `results.md` is generated (`tutorials/tables.py`) and compares it
   with the previous step; `tutorials/results.md` gathers all the steps,
   with figures of what each step changes (`tutorials/plot.gp`). Found while writing them: the activity model's
   warnings on the composition were issued during the iterations (fixed by
   the hook `model_converged`, see "Activity model").
   Step 2, done: the examples with the HKF variants, and example 5 (quartz
   solubility to 20 kbar against Manning, 1994); each `results.md` gathers
   the example's figures and tables. Found along the way: PHREEQC's
   pressure limit of 1500 atm for gas phases (raised with IAPWS water, see
   "Pressure limit"), the CO₂ dimer of `phreeqc.dat` with HKF data (see
   `TODO.md`), and the starting point of reaction steps with
   `helgeson_nacl` (see "Activity model").
   Step 3, done: the root `README.md` and the user guide
   (`doc/user_guide.md`): the keywords, the databases, advice for high
   temperature and pressure, and the validity ranges with the text of their
   warnings.

## Pressure limit

PHREEQC limits the pressure of a fixed-volume gas phase to 1500 atm
(`MAX_P_NONLLNL`, `global_structures.h`) when the database is not LLNL-type:
beyond it, the pressure used for log K and volumes stays at 1500 atm while
the gas pressure goes on rising, and the calculation fails ("Program limit").
The limit protects PHREEQC's own water model, whose fits do not go further.
Pressures given directly (`SOLUTION -pressure`, `REACTION_PRESSURE`) are not
limited.

The project is meant for deep crustal fluids, and will eventually include the
Deep Earth Water model (Sverjensky et al., 2014, to 6 GPa). With an equation
of state for water other than PHREEQC's (`-eos iapws95`), the limit is
therefore 6 GPa (59215 atm), the upper limit of the widest-ranging model
available (the dielectric constant of Sverjensky et al., 2014). It is not a
validity limit, which the models' own warnings report ("Validity ranges"),
but a guard against the transient pressures of the iterations, which the
Peng-Robinson equation can send far beyond any meaningful value (3.8·10⁷ atm
when a 1 L gas phase holds 38 mol of CO₂, near its covolume): there, the IAPWS
dielectric constant is meaningless (at 25 °C, it falls from 164 at 6 GPa to
0.006 at 20 GPa). With PHREEQC's water model, even selected with
`CALCULISTO_WATER_MODEL -eos phreeqc`, the limit stays 1500 atm
(`max_pressure` in `extension.cpp`; tested in `tests/water.cpp`).

Found with the CO₂-water example (PHREEQC's example 22): with `hkf.dat`, which
dissolves less CO₂ at 100 °C than `phreeqc.dat`, the last point of the
example went just beyond 1500 atm and failed; `phreeqc.dat` fails in the
same way one step further.

## Out of scope for now

- Using PHREEQC as a library (IPhreeqc, PhreeqcRM): only the `phreeqc` program is
  built. See `TODO.md`.
- Saving the extension's settings with `DUMP` / `_RAW` blocks.
- New Basic functions for H, S, Cp and V of species and reactions (Phase 6),
  reserved for the future. See `TODO.md`.

## Open questions

See [TODO.md](TODO.md).
