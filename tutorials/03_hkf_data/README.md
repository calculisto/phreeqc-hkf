# Step 3: HKF data

Adds the HKF data of the species and minerals of the calculation, taken from
SUPCRT92 (Johnson et al., 1992), which is built into this PHREEQC:

```
CALCULISTO_HKF_SPECIES
H2O
    -supcrt H2O
Na+
    -supcrt Na+
...
H4SiO4
    -supcrt SiO2,aq
    -hydration 2
...
CALCULISTO_HKF_PHASES
Calcite
    -supcrt CALCITE
Quartz
    -supcrt QUARTZ
```

Each entry names a species or phase of `phreeqc.dat` and the SUPCRT92 entry
that gives its data. With them, the log K of every reaction whose species all
have data is computed from the Gibbs energies of HKF's equations of state,
consistently at any temperature and pressure (to 1000 °C and 5 kb), instead of
`phreeqc.dat`'s expressions; and the molar volumes of these species come from
HKF too.

Points to note in [input.pqi](input.pqi):

- `H2O` gives the reference values of water: `-supcrt H2O` selects those
  SUPCRT92's data were fitted with.
- SUPCRT92 writes dissolved silica `SiO2,aq`, PHREEQC `H4SiO4`, which is
  `SiO2,aq` plus two waters: `-hydration 2` says so. Without it, the extension
  stops with an error, since the compositions differ (it checks them).
- HKF data require the IAPWS water model: the `CALCULISTO_WATER_MODEL` block
  of step 2 stays.

## What to look at

In [results.md](results.md), next to step 2:

- Up to 300 °C, the log K change by a few hundredths to a few tenths: two
  sets of data, both fitted to measurements, which agree within their
  uncertainties.
- At 350 and 400 °C, the log K keep their trend, and the solubility of
  calcite no longer jumps; with the molar volumes of HKF, the density of the
  solution at 400 °C is 0.60 g/cm³, a few percent above that of the water,
  as at lower temperatures.
- The warnings: some species of `phreeqc.dat` have no HKF data here (the
  example given is the first met), and their reactions keep `phreeqc.dat`'s
  log K. A second warning says that these expressions are used beyond their
  usual range (here, above the saturation pressure, from 25 °C). To give
  every species HKF data, use a database that has them (steps 6 and 7).
- At 400 °C, a warning that the volumes of charged species are uncertain
  there (between 350 °C and the critical region, below 1000 bar).
- "Maximum iterations exceeded" and "Trying smaller step size" are PHREEQC's
  own messages when it changes its convergence parameters: the calculation
  then converges.
