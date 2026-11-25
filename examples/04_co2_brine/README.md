# Example 4: CO₂ and water at high pressure

**Purpose:** a gas phase at high pressure, as in CO₂ storage: the solubility of
CO₂ in water, compared with measurements, and the water content of the
CO₂-rich gas, which depends on the log K of `H2O(g)`.

## The calculation

As in PHREEQC's example 22, with `phreeqc.dat`: CO₂ is added step by step to
pure water in contact with a fixed-volume gas phase of CO₂ and H₂O, at 25, 50,
75 and 100 °C; the pressure of the gas increases up to about 1500 atm. The
fugacity coefficients of the gases come from the Peng-Robinson equation of
state.

The measured solubilities (`data/`) are the compilations of Duan et al. (2006)
and Spycher et al. (2003), as distributed with PHREEQC's example 22.

The water model acts through:

- the log K of `H2O(g)`: with IAPWS-95, it includes the pressure dependence of
  liquid water (Poynting effect), which `phreeqc.dat`'s expression does not;
- the molar volumes of the aqueous species (pressure dependence of log K);
- the activity coefficients.

The HKF variants also change the log K and volumes of the species and gases
with SUPCRT92 data, and `hkf.dat` its activity model.

## Results

[results.md](results.md), generated with the figures: the CO₂ solubility for the
four variants and the measurements, with the errors, and the water content of
the gas (figures and tables).

## Observations

- The CO₂ solubility is the same with both water models (the curves
  coincide), and agrees with the measurements within a few percent.
- **HKF** overestimates it at 75 and 100 °C (up to 22 % RMS, 47 % at
  700 atm and 100 °C), because of a species without HKF data:
  `phreeqc.dat`'s CO₂ dimer, `2 CO2 = (CO2)2`, which corrects the activity
  of CO₂ at high molality ("to MacInnes gamma for CO2 in pitzer.dat", says
  its comment). PHREEQC rewrites its reaction in terms of the
  master species CO₃²⁻, so its log K, taken from `phreeqc.dat`, includes
  `phreeqc.dat`'s log K of CO₂(aq), while CO₂(aq) itself gets HKF's: the
  dimer is then favored by twice their difference (0.46 mol/kgw of dimer at
  700 atm and 100 °C, against 0.17). Mixing HKF data with a database's own
  log K needs care for such species (a warning names one of them; see
  [doc/TODO.md](../../doc/TODO.md)).
- **hkf.dat** has no dimer: its RMS error is 2 to 8 %, and from 50 °C its
  solubility is below the measurements at high pressure, probably the
  deficit the dimer corrects in `phreeqc.dat`.
- The last point at 100 °C is just above 1500 atm with `hkf.dat`, PHREEQC's
  limit with its own water model: with IAPWS water, the limit is 6 GPa (see
  "Pressure limit" in [doc/plan.md](../../doc/plan.md)).
- The water content of the gas differs by up to about 2 % between the water
  models, and up to 7 % with HKF, at the highest pressures. It depends on
  the log K of `H2O(g)`, whose pressure dependence differs between the
  models, and on the activity of water. No measurements are included here:
  a comparison with measured water contents of compressed CO₂ (for example
  those compiled by Spycher et al., 2003) would be a natural extension.
