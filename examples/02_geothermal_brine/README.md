# Example 2: a brine heated along its boiling curve

**Purpose:** follow a saline solution from 25 °C to 350 °C, the upper limit of
PHREEQC's own water properties, and see where the water models start to
matter, and where PHREEQC's models stop being meaningful.

## The calculation

A synthetic geothermal brine (about 1 mol/kgw NaCl, with calcium, potassium,
sulfate, carbonate and silica; not a specific published analysis) is defined
at 25 °C, then heated in a closed system, with `phreeqc.dat`. At every
temperature, the pressure is raised to the boiling pressure of the brine. No
mineral is allowed to precipitate: the example follows the speciation, the
pH and the saturation indices of calcite, anhydrite and quartz.

The boiling pressure is computed differently by the two models:

- PHREEQC: the saturation pressure of pure water (an empirical fit) times the
  water activity (Raoult's law);
- IAPWS: the pressure at which the chemical potential of water in the
  solution equals that of the vapor, both from IAPWS-95 (see "IAPWS water" in
  [doc/plan.md](../../doc/plan.md)).

## What to look at

- [figures/water.svg](figures/water.svg): boiling pressure, dielectric
  constant, density of water and Debye-Hückel A, for both models (the curves
  almost coincide);
- [figures/water_differences.svg](figures/water_differences.svg): the same
  quantities, IAPWS-95 relative to PHREEQC;
- [figures/speciation.svg](figures/speciation.svg): pH and saturation indices;
- [results.md](results.md): the values at each temperature.

## Observations

- **Up to about 300 °C**, the water properties differ by about 1 % at most,
  the pH by less than 0.01 and the saturation indices by about 0.01 at most:
  the water model is not what limits the accuracy of such a calculation.
- **Between 300 and 350 °C**, the results diverge, and both become
  meaningless. Approaching the critical point of water (374 °C), its
  compressibility increases sharply; so does the Debye-Hückel limiting slope
  of the molar volumes, and the molar volumes of the ions become very
  negative (about −600 cm³/mol for Cl⁻ at 350 °C with PHREEQC's water model,
  −1400 with IAPWS-95, whose compressibility is the more accurate). PHREEQC
  then corrects its log K for the pressure with these volumes, and the
  correction exceeds a log unit: the pH drops from 7.3 to 6.4 with PHREEQC's
  model, to 4.0 with IAPWS-95.

A better water model alone does not fix this: PHREEQC's log K are fitted
expressions in temperature, valid along the saturation curve, and its volume
model was fitted at lower temperatures. Near the critical point, it takes log K
computed consistently at T and P from the Gibbs energies of the species,
without a separate volume correction: this is what HKF provides (Phase 3, see
[doc/plan.md](../../doc/plan.md)).

## Limit of the saturation pressure of solutions

Above about 350 °C, the boiling pressure of this brine computed from the
equality of chemical potentials falls below the limit of metastable liquid
water (its spinodal): IAPWS-95 then has no liquid water to describe, and the
calculation stops with an error. Close to the critical point, the
approximation of the solvent by pure water at the pressure of the solution
breaks down even for moderately saline solutions (at 360 °C, from a water
activity of about 0.97, that is about 0.8 mol/kgw NaCl). See
[doc/TODO.md](../../doc/TODO.md).
