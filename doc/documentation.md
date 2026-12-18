# Documentation

How to get, build and test the project, regenerate its databases, and check
that PHREEQC's own results are unchanged. How to write inputs is in the
[user guide](user_guide.md).

## Cloning the project

The project combines code from several sources:

- `phreeqc3/`: PHREEQC's sources (v3.9.0), as a **git subtree**, part of
  this repository;
- `phreeqcrm/`: PhreeqcRM's sources (v3.9.0), as a git subtree too, without
  their copy of PHREEQC (they are compiled with `phreeqc3/`'s);
- the calculisto libraries `hkf` and `iapws` (header-only), and theirs
  (`array`, `root_finding`, `automatic_differentiation`): CMake downloads
  them when the project is configured (`FetchContent`, pinned to release
  tags), unless compatible versions are installed.

```sh
git clone https://github.com/calculisto/phreeqc-hkf.git
cd phreeqc-hkf
```

### Requirements

| Tool | For |
|---|---|
| CMake 3.25 or later | the build; it downloads the calculisto libraries at the first configuration (network access needed, unless they are installed) |
| a C++23 compiler (GCC 14 or Clang 18 and later; GCC 16 is used) | the extension, and PHREEQC's sources, compiled in the same standard (see the top-level `CMakeLists.txt`); they keep their own flags |
| Python 3 (standard library only) | the tests that run the `phreeqc` executable or check `hkf.dat` (`calculisto.same_outputs`, `calculisto.bad_input`, `calculisto.install`, `calculisto.hkf_dat`, `calculisto.phreeqcrm`, `calculisto.install_phreeqcrm`, not run without it), the tables of the tutorials and examples |
| matplotlib | the figures of the tutorials and examples |

The targets `examples` and `tutorials` run the Python that CMake finds: to
use another one, such as that of a virtual environment where matplotlib is
installed, configure with `-DPython3_EXECUTABLE=<path>`.

## Building

```sh
cmake -S . -B build/current/build
cmake --build build/current/build --parallel
```

The top-level `CMakeLists.txt` builds PHREEQC from `phreeqc3/` with
PHREEQC's own, unmodified, `CMakeLists.txt`, links it with the extension
(`src/calculisto/`, a static library compiled separately), and builds the
extension's tests (`tests/`), in the Release configuration by default. The
executable is `build/current/build/phreeqc3/phreeqc` (`phreeqcd` in the
Debug configuration). The changes made to PHREEQC's sources are listed in
[PATCHES.md](../PATCHES.md).

Other targets:

| Target | Regenerates |
|---|---|
| `tutorials` | the results and figures of the [tutorials](../tutorials/README.md), which add the new models one at a time to one calculation |
| `examples` | the results and figures of the [examples](../examples/README.md), typical calculations with PHREEQC's models and the new ones, compared with measurements |
| `compare_water` (not built by default) | the program that writes [water_comparison.md](water_comparison.md), the differences between PHREEQC's water properties and IAPWS's within PHREEQC's range (see the end of that file) |

For example `cmake --build build/current/build --target tutorials`.

For an editor or a language server (clangd, for example in Neovim),
`compile_flags.txt` gives the extension's flags in the test mode (C++23,
warnings as errors), with the headers of the calculisto libraries that the
`dev` preset downloads (`cmake --preset dev`), and with PhreeqcRM's (the
preset also writes PhreeqcRM's export header, `build/dev/irm_dll_export.h`).
PHREEQC's own sources, which are compiled with fewer warnings, then show
theirs.

### Installation

```sh
cmake --install build/current/build --prefix <prefix>
```

installs the `phreeqc` executable in `<prefix>/bin`, PHREEQC's databases
with `hkf.dat` in `<prefix>/share/phreeqc_hkf/database`, and PHREEQC's
notice in `<prefix>/share/doc/phreeqc_hkf`. PHREEQC's own installation
rules are not used: they install files made for its release archives, which
the repository doesn't have.

### PhreeqcRM

```sh
cmake -S . -B build/current/build -DPHREEQC_HKF_PHREEQCRM=ON
```

