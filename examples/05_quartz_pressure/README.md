# Example 5: quartz solubility at high pressure

**Purpose:** fluids of the lower crust and upper mantle. How far SUPCRT92's
HKF data hold beyond 5 kbar, the pressure up to which they were fitted:
quartz solubility in pure water from 500 to 900 °C and 5 to 20 kbar, against
the measurements of Manning (1994).

## The calculation

Pure water is equilibrated with quartz along five isotherms, 500 to 900 °C.
Each isotherm is reached by heating at 5 kbar in steps of 100 °C, and the
pressure is then raised from 5 to 20 kbar in steps of 0.5 kbar.

The input sets `INCREMENTAL_REACTIONS true`, so that each step starts from
the previous one. By default, PHREEQC starts each reaction step from the
initial solution (pH 7 and pe 4, at 25 °C), which is too far from the
solution at these conditions for `hkf.dat`'s activity model: the
calculation fails from about 740 °C at 5 kbar, with a warning that explains
why (see "Activity model" in [doc/plan.md](../../doc/plan.md)). The system
is closed, so the results do not depend on the path.

The measurements (`data/`) are those of Manning's Table 1, less the runs at
615 °C (large temperature uncertainty, which Manning left out of his fit)
and the four runs whose quench was lengthened on purpose to study its
effect.

### Model variants

This example runs without PHREEQC's own models (file `variants`):

- **IAPWS-95**: IAPWS water, with `phreeqc.dat`'s log K;
- **HKF**: IAPWS water and SUPCRT92's HKF data, with `phreeqc.dat`;
- **HKF, Sverjensky ε**: the same, with the dielectric constant of water of
  Sverjensky et al. (2014) (`-dielectric sverjensky_2014`), the one of the
  Deep Earth Water (DEW) model, fitted up to 60 kbar;
- **hkf.dat**: `database/hkf.dat`.

PHREEQC's own models cannot be used here: its water model stops at 350 °C,
and the calculation fails at 300 °C and 5 kbar. With IAPWS water,
`phreeqc.dat`'s log K of quartz, an expression fitted below 300 °C, is
extrapolated.

In every variant, the dissolved silica is almost all neutral H₄SiO₄
(SUPCRT92's SiO₂,aq): the activity model plays little part. The three HKF
variants differ by the dielectric constant, by the species without HKF data
and, for `hkf.dat`, by its activity model.

## Results

[results.md](results.md), generated with the figures: the solubility along
each isotherm for the four variants and the measurements (figure), the
error by pressure range, and every measurement against each variant
(tables).

## Observations

- **Up to 5 kbar**, SUPCRT92's data hold: HKF and `hkf.dat` are within
  about 10 % of the measurements (RMS), from +15 % at 500 °C to −11 % at
  800 °C.
- **Beyond 5 kbar**, they diverge fast: the computed solubility rises
  almost exponentially with pressure, while the measured one levels off.
  At 500 °C, HKF gives 2.6 times the measurement at 10 kbar and 14 times
  at 20 kbar (RMS error 60 % from 5 to 10 kbar, about 600 % above). The
  divergence is weaker at high temperature: at 900 °C, HKF is still within
  16 % at 10 kbar.
- **IAPWS-95**, with `phreeqc.dat`'s log K extrapolated from below 300 °C,
  is already 64 to 85 % too high at 5 kbar, but its error grows much more
  slowly with pressure (+189 % at 500 °C and 20 kbar, against +1331 % for
  HKF): its pressure dependence comes from PHREEQC's pressure correction of
  log K with `phreeqc.dat`'s molar volumes, not from HKF's equations of
  state. It is not a better model, only a gentler extrapolation.
- **Sverjensky et al.'s dielectric constant alone does not help**: it
  raises the solubility by about 10 % everywhere, which improves the
  results at 800 and 900 °C and worsens them elsewhere. In the DEW model,
  the HKF parameters of aqueous silica were also refitted on Manning's
  solubilities and Mysen's (2010) Raman speciation, with a silica dimer
  (Sverjensky et al., 2014): the dielectric constant is only one part of
  the model. This example is the natural test of DEW when it is added.
- **Warnings**: every variant warns that its models are extrapolated beyond
  their ranges: IAPWS-95 and its dielectric constant beyond 10 kbar (1000
  MPa), the HKF parameters of aqueous species beyond 5 kbar, those of
  minerals beyond 10 kbar, and, with `hkf.dat`, the activity model beyond
  5 kbar. The results above show what these extrapolations are worth for
  quartz.
- The slight kinks in the curves, near 8.7 kbar at 800 °C and 12.5 kbar at
  900 °C, are the α–β transition of quartz in SUPCRT92's data (848 K at
  1 bar, rising by 1 K every 38.5 bar).
