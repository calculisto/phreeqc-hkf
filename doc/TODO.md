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

About 40 entries (aqueous species and minerals) have a ΔG that does not
reproduce their published log K at 25 °C (median deviation 1.9 log units,
maximum 11). HKF computes log K from ΔG.

- [ ] Decide with the BRGM, after they have reviewed the summary below, whether
      to compute log K from ΔG or keep Thermoddem's published log K.

### 3. Redistribution of the source databases

- [ ] Check the BRGM's terms of use for redistributing
      `assets/xml_thermoddem_lvl2_no-org_10jul26.xml`, and the conditions for
      `assets/sprons92.dat`, before the repository is published.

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

- [ ] Produce a summary of the missing and inconsistent Thermoddem entries, to
      submit to the BRGM:
  - [ ] aqueous species without HKF parameters, without S, without Cp or without
        molar volume;
  - [ ] minerals without Maier-Kelley Cp, without S or without molar volume;
  - [ ] gases without molar volume;
  - [ ] entries whose ΔG does not reproduce the published log K at 25 °C, with
        both values and the deviation;
  - [ ] the reaction conventions observed (formation reactions for aqueous species,
        dissolution reactions for minerals and gases), so that they can confirm them.
- [ ] Complete the Thermoddem section of `plan.md` once the activity model is chosen.
