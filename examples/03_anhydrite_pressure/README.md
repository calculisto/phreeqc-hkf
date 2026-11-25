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
water. The HKF variant keeps Pitzer's model, with HKF's log K and volumes for
the species and phases that have SUPCRT92 data; `hkf.dat` replaces Pitzer's
model with its own (`helgeson_nacl`).

## Results

[results.md](results.md), generated with the figures: the solubility against
NaCl at each temperature and pressure, for the four variants and the
measurements, and the error of each variant against the measurements (figure and
table).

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
their accuracy dominates.

- **HKF with Pitzer's model**: about as close to the measurements overall
  (15 % against 14 %), but worse at 100 °C under pressure (13 to 17 % against
  7 %). The Pitzer parameters of `pitzer.dat` were fitted together with its
  own log K and volumes; replacing them with HKF's breaks that consistency.
- **hkf.dat**: further from the measurements (23 %), and at 100 °C its
  solubility keeps increasing with NaCl instead of going through a maximum.
  `helgeson_nacl` has no specific interaction between Ca²⁺, SO₄²⁻ and the
  NaCl medium: it describes the medium, not the solute.

A consistent improvement needs activity parameters fitted with the standard
properties they are used with: Pitzer parameters fitted with HKF data, or
measurements such as these to fit them.
