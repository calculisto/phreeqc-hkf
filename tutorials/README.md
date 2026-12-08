# Tutorials

Step-by-step guides to what this modified PHREEQC brings. They start from an
ordinary PHREEQC calculation and add the new models one at a time, so that
each step changes one thing and its effect can be seen alone.

## The calculation

The same throughout: a 1 mol/kgw NaCl brine with a little dissolved carbonate
(0.01 mol/kgw NaHCO₃), in equilibrium with calcite and quartz, heated from 25
to 400 °C at 500 atm. It is the kind of fluid found in sedimentary basins and
geothermal systems, and the temperatures go beyond the range of PHREEQC's own
water model (0–350 °C) and of the log K expressions of its databases (usually
fitted from 0 to 300 °C).

Each step's `input.pqi` is complete: it can be copied and run as it is. The
quantities followed are the density and dielectric constant of water, the
density of the solution, the log K of calcite and quartz, the dissolved Ca and
Si (the solubilities of calcite and quartz), the pH, and the activity
coefficient of Na⁺.

## The steps

| Step | Adds | Database |
|---|---|---|
| [1. PHREEQC alone](01_phreeqc/README.md) | nothing: the reference | `phreeqc.dat` |
| [2. IAPWS water](02_iapws_water/README.md) | the water model `CALCULISTO_WATER_MODEL` | `phreeqc.dat` |
| [3. HKF data](03_hkf_data/README.md) | log K and volumes from HKF data, `CALCULISTO_HKF_SPECIES` and `CALCULISTO_HKF_PHASES` | `phreeqc.dat` |
| [4. The dielectric model](04_dielectric/README.md) | a side step: SUPCRT92's dielectric constant instead of the default | `phreeqc.dat` |
| [5. The activity model](05_activity/README.md) | the activity model `CALCULISTO_ACTIVITY_MODEL` (from step 3) | `phreeqc.dat` |
| [6. The hkf.dat database](06_hkf_dat/README.md) | a standalone database with all of the above | `database/hkf.dat` |
| [7. The thermoddem.dat database](07_thermoddem_dat/README.md) | another standalone database | `database/thermoddem.dat` |

Each step has a `README.md` (what it adds, and what to look at) and a
`results.md` (its results next to the previous step's, and the warnings
PHREEQC issued).

[results.md](results.md) gathers the results of all the steps: figures
showing what each step changes (`figures/`), and a table per quantity with
every step side by side.

## Running them

```sh
cmake --build build/current/build --target tutorials
```

or, with an existing build, `python3 tutorials/run.py PHREEQC [WORK_DIR]`
(Python 3 and matplotlib needed). The runs are made in `WORK_DIR` (by default
`build/tutorials`), and the `results.md` files and the figures are
regenerated. Step 7 needs `database/thermoddem.dat`, which is not in the
repository (see `doc/documentation.md`): without it, the step is skipped, and
its `results.md`, the summary and the figures are left as they are.

To run a step by hand, from its directory:

```sh
phreeqc input.pqi output.txt ../../phreeqc3/database/phreeqc.dat
```

with the database named in the step's `database` file.
