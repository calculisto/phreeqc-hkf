# Plan: IAPWS water and HKF species properties in PHREEQC

## Goals

- IAPWS formulations as the equation of state of water (density,
  compressibility, dielectric constant and derived quantities).
- HKF properties of aqueous species, minerals and gases (Gibbs energy, hence
  log K, plus volume, enthalpy, entropy and heat capacity), from a standalone
  HKF database.
- PHREEQC's original models available and unchanged without the new keywords.
- As few changes as possible to PHREEQC's sources (`phreeqc3/`); all new code
  outside them.

## Decisions

| Topic | Decision |
|---|---|
| Scope of HKF | Aqueous species, minerals and gases. Exchange and surface species keep PHREEQC's log K. |
| Database model | Standalone HKF database: every aqueous species and phase uses HKF. |
| Electron convention | Standard hydrogen electrode: G(e⁻) = ½·G(H₂,g) − G(H⁺) at T and P, G(H⁺) = 0. |
| Keyword names | Prefix `CALCULISTO_`. |
| Entries without HKF or Cp data (Thermoddem) | The database's log K polynomial, with warnings. |
| Source databases | Kept in `private/assets/` (Thermoddem XML, SUPCRT92 `sprons92.dat`), not in git. |
| Lifetime of the settings | Persist across simulations until another `CALCULISTO_` block changes them; reset when a database is loaded. |
| Log K with HKF | From the HKF Gibbs energies at T and P only: no V·dP correction, no ionic-strength ΔV term. |
| Molar volumes with HKF | V°(HKF) + ½·z²·A_v·√I, with PHREEQC's `b_Av` and `vmi1`…`vmi4` terms (0 by default); V°(HKF) alone with B-dot and tabulated A and B (activity coefficients independent of pressure). For density, `V_solutes` and `VM()`, not for log K. |
| Pitzer's A_φ with IAPWS | The database's `APHI` fit if any, else from the selected water model. |
| Log K of `H2O(g)` with IAPWS | From IAPWS (log K hook), whatever the database gives. |
| Beyond the metastable liquid | Error when the saturation pressure of the solution falls beyond IAPWS-95's liquid branch. |
| Validity ranges | Allowed, with a warning (once per model, limit and simulation), also for metastable liquid water; errors only when nothing can be computed. |
| `-eos` and `-dielectric` | The dielectric model follows the equation of state (`iapws95` → `iapws`, `phreeqc` → `phreeqc`) unless `-dielectric` is given. `-eos iapws95` accepts every dielectric model, `-eos phreeqc` only `phreeqc`. |
| Position of the hooks | Before the LLNL early return of `calc_rho_0`, `calc_dielectrics`, `calc_vm` and `calc_vm0` (see "LLNL-type databases"). |
| Water model of HKF | IAPWS-95 and a density-based dielectric model: a log K from HKF data with `-eos phreeqc` or `-dielectric phreeqc` is an error. The HKF databases select `-eos iapws95`. |
| Dielectric constant of HKF | The one of `-dielectric` (`iapws`, `sverjensky_2014`, `johnson_norton_1991`, `uematsu_franck_1980`), for the Born functions and PHREEQC's Debye-Hückel parameters alike. |
| Default pressure with HKF | PHREEQC's 1 atm, raised to the saturation pressure of the solution (not SUPCRT92's 1 bar). |
| Reference values of water with HKF | Entry `H2O` of `CALCULISTO_HKF_SPECIES` (`-supcrt H2O` for SUPCRT92's convention, else `-parameters G H S`); CODATA's by default. |
| Standard state of gases with HKF | 1 atm, as PHREEQC's partial pressures: SUPCRT92's G (1 bar) + RT·ln(1.01325). |
| Activity model of the HKF databases | Helgeson, Kirkham and Flowers (1981), revised by Oelkers and Helgeson (1990), for NaCl-dominated solutions (`helgeson_nacl`, see "Activity model"), chosen by the expert. More complex brines: future work. |
| Units of inline HKF data | `-units si` (default) or `supcrt92` (SUPCRT92's printed values: cal, bar, cm³, with its scale factors); `thermoddem.dat` writes SI, `hkf.dat` uses `-supcrt` only. |

## Relevant PHREEQC code (v3.9.0)

Line numbers are those of the patched files in `phreeqc3/src`.

### Water properties

- `utilities.cpp:165`, `calc_rho_0(tc, pa)`: density of pure water (fit
  valid from 0 to 350 °C), compressibility, saturation pressure;
  `utilities.cpp:81`, `calc_dielectrics(tc, pa)`: dielectric constant and the
  quantities derived from it. What they write: see "Side effects of the
  hooked functions".
- Both, and `calc_vm` and `calc_vm0`, return at once when the database defines
  `LLNL_AQUEOUS_MODEL_PARAMETERS`, unless `-use_phreeqc_dha_dhb true`
  (`if (llnl_temp.size() > 0 && !use_phreeqc_dha_dhb) return OK;`; see
  "LLNL-type databases").
- Every aqueous model calls `calc_rho_0` and `calc_dielectrics`: ion
  association through `k_temp` (`prep.cpp:5489`), Pitzer (`pitzer.cpp:747`),
  SIT (`sit.cpp:1621`), and Peng-Robinson gases (`prep.cpp:4021`).
- The viscosity of water (`transport.cpp:6000`, `viscosity`) already uses
  IAPWS R12-08 (Huber et al. 2009) with `rho_0`: it follows the IAPWS density
  unchanged.

### Log K and volumes

- `prep.cpp:5466`, `k_temp`: log K of all species and phases at T and P,
  through `k_calc`; returns early when T, P and ionic strength are unchanged.
- `prep.cpp:5548`, `k_calc(logk, T, P)`: evaluates a reaction's coefficient
  array, temperature fit + ΔV·ΔP correction (only above 1 atm), without
  knowing the reaction. Also called on a reaction's array by:
  - `prep.cpp:5229`, `calc_lk_phase` (and `prep.cpp:5321`);
  - `print.cpp:447, 1244` (pe of redox couples), `print.cpp:1286, 1390`
    (printed saturation indices);
  - `basicsubs.cpp:760, 789` (Basic `SI`, `LK_PHASE`…), `basicsubs.cpp:869–870,
    898–899` (`DELTA_H_PHASE`…, finite differences at T ± 1 K);
  - `tidy.cpp:4439–4440, 5059–5061` (solid-solution miscibility gaps, at the
    reference pressure);
  - `inverse.cpp:1964` (inverse modeling);
  - and `basicsubs.cpp:719`, on a log K built from `NAMED_EXPRESSIONS` only,
    not tied to a species or phase.
- Reactions are stored with the defined species first (coefficient −1) and
  the reactants with positive coefficients (`parse.cpp:193`).
- `prep.cpp:5326`, `calc_vm`: molar volumes of aqueous species (solution
  density, pressure effect); `prep.cpp:5414`, `calc_vm0`: volume of one
  species (Basic `VM()`, `basicsubs.cpp:497`); `utilities.cpp:53`,
  `calc_delta_v`: ΔV of a reaction.

### Input and object structure

- `PhreeqcKeywords/Keywords.{h,cpp}` and `read.cpp`: keyword registration and
  dispatch.
- PHREEQC's state is `protected`; `PBasic` reaches it as a `friend`
  (`Phreeqc.h:1846`).
- `Phreeqc.cpp`: constructor (`:437`), destructor (`:62`), copy constructor
  (`:1156`), `InternalCopy` (`:1170`), `operator=` (`:2023`).

## Side effects of the hooked functions

Hooks sit as close as possible to where a value is evaluated, so that the
surrounding PHREEQC code runs with all its side effects: log K is substituted
inside the reaction-based `k_calc`, and `k_temp`, `calc_lk_phase`, the
printing and Basic routines run unchanged. Only the four functions below are
bypassed, and their replacement reproduces everything they write. Units are
PHREEQC's (°C, atm).

### `calc_rho_0(tc, pa)` (`utilities.cpp:165`)

| Written | Value | Read by |
|---|---|---|
| return value | density of pure water, g/cm³ | assigned to `rho_0` by the callers (`k_temp`, `pitzer.cpp:747`, `sit.cpp:1621` also to `DW0`, `prep.cpp:4021`) |
| `rho_0` | the same density, in **kg/m³** | overwritten by the callers; see below |
| `rho_0_sat` | density at saturation, kg/m³ | nothing else |
| `p_sat` | saturation pressure (atm), × `ah2o_x` when `ah2o_x` ≤ 1 | nothing else (commented-out code in `model.cpp`) |
| `patm_x` | the pressure, raised to `p_sat` if it or the solution's own pressure is lower; not set with a gas phase | everything that uses the current pressure |
| `kappa_0` | compressibility of water, 1/atm | `calc_dielectrics` (`DH_Av`), Basic `KAPPA` |
| `need_temp_msg` | incremented after the "above 350 °C" warning (once per run) | itself |

Also: the LLNL early return (no change at all), skipped when IAPWS is
selected (see "LLNL-type databases"); temperature clamped to 350 °C with one
warning (replaced by the IAPWS validity warnings); `rho_0` ≥ 0.01 kg/m³.

`calc_lk_phase` (`prep.cpp:5263`) calls `calc_rho_0` without assigning the
result, leaving `rho_0` in kg/m³ until the next assignment (a phase with a
molar volume and H₂O in its reaction, in the initial Peng-Robinson
calculations, `prep.cpp:4023`). The replacement keeps the contract (member
in kg/m³, return value in g/cm³), so behavior is identical; the quirk should
be reported upstream.

### `calc_dielectrics(tc, pa)` (`utilities.cpp:81`)

Called after `calc_rho_0`: reads `rho_0` (g/cm³) and `kappa_0`.

| Written | Value | Read by |
|---|---|---|
| `eps_r` | dielectric constant | surface double layer (`integrate.cpp`), diffusion coefficients (`basicsubs.cpp`), `transport.cpp`, Basic `EPS_R` |
| `DH_A` | Debye-Hückel A, (mol/kg)^-½ | activity coefficients (`model.cpp`, `basicsubs.cpp`), Basic `DH_A` |
| `DH_B` | Debye-Hückel B, Å⁻¹(mol/kg)^-½ (computed per cm, divided by 10⁸) | activity coefficients, diffusion, volumes, Basic `DH_B` |
| `DH_Av` | limiting slope of the volume, (cm³/mol)(mol/kg)^-½ | molar volumes (`prep.cpp`, `transport.cpp`), Basic `DH_Av` |
| `A0` | Pitzer/SIT Debye-Hückel parameter (only with `pitzer_model` or `sit_model`); from the database's `APHI` if any, through `calc_pitz_param`, which also sets `aphi->p` | `pitzer.cpp`, `sit.cpp` |
| `a_llnl`, `b_llnl` | copies of `DH_A` and `DH_B` | the B-dot model; `model.cpp:621` sets them from the tables instead unless `-use_phreeqc_dha_dhb` |
| `ZBrn` | Born function (1 − 1/ε) × 41.84004 | commented-out code only |
| `QBrn` | Born function Q × 41.84004, cm³/mol | molar volumes (`prep.cpp`, `transport.cpp:6331`), Basic `QBRN` |
| `dgdP` | 0 | commented-out code only |

Also: the LLNL early return, skipped when IAPWS is selected (`model.cpp:615`
calls the function itself when `-use_phreeqc_dha_dhb true`); temperature
clamped to 350 °C; `eps_r` = 10, with a warning, when the fit is negative.

### `calc_vm(tc, pa)` (`prep.cpp:5326`)

For each species of `s_x`:

| Written | Value |
|---|---|
| `s_h2o->logk[vm_tc]` | 18.016 / `rho_0` (`rxn_x.logk[vm_tc]` is not set for H₂O) |
| `s_x[i]->rxn_x.logk[vm_tc]`, `s_x[i]->logk[vm_tc]` | molar volume at T, P and I: V° (SUPCRT parameters or Millero) + ½·z²·`DH_Av`·√I (or its extended form with `b_Av`·`DH_B`) + the terms `vmi1`…`vmi4` |

Species without volume parameters keep their previous values. Its LLNL early
return is not bypassed: there, only the species with HKF data get a volume.

The hook (Phase 4, `extension.cpp`) calls PHREEQC's `calc_vm` first
(re-entrantly: the hook then returns false to it), so that the species
without HKF data and every side effect are PHREEQC's, then replaces the
volumes of the species with HKF data: V° from HKF at T and P, plus the
ionic-strength terms of the decision (limiting law, extended form with
`b_Av`, `vmi` terms, 0 when not given), not Millero's; with LLNL tables
(no `-use_phreeqc_dha_dhb`), A and B do not depend on pressure, so V =
V°(HKF). PHREEQC's volume of each replaced species is kept for
`calc_delta_v` (`delta_v_volume`), so that the pressure correction of the
log K PHREEQC still computes (reactions with a species without HKF data)
stays PHREEQC's: HKF volumes are not for log K. The volumes are read by
`calc_delta_v` (ΔV of reactions, hence `mu_terms_in_logk` and the pressure
correction in `k_temp`), the solution density and `V_solutes`. Charged
species get a warning above 350 °C below 1000 bar, where SUPCRT92 computes
only their Gibbs energy (the derivatives of g are too uncertain).

### `calc_vm0(name, tc, pa, mu)` (`prep.cpp:5414`)

No side effects: returns the volume of one species (`OK`, that is 1, through
the LLNL early return), with the current `DH_Av`, `DH_B` and `QBrn` (for the
current T and P, not `tc` and `pa`). The HKF replacement computes V° at the
given T and P.

### LLNL-type databases

With `LLNL_AQUEOUS_MODEL_PARAMETERS` (the B-dot setup of Thermoddem), and
without `-use_phreeqc_dha_dhb true`, the four functions return at once: the
B-dot model takes A, B and Ḃ from tables in temperature (along the
saturation curve) and log K from fits without volumes, an EQ3/6-like model
without pressure effects. The rest of PHREEQC gets placeholder values:

| Variable | Value | Consequence |
|---|---|---|
| `rho_0` | 1 g/cm³, by accident: `k_temp` assigns it the `OK` (= 1) of the early return | water density 1 at every T and P |
| species volumes (`vm_tc`) | 0 | density = (1000 + solute mass per kg of water) / 1000; ΔV = 0, so log K independent of pressure |
| `eps_r` | 78.5 (constructor) | the surface double layer (`integrate.cpp`) uses the 25 °C value |
| `DH_A`, `DH_B`, `DH_Av`, `kappa_0` | 0 | no `DH_B` terms in diffusion coefficients and specific conductance (`basicsubs.cpp:343`); viscosity with `rho_0` = 1 |

`model.cpp:612–624` sets `a_llnl` and `b_llnl` from the tables at every
iteration, or calls `calc_dielectrics` with `-use_phreeqc_dha_dhb true`.

Decision (confirmed by an expert, for whom nothing in the LLNL/EQ3/6
tradition requires the water properties to stay off when a water model is
chosen): the hooks come **before** the early return, so that IAPWS or HKF
always takes effect: `rho_0`, `eps_r`, `kappa_0`, `DH_Av` and the HKF
volumes get physical values (density, conductance, double layer, pressure
effects). Species without HKF data keep a volume of 0 (PHREEQC's `calc_vm`,
called by the hook, still returns early; `llnl.dat` and our databases have
no volume parameters for aqueous species anyway). The activity coefficients
keep the tabulated A and B unless `-use_phreeqc_dha_dhb true`, since
`model.cpp` overwrites `a_llnl` and `b_llnl` after the hook: that choice
stays separate and explicit. Without `CALCULISTO_` keywords, the early
returns are unchanged. (After the early return, IAPWS would have been
silently ineffective without `-use_phreeqc_dha_dhb true`.)

### Functions that are not bypassed

- `k_calc` has no side effects.
- `calc_lk_phase` writes `rxn.logk[delta_v]` and calls `calc_rho_0`; only its
  final `k_calc` call switches to the reaction-based variant.
- `k_temp` writes `rho_0`, `patm_x` (through `calc_rho_0`), `s_x[i]->lk`,
  `phases[i]->lk`, every reaction's `delta_v`, `mu_terms_in_logk`, the cache
  `current_tc`/`current_pa`/`current_mu`, and the solid solutions
  (`ss_prep`). One change: it skips a species' log K when only the pressure
  changed and ΔV is 0 (`prep.cpp:5502`), which must not happen with HKF,
  whose G depends on pressure.
- `calc_vm_Cl` (`transport.cpp:6303`) computes the volume of Cl⁻ from its
  SUPCRT parameters for the viscosity; with HKF it should use HKF's (low
  priority).

## Relevant calculisto code

- `hkf::compute_properties(data, T, P[, h2o])`: standard molal properties of a
  mineral, gas or aqueous species, in SI (K, Pa, J/mol, m³/mol), from SUPCRT's
  unscaled calorie values (a₁ = printed value × 0.1, a₂ × 10², a₄ and c₂ ×
  10⁴, ω × 10⁵).
- `hkf::iapws_eos_t`: water from IAPWS R6-95 and R8-97, with the Born
  functions and the g function.
- `hkf::database_t`: database interface; `hkf::supcrt92_prons`: the built-in
  SUPCRT92 data.
- `iapws`: R6-95, R7-97 (including saturation), R8-97, R12-08 (viscosity) and
  others.

## Architecture

```
phreeqc3/src/              ← subtree: small hook patches only (118 lines, PATCHES.md)
phreeqcrm/                 ← subtree: PhreeqcRM, unpatched, without its copy of
                             PHREEQC (PATCHES.md)
cmake/phreeqcrm.cmake      ← PhreeqcRM with the extension (option
                             PHREEQC_HKF_PHREEQCRM), and its CMake package
src/calculisto/            ← all new code (C++23)
   hooks.h                 ← small header included by PHREEQC, without calculisto headers
   access.h                ← the only access to Phreeqc's protected members (friend class)
   extension.{h,cpp}       ← one object per Phreeqc instance: the selected models, and
                             the hooks
   water.{h,cpp}           ← IAPWS water and the dielectric models
   hkf_data.{h,cpp}        ← HKF data read from the input: units, SUPCRT92 lookups
   hkf_logk.{h,cpp}        ← Gibbs energies and molar volumes from the HKF data,
                             cached per state of water; the activity model's parameters
   read_keywords.cpp       ← parsers of the CALCULISTO_ keyword blocks
   messages.h              ← units and numbers in messages, without PHREEQC
database/hkf.dat           ← standalone HKF database from SUPCRT92 (generated)
database/thermoddem.dat    ← standalone HKF database from Thermoddem (converted
                             from Thermoddem's XML, published with the BRGM's
                             authorization)
tools/regression/          ← comparison of PHREEQC's outputs with the original
tools/water_comparison/    ← comparison of the water models (water_comparison.md)
tests/                     ← tests of the extension (ctest -L calculisto)
tutorials/                 ← step-by-step tutorials, with their results
examples/                  ← examples against measurements, with their results
doc/                       ← this plan, the user guide, TODO.md and the reports
CMakeLists.txt             ← our own build: PHREEQC sources + extension
README.md                  ← overview, build, first calculation
PATCHES.md                 ← every change made inside phreeqc3/
```

### The extension object

PHREEQC holds the extension through an opaque pointer. `hooks.h` declares
only its type and free functions (`copy`, `destroy`, `read_keyword`, the
hooks), so PHREEQC's files never include C++23 code, and the type need not
be complete where PHREEQC copies or destroys it. The extension is compiled
in C++23 once per target that contains PHREEQC (`phreeqc_hkf_extension` in
`src/calculisto/CMakeLists.txt`: a static library for the `phreeqc`
program, objects within PhreeqcRM's library), with that target's include
directories and compile definitions (which set the layout of `Phreeqc`, and
differ between the two); PHREEQC's sources
keep their flags, but are compiled in C++23 too (with libc++, translation
units in different standards can break the one definition rule).
`Phreeqc` has one friend,
`calculisto::phreeqc::access` (`access.h`), which lists explicitly each
protected member the extension uses.

Lifetime: created by the first `CALCULISTO_` keyword (null otherwise); copied
by the copy constructor, `operator=` and `InternalCopy`; destroyed by the
destructor. Settings given in a simulation or in the database persist for the
following simulations until another `CALCULISTO_` block changes them, as for
`KNOBS`, and are reset when a database is loaded (`read_database`; in
PhreeqcRM, `LoadDatabase` calls IPhreeqc's `UnLoadDatabase`, whose
`clean_up` destroys the extension, before `read_database`).

### PhreeqcRM

`cmake/phreeqcrm.cmake` builds the static library `calculisto_phreeqcrm`
from PhreeqcRM's sources (`phreeqcrm/`, unpatched), PHREEQC's (`phreeqc3/`,
patched, as for the program) and the extension; it is installed as the
CMake package `phreeqc_hkf` (target `phreeqc_hkf::phreeqcrm`), named after
this project so that it cannot be mistaken for upstream's PhreeqcRM.

Each PHREEQC instance of PhreeqcRM (one worker per thread, the initial and
the utility instances) has its own extension. A setting reaches an
instance through the database (`LoadDatabase` loads it in all of them) or
an input run on it (`RunFile`, `RunString`); `InitialPhreeqc2Module` copies
reactants, not settings. So `CALCULISTO_` blocks in an input run on the
initial instance only don't reach the workers, which compute with the
database's settings, silently: the extension of a worker can't know what
the other instances were given, and PhreeqcRM is not patched. The user
guide documents it; `tests/phreeqcrm.py` checks it, and would tell if a
later PhreeqcRM copied the settings.

The results don't depend on the number of threads, nor on the cells a
worker computed before (Γ of `helgeson_nacl` restarts at each calculation,
"Activity model"). A worker's earlier simulations, before the cells, still
change its results within PHREEQC's convergence tolerance (also with
`phreeqc.dat`, without the extension).

### Patches to PHREEQC

| File | Change |
|---|---|
| `Phreeqc.h` | include `hooks.h`; `friend` declaration; the opaque pointer; the reaction-based `k_calc` variants |
| `Phreeqc.cpp`, `structures.cpp`, `mainsubs.cpp` | null pointer in `init` (every constructor), copy in `InternalCopy` (copy constructor and `operator=`), destruction in `clean_up` (destructor and `operator=`) and `read_database` |
| `Keywords.h/.cpp` | enum values and map entries of the `CALCULISTO_` keywords |
| `read.cpp` | a `case` for the new keywords, forwarding to the extension's parsers |
| `utilities.cpp` | hooks in `calc_rho_0` and `calc_dielectrics`, before the LLNL early return, which is skipped when a water model is selected (`water_model_selected`); in `calc_delta_v`, PHREEQC's volumes for the species whose volume HKF replaced |
| `prep.cpp` | `k_calc` taking the reaction itself; hooks in `calc_vm` and `calc_vm0`, before the LLNL early return; in `k_temp`, no skipping of log K on pressure-only changes with HKF |
| `model.cpp` | in `gammas`, beyond the B-dot tables' temperatures, a warning and the nearest end of the tables instead of the error (Phase 2); at the end of `gammas`, the hook of `CALCULISTO_ACTIVITY_MODEL`; at the end of `model`, once converged, the hook `model_converged`; in `set`, the hook `calculation_started` |
| `model.cpp`, `print.cpp` | the pressure limit of fixed-volume gas phases, `max_pressure` instead of `MAX_P_NONLLNL`, in `calc_gas_pressures`, `reset` and `print_gas_phase` (see "Pressure limit") |
| `kinetics.cpp` | in `set_and_run_wrapper`, when every set of convergence parameters has failed, the hook `convergence_failed` (failures with `helgeson_nacl`) |
| `prep.cpp`, `print.cpp`, `basicsubs.cpp`, `tidy.cpp`, `inverse.cpp` | the 19 calls of `k_calc` on a species' or phase's reaction switched to the reaction-based variant (listed above) |

The reaction-based `k_calc` asks the extension first: with HKF data for every
species of the reaction, it returns HKF's log K at T and P, otherwise
PHREEQC's array-based one. HKF's log K replaces the whole log K, so the
`-add_logk` and `-add_constant` contributions (added to the reaction's array)
are ignored. Log K of `NAMED_EXPRESSIONS` (`calc_logk_n`) stay array-based.

Without `CALCULISTO_` keywords, the pointer is null and PHREEQC behaves as
before. Every patched line ends with `// calculisto` and is listed in
`PATCHES.md` (118 lines in 15 files), to keep `git subtree pull` merges
manageable. PHREEQC's own `CMakeLists.txt` is unchanged.

## Keywords

```
DATABASE hkf.dat                    # standalone HKF database

CALCULISTO_WATER_MODEL
    -eos         iapws95            # or phreeqc (default)
    -dielectric  iapws              # or phreeqc, sverjensky_2014,
                                    # johnson_norton_1991, uematsu_franck_1980
```

- `-eos`: `phreeqc` (PHREEQC's fit, the default) or `iapws95` (IAPWS R6-95).
- `-dielectric`: `phreeqc` (PHREEQC's fit, Bradley and Pitzer 1979, a
  function of T and P), `iapws` (IAPWS R8-97), `sverjensky_2014`,
  `johnson_norton_1991` (SUPCRT92's) or `uematsu_franck_1980`; all but
  `phreeqc` are functions of the density, from IAPWS-95. Default: `iapws`
  with `-eos iapws95`, `phreeqc` with `-eos phreeqc`. An explicit
  `-dielectric` takes precedence whatever the order of the options; a block
  with `-eos` and no `-dielectric` resets the dielectric model to the
  default.
- `-eos iapws95` allows every dielectric model; `-eos phreeqc` only
  `phreeqc`, anything else being an input error. The check is made on the
  settings that result from the block, since they persist: `-dielectric
  iapws` alone after `-eos phreeqc` (or by default) is an error too. Allowed
  in Phase 2, this combination was removed afterwards: PHREEQC's density fit
  is held at its 350 °C value above 350 °C, the saturation pressure stayed
  Raoult's, these dielectric models were fitted with other densities, HKF
  would have needed another error case, and `-eos iapws95` with the same
  dielectric model gives nearly the same result within PHREEQC's range
  ([water_comparison.md](water_comparison.md)).

The database contains the usual `SOLUTION_MASTER_SPECIES`, `SOLUTION_SPECIES`
and `PHASES` (reactions only; their log K are not used), plus the HKF data:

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

- Each entry is a PHREEQC species or phase name and its data: `-supcrt NAME`
  (SUPCRT92's `sprons92.dat`, built into `hkf`; case sensitive) or
  `-parameters`. A later block redefines an entry; the data persist across
  simulations and are removed when a database is loaded.
- `-supcrt` checks the kind of entry (aqueous species in
  `CALCULISTO_HKF_SPECIES`, mineral or gas in `CALCULISTO_HKF_PHASES`), and
  rejects SUPCRT92's markers of missing values (999999 for the G of minerals
  and gases, 999 for a1–a4 of aqueous species, tested on a3); missing
  phase-transition values are 0, as in SUPCRT92 (`rep92d.f`). The first time
  a log K uses the entry, its elemental composition (SUPCRT92's formula) is
  compared with the PHREEQC species' or phase's: a difference is an error
  (`H4SiO4` against `SiO2,aq` would otherwise give a wrong log K silently),
  and for n H₂O the message suggests `-hydration`.
- `-hydration n` (aqueous species, before or after the data): the PHREEQC
  species is the data's plus n H₂O, waters of hydration being solvent: G =
  G(data) + n G(H₂O) and V = V(data) + n V(H₂O) at any T and P, G(H₂O) from
  the database's reference values. For example `H4SiO4` with `-supcrt
  SiO2,aq` and `-hydration 2`, `H3SiO4-` with `HSiO3-` and `-hydration 1`;
  n may be negative; the formula check includes the n H₂O. Refused for
  phases: gypsum is a different phase from anhydrite, not the same phase
  written differently.
- `-parameters` of a phase: a mineral without phase transition (those with
  transitions come from `-supcrt`). A gas: `-gas_parameters G H S a b c
  [Tmax]` (no volume; ideal gas at 1 bar converted to 1 atm, like SUPCRT92's
  gases; with `supcrt92` units, b × 10³ and c × 10⁻⁵). Tmax must be above
  298.15 K (an input error otherwise); without it, the heat capacity has no
  maximum temperature. An aqueous species given with `-parameters` takes
  its charge from the PHREEQC species.
- `-units` applies to the data lines that follow it in the block, and goes
  back to `si` at the start of each block:
  - `si` (the default, to encourage it over the legacy units): plain SI,
    without scale factors: G, H in J/mol; S in J/(mol·K); V in m³/mol; a1 in
    J/(mol·Pa), a2 in J/mol, a3 in J·K/(mol·Pa), a4 in J·K/mol, c1 in
    J/(mol·K), c2 in J·K/mol, ω in J/mol; Maier-Kelley Cp = a + b·T + c/T²
    with a in J/(mol·K), b in J/(mol·K²), c in J·K/mol; Tmax in K.
  - `supcrt92`: SUPCRT92's printed values (`sprons92.dat`, published
    tables): thermochemical calorie (4.184 J), bar, cm³, K, with its scale
    factors (a1 ×10, a2 ×10⁻², a4 ×10⁻⁴, c2 ×10⁻⁴, ω ×10⁻⁵, Maier-Kelley b
    ×10³ and c ×10⁻⁵; `sup92d.f`, `getaqs` and `getmin`). Not CGS (whose
    energy unit is the erg).
  `thermoddem.dat` writes SI; `hkf.dat` uses `-supcrt` only. The data are
  stored as `hkf` expects them (`hkf_data.{h,cpp}`): SUPCRT92's units
  without the scale factors.
- The entry `H2O` gives the reference values that anchor water's Gibbs
  energy (from IAPWS-95) to the convention of the species data (see
  "Computing log K with HKF"): `-supcrt H2O` (SUPCRT92's; `hkf.dat`), or
  `-parameters G H S` at 25 °C and 1 bar in the units of `-units` (G and S
  anchor IAPWS-95's enthalpy and entropy; H is read but not used). Default:
  CODATA's values (Cox et al., 1989).

HKF data require `-eos iapws95` and a density-based dielectric model, which
the HKF databases select. `CALCULISTO_WATER_MODEL` also works alone with
PHREEQC's databases (`phreeqc.dat`…): IAPWS water with their species models.

## Activity model

```
CALCULISTO_ACTIVITY_MODEL
    -model  helgeson_nacl           # or database (the default)
```

- `database`: the database's activity model, computed by PHREEQC (Davies,
  WATEQ, B-dot of `LLNL_AQUEOUS_MODEL_PARAMETERS`…).
- `helgeson_nacl`: Helgeson, Kirkham and Flowers (1981), revised with Tanger
  and Helgeson's (1988) equations by Oelkers and Helgeson (1990, appendix
  B), for NaCl-dominated solutions; chosen by the expert for the HKF
  databases ("Activity model of the HKF databases" in `TODO.md`):
  - charged species: log γⱼ = −A_γ zⱼ² √Ī / (1 + å B_γ √Ī) + Γ_γ + b_γ Ī;
  - neutral species: log γ = Γ_γ (γ = 1 on the mole fraction scale);
  - A_γ, B_γ: PHREEQC's Debye-Hückel parameters from the selected water
    model; Ī: PHREEQC's ionic strength; Γ_γ = −log(1 + 0.0180153 m*), m* the
    sum of the molalities of the solutes;
  - b_γ: the extended term parameter of NaCl at T and P, eq. B-12 of Oelkers
    and Helgeson with the Born functions of the selected water model,
    corrected as described in `TODO.md` (`hkf_logk.cpp`, `nacl_activity`);
  - å = rₑ(Na⁺) + rₑ(Cl⁻) at T and P (rₑ = rₑ,ref + |z| g; 3.72 Å at 25 °C).
- It requires `-eos iapws95` and a density-based dielectric model (an error
  when the activity coefficients are computed), and excludes the Pitzer and
  SIT models (an input error).
- A hook at the end of `Phreeqc::gammas` replaces the activity coefficients
  (`lg`) and their derivative with respect to the ionic strength (`dg`, for
  the Jacobian); the water activity stays PHREEQC's. Γ depends on the
  molalities of all solutes, neutral ones included, which the Jacobian
  ignores: with much neutral solute (CO₂ from a gas phase at high pressure,
  example 4) the iterations diverged. Γ is therefore relaxed (each iteration
  moves it halfway to its value for the current composition) and frozen
  while PHREEQC computes numerical derivatives (`calculating_deriv`);
  `model_converged` checks at convergence that it agrees with the
  composition (a warning otherwise). Each calculation starts the relaxation
  from Γ = 0, its value for the zero molalities `Phreeqc::set` gives the
  species (the hook `calculation_started`), not from the Γ of the
  calculation made before: otherwise the results depend, in their last
  digits, on the order of the calculations, and in PhreeqcRM on the number
  of threads. Γ can't start from the composition of the initial guesses:
  the first call of `gammas`, at the start of `revise_guesses`, comes before
  the moles are computed (they are still those of the calculation made
  before).
- Warnings: beyond 1000 °C or 5 kb (the range of b_γ); above an ionic
  strength of 6 mol/kgw (the range of the comparison with Pitzer et al.,
  1984); when Na⁺ and Cl⁻ make less than half of the ionic strength (above
  0.1 mol/kgw). The last two are checked on the converged solution
  (`model_converged`, at the end of `Phreeqc::model`): the iterations can be
  far from it (spurious warnings while heating a 1 mol/kgw NaCl brine with
  calcite and quartz to 400 °C).
- Starting point. Unless `INCREMENTAL_REACTIONS` is true, each reaction step
  starts from the initial state of its reactants, the pH and pe of the
  solution at its own temperature (`copy_use` in `run_simulations`, then
  `set` takes its guesses from the solution). Far from it, the first
  iterations can reach absurd molalities: pure water at pH 7 and pe 4 heated
  to 740 °C at 5 kb gives HO₂⁻ (`2 H2O = HO2- + 3 H+ + 2 e-`, `hkf.dat`) an
  activity of about 10⁵ and an ionic strength of about 500 mol/kgw.
  PHREEQC's models recover through huge activity coefficients (Davies' −0.3 I
  term: log γ ≈ +198), which make the molalities tiny; `helgeson_nacl` stays
  physical (log γ ≈ −2.5) and recovers only while b_γ of NaCl is positive,
  its b_γ I term playing the part of Davies'. With `hkf.dat`, pure water
  heated by `REACTION_TEMPERATURE` steps fails from 740 °C at 5 kb, where
  b_γ changes sign. Capping the ionic strength, a restoring term above
  50 mol/kgw, or capping the molality in Γ did not help: the cause is the
  starting point. The remedy is steps that each start from the previous
  one: `INCREMENTAL_REACTIONS true` (temperatures and pressures stay
  absolute; for a closed system, the results are those of SAVE and USE,
  identical at every step in example 5), or SAVE and USE. It is not made
  the default with `helgeson_nacl`: it changes the meaning of reaction
  amounts and kinetic time steps, so the same input would describe
  different systems with different activity models. On a failure with
  `helgeson_nacl`, the hook `convergence_failed` (`set_and_run_wrapper`)
  warns, before PHREEQC's error, with the cause, the remedy and b_γ of NaCl
  at T and P.
- Tests (`tests/activity.cpp`): b_γ against Oelkers and Helgeson's Table A-2
  with Johnson and Norton's dielectric constant (tolerance 0.005 up to
  300 °C and 5 kb, 0.01 below 1000 °C, 0.03 at 1000 °C); γ± of NaCl at 25 °C
  against Pitzer et al. (1984) (within 2.5 % from 0.1 to 6 mol/kg; tolerance
  3 %); the activity coefficients PHREEQC uses against the formula;
  `-model database` restoring PHREEQC's; the warnings, including the one on
  the starting point (pure water heated to 800 °C at 5 kb with `hkf.dat`
  fails with it, and converges with `INCREMENTAL_REACTIONS true`).

## IAPWS water

The hooks replace `calc_rho_0` and `calc_dielectrics` and write everything
they write, in the same units ("Side effects of the hooked functions"):
density, compressibility, saturation pressure and pressure, dielectric
constant, Debye-Hückel parameters, Born functions, Pitzer's A0, the LLNL A
and B.

- `p_sat` is the liquid-vapor limit of the solution: μ_l(T, P) + RT·ln a_w =
  μ_v(T, P), both from IAPWS-95 (expert opinion; question 1 of `TODO.md`).
  PHREEQC's Raoult law (pure water's saturation pressure × `ah2o_x`) is its
  limit for an ideal vapor and an incompressible liquid. Below pure water's
  saturation pressure, the water properties are those of metastable liquid
  water; beyond IAPWS-95's liquid branch (the liquid spinodal, near the
  critical point), the calculation stops with an error.
- The log K of `H2O(g)` comes from IAPWS (log K hook), whatever the
  database gives: PHREEQC's vapor pressure and IAPWS's would disagree.
- Pitzer's A0: the database's `APHI` fit if any (its interaction parameters
  were fitted with it), else from the selected water model, as PHREEQC does.
- The viscosity needs no hook (see above).
- PHREEQC's 350 °C limit in these functions no longer applies; the IAPWS
  validity ranges are checked instead ("Validity ranges"). PHREEQC's
  dielectric constant (`-eos iapws95 -dielectric phreeqc`) is still
  evaluated at 350 °C at most, with a warning above.

Implementation notes (checked with the libraries before Phase 2):

- `iapws::r6_inverse::density_pt (P, T)` starts from IF-97, whose region
  selection gives vapor below the saturation pressure: the liquid there
  (metastable) needs an explicit liquid starting point, the density of the
  saturated liquid (`water::saturation`). `hkf::iapws_eos_t::compute_properties_tp
  (T, P)` calls `density_pt` without one; `compute_properties_dt (D, T)`
  (added before Phase 3) takes the density, and the extension gives it the
  one it computes for the solution.
- The libraries' iteration failures are turned into PHREEQC error messages.
- The extension links hkf and iapws (`calculisto::hkf`,
  `calculisto::iapws`, which bring their dependencies).
- The last results are cached (`extension.h`), the calculations being
  iterative: pure water's saturation per T, the solution's per (T, a_w),
  the density per (T, P).

## Computing log K with HKF

log K = −ΔrG°/(RT·ln 10), with ΔrG° = Σ G(products) − Σ G(reactants) at T
and P, and SUPCRT92's gas constant (1.9872 cal/mol/K). PHREEQC stores a
reaction with the defined species or phase first (token 0) and coefficients
cᵢ for the others, such that log a₀ = log K + Σ cᵢ·log aᵢ for a species
(association) and log K = Σ cᵢ·log aᵢ for a phase (dissociation): log K =
(Σ cᵢ·Gᵢ − G₀)/(RT·ln 10) for a species, (G₀ − Σ cᵢ·Gᵢ)/(RT·ln 10) for a
phase (`extension.cpp`, `hkf_log_k`), over the reaction as rewritten by
PHREEQC in terms of the master species of the current model.

- HKF's log K is used when every species and phase of the reaction has HKF
  data (H₂O, H⁺ and e⁻ implicitly) and at least one has explicit data;
  otherwise PHREEQC's. Exchange and surface species never have HKF data.
- The Gibbs energies are computed in `hkf_logk.{h,cpp}` (which does not
  include `Phreeqc.h`), cached per state of water (T, P, density) and
  dielectric model in each instance: `k_temp` runs inside iteration loops
  and for every transport cell, and IAPWS needs an iterative density
  inversion.
- Water: G = M·(h − T·(s + s₀)) + c, with h and s from IAPWS-95 (zero for
  the liquid at the triple point) and s₀, c from the reference values
  (entry `H2O`). SUPCRT92's convention applies its triple-point values
  (Helgeson and Kirkham, 1974; `h2o92d.f`, `tpset` and `triple`) and molar
  mass to IAPWS-95's h and s, which have the same zero; given values
  (CODATA by default) set G and S at 25 °C, 1 bar. CODATA's G is 9.2 cal/mol
  above SUPCRT92's at 25 °C: 0.0067 in log K per H₂O in the reaction (Kw:
  −13.988 instead of −13.995). SUPCRT92's species data were fitted with its
  own values, Thermoddem's with CODATA's. `hkf`'s own G of water
  (`iapws_eos_t`, CODATA's) is not used.
- H₂O's properties come from `hkf`'s `iapws_eos_t::compute_properties_dt`,
  with the solution's water density computed by the extension (possibly
  metastable liquid) and the dielectric model of `-dielectric`, passed to
  its constructor (`hkf::dielectric_model_t`: `iapws_r8_97`,
  `sverjensky_2014`, `johnson_norton_1991`, `uematsu_franck_1980`; added in
  `hkf` before Phase 3).
- With `-eos phreeqc` or `-dielectric phreeqc`, a log K from HKF data is an
  error, raised then rather than when the data are read, since the
  settings may change between simulations.
- The charge in the Born coefficient ω is SUPCRT92's with `-supcrt` (an
  error if it differs from the PHREEQC species'), the PHREEQC species' with
  `-parameters`.
- e⁻: standard hydrogen electrode (see Decisions), G(e⁻) = ½·G(H₂,g) at T
  and P, with SUPCRT92's `HYDROGEN` gas (standard state 1 bar).
- Gases: SUPCRT92's standard state, the ideal gas at 1 bar, is converted
  to PHREEQC's atm by adding RT·ln(1.01325) to G (0.0057 in log K, as for
  `H2O(g)` in Phase 2). Phases given with `-parameters` are minerals, not
  converted.
- HKF's G includes pressure, so `k_calc`'s ΔV·ΔP correction, ionic-strength
  terms included, is not applied: the activity model accounts for the
  pressure dependence of the activity coefficients through the mass action
  law (confirmed by an expert; question 7 of `TODO.md`).
- Pressure: PHREEQC's atm, HKF's Pa with a reference of 1 bar. HKF gets the
  solution pressure (at least `p_sat`), converted exactly; PHREEQC's rule of
  pressure corrections only above 1 atm does not apply. The default stays
  PHREEQC's 1 atm below 100 °C (SUPCRT92 uses 1 bar; below 10⁻³ in log K).
- An entry without HKF (or Maier-Kelley) data, as some of Thermoddem's,
  uses a log K polynomial, with a warning, and another outside 0–300 °C or
  above the saturation pressure. An entry with neither keeps the database's
  `log_k` and `delta_h` (van 't Hoff); none of our databases has one.

## Validity ranges

Calculations may leave the validity range of any model: a warning says so,
and nothing is refused; the only errors are calculations that cannot be done
(no liquid water beyond IAPWS-95's liquid spinodal, see "IAPWS water").
Limits are compared with a relative tolerance of 10⁻⁹ (`above` and `below`
in `extension.cpp`), since a limit in bar or °C is reached from atm or K only
within rounding (5000 bar is 4934.62 atm).

Warnings are issued for:

- IAPWS R6-95 (equation of state) and R8-97 (dielectric constant);
- the other dielectric models (Sverjensky et al. 2014, Johnson and Norton
  1991, Uematsu and Franck 1980), and PHREEQC's dielectric fit above 350 °C
  with `-eos iapws95` (see "Keywords");
- HKF ("Validity warnings of HKF" in `TODO.md`): charged species below a
  water density of 0.35 g/cm³ (the range of the g function) and between 350
  and 400 °C below 500 bar (near the critical point); neutral species below
  0.05 g/cm³; aqueous species beyond 1000 °C or 5 kbar; minerals and gases
  above 10 kbar, and each phase above the maximum temperature of its heat
  capacity coefficients (Thermoddem's per-mineral `Tmax` included); with
  Sverjensky et al. (2014), the reference state of aqueous species (25 °C,
  1 bar), always outside that model's range;
- volumes of charged species with HKF above 350 °C below 1000 bar
  (`hkf_volume`: the derivatives of g are too uncertain, and SUPCRT92
  computes only their Gibbs energy);
- the fallback log K polynomials (0–300 °C, saturation pressure): with HKF
  data, a reaction that keeps the database's log K expression gets a
  warning, and another outside 0–300 °C or above the saturation pressure
  (`warn_fallback` in `extension.cpp`);
- the B-dot tables beyond their temperatures (0–300 °C for Thermoddem and
  `llnl.dat`): PHREEQC's error ("Temperature out of range of
  LLNL_AQUEOUS_MODEL parameters", `gammas` in `model.cpp`) becomes a
  warning with the extension, and the parameters taken from the tables (Ḃ,
  and A and B unless `-use_phreeqc_dha_dhb true`) keep their value at the
  nearest end; without `CALCULISTO_` keywords, the error is unchanged;
- temperatures above the critical temperature of water, where the pressure
  is not raised to a saturation pressure;
- metastable water. Below the saturation pressure of pure water (the water
  activity lowers the solution's), the water properties are those of
  metastable liquid, which IAPWS-95 describes, as requested ("IAPWS
  water"), but the result relies on it. The solution itself is not
  metastable (it is above its own saturation pressure), so the warning
  says only that:

  ```
  WARNING: Water properties are those of metastable liquid water
  (P = 3.2 atm, below the saturation pressure of pure water, 4.7 atm, at 150 °C).
  ```

  Supercooled water (below the melting temperature), metastable and outside
  R6-95's range, gets a warning too.

The exact limits of each formulation come from its release or publication,
and the user guide ([user_guide.md](user_guide.md)) lists them with the text
of their warnings.

Each warning is issued for each model and limit the first time it is
exceeded in a simulation, with the conditions at that point (T and P, and
the density of water for HKF and the density-based dielectric models), and
again in the next simulation if still exceeded: `k_temp` and the hooks run at
every iteration, and one warning per evaluation would flood the output.
Without `CALCULISTO_` keywords, no new warning is issued (the outputs stay
those of the original PHREEQC).

## The HKF database

`database/hkf.dat` is generated from SUPCRT92's `sprons92.dat` (the data
built into `hkf`) and, for its conventions, Thermoddem's XML file
("Conventions of `hkf.dat`" in `TODO.md`), by a private generator, as the
source databases are. It is not edited by hand.

- Entries: SUPCRT92's 293 aqueous species with data less its organic
  species (Shock and Helgeson, 1990, and the acetate complexes; methane is
  kept, as carbon(−4)): 201 aqueous species; 131 minerals (with a Gibbs
  energy, and elements that have aqueous species: not rutile and
  titanite); 16 gases.
- Names: Thermoddem's for the same species (same composition and charge),
  or for the same species with other waters of hydration, through
  `-hydration` (`B(OH)4-` from `BO2-`, `H3SiO4-` from `HSiO3-`, `H2SO3` from
  `SO2,aq`, `H4SiO4` from `SiO2,aq`); else SUPCRT92's without `,aq`
  (`Ca(HCO3)+`). Minerals: Thermoddem's name when it is SUPCRT92's with the
  variant in parentheses (`ALBITE,LOW` is `Albite(low)`), else that form of
  SUPCRT92's (`Quartz`); gases: Thermoddem's (`CO2(g)`).
- Master species: Thermoddem's for every element (all in SUPCRT92, up to
  hydration), with its alkalinities and gram formula weights, and its
  valence states where SUPCRT92 has the species (`Fe(3)`, `S(-2)`, ...).
- Reactions: from the master species, H⁺, H₂O and e⁻, by elemental formula
  (`log_k` at 25 °C, 1 bar from SUPCRT92's Gibbs energies, for information
  only). Mineral formulas are SUPCRT92's with PHREEQC's notation of waters
  of hydration (`:` for `*`) and its typos fixed (`H20`), or written from
  the data's composition when they differ (amorphous silica, `SiO2*NH2O`,
  whose data exclude the waters, is `SiO2`).
- The extension's blocks: IAPWS-95 water (default dielectric model R8-97;
  the header says that `-dielectric johnson_norton_1991` reproduces
  SUPCRT92), `helgeson_nacl`, SUPCRT92's reference values of water
  (`-supcrt H2O`), and `-supcrt` (and `-hydration`) for every entry but
  `H2O(g)`, whose log K comes from IAPWS-95. No ion sizes: `-model database`
  gives PHREEQC's Davies equation. The 8 gases Thermoddem also has get its
  critical constants (Peng-Robinson), and the pairs of gases `phreeqc.dat`'s
  binary interaction parameters (`GAS_BINARY_PARAMETERS`, "Gas binary
  parameters" in `TODO.md`).
- Validation: the log K of all 280 reactions at 25 °C, 1 bar against
  SUPCRT92's Gibbs energies (within 4·10⁻¹⁰, a private test with the source
  databases); 22 reactions against SUPCRT92 itself with `-dielectric
  johnson_norton_1991`, 25 to 600 °C, up to 5 kb (`tests/hkf_dat.py`:
  within 0.018 up to 2 kb, 0.096 at 5 kb, where the water models differ
  most).

## The Thermoddem database

`database/thermoddem.dat` is converted from Thermoddem V1.10 (BRGM),
`xml_thermoddem_lvl2_no-org_10jul26.xml`, in the syntax of `hkf.dat`
(PHREEQC never parses XML), and published with the BRGM's authorization;
the XML file is private. We update the database when Thermoddem changes.

- The database selects `-eos iapws95` (hence R8-97, see "Dielectric model
  of the HKF databases" in `TODO.md`), with which Thermoddem's published
  log K were computed, and `helgeson_nacl`. It keeps Thermoddem's B-dot
  setup (A, B and Ḃ tables from 0 to 300 °C, ion sizes:
  `LLNL_AQUEOUS_MODEL_PARAMETERS`, `-llnl_gamma`), which `-model database`
  restores.
- Names already follow PHREEQC's conventions (`Ca+2`, `CO2(g)`, `Calcite`);
  the file gives the elements and gram formula weights.
- Units: plain SI (`-units si`): J/mol, J/mol/K, and the HKF parameters
  without SUPCRT's scale factors. Maier-Kelley Cp = A + B·10⁻³·T +
  C·10⁵/T², one temperature segment (polymorphs are separate minerals).
- Reactions: formation for aqueous species, dissolution for minerals and
  gases; redox written with O₂(aq), and O₂ with e⁻ (`2 H2O = O2 + 4 H+ + 4
  e-`), kept as they are (as in the conversion shipped with PHREEQC).
  PHREEQC rewrites them in terms of the master species (O₂ replaced by H₂O,
  H⁺ and e⁻, `-analytic` coefficients summed), and HKF's Gibbs energies add
  up the same way in the rewritten reaction.
- Thermoddem's polynomial A + B·T + C/T + D·log₁₀T + E/T² is PHREEQC's
  `-analytic`: written for every entry that has one, those with HKF or
  Maier-Kelley data included, since a reaction falls back to it when any of
  its species lacks HKF data. Entries without HKF or Maier-Kelley data are
  plain `-analytic` entries (with the extension's warnings), without molar
  volume, hence without pressure correction.
- Contents: ΔfG, ΔfH, S° and HKF parameters of the aqueous species, ΔfG,
  ΔfH, S° and Maier-Kelley coefficients of the minerals and gases
  (`-parameters`, `-gas_parameters`), with water's reference values
  (CODATA's); a mineral without molar volume has V = 0 (G independent of
  pressure); `H2O(g)` has no data (log K from IAPWS-95). `-Vm` (minerals),
  `-T_c`, `-P_c` and `-Omega` (gases) for PHREEQC's own uses (pressure
  correction of the polynomials, Peng-Robinson), and `phreeqc.dat`'s
  binary interaction parameters for the pairs of gases
  (`GAS_BINARY_PARAMETERS`, "Gas binary parameters" in `TODO.md`); 15
  significant digits, so that reactions with coefficients such as 4/3
  balance. Not included: diffusion coefficients and viscosity parameters,
  whose conventions differ from those of PHREEQC's `-dw` and `-viscosity`.
- Validation, by a private test with the XML file: the log K at
  Thermoddem's points (0 to 300 °C, 1 bar or the saturation pressure)
  against the points when it comes from HKF data (10776 values: 99 % within
  0.015 up to 250 °C, 0.03 at 300 °C; tolerances 0.025 up to 200 °C and
  0.035 above, with a few exceptions, up to 0.13 for connellite), and
  against Thermoddem's polynomial otherwise (within 0.001, 0 to 100 °C).

## Phases

Each phase ends with tests and the regression check of the original models.
Each phase that changes the models regenerates the results of the tutorials
and examples (`cmake --build ... --target tutorials` and `--target
examples`; [tutorials/README.md](../tutorials/README.md),
[examples/README.md](../examples/README.md)), with the new models as
variants of the examples when relevant, and commits them with the code, so
that the figures match the code.

0. **Build and baseline**, done: the top-level `CMakeLists.txt` builds
   PHREEQC from the subtree (`add_subdirectory(phreeqc3)`);
   `tools/regression/regression.sh` builds the reference from the tree of
   the latest subtree squash commit (outputs not committed, about 150 MB)
   and compares the outputs of `phreeqc3/examples` and `phreeqc3/mytest`
   for both builds, without the run-time lines and the `.log` screen
   outputs; three reference runs are identical (`documentation.md`).
1. **Scaffolding and hooks, no behavior change** (outputs byte-identical),
   done: `hooks.h`, `access.h`, `extension.{h,cpp}`, `read_keywords.cpp` and
   the patches of `PATCHES.md`. The keywords accepted only PHREEQC's own
   models (`-eos phreeqc`, `-dielectric phreeqc`, empty HKF blocks), anything
   else being an input error. Tests: the regression check (508 cases
   identical) and `ctest -L calculisto`.
2. **IAPWS water (`CALCULISTO_WATER_MODEL`)**: compare with PHREEQC's fit
   within its range (0–350 °C at saturation, 0–300 °C up to 1000 atm), then
   extend beyond; quantify the effect of PHREEQC's density on the
   density-based dielectric models; below the saturation pressure, clamp
   to it as PHREEQC does, with the solution's saturation pressure from the
   chemical potentials ("IAPWS water"); check `p_sat` and the `H2O(g)`
   log K. Done: `water.{h,cpp}` (IAPWS-95, R8-97, Sverjensky 2014, Johnson
   and Norton 1991, first named after Uematsu and Franck 1980, whose own
   model was then added as `uematsu_franck_1980`; saturation pressure of
   solutions; log K of `H2O(g)`), the hooks in `extension.cpp`, and two
   patches: no LLNL early return in `calc_rho_0` and `calc_dielectrics`
   with a water model, and the B-dot tables read at their nearest end. The
   metastable warning starts 0.1 % below pure water's saturation pressure
   (every solution is slightly below it). Tests: `tests/water.cpp`, the
   regression check. Against PHREEQC's fits within their range: density
   within 0.1 % (6·10⁻⁴ at 300 °C, 500 atm), dielectric constant and
   Debye-Hückel A within 1 % along the saturation curve, up to 1.2 % and
   1.8 % at 100 to 1000 atm (`water_comparison.md`), log K of `H2O(g)`
   within 0.02.
3. **HKF log K**: aqueous species, then minerals and gases, against SUPCRT92
   (planned with hkf's `tests/supcrt_results.hpp`), with
   tolerances for the water models (Haar-Gallagher-Kell in SUPCRT92,
   IAPWS-95 in `hkf`); the equilibrium, printed saturation indices, Basic
   `SI()` and `LK_PHASE()` and solid solutions use the same log K.
   Prerequisites in `hkf`, done: `iapws_eos_t::compute_properties_dt`
   (metastable liquid) and the choice of dielectric model. `hkf.dat` came
   only in Phase 5: the tests use `phreeqc.dat`'s reactions with
   `-supcrt` data, reactions with a species without data keeping
   PHREEQC's log K.
   - Step 1, done: reading the HKF data (`hkf_data.{h,cpp}`,
     `tests/hkf_input.cpp`).
   - Step 2, done: the log K hook (`hkf_logk.{h,cpp}`, `extension.cpp`),
     with the reference values of water, the electron and the standard
     state of gases; no skipping in `k_temp` on pressure-only changes with
     HKF data. Tests (`tests/hkf_logk.cpp`): seven reactions against
     SUPCRT92 from 25 to 500 °C up to 2000 bar, with R8-97 (observed: 0.005
     at 25–100 °C and low pressure, 0.11 up to 300 °C, 0.28 at 400–500 °C;
     tolerances 0.005 (0.03 at 500 and 2000 bar), 0.15 and 0.35: the water
     models), the reference values of water, the fallback to PHREEQC's
     log K, log K after a pressure change, the equilibrium with a mineral.
   - Step 3, done, without code change: every use of log K agrees
     (`tests/hkf_logk.cpp`), where HKF's log K differ clearly from
     `phreeqc.dat`'s: Basic `SI`, `LK_PHASE`, `LK_SPECIES` and
     `DELTA_H_PHASE` (against ΔG + T·ΔS from SUPCRT92's data), printed
     saturation indices, the pe of a redox couple (PHREEQC's working
     reaction, `print_eh`), the Guggenheim parameters of a solid solution
     from a distribution coefficient (the components' K at 1 atm,
     `ss_calc_a0_a1`), and the saturation indices of inverse modeling.
   - Step 4, done: HKF's validity warnings (`check_hkf`; question 12 of
     `TODO.md`), tested in `tests/hkf_logk.cpp`.
4. **HKF volumes in `calc_vm` and `calc_vm0`** (density, pressure effect,
   Basic `VM()`), done: the hooks (see "`calc_vm`") and a patch to
   `calc_delta_v`. Tests (`tests/hkf_volumes.cpp`): V° of four species
   against SUPCRT92 from 25 to 500 °C up to 2000 bar (within 1 cm³/mol +
   6 %, the water models, mostly through the Born function Q; 0.1 cm³/mol
   for CO₂), the ionic-strength terms, the model's volumes (density) against
   Basic `VM()`, LLNL-type databases (V = V°), species without HKF data, the
   warning.
5. **Standalone databases.** Prerequisites, done: the activity model
   ("Activity model"), `-gas_parameters`, `-hydration`, the formula check of
   `-supcrt`, the warnings for entries without HKF data.
   - Step 1, done: `database/thermoddem.dat` ("The Thermoddem database").
   - Step 2, done: `database/hkf.dat` ("The HKF database"), with two fixes
     to the extension: the formula check reads `sprons92.dat`'s quirks (a
     stray parenthesis, an unspecified number of waters), and the limits
     are compared with a relative tolerance of 10⁻⁹ (5000 bar given as
     4934.62 atm is not beyond 5000 bar).
   - Step 3, done: the report of the data missing from both databases
     against `phreeqc.dat`, `doc/missing_data.md`; findings in `TODO.md`.
6. **Optional:** H, S, Cp and V of species and reactions through new Basic
   functions, which needs a patch to `PBasic`, the only larger change.
   Skipped for now (November 2026); see "Out of scope for now".
7. **Documentation and examples.**
   - Step 1, done: the tutorials (`tutorials/`): a 1 mol/kgw NaCl brine with
     calcite and quartz heated from 25 to 400 °C at 500 atm, with PHREEQC
     alone, then IAPWS water, HKF data inline, SUPCRT92's dielectric model
     (a side step), the activity model, and the two databases. Each step's
     `results.md` (`tutorials/tables.py`) compares it with the previous
     one; `tutorials/results.md` gathers them, with figures of what each
     step changes (`tutorials/plot.py`). Found: the activity model's
     composition warnings were issued during the iterations (fixed by
     `model_converged`).
   - Step 2, done: the examples with the HKF variants, and example 5
     (quartz solubility to 20 kbar against Manning, 1994); each `results.md`
     gathers the example's figures and tables. Found: PHREEQC's 1500 atm
     limit for gas phases ("Pressure limit"), `phreeqc.dat`'s CO₂ dimer with
     HKF data (`TODO.md`), and the starting point of reaction steps with
     `helgeson_nacl` ("Activity model").
   - Step 3, done: the root `README.md` and the user guide
     (`doc/user_guide.md`): keywords, databases, advice for high
     temperature and pressure, validity ranges with their warnings.

## Pressure limit

PHREEQC limits the pressure of a fixed-volume gas phase to 1500 atm
(`MAX_P_NONLLNL`, `global_structures.h`) for databases that are not
LLNL-type: beyond it, the pressure used for log K and volumes stays at
1500 atm while the gas pressure rises, and the calculation fails ("Program
limit"). The limit protects PHREEQC's water model, whose fits go no further.
Pressures given directly (`SOLUTION -pressure`, `REACTION_PRESSURE`) are
not limited.

The project targets deep crustal fluids, and will include the Deep Earth
Water model (Sverjensky et al., 2014, to 6 GPa). With another equation of
state than PHREEQC's (`-eos iapws95`), the limit is 6 GPa (59215 atm), the
upper limit of the widest-ranging model (Sverjensky et al.'s dielectric
constant). It is not a validity limit (the models' warnings report those)
but a guard against the transient pressures of the iterations, which
Peng-Robinson can send far beyond any meaning (3.8·10⁷ atm with 38 mol of
CO₂ in a 1 L gas phase, near its covolume), where the IAPWS dielectric
constant is meaningless (at 25 °C, 164 at 6 GPa, 0.006 at 20 GPa). With
PHREEQC's water model, even selected with `-eos phreeqc`, the limit stays
1500 atm (`max_pressure` in `extension.cpp`; tested in `tests/water.cpp`).

Found with the CO₂-water example (PHREEQC's example 22): with `hkf.dat`,
which dissolves less CO₂ at 100 °C than `phreeqc.dat`, the last point went
just beyond 1500 atm and failed; `phreeqc.dat` fails one step further.

## Out of scope for now

- IPhreeqc on its own, and PhreeqcRM's Fortran, Python, YAML and MPI
  interfaces: only PhreeqcRM's C++ interface is tested ("PhreeqcRM" above).
- Saving the extension's settings with `DUMP` / `_RAW` blocks.
- New Basic functions for H, S, Cp and V of species and reactions (Phase 6).
  See `TODO.md`.

## Open questions

See [TODO.md](TODO.md).
