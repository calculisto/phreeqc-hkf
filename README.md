# PHREEQC with HKF

PHREEQC (version 3.9.0, USGS) extended for aqueous geochemistry at high
temperature and pressure, towards the fluids of the deep crust and the upper
mantle:

- **water**: the IAPWS-95 equation of state, with a choice of dielectric
  constants (IAPWS R8-97, Johnson and Norton 1991 as in SUPCRT92, Sverjensky
  et al. 2014 as in the Deep Earth Water model, Uematsu and Franck 1980);
- **species**: log K and molar volumes from the Helgeson-Kirkham-Flowers
  (HKF) equations of state, with SUPCRT92's data built in, or your own;
- **activity**: the model of Helgeson et al. (1981) for NaCl-dominated
  solutions, to 1000 °C and 5 kb;
- **databases**: `hkf.dat` (SUPCRT92) and `thermoddem.dat` (Thermoddem),
  which use all of the above;
- **validity**: a warning whenever a calculation leaves the range of a model
  in use; nothing is refused for being outside a range.

The new models are selected by new keywords (`CALCULISTO_WATER_MODEL`,
`CALCULISTO_HKF_SPECIES`, `CALCULISTO_HKF_PHASES`,
`CALCULISTO_ACTIVITY_MODEL`), in the database or in the input. Without
them, PHREEQC's results are unchanged. For example, quartz in water at
400 °C and 1000 atm, with `phreeqc.dat`'s reactions, IAPWS water and
SUPCRT92's data for quartz and dissolved silica (0.028 mol/kgw of silica;
the other species keep `phreeqc.dat`'s log K, with a warning):

```
CALCULISTO_WATER_MODEL
    -eos iapws95
CALCULISTO_HKF_PHASES
Quartz
    -supcrt QUARTZ
CALCULISTO_HKF_SPECIES
H2O
    -supcrt H2O
H4SiO4
    -supcrt SiO2,aq
    -hydration 2
SOLUTION 1
    -temp     400
    -pressure 1000
EQUILIBRIUM_PHASES 1
    Quartz 0 1
END
```

## Getting started

```sh
git clone https://github.com/calculisto/phreeqc-hkf.git
cd phreeqc-hkf
git submodule update --init
cmake -S . -B build/current/build
cmake --build build/current/build --parallel
build/current/build/phreeqc3/phreeqc input.pqi output.txt database/hkf.dat
```

Requirements (details in [doc/documentation.md](doc/documentation.md)):
CMake 3.16, a C++26 compiler (GCC 16), fmt and Eigen 3; Python 3 and gnuplot
for the tutorials and examples.

## Documentation

| Document | For |
|---|---|
| [doc/user_guide.md](doc/user_guide.md) | writing inputs: the keywords, the databases, advice for high temperature and pressure, the validity ranges and their warnings |
| [tutorials/](tutorials/README.md) | learning: one calculation, a brine with calcite and quartz to 400 °C, with the new models added one at a time |
| [examples/](examples/README.md) | judging: five typical calculations with each model, against measurements (anhydrite, CO₂, quartz to 20 kbar) |
| [doc/documentation.md](doc/documentation.md) | building, testing, regenerating the databases, the regression check |
| [doc/plan.md](doc/plan.md) | the design and every implementation detail |
| [PATCHES.md](PATCHES.md) | the changes to PHREEQC's own sources (116 marked lines) |
| [doc/TODO.md](doc/TODO.md) | decisions taken, open questions, planned work |
| [doc/bibliography.md](doc/bibliography.md) | references |

## Status

All the models above are implemented and tested. Planned: the Deep Earth
Water model (Sverjensky et al., 2014), whose species data are needed beyond
5 kbar, where SUPCRT92's data no longer hold (example 5); Basic functions
for the enthalpy, entropy and heat capacity of reactions. See
[doc/TODO.md](doc/TODO.md).

## Layout

| Directory | Contents |
|---|---|
| `phreeqc3/` | PHREEQC's sources (git subtree), with small marked patches |
| `src/calculisto/` | the extension |
| `external/calculisto/` | the IAPWS and HKF libraries and their dependencies (git submodules) |
| `database/` | `hkf.dat` (and `thermoddem.dat`, once made) |
| `tests/` | the extension's tests (`ctest -L calculisto`) |
| `tools/` | the database generators and the regression check |
| `tutorials/`, `examples/` | inputs, generated results and figures |

## Credits

PHREEQC is developed by D. L. Parkhurst and C. A. J. Appelo at the U.S.
Geological Survey. SUPCRT92's data are those of Johnson, Oelkers and
Helgeson (1992); Thermoddem is developed by the BRGM.
