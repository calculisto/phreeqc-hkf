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
| [4. CO₂ and water](04_co2_brine/README.md) | gas solubility, gas phase at high pressure | 25–100 °C, up to about 1400 atm | Duan et al. (2006), Spycher et al. (2003) |

## Models compared

| Name in the results | Keywords added before the input |
|---|---|
| PHREEQC | none (PHREEQC's own models) |
| IAPWS-95 | `CALCULISTO_WATER_MODEL` with `-eos iapws95` (and therefore `-dielectric iapws`) |

The species properties (log K, molar volumes) are those of the example's
database in both cases. The HKF models will be added as further variants when
they are available (see [doc/plan.md](../doc/plan.md)).

## Summary of what they show

- **Ordinary conditions** (example 1): the water models give the same results,
  to a few hundredths of a percent.
- **Up to about 300 °C, or under pressure** (examples 2, 3, 4): the
  differences remain small (below a few percent), and smaller than the
  differences between the models and the measurements: the species
  properties of the databases, fitted with PHREEQC's own water model, dominate
  the accuracy.
- **Approaching the critical point of water** (example 2, above about
  300 °C): PHREEQC's log K and volume model break down, and a better water
  model makes it worse, not better. This is where HKF, which computes log K
  consistently at T and P, is needed.

## Running the examples

Each example directory contains `input.pqi` (the input, without any
`CALCULISTO_` keyword), `database` (the name of its database), `plot.gp` (its
figures) and `README.md`. The results, `figures/*.svg` and `results.md`, are
generated:

```sh
cmake --build build/current/build --target examples
```

or, with an existing build, `examples/run.sh PHREEQC [WORK_DIR]`. It requires
gnuplot and Python 3. The runs are made in `WORK_DIR` (by default
`build/examples`), one directory per example and model.

The results are regenerated, and committed, whenever the models change (at the
end of each phase of [doc/plan.md](../doc/plan.md)), so that the figures always
match the code.
