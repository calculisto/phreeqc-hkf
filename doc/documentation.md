# Documentation

## Cloning the project

The project combines code from several sources:

- `phreeqc3/` contains the PHREEQC source code (v3.9.0) as a **git subtree**. It is
  part of this repository and needs no extra step.
- `external/calculisto/` contains six header-only libraries as **git submodules**:
  `array`, `auto_diff`, `finite_difference`, `root_finding`, `iapws` and `hkf`.

### Clone, then fetch the submodules

```sh
git clone https://github.com/calculisto/phreeqc-hkf.git
cd phreeqc-hkf
git submodule update --init
```

The repository is private for the moment: cloning it requires access granted on
GitHub.

### Do not fetch the submodules recursively

Each calculisto library contains its own nested copies of the other calculisto
libraries (under `git_submodules/`). This project does not use them: every library
is pinned once in `external/calculisto/`. Therefore, avoid the options that recurse
into nested submodules:

- `git clone --recurse-submodules`
- `git submodule update --recursive`
- the `submodule.recurse` configuration setting

### Bringing the submodules up to date after a pull

When a pull changes the pinned submodule versions, run:

```sh
git submodule update --init
```

### System dependencies

The calculisto libraries also need these libraries installed on the system:

- [fmt](https://github.com/fmtlib/fmt)
- [Eigen 3](https://eigen.tuxfamily.org)

## Building

The top-level `CMakeLists.txt` builds PHREEQC from `phreeqc3/` with PHREEQC's own
(unmodified) `CMakeLists.txt`, links it with the extension
(`src/calculisto/`, a static library), and builds the extension's tests
(`tests/`), in the Release configuration by default:

```sh
cmake -S . -B build/current/build
cmake --build build/current/build --parallel
```

The executable is `build/current/build/phreeqc3/phreeqc` (`phreeqcd` in the Debug
configuration). Requirements: CMake 3.16 or later and a C++ compiler supporting
C++26 for the extension (GCC 16 is used). PHREEQC's own sources keep their own
C++ standard and flags: the extension is compiled separately.

The changes made to PHREEQC's sources are listed in [PATCHES.md](../PATCHES.md).

## Tests of the extension

```sh
cd build/current/build
ctest -L calculisto --output-on-failure
```

- `calculisto.lifetime` (`tests/lifetime.cpp`): the extension is created by a
  `CALCULISTO_` keyword (in the database or in the input), kept across
  simulations, copied with the `Phreeqc` instance, reset when a database is
  loaded, and destroyed by `clean_up`.
- `calculisto.same_outputs` (`tests/same_outputs.sh`): 20 test cases of
  `phreeqc3/examples` and `phreeqc3/mytest` (equilibrium, gases, surfaces,
  kinetics, solid solutions, transport, inverse modeling, pressure, and the
  Pitzer, SIT and LLNL activity models) are run twice, the second time with a
  database containing `CALCULISTO_` blocks that select PHREEQC's own models; the
  outputs must be identical. A run that does not complete is a failure.
- `calculisto.bad_input` (`tests/bad_input.sh`): invalid `CALCULISTO_` input is
  rejected with the expected message.

`ctest` without `-L` also runs PHREEQC's own test cases, whose outputs are compared
with the original PHREEQC by the regression check below.

## Regression check

`tools/regression/regression.sh` checks that our changes leave PHREEQC's results
unchanged when the new keywords are not used. It runs PHREEQC's test cases
(`phreeqc3/examples` and `phreeqc3/mytest`, 508 cases) for two builds, and
compares their output files. Each build and run takes about one minute on 14 cores.

- the reference: PHREEQC as imported, that is the tree of the latest
  "Squashed 'phreeqc3/' content" commit made by `git subtree`, built with its own
  `CMakeLists.txt`;
- the current tree, built with the top-level `CMakeLists.txt`.

```sh
tools/regression/regression.sh all          # reference, current, compare
tools/regression/regression.sh current      # rebuild and rerun the current tree only
tools/regression/regression.sh compare      # compare the last two runs
tools/regression/regression.sh --help
```

Results are written to `build/reference/` and `build/current/` (`ctest.log`,
`failed.txt`, `diff-examples.txt`, `diff-mytest.txt`). The tests that take more
than 600 s are skipped unless `--long` is given.

What is compared, and why:

- every output file of every test case, byte for byte, except:
  - the line `End of Run after … Seconds.`, and differences made only of lines of
    dashes (those around that line change length with the run time);
  - the `.log` files: each test's `.log` is PHREEQC's screen output, whose
    progress messages are refreshed on a timer and interleave with the other
    messages in a timing-dependent order (its warnings and errors are also in the
    `.out` file); `phreeqc.log` is written by several test cases at once;
- the list of failed tests (upstream's CTest only checks that each case runs, some
  being expected to fail).

With these exclusions, three runs of the reference gave identical results. The
output files committed by the USGS in `phreeqc3/mytest` cannot serve as reference:
they were produced with other compilers, and 287 of 475 differ from ours (for
example in the order of species with equal values).
