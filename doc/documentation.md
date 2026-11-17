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
