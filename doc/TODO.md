# TODO

See [plan.md](plan.md) for the overall plan.

## Open questions

### 1. Which activity model do we use?

This question applies to both HKF databases (SUPCRT92 and Thermoddem). The
alternatives available in PHREEQC are:

| Model | How it is selected in PHREEQC | Notes |
|---|---|---|
| Davies | default for species without ion size parameters | simplest; limited to low ionic strength |
| Extended Debye-Hückel / WATEQ | `-gamma a b` in `SOLUTION_SPECIES` | needs an ion size (and b) per species |
| B-dot (Helgeson 1969) | `LLNL_AQUEOUS_MODEL_PARAMETERS` + `-llnl_gamma` | used with HKF; Thermoddem provides A, B and Ḃ tables (0–300 °C) and an ion size per species (`RayonIonique`). With `-use_phreeqc_dha_dhb true`, A and B are computed from the water properties (hence from IAPWS when it is selected). Ḃ is only tabulated up to 300 °C. |
| Pitzer | `PITZER` keyword | high salinity; needs its own interaction parameters, not provided by Thermoddem or SUPCRT92 |
| SIT | `SIT` keyword | needs its own interaction parameters, not provided by Thermoddem or SUPCRT92 |

To decide:

- [ ] Model to use with each database.
- [ ] Whether Ḃ must be extrapolated beyond 300 °C, or calculations above 300 °C
      must be refused or warned about.

### 2. Thermoddem entries whose ΔG and log K disagree

16 minerals have a ΔG that does not reproduce their published log K at 25 °C,
by 0.02 to 0.075 log units (see section 1.1 of
[thermoddem_fixme.md](thermoddem_fixme.md)). HKF computes log K from ΔG.
The report also lists other inconsistencies to discuss with the BRGM: Cp° of 185
aqueous species that disagrees with their HKF parameters, 112 log K polynomials
that depart from their log K points, and 20 implausible mineral Cp° values.

- [ ] Decide with the BRGM, after they have reviewed the summary below, whether
      to compute log K from ΔG or keep Thermoddem's published log K.

### 3. Redistribution of the source databases

- [ ] Check the BRGM's terms of use for redistributing
      `assets/xml_thermoddem_lvl2_no-org_10jul26.xml`, and the conditions for
      `assets/sprons92.dat`, before the repository is published.

### 4. IAPWS hook and the LLNL shortcut

`calc_rho_0`, `calc_dielectrics` and `calc_vm` return immediately when the database
defines `LLNL_AQUEOUS_MODEL_PARAMETERS` (the B-dot setup used by Thermoddem),
unless `-use_phreeqc_dha_dhb true` is set. Then the water density, the dielectric
constant and the molar volumes are not computed at all.

- [ ] Choose: place the IAPWS hook before the early return, so that IAPWS is always
      used when selected (A and B of B-dot would still come from the tables unless
      `-use_phreeqc_dha_dhb true` is set); or after it, so that selecting IAPWS with
      such a database requires `-use_phreeqc_dha_dhb true`.

### 5. Lifetime of the CALCULISTO_ settings

- [ ] Confirm that the settings of the `CALCULISTO_` keywords persist across
      simulations until changed (like `KNOBS`), and are reset when a new database
      is loaded.

### 6. Library use (IPhreeqc, PhreeqcRM)

Only the `phreeqc` program is planned. Using the new models from other programs
(IPhreeqc, PhreeqcRM, for example in a transport code) would require the separate
IPhreeqc repository, which embeds PHREEQC's sources.

- [ ] Decide whether library use is needed, and when.

### 7. Molar volumes with HKF: keep PHREEQC's ionic-strength terms?

HKF gives the standard molar volume V° (infinite dilution). PHREEQC adds
ionic-strength terms to it: ½·z²·`DH_Av`·√I (or its extended form with `b_Av`) and
the `vmi1`…`vmi4` terms.

- [ ] Choose: V = V°(HKF) + PHREEQC's ionic-strength terms (when the database
      provides them), or V = V°(HKF) only.

### 8. Pitzer's A_φ with IAPWS

When the Pitzer database defines `APHI`, PHREEQC takes A0 from that fit rather
than from the dielectric constant.

- [ ] Choose, when IAPWS is selected with a Pitzer database: keep the database's
      `APHI` fit, or compute A_φ from IAPWS (the database's interaction parameters
      were fitted with its own A_φ).

## Decisions taken

- **Thermoddem entries without HKF or Cp data** (173 of 1076 aqueous species
  without HKF parameters, 73 of them also without S; 204 of 776 minerals without
  Maier-Kelley Cp; 123 minerals without S; 128 minerals and 14 of 23 gases without
  molar volume): use Thermoddem's log K polynomial, which is valid along the
  saturation curve from 0 to 300 °C. Warn when such an entry is used, and warn
  again when it is used outside 0–300 °C or away from the saturation pressure.
- **Source databases** are kept for reference in `assets/`:
  - `xml_thermoddem_lvl2_no-org_10jul26.xml`: Thermoddem V1.10 (BRGM, 10 July 2026);
  - `sprons92.dat`: the original SUPCRT92 database (last updated 15 February
    1991), from which `hkf`'s `database_supcrt92_prons.hpp` was generated.

## Things to do

- [x] Produce a summary of the missing and inconsistent Thermoddem entries:
      [thermoddem_fixme.md](thermoddem_fixme.md).
- [ ] Submit it to the BRGM.
- [ ] Report upstream (USGS) that `calc_lk_phase` (`prep.cpp:5263`) calls
      `calc_rho_0` without assigning the result, which leaves `rho_0` in kg/m³
      instead of g/cm³ (see "Side effects of the hooked functions" in `plan.md`).
      Check first with a test case that it has a visible effect.
- [ ] Complete the Thermoddem section of `plan.md` once the activity model is chosen.
- [ ] Compare our Thermoddem conversion with the one shipped with PHREEQC,
      `phreeqc3/database/PHREEQC_ThermoddemV1.10_15Dec2020.dat` (Thermoddem
      MAJ2020, converted by the BRGM's ThermoBridge 1.0.3.4): choice of master
      species, reaction writing (e⁻ versus O₂), activity model setup, and log K
      values. Note that it is built from the 2020 release, ours from the 2026 one.
- [ ] Write the validation tests (see the phases in `plan.md`):
  - [ ] non-regression: the outputs of `phreeqc3/examples` and `phreeqc3/mytest`
        stay byte-identical when no `CALCULISTO_` keyword is used;
  - [ ] IAPWS water: density, compressibility, dielectric constant, Debye-Hückel
        parameters and saturation pressure against IAPWS reference values, and
        against PHREEQC's own fit within its range; consistency of `p_sat` with
        the `H2O(g)` log K;
  - [ ] HKF: standard properties of species and log K of reactions against SUPCRT92
        reference values, with tolerances for the different water models;
  - [ ] consistency: the equilibrium, the printed saturation indices, the Basic
        `SI()` and `LK_PHASE()` functions, the solid-solution calculations and
        inverse modeling all use the same log K;
  - [ ] volumes: solution density and Basic `VM()` with HKF volumes;
  - [ ] databases: `database/hkf.dat` against SUPCRT92 for a set of reactions,
        `database/thermoddem.dat` against Thermoddem's log K points (0–300 °C, at
        the pressures given with the points);
  - [ ] warnings: each validity-range and fallback warning is issued when expected,
        and only then;
  - [ ] instances: copying, resetting and reloading the database behave as specified.
