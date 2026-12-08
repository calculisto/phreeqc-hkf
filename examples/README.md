# Examples

Typical PHREEQC calculations, run with PHREEQC's own models and with the new
ones, to show how much, and where, they differ. Each example compares the
results with measurements when they are available: a difference between two
models does not say which one is right.

| Example | Calculation | Conditions | Measurements |
|---|---|---|---|
| [1. Seawater](01_seawater/README.md) | speciation; carbonate saturation with depth | 2–25 °C, 1–600 atm | — |
| [2. Brine heated along its boiling curve](02_geothermal_brine/README.md) | speciation, pH, saturation indices, boiling pressure | 25–350 °C, saturation pressure | — |
| [3. Anhydrite in NaCl solutions](03_anhydrite_pressure/README.md) | mineral solubility, Pitzer model | 100–200 °C, up to 1000 atm, 0–6 mol/kgw NaCl | Blount and Dickson (1969) |
| [4. CO₂ and water](04_co2_brine/README.md) | gas solubility, gas phase at high pressure | 25–100 °C, up to about 1500 atm | Duan et al. (2006), Spycher et al. (2003) |
| [5. Quartz at high pressure](05_quartz_pressure/README.md) | mineral solubility in the lower crust and upper mantle | 500–900 °C, 5–20 kbar | Manning (1994) |

## Models compared

| Name in the results | Keywords added before the input |
|---|---|
| PHREEQC | none (PHREEQC's own models), the example's database |
| IAPWS-95 | `CALCULISTO_WATER_MODEL` with `-eos iapws95` (and therefore `-dielectric iapws`), the example's database |
| HKF | as IAPWS-95, and `CALCULISTO_HKF_SPECIES` and `CALCULISTO_HKF_PHASES` with SUPCRT92's data for the species and phases of the example's database that have them ([hkf_supcrt92.pqi](hkf_supcrt92.pqi)) |
| hkf.dat | none: the database `database/hkf.dat` (IAPWS water, SUPCRT92's HKF data for every entry, and the activity model `helgeson_nacl`) |
| HKF, Sverjensky ε | as HKF, with `-dielectric sverjensky_2014`: the dielectric constant of water of Sverjensky et al. (2014), that of the DEW model (example 5 only) |

Example 5 runs without PHREEQC's own models, which cannot reach its
temperatures, and with the fifth variant (its file `variants`).

With PHREEQC and IAPWS-95, the species properties (log K, molar volumes) are
those of the example's database. With HKF, the species and phases without
SUPCRT92 data keep the database's log K (with a warning). hkf.dat changes
everything at once, the activity model included: its results differ from the
others' for all these reasons.

## Summary of what they show

- **Ordinary conditions** (example 1): the water models give the same results,
  to a few hundredths of a percent.
- **Up to about 300 °C, or under pressure** (examples 2, 3, 4): the
  differences between the water models remain small (below a few percent),
  and smaller than the differences between the models and the
  measurements: the species
  properties of the databases, fitted with PHREEQC's own water model, dominate
  the accuracy.
- **Approaching the critical point of water** (example 2, above about
  300 °C): PHREEQC's log K and volume model break down, and a better water
  model makes it worse, not better. With HKF, which computes log K
  consistently at T and P, the results stay smooth up to 350 °C.
- **Where measurements exist** (examples 3 and 4), the HKF variants are not
  closer to them than the databases' own data, fitted on such measurements:
  the activity parameters (Pitzer's, or the CO₂ dimer of `phreeqc.dat`) were
  fitted together with the databases' log K and volumes, and mixing them
  with HKF's breaks that consistency; `hkf.dat`'s activity model, meant for
  NaCl-dominated fluids at high temperature, lacks ion-specific
  interactions. HKF is what makes calculations possible beyond the
  databases' range, not what improves them within it.
- **Beyond 5 kbar** (example 5), SUPCRT92's HKF data, fitted up to 5 kbar,
  no longer hold: within 10 % of the measured quartz solubility at 5 kbar,
  they overestimate it by up to 14 times at 20 kbar. The dielectric constant
  of the DEW model alone does not change this; the DEW model also refits
  the species' parameters at high pressure.

## Running the examples

Each example directory contains `input.pqi` (the input, without any
`CALCULISTO_` keyword), `database` (the name of its database), `plot.py` (its
figures), `README.md` (the example and the observations), and optionally
`variants` (the model variants it runs, when not the default four). The
results are generated: `results.md` gathers the figures (`figures/*.svg`)
and the tables of each example in one document.

```sh
cmake --build build/current/build --target examples
```

or, with an existing build, `python3 examples/run.py PHREEQC [WORK_DIR]`. It
requires Python 3 and matplotlib. The runs are made in `WORK_DIR` (by default
`build/examples`), one directory per example and model variant.

The results are regenerated, and committed, whenever the models change (at the
end of each phase of [doc/plan.md](../doc/plan.md)), so that the figures always
match the code.
