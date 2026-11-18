# Example 3: anhydrite solubility in NaCl solutions, up to 1000 atm

**Purpose:** compare the models with measurements, under pressure and in
concentrated solutions, where the water model enters through the molar
volumes and the activity coefficients.

## The calculation

Blount and Dickson (1969) measured the solubility of anhydrite (CaSO₄) in NaCl
solutions from 100 to 450 °C and 1 to 1000 bar. Their summary table, as
distributed with PHREEQC's test case `mytest/anh_P_NaCl`, is in `data/`: 100,
150 and 200 °C, at the saturation pressure, 493 and 987 atm, from 0 to
6 mol/kgw NaCl.

The calculation follows PHREEQC's test case: Pitzer's model (`pitzer.dat`),
anhydrite at equilibrium, NaCl added in steps. With `pitzer.dat`, the
Debye-Hückel parameter of Pitzer's model (A_φ) comes from the database's own
fit with both water models (see "Decisions taken" in
[doc/TODO.md](../../doc/TODO.md)); the water model acts through the molar
volumes, hence the pressure dependence of log K, and through the density of
water.

## What to look at

- [figures/solubility.svg](figures/solubility.svg): the solubility against
  NaCl, at each temperature and pressure, for both models (lines) and the
  measurements (points);
- [results.md](results.md): the error of each model against the
  measurements.

## Observations

- Both models reproduce the main features: the solubility increases with
  pressure and with NaCl, and decreases with temperature (anhydrite has a
  retrograde solubility).
- Against the measurements, the error is about 7 % at 100 °C and grows with
  temperature (15 to 25 % at 200 °C). The difference between the two water
  models is much smaller (1 to 7 %), and neither is consistently closer to the
  measurements.

Here the water model is not the limiting factor: the Pitzer parameters and the
molar volumes of `pitzer.dat` were fitted with PHREEQC's own water model, and
their accuracy dominates. A consistent improvement requires parameters fitted
with the new water model, or HKF for the standard properties of the species.
