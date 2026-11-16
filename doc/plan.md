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

Exchange and surface species are not covered by HKF and keep PHREEQC's log K.

## Relevant PHREEQC code (v3.9.0)

- `phreeqc3/src/utilities.cpp:161`, `calc_rho_0`: density of pure water (fit valid
  from 0 to 350 °C), compressibility `kappa_0`, saturation pressure `p_sat`. It also
  sets `patm_x`.
- `phreeqc3/src/utilities.cpp:81`, `calc_dielectrics`: relative dielectric constant
  `eps_r` and the quantities derived from it (`DH_A`, `DH_B`, `DH_Av`, `ZBrn`, `QBrn`,
  Pitzer's `A0`).
- All aqueous models call these two functions: ion association (`prep.cpp:5484`),
  Pitzer (`pitzer.cpp:747`) and SIT (`sit.cpp:1621`).
- `phreeqc3/src/prep.cpp:5461`, `k_temp`: log K of all species and phases at T and P,
  through `k_calc` (temperature fit + ΔV·ΔP pressure correction).
- `phreeqc3/src/prep.cpp:5224`, `calc_lk_phase`: log K of one phase on demand (`SI()`
  Basic function, gas phases).
- `phreeqc3/src/prep.cpp:5303`, `calc_vm`: molar volumes of aqueous species (solution
  density, pressure effect).
- `phreeqc3/src/PhreeqcKeywords/Keywords.{h,cpp}` and `phreeqc3/src/read.cpp`:
  keyword registration and dispatch.
- The PHREEQC state is `protected`; `PBasic` reaches it through a `friend`
  declaration (`Phreeqc.h:1842`).

## Relevant calculisto code

- `hkf::compute_properties(data, T, P[, h2o])`: standard molal properties of a
  mineral, gas or aqueous species, in SI units (K, Pa, J/mol, m³/mol).
- `hkf::iapws_eos_t`: water properties from IAPWS R6-95 (thermodynamics) and R8-97
  (dielectric constant), with Born functions and the HKF g-function.
- `hkf::database_t`: abstract database interface; `hkf::supcrt92_prons` is the
  built-in SUPCRT92 data.

## Architecture

```
phreeqc3/src/              ← subtree: small hook patches only (~40 lines in total)
src/calculisto/            ← all new code (C++26)
   extension.{h,cpp}       ← one object per Phreeqc instance, holds the selected models
   water_iapws.cpp         ← fills rho_0, kappa_0, p_sat, eps_r, DH_A/B/Av, QBrn, ZBrn, A0 …
   hkf_logk.cpp            ← log K from HKF Gibbs energies
   hkf_volumes.cpp         ← HKF molar volumes for calc_vm
   read_keywords.cpp       ← parsers for the CALCULISTO_ keyword blocks
   hkf_database.cpp        ← database_t backed by the data read from input/database files
database/hkf.dat           ← standalone HKF database (generated, editable)
tools/make_hkf_dat.cpp     ← generator from hkf's built-in SUPCRT92 data
CMakeLists.txt             ← our own build: PHREEQC sources + extension
PATCHES.md                 ← list of every change made inside phreeqc3/
```

### Patches to PHREEQC

| File | Change |
|---|---|
| `Phreeqc.h` | forward declaration, `friend class calculisto::extension;`, one `std::unique_ptr` member (one extension per instance, as IPhreeqc needs) |
| `Phreeqc.cpp` | copy or reset the member in the constructor and `InternalCopy` |
| `Keywords.h/.cpp` | new enum values and map entries for the `CALCULISTO_` keywords |
| `read.cpp` | one `case` per new keyword, forwarding to `calculisto::read_…(this)` |
| `utilities.cpp` | at the top of `calc_rho_0` and `calc_dielectrics`: `if (ext && ext->water(...)) return …;` |
| `prep.cpp` | after the loops in `k_temp`, and in `calc_lk_phase` and `calc_vm`: `if (ext) ext->override_…(…);` |

When no `CALCULISTO_` keyword is used, the extension pointer is null and PHREEQC
behaves exactly as before. Every patched line carries a `// calculisto` marker and
is listed in `PATCHES.md`, to keep `git subtree pull` merges manageable. PHREEQC's
own `CMakeLists.txt` is not modified.

## Keywords

```
DATABASE hkf.dat                    # standalone HKF database

CALCULISTO_WATER_MODEL
    -eos         iapws95            # default: phreeqc
    -dielectric  r8_97              # or sverjensky_2014, uematsu_1980 (provided by hkf)
```

The database file contains the usual `SOLUTION_MASTER_SPECIES`, `SOLUTION_SPECIES`
and `PHASES` blocks (reactions only; their log K are not used), plus the HKF data:

```
CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt      Ca+2                               # take data from SUPCRT92
CaHCO3+
    -parameters  G H S a1 a2 a3 a4 c1 c2 omega      # or give it inline

CALCULISTO_HKF_PHASES
Calcite
    -supcrt      CALCITE
CO2(g)
    -supcrt      CARBON-DIOXIDE
```

`CALCULISTO_WATER_MODEL` can also be used on its own with PHREEQC's original
databases (for example `phreeqc.dat`), to get IAPWS water with the original species
models.

## Computing log K with HKF

For a reaction, log K = −Σνᵢ·Gᵢ(T,P) / (RT·ln 10), summed over the species of the
reaction as rewritten by PHREEQC in terms of the master species of the current
model. This applies to aqueous species and phases alike.

- H₂O comes from IAPWS through `hkf`.
- e⁻ uses the standard hydrogen electrode convention (see Decisions).
- HKF's G already includes pressure, so the ΔV·ΔP correction of `k_calc` is skipped.
- A species or phase without HKF (or Maier-Kelley) data must have a log K
  polynomial instead; this is the case for some Thermoddem entries. Using one
  triggers a warning, and another one outside 0–300 °C or away from the saturation
  pressure. A species or phase with neither is an error, reported when the
  database is read.

## The HKF database

`database/hkf.dat` is generated once by `tools/make_hkf_dat.cpp` from the SUPCRT92
data built into `hkf`, then maintained by hand. The generator must:

- choose the master species of each element,
- write the association reaction of each aqueous species and the dissolution
  reaction of each phase from their elemental formulas,
- translate SUPCRT92 names to PHREEQC names (for example `…,AQ` for neutral
  complexes) and write the corresponding `-supcrt` lines.

## The Thermoddem database

A second standalone database is built from Thermoddem V1.10 (BRGM), kept in
`assets/xml_thermoddem_lvl2_no-org_10jul26.xml`. The original SUPCRT92 database is
kept next to it, in `assets/sprons92.dat`.

- `tools/thermoddem_to_dat.py` converts the XML into `database/thermoddem.dat`, in
  the same `CALCULISTO_` syntax as `database/hkf.dat`. PHREEQC never parses XML.
- Names already follow PHREEQC conventions (`Ca+2`, `CO2(g)`, `Calcite`), and the
  file provides the elements and gram formula weights needed for
  `SOLUTION_MASTER_SPECIES`.
- Units: energies are in J (ΔfG and ΔfH in J/mol, S in J/mol/K). The HKF
  parameters are SUPCRT's calorie-based values multiplied by 4.184 (`Cal_Joules`).
  The Maier-Kelley Cp is A + B·10⁻³·T + C·10⁵/T², in J, with a single temperature
  segment (polymorphs are separate minerals; 242 minerals have a `Tmax`).
- Reaction conventions: formation reactions for aqueous species, dissolution
  reactions for minerals and gases; redox reactions are written with O₂(aq).
- Entries without HKF or Maier-Kelley data use Thermoddem's log K polynomial
  (valid along the saturation curve, 0–300 °C), with warnings (see `TODO.md`).
- Thermoddem specifies the B-dot activity model (A, B and Ḃ tables from 0 to
  300 °C, ion size per species). The choice of activity model is still open
  (see `TODO.md`).

## Phases

Each phase ends with tests, and the outputs of the original models are checked
against a reference after every phase.

0. **Build and baseline:** our CMake builds PHREEQC from the subtree. Record the
   outputs of `phreeqc3/examples` and `phreeqc3/mytest` as the reference.
1. **Scaffolding and hooks, no behavior change:** the reference outputs must stay
   byte-identical.
2. **IAPWS water (`CALCULISTO_WATER_MODEL`):** compare with PHREEQC's fit within
   0–350 °C, then extend beyond it. Below the saturation pressure, clamp to
   saturation as PHREEQC does now.
3. **HKF log K:** aqueous species, then minerals and gases. Check against the
   SUPCRT92 reference values in `external/calculisto/hkf/tests/supcrt_results.hpp`.
4. **HKF volumes in `calc_vm`** (solution density, pressure effect).
5. **Standalone databases:** generator for `database/hkf.dat` (validated against
   SUPCRT92 for a set of reactions) and converter for `database/thermoddem.dat`
   (validated against Thermoddem's log K points from 0 to 300 °C).
6. **Optional:** expose H, S, Cp and V of species and reactions through new Basic
   functions. This requires a patch to `PBasic`, the only larger change.
7. **Documentation and examples.**

## Open questions

See [TODO.md](TODO.md).
