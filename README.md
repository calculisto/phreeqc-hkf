# PHREEQC with HKF

PHREEQC (version 3.9.0, USGS) extended for aqueous geochemistry at high
temperature and pressure, towards the fluids of the deep crust and the upper
mantle.

## What it adds

- **Water**: the IAPWS-95 equation of state, with a choice of dielectric
  constants (IAPWS R8-97, Johnson and Norton 1991 as in SUPCRT92, Sverjensky
  et al. 2014 as in the Deep Earth Water model, Uematsu and Franck 1980).
- **Species**: log K and molar volumes from the Helgeson-Kirkham-Flowers
  (HKF) equations of state, with SUPCRT92's data built in, or your own.
- **Activity**: the model of Helgeson et al. (1981) for NaCl-dominated
  solutions, to 1000 °C and 5 kb.
- **Databases**: `hkf.dat` (SUPCRT92) and `thermoddem.dat` (Thermoddem),
  which use all of the above.
- **Validity**: a warning whenever a calculation leaves the range of a model
  in use; nothing is refused for being outside a range.
- **PhreeqcRM**: optionally, PhreeqcRM (for transport codes) with all of the
  above, as a library with a CMake package (see the
  [user guide](doc/user_guide.md#phreeqcrm)).

You select the new models with new keywords (`CALCULISTO_WATER_MODEL`,
`CALCULISTO_HKF_SPECIES`, `CALCULISTO_HKF_PHASES`,
`CALCULISTO_ACTIVITY_MODEL`), in the database or in the input. **Without
them, PHREEQC's results are unchanged.**

## Two examples

The simplest way is to use one of the new databases, which select all the
new models. Quartz and calcite in a 1 mol/kgw NaCl brine at 300 °C and
500 atm, with `database/hkf.dat`:

```
SOLUTION 1  1 mol/kgw NaCl brine at 300 °C and 500 atm
    -units    mol/kgw
    -temp     300
    -pressure 500
    pH        7
    pe        -3
    Na        1
    Cl        1 charge
EQUILIBRIUM_PHASES 1
    Quartz  0 1
    Calcite 0 1
END
```

(The `pe` matters: PHREEQC's default is too oxidizing at high temperature.)

You can also add the new models to PHREEQC's own databases. Quartz in water
at 400 °C and 1000 atm, with `phreeqc.dat`, IAPWS water, and SUPCRT92's data
for quartz and dissolved silica:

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

This gives 0.028 mol/kgw of silica. The other species keep `phreeqc.dat`'s
log K, and the output warns about it.

## Getting started

```sh
# get the sources
git clone https://github.com/calculisto/phreeqc-hkf.git
cd phreeqc-hkf

# build
cmake -S . -B build/current/build
cmake --build build/current/build --parallel

# run: input, output, database
build/current/build/phreeqc3/phreeqc input.pqi output.txt database/hkf.dat
```

Requirements: CMake 3.25 and a C++23 compiler (GCC 14 or Clang 18 and
later); Python 3 and matplotlib for the tutorials and examples. The first
configuration downloads the calculisto libraries. Details are in
[doc/documentation.md](doc/documentation.md).

## Documentation

Start with the user guide and the tutorials:

| Document | For |
|---|---|
| [doc/user_guide.md](doc/user_guide.md) | writing inputs: the keywords, the databases, advice for high temperature and pressure, the validity ranges and their warnings |
| [tutorials/](tutorials/README.md) | learning: one calculation, a brine with calcite and quartz to 400 °C, with the new models added one at a time |
| [examples/](examples/README.md) | judging the models: five typical calculations, against measurements (anhydrite, CO₂, quartz to 20 kbar) |

For developers:

| Document | For |
|---|---|
| [doc/documentation.md](doc/documentation.md) | building, testing, the databases, the regression check |
| [doc/plan.md](doc/plan.md) | the design and every implementation detail |
| [PATCHES.md](PATCHES.md) | the changes to PHREEQC's own sources (118 marked lines) |
| [doc/TODO.md](doc/TODO.md) | decisions taken, open questions, planned work |
| [doc/bibliography.md](doc/bibliography.md) | references |

## Status

All the models above are implemented and tested. Planned:

- the Deep Earth Water model (Sverjensky et al., 2014), whose species data
  are needed beyond 5 kbar, where SUPCRT92's data no longer hold (example 5);
- Basic functions for the enthalpy, entropy and heat capacity of reactions.

See [doc/TODO.md](doc/TODO.md).

## Layout

| Directory | Contents |
|---|---|
| `phreeqc3/` | PHREEQC's sources (git subtree), with small marked patches |
| `phreeqcrm/` | PhreeqcRM's sources (git subtree), unpatched, without their copy of PHREEQC (see [PATCHES.md](PATCHES.md)) |
| `src/calculisto/` | the extension |
| `database/` | `hkf.dat` and `thermoddem.dat` |
| `tests/` | the extension's tests (`ctest -L calculisto`) |
| `tools/` | the database generators and the regression check |
| `tutorials/`, `examples/` | inputs, generated results and figures |
| `doc/` | the documents listed above |

## Credits

PHREEQC is developed by D. L. Parkhurst and C. A. J. Appelo at the U.S.
Geological Survey. SUPCRT92's data are those of Johnson, Oelkers and
Helgeson (1992); Thermoddem is developed by the BRGM, who authorized us to
publish `thermoddem.dat`, our conversion of it.

## License
SPDX-License-Identifier: AGPL-3.0-or-later (`LICENSE.txt`), apart from:
- PHREEQC's sources and databases (`phreeqc3/`), which keep the U.S.
  Geological Survey's terms (`phreeqc3/doc/NOTICE.TXT`);
- PhreeqcRM's sources (`phreeqcrm/`), which keep their terms (public domain
  and BSD 3-clause, `phreeqcrm/LICENSE`);
- `database/thermoddem.dat`, converted from Thermoddem and published with
  the BRGM's authorization.

## Affiliation
This material is developed by the Numerical Modelling platform at the
Institut des Sciences de la Terre d'Orléans (https://www.isto-orleans.fr),
a joint laboratory of the University of Orléans (https://www.univ-orleans.fr),
the french National Center For Scientific Research (https://www.cnrs.fr) and
the french Geological Survey (https://www.brgm.fr).

[![logo ISTO][isto-logo]][isto] &emsp;
[![logo CNRS][cnrs-logo]][cnrs] &emsp;
[![logo UO][uo-logo]][uo] &emsp;
[![logo BRGM][brgm-logo]][brgm]

[isto-logo]: https://calcul-isto.cnrs-orleans.fr/logos/isto-156.png
[isto]: https://www.isto-orleans.fr
[cnrs-logo]: https://calcul-isto.cnrs-orleans.fr/logos/cnrs-128.png
[cnrs]: https://www.cnrs.fr
[uo-logo]: https://calcul-isto.cnrs-orleans.fr/logos/uo-128.png
[uo]: https://www.univ-orleans.fr
[brgm-logo]: https://calcul-isto.cnrs-orleans.fr/logos/brgm-256.png
[brgm]: https://www.brgm.fr
