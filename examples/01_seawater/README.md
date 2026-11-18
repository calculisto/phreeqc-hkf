# Example 1: seawater, at the surface and in the deep ocean

**Purpose:** a baseline. Under the conditions of most PHREEQC calculations, the
choice of the water model should not matter; this example checks it, and
shows how small the differences are.

## The calculation

- **Surface seawater**: the speciation of the seawater of Nordstrom et al.
  (1979), as in PHREEQC's example 1, at 25 °C and 1 atm, with `phreeqc.dat`:
  saturation indices of calcite, aragonite and gypsum, activity coefficients
  and complexes of the carbonate and sulfate systems.
- **Deep water**: the same water cooled to 2 °C, then brought from 1 to
  600 atm, that is from the surface to about 6000 m depth. Pressure decreases
  the saturation of calcium carbonates (their dissolved ions take less volume
  than the solids), which is why carbonates dissolve in the deep ocean.

This is an illustration of the pressure effect, not a model of a real
oceanic profile: the composition is that of surface water, while deep waters
contain more dissolved CO₂ and are less saturated.

## What to look at

- [figures/depth.svg](figures/depth.svg): left, the saturation indices of
  calcite and aragonite with depth for both water models (the curves are
  indistinguishable); right, their difference, in thousandths.
- [results.md](results.md): the speciation at the surface, and the profile.

## Observations

- At 25 °C and 1 atm, the two water models give the same speciation to a few
  hundredths of a percent: their densities and dielectric constants differ
  by about 0.03 % (see [doc/water_comparison.md](../../doc/water_comparison.md)).
- With depth, the saturation indices decrease by about 0.55 over 6000 m, and
  the two models differ by less than 0.0004: the pressure effect comes from
  the molar volumes of PHREEQC's database, which are the same in both cases.

The new models are thus a safe replacement under ordinary conditions: they
change nothing that matters there.