also builds `calculisto_phreeqcrm` (`cmake/phreeqcrm.cmake`), a static
library of PhreeqcRM's and IPhreeqc's sources (`phreeqcrm/`), PHREEQC's
(`phreeqc3/`, with its patches), and the extension, compiled a second time
with PhreeqcRM's compile definitions (they set the layout of `Phreeqc`).
It uses OpenMP where CMake finds it (PhreeqcRM then computes the cells in
several threads), and is compiled with position-independent code, so that
it can be linked into a shared library. MPI, YAML, Fortran and Python are
left out. The option is off by default; the presets turn it on.

The installation then adds the library, PhreeqcRM's headers in
`<prefix>/include/phreeqc_hkf/phreeqcrm`, the CMake package `phreeqc_hkf`
in `<prefix>/lib/cmake/phreeqc_hkf` (target `phreeqc_hkf::phreeqcrm`,
which requires C++23 of the programs using it: `std::string` and
`std::vector` cross PhreeqcRM's interface), and PhreeqcRM's license
notice, `PhreeqcRM_LICENSE`. The [user guide](user_guide.md#phreeqcrm)
shows a program using it.

### On Windows

With Visual Studio and its C++ tools (the CI uses Visual Studio 2026, MSVC
19.52; clang-cl 22 is tested too), from a command prompt:

```bat
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release -L calculisto --output-on-failure
```

For clang-cl, add `-T ClangCL` to the first command. Visual Studio's
generator holds several configurations: the configuration is chosen when
building and installing (`--config`) and testing (`-C`), and the executable is
`build\phreeqc3\Release\phreeqc.exe`. This generator writes no compilation
database.

Python 3 runs the same tests of the extension as on Linux (without it, they
are not run).
The tutorials and examples are run by the same scripts too, but haven't been
tried on Windows yet:

```bat
python examples\run.py build\phreeqc3\Release\phreeqc.exe
```

The regression check (`tools/regression/regression.sh`) and the `Makefile`s
of the tools need a Unix shell: they are not run on Windows.

## Tests of the extension

```sh
cd build/current/build
ctest -L calculisto --output-on-failure
```

The test mode, configured with `-DPHREEQC_HKF_STRICT=ON`
(`cmake/strict.cmake`), builds everything, PHREEQC's sources included, with
the address and undefined behavior sanitizers (only the address sanitizer on
Windows), and our code (`src/calculisto/`, `tests/`, `tools/`) with warnings
as errors, with the flags of the calculisto libraries. PHREEQC's own leaks
when a `Phreeqc` instance is copied are ignored
(`tests/lsan_suppressions.txt`). The executable built for use stays without
the sanitizers: the option is off by default.

The presets (`CMakePresets.json`) configure the test mode in Debug, with
PhreeqcRM (`PHREEQC_HKF_PHREEQCRM`), in `build/<preset>`; a workflow
preset configures, builds, and runs the extension's tests:

```sh
cmake --workflow --preset gcc
```

The presets are `dev` (the default compiler), `gcc`, `clang`,
`clang-libcxx`, and, on Windows, `msvc` and `clang-cl`.

| Test | File | What it checks |
|---|---|---|
| `calculisto.lifetime` | `tests/lifetime.cpp` | the extension is created by a `CALCULISTO_` keyword (in the database or the input), kept across simulations, copied with the `Phreeqc` instance, reset when a database is loaded, and destroyed by assignment (which calls `clean_up`) |
| `calculisto.water` | `tests/water.cpp` | the water models against the IAPWS releases' reference values and PHREEQC's fits within their range; the values PHREEQC uses (`rho_0`, `eps_r`, `DH_A`, ...) against the formulas; the saturation pressure of solutions; metastable liquid water and the liquid spinodal; the log K of `H2O(g)`; the choice of models; the warnings; the pressure limit of a fixed-volume gas phase (1500 atm with PHREEQC's water, beyond with IAPWS-95); LLNL-type databases |
| `calculisto.hkf_input` | `tests/hkf_input.cpp` | the HKF data read from `CALCULISTO_HKF_SPECIES` and `CALCULISTO_HKF_PHASES` (`-supcrt`, `-parameters` in both units) against the SUPCRT92 data built into `hkf`; the scope of `-units`; redefinition, persistence, removal when a database is loaded |
| `calculisto.hkf_logk` | `tests/hkf_logk.cpp` | the log K of `phreeqc.dat`'s reactions with SUPCRT92's data against SUPCRT92 itself (carbonate system, calcite, CO₂(g), Kw, the electron through O₂ and H₂), 25 to 500 °C up to 2000 bar, with tolerances for the water models; the reference values of water; the fallback to PHREEQC's log K; log K after a pressure change; every other use of log K (equilibrium with a mineral, printed saturation indices, Basic functions, pe of redox couples, solid-solution parameters, inverse modeling); HKF's validity warnings, each once and only where expected; the warnings for reactions without HKF data; `-gas_parameters`; waters of hydration (`H4SiO4` from `SiO2,aq` with `-hydration 2`: the log K of quartz, V(H₂O) added to the volume) |
| `calculisto.hkf_volumes` | `tests/hkf_volumes.cpp` | the molar volumes of species with HKF data against SUPCRT92; the ionic-strength terms; the volumes of the density against Basic `VM()`; LLNL-type databases; species without HKF data; the warning above 350 °C below 1000 bar; volumes at 1 atm above 100 °C (specific conductance) |
| `calculisto.activity` | `tests/activity.cpp` | `helgeson_nacl`: b_γ of NaCl against Oelkers and Helgeson (1990); γ± of NaCl at 25 °C against Pitzer et al. (1984); the activity coefficients PHREEQC uses against the formula; `-model database` restoring PHREEQC's; results independent of the calculations made before in the instance; the warnings (beyond 1000 °C or 5 kb, above 6 mol/kgw, a solution not NaCl-dominated; none for a brine heated with calcite and quartz with `hkf.dat`); convergence with much CO₂ at high pressure; the warning when pure water heated to 800 °C at 5 kb fails, and convergence with `INCREMENTAL_REACTIONS true`; the incompatibility with the Pitzer model |
| `calculisto.same_outputs` | `tests/same_outputs.py` (Python 3) | 20 test cases of `phreeqc3/examples` and `phreeqc3/mytest` (equilibrium, gases, surfaces, kinetics, solid solutions, transport, inverse modeling, pressure, the Pitzer, SIT and LLNL models), run twice, the second time with `CALCULISTO_` blocks that select PHREEQC's own models: identical outputs, apart from the run time, the database name and the `CALCULISTO_` keywords echoed from the database (`.log` files not compared); a run that does not complete fails |
| `calculisto.bad_input` | `tests/bad_input.py` (Python 3) | invalid `CALCULISTO_` input is rejected with the expected message, and so are HKF data unusable when a log K is computed (PHREEQC's water models, a charge or composition that differs from the species', with or without `-hydration`) |
| `calculisto.install` | `tests/install.py` (Python 3) | the installation (`cmake --install` into the build directory): the installed `phreeqc`, with the installed `hkf.dat`, gives the same output as that of the build tree, apart from the run time and the database name |
| `calculisto.hkf_dat` | `tests/hkf_dat.py` (Python 3) | the log K of 22 reactions of `database/hkf.dat` against SUPCRT92 itself, 25 to 600 °C up to 5 kb ("The HKF database" in `plan.md`) |

With `-DPHREEQC_HKF_PHREEQCRM=ON`, the tests of PhreeqcRM with the
extension (`tests/phreeqcrm_run.cpp`: a driver running cells of
`tests/phreeqcrm_input.pqi`, a brine with quartz and calcite, each at its
own temperature and pressure):

| Test | File | What it checks |
|---|---|---|
| `calculisto.phreeqcrm_lifetime` | `tests/phreeqcrm_lifetime.cpp` | a database loaded again (`hkf.dat`, then `phreeqc.dat`; `hkf.dat` twice) gives the results of a new PhreeqcRM, bit for bit; no extension is leaked |
| `calculisto.phreeqcrm` | `tests/phreeqcrm.py` (Python 3) | with `hkf.dat`, the same results at 1, 2 and 4 threads, and for the cells at the same conditions, bit for bit; those of the `phreeqc` executable within its convergence tolerance (1e-8); `CALCULISTO_` blocks in an input reach the workers only if it is run on them (`RunFile`'s first argument) |
| `calculisto.install_phreeqcrm` | `tests/install_phreeqcrm.py` (Python 3) | the installation: a separate project (`tests/phreeqcrm_consumer`) finds the package `phreeqc_hkf`, builds the driver against it with the build's settings, and gets the results of the build tree's driver, bit for bit |

- The C++ tests share the helpers of `tests/harness.h` (checks, and
  `Phreeqc` instances fed from strings); `tests/lifetime.cpp` and
  `tests/phreeqcrm_lifetime.cpp` have their own (the latter cannot use
  `Phreeqc` directly: PhreeqcRM's is compiled with other definitions).
- `ctest` without `-L` also runs PHREEQC's own test cases, whose outputs
  the regression check below compares with the original PHREEQC's.

## Databases

- `database/hkf.dat` is generated from SUPCRT92's `sprons92.dat` and, for
  its conventions, Thermoddem's XML file.
- `database/thermoddem.dat` is converted from Thermoddem's XML file (V1.10,
  BRGM) and published with the BRGM's authorization; we update it when
  Thermoddem changes.
- `doc/missing_data.md` lists the data missing from both databases.

The source databases, and the tools that read them or regenerate the
databases and the report, are private, not in the repository.

## Regression check

`tools/regression/regression.sh` checks that our changes leave PHREEQC's
results unchanged when the new keywords are not used. It builds two trees,
runs PHREEQC's test cases (`phreeqc3/examples` and `phreeqc3/mytest`, 508
cases) with each, and compares their output files:

- the reference: PHREEQC as imported, that is the tree of the latest
  "Squashed 'phreeqc3/' content" commit made by `git subtree`, built with
  its own `CMakeLists.txt`;
- the current tree, built with the top-level `CMakeLists.txt`. It also runs
  the 10 tests of the extension (518 in all), whose failures then show in
  the list of failed tests.

Each build and run takes about one minute on 14 cores.

```sh
tools/regression/regression.sh all              # reference, current, compare
tools/regression/regression.sh reference [DIR]  # build and run the reference only
tools/regression/regression.sh current [DIR]    # rebuild and rerun the current tree only
tools/regression/regression.sh compare [A] [B]  # compare two runs (default: reference, current)
tools/regression/regression.sh --help
```

- **`current` deletes and rebuilds `build/current/`**, including the
  development build `build/current/build`.
- Each run writes, in `build/reference/` or `build/current/`:
  `configure.log`, `build.log`, `ctest.log`, `failed.txt`, and `outputs`
  (the path of the directory of the test outputs). The comparison writes
  `diff-examples.txt`, `diff-mytest.txt` and `diff-failed.txt` in the
  second directory.
- `-j N` sets the number of parallel jobs (default: all cores); the tests
  that take more than 600 s are skipped unless `--long` is given.

What is compared, and why:

- every output file of every test case, byte for byte, except:
  - the line `End of Run after … Seconds.`, and differences made only of
    lines of dashes (those around that line change length with the run
    time);
  - the `.log` files: each test's `.log` is PHREEQC's screen output, whose
    progress messages are refreshed on a timer and interleave with the
    other messages in a timing-dependent order (its warnings and errors are
    also in the `.out` file); `phreeqc.log` is written by several test
    cases at once;
- the list of failed tests (upstream's CTest only checks that each case
  runs, some being expected to fail).

With these exclusions, three runs of the reference gave identical results.
The output files committed by the USGS in `phreeqc3/mytest` cannot serve as
reference: they were produced with other compilers, and 287 of 475 differ
from ours (for example in the order of species with equal values).

## Continuous integration

`.github/workflows/ci.yml` runs on every push and pull request:

- the job `check`, for each platform, builds and tests in the test mode
  with the platform's workflow preset (`cmake --workflow --preset <name>`):
  `gcc` (g++ 14) and `clang` on Ubuntu 24.04, `clang-libcxx` (Apple clang)
  on macOS, `msvc` and `clang-cl` on Windows;
- the job `regression`, with g++ 14 and with clang on Ubuntu 24.04, runs the
  regression check (`tools/regression/regression.sh all`), which builds
  PHREEQC twice, the reference and the current tree, as for use (Release,
  without the sanitizers), and then the extension's tests on that build
  (`ctest -L calculisto`). When it fails, its build and test logs are kept
  as an artifact of the run.

