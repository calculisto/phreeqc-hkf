# Example 4: CO₂ and water at high pressure

**Purpose:** a gas phase at high pressure, as in CO₂ storage: the solubility of
CO₂ in water, compared with measurements, and the water content of the
CO₂-rich gas, which depends on the log K of `H2O(g)`.

## The calculation

As in PHREEQC's example 22, with `phreeqc.dat`: CO₂ is added step by step to
pure water in contact with a fixed-volume gas phase of CO₂ and H₂O, at 25, 50,
75 and 100 °C; the pressure of the gas increases up to more than 1000 atm. The
fugacity coefficients of the gases come from the Peng-Robinson equation of
state.

The measured solubilities (`data/`) are the compilations of Duan et al. (2006)
and Spycher et al. (2003), as distributed with PHREEQC's example 22.

The water model acts through:

- the log K of `H2O(g)`: with IAPWS-95, it includes the pressure dependence of
  liquid water (Poynting effect), which `phreeqc.dat`'s expression does not;
- the molar volumes of the aqueous species (pressure dependence of log K);
- the activity coefficients.

## What to look at

- [figures/co2.svg](figures/co2.svg): left, the CO₂ solubility for both
  models (lines) and the measurements (points); right, the mole fraction of
  water in the gas;
- [results.md](results.md): the errors against the measurements, and the
  difference between the models on the water content of the gas.

## Observations

- The CO₂ solubility is the same with both models (the curves coincide), and
  agrees with the measurements within a few percent.
- The water content of the gas differs by up to about 2 % at the highest
  pressures; it depends on the log K of `H2O(g)` (whose pressure dependence
  differs between the models) and on the activity of water. No
  measurements are included here; the comparison with measured water contents
  of compressed CO₂ (for example those compiled by Spycher et al., 2003) would
  be a natural extension.
