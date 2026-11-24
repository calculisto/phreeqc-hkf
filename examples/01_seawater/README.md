# Example 1: seawater, at the surface and in the deep ocean

**Purpose:** a baseline. Under the conditions of most PHREEQC calculations, the
choice of the water model should not matter; this example checks it, and
shows how small the differences are. It also shows what changes with HKF data
and with `hkf.dat`, whose activity model is meant for NaCl-dominated
solutions.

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

## Results

[results.md](results.md), generated with the figures: the speciation at the
surface, and the saturation indices of calcite and aragonite with depth for the
four variants (figure and tables).

## Observations

- At 25 °C and 1 atm, the two water models give the same speciation to a few
  hundredths of a percent: their densities and dielectric constants differ
  by about 0.03 % (see [doc/water_comparison.md](../../doc/water_comparison.md)).
- With depth, the saturation indices decrease by about 0.55 over 6000 m, and
  the two models differ by less than 0.0004: the pressure effect comes from
  the molar volumes of PHREEQC's database, which are the same in both cases.

The new water model is thus a safe replacement under ordinary conditions: it
changes nothing that matters there.

- **HKF** (SUPCRT92's data for the species and phases of `phreeqc.dat` that
  have them): the saturation indices change by up to 0.05, the size of the
  differences between databases; the pressure effect over 6000 m is
  5 % larger (−0.58 instead of −0.55 for calcite), from HKF's molar volumes.
- **hkf.dat**: the saturation indices are 0.2 to 0.3 lower. Its activity
  model, `helgeson_nacl`, gives every ion of the same charge the same
  activity coefficient (0.148 for Ca²⁺, CO₃²⁻ and SO₄²⁻, against 0.18 to
  0.25 with `phreeqc.dat`), and `hkf.dat` lacks many of the complexes of
  seawater (`MgSO4`, `NaSO4-`, `NaHCO3`, ...; gypsum too, see
  [doc/missing_data.md](../../doc/missing_data.md)). Seawater is within the
  range of `helgeson_nacl` (NaCl makes most of its ionic strength), but
  `phreeqc.dat`'s ion-specific model and complexes describe it better: the
  model fits extreme conditions, not the ocean.
