# User guide

This modified PHREEQC (version 3.9.0) computes the properties of water and of
the dissolved species with models meant for high temperatures and pressures:

- **water**: the IAPWS-95 equation of state, and a choice of dielectric
  constants of water;
- **species**: log K and molar volumes from the Helgeson-Kirkham-Flowers
  (HKF) equations of state, with SUPCRT92's data or your own;
- **activity**: the activity model of Helgeson et al. (1981) for
  NaCl-dominated solutions;
- **databases**: two databases that use all of the above, `hkf.dat`
  (SUPCRT92) and `thermoddem.dat` (Thermoddem).

You select these models with new keywords, all starting with `CALCULISTO_`.
**Without them, PHREEQC is unchanged**: its outputs are identical to the
original's (checked on PHREEQC's 508 test cases).

This guide explains how to write inputs. Other documents:

- the [tutorials](../tutorials/README.md) introduce the models one at a
  time, on one calculation;
- the [examples](../examples/README.md) compare the models with
  measurements;
- [documentation.md](documentation.md) explains how to build and test the
  program;
- [plan.md](plan.md) describes the design, with every detail of the
  implementation.

## Contents

1. [Quick start](#quick-start)
2. [Choosing a setup](#choosing-a-setup)
3. [Keywords](#keywords)
4. [Databases](#databases)
5. [Calculations at high temperature and pressure](#calculations-at-high-temperature-and-pressure)
6. [Validity ranges and warnings](#validity-ranges-and-warnings)
7. [Errors](#errors)
8. [PhreeqcRM](#phreeqcrm)
9. [Scope and limitations](#scope-and-limitations)

## Quick start

Once built (see [documentation.md](documentation.md)), the program is
`build/current/build/phreeqc3/phreeqc`. It is run like the original, with
the input, the output and the database in that order (an optional fourth
argument names the log file):

```sh
phreeqc input.pqi output.txt database/hkf.dat
```

The simplest way to use the new models is one of the two new databases,
which select all of them. For example, this input computes the solubility of
quartz and calcite in a 1 mol/kgw NaCl brine at 300 °C and 500 atm:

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

With `hkf.dat`, about 0.012 mol of quartz and 0.0009 mol of calcite
dissolve, and the run gives no warning. Note the `pe`: PHREEQC's default pe
is too oxidizing at high temperature (see "Give a redox state" below).

When a calculation leaves the validity range of a model, the output says so
with a `WARNING` line, but the calculation goes on: read the warnings (see
[Validity ranges and warnings](#validity-ranges-and-warnings)).

## Choosing a setup

| Goal | Setup |
|---|---|
| A better water model, with a database's own species data | `CALCULISTO_WATER_MODEL -eos iapws95` with the database (for example `phreeqc.dat`) |
| HKF log K and volumes for some species, with an existing database | the above, and `CALCULISTO_HKF_SPECIES` and `CALCULISTO_HKF_PHASES` for these species and phases |
| SUPCRT92's data for the species of `phreeqc.dat` (or `pitzer.dat`) that have some | the above, with the blocks of [examples/hkf_supcrt92.pqi](../examples/hkf_supcrt92.pqi) |
| HKF for everything, with an activity model for high temperature | the database `database/hkf.dat` (SUPCRT92) or `database/thermoddem.dat` (Thermoddem) |

The [tutorials](../tutorials/README.md) show, step by step, what each setup
changes. Two findings of the [examples](../examples/README.md) help choose:

- **Within a database's range** (up to about 300 °C and a few hundred atm),
  the database's own data, fitted on measurements, are usually as good as
  HKF's, or better. Mixing HKF data with a database's own data can also
  break their consistency: `pitzer.dat`'s interaction parameters were fitted
  with its own log K (example 3), and `phreeqc.dat`'s CO₂ dimer with its own
  log K of CO₂ (example 4).
- **Beyond that range**, the databases' log K expressions break down (above
  about 300 °C), and HKF is what makes the calculation possible. SUPCRT92's
  data hold up to about 5 kbar. Beyond that they are extrapolated: for
  quartz, the solubility is up to 14 times too high at 20 kbar (example 5).

## Keywords

The `CALCULISTO_` keywords can be given in the database or in the input.
Their settings persist from one simulation to the next, until another block
changes them. They are reset when a database is loaded.

### CALCULISTO_WATER_MODEL

Selects the model of water.

```
CALCULISTO_WATER_MODEL
    -eos         iapws95    # or phreeqc (the default)
    -dielectric  iapws      # or phreeqc, sverjensky_2014,
                            # johnson_norton_1991, uematsu_franck_1980
```

`-eos` selects the equation of state of water, which gives its density, and
its Gibbs energy for the log K of `H2O(g)` and for HKF:

| `-eos` | Model | Range |
|---|---|---|
| `phreeqc` (default) | PHREEQC's own fit | 0–350 °C |
| `iapws95` | IAPWS-95 (IAPWS R6-95) | melting curve to 1000 °C, 1000 MPa (9869 atm) |

`-dielectric` selects the dielectric constant of water, which sets the
Debye-Hückel parameters A and B, and the Born functions of HKF:

| `-dielectric` | Model | Range |
|---|---|---|
| `phreeqc` | PHREEQC's fit (Bradley and Pitzer, 1979); the default with `-eos phreeqc` | to 350 °C |
| `iapws` | IAPWS R8-97; the default with `-eos iapws95` | melting curve to 600 °C, 1000 MPa |
| `sverjensky_2014` | Sverjensky et al. (2014), that of the Deep Earth Water (DEW) model | 100–1200 °C, 1–60 kbar |
| `johnson_norton_1991` | Johnson and Norton (1991), that of SUPCRT92 | 0–1000 °C, 1–5000 bar |
| `uematsu_franck_1980` | Uematsu and Franck (1980) | 0–550 °C, up to about 500 MPa |

- Choose `johnson_norton_1991` to reproduce SUPCRT92's log K: SUPCRT92's
  parameters were fitted with it, and above about 300 °C the dielectric
  models differ by tenths of a log unit in log K.
- Every dielectric model but `phreeqc` is computed from the density of
  water, and therefore requires `-eos iapws95`. With `-eos phreeqc`, only
  `-dielectric phreeqc` is allowed (anything else is an input error).
- A block that gives `-eos` without `-dielectric` resets the dielectric
  model to the default of that equation of state. An explicit `-dielectric`
  takes precedence, whatever the order of the options.
- With a B-dot database (`LLNL_AQUEOUS_MODEL_PARAMETERS`, such as
  `llnl.dat`), the activity coefficients take A and B from the database's
  tables, not from the dielectric model, unless `-use_phreeqc_dha_dhb true`
  is given.

What changes with `-eos iapws95`:

- **Saturation pressure.** The saturation pressure of a solution comes from
  the equality of the chemical potential of water in the solution and in
  the vapor (IAPWS-95), instead of PHREEQC's Raoult's law.
- **Metastable water.** Below the saturation pressure of pure water (in a
  solution whose saturation pressure is lowered by its solutes), the water
  properties are those of metastable liquid water, with a warning.
- **Above the critical temperature** of water (373.946 °C), the pressure is
  not raised to a saturation pressure: give it (`-pressure`,
  `REACTION_PRESSURE`), or PHREEQC's default of 1 atm is used.
- **Water vapor.** The log K of `H2O(g)` comes from IAPWS-95, whatever the
  database gives.
- **Gas phases.** The pressure of a fixed-volume gas phase may reach 6 GPa
  instead of PHREEQC's 1500 atm (see "Supercritical water and pressure").

### CALCULISTO_HKF_SPECIES and CALCULISTO_HKF_PHASES

Give HKF data to the aqueous species (`CALCULISTO_HKF_SPECIES`) and to the
minerals and gases (`CALCULISTO_HKF_PHASES`). The reactions stay those of
the database's `SOLUTION_SPECIES` and `PHASES`: only their log K, and the
molar volumes of the species, come from the HKF data.

```
CALCULISTO_HKF_SPECIES
    -units  supcrt92                              # or si (the default)
H2O
    -supcrt H2O                                   # reference values of water
Ca+2
    -supcrt Ca+2                                  # SUPCRT92's data
H4SiO4
    -supcrt SiO2,aq                               # SUPCRT92 writes SiO2,aq:
    -hydration 2                                  # H4SiO4 is SiO2,aq + 2 H2O
CaHCO3+
    -parameters G H S a1 a2 a3 a4 c1 c2 omega     # your own data

CALCULISTO_HKF_PHASES
Calcite
    -supcrt CALCITE
Magnesite
    -parameters G H S V a b c Tmax                # Tmax is optional
CO2(g)
    -supcrt CARBON-DIOXIDE
CH4(g)
    -gas_parameters G H S a b c Tmax              # Tmax is optional
```

Each entry is the name of a PHREEQC species or phase, followed by its data.
A later block redefines an entry; entries persist across simulations.

| Option | Data |
|---|---|
| `-supcrt NAME` | the data of SUPCRT92's `sprons92.dat`, built into the program (names are case sensitive). An aqueous species must be given in `CALCULISTO_HKF_SPECIES`, a mineral or a gas in `CALCULISTO_HKF_PHASES`. Minerals with phase transitions (quartz's α–β transition, for example) can only be given this way. |
| `-parameters` | your own data. Aqueous species: G H S a1 a2 a3 a4 c1 c2 ω (the charge is the PHREEQC species'). Mineral: G H S V and the Maier-Kelley coefficients a b c of its heat capacity (Cp = a + b T + c/T²), and optionally Tmax, the maximum temperature of these coefficients. |
| `-gas_parameters` | a gas: G H S a b c, and optionally Tmax. No volume; the standard state, the ideal gas at 1 bar, is converted to PHREEQC's 1 atm. |
| `-hydration n` | aqueous species only: see below. |
| `-units` | the units of the data lines that follow it in the block: see below. |

**Units.** `-units` applies to the `-parameters` and `-gas_parameters`
lines that follow it in the block (that of `H2O` included). Each block
starts with `si`:

- `si`: J/mol, J/(mol·K), m³/mol, Pa and K, without scale factors;
- `supcrt92`: the values printed in SUPCRT92's data files and in the
  published tables: thermochemical calories (4.184 J), bar, cm³, K, with
  SUPCRT92's scale factors (a1 × 10, a2 × 10⁻², a4 × 10⁻⁴, c2 × 10⁻⁴,
  ω × 10⁻⁵, and b × 10³ and c × 10⁻⁵ for heat capacities).

**Waters of hydration.** With `-hydration n`, the PHREEQC species is the
species of the data plus n H₂O: waters of hydration count as solvent, so
its G and V are those of the data plus n times those of water. For example
`H4SiO4` from SUPCRT92's `SiO2,aq` (`-hydration 2`), or `H3SiO4-` from
`HSiO3-` (`-hydration 1`); n may be negative. It is not allowed for phases:
gypsum and anhydrite are different minerals.

**Reference values of water.** The entry `H2O` anchors the Gibbs energy of
water from IAPWS-95 to the convention of the data. Give `-supcrt H2O` for
SUPCRT92's convention (use it with SUPCRT92's data), or `-parameters G H S`
at 25 °C and 1 bar. Without it, CODATA's values are used. The difference
shifts log K by 0.0067 per H₂O in the reaction.

How the log K is computed:

- **HKF's log K is used when every species and phase of the reaction has
  HKF data** (H₂O, H⁺ and e⁻ have theirs implicitly). Otherwise the
  database's log K is used, with a warning; this guide calls such reactions
  *fallbacks*. The reaction is the one PHREEQC uses, rewritten in terms of
  the master species: a species without data whose reaction involves a
  species with data mixes both (see "Mixing HKF data with a database's own
  data").
- **The formula is checked.** The first time a `-supcrt` entry is used, its
  composition and charge are compared with those of the PHREEQC species or
  phase: a difference is an error, since a species written differently
  would otherwise give a wrong log K. For a difference in waters, the
  message suggests `-hydration`. Data given with `-parameters` are not
  checked (their charge is the PHREEQC species').
- **Pressure is in the Gibbs energies.** HKF's Gibbs energies include the
  effect of pressure, so PHREEQC's pressure correction of log K (from the
  molar volumes) is not applied to these reactions.
- **HKF requires IAPWS-95**, with a dielectric model other than `phreeqc`:
  computing a log K from HKF data otherwise is an error.
- **Volumes.** The molar volume of a species with HKF data (for the density
  of the solution and for Basic `VM`) is HKF's.

### CALCULISTO_ACTIVITY_MODEL

Selects the activity model.

```
CALCULISTO_ACTIVITY_MODEL
    -model  helgeson_nacl      # or database (the default)
```

- `database`: the activity model of the database, computed by PHREEQC
  (Davies, WATEQ Debye-Hückel, B-dot of `LLNL_AQUEOUS_MODEL_PARAMETERS`).
- `helgeson_nacl`: the model of Helgeson, Kirkham and Flowers (1981),
  revised by Oelkers and Helgeson (1990), for NaCl-dominated solutions:
  - charged species: log γ = −A z² √I / (1 + å B √I) + Γ + b_γ I;
  - neutral species: log γ = Γ;
  - A and B come from the water model; Γ = −log(1 + 0.0180153 m*), where m*
    is the sum of the molalities of the solutes; b_γ and å are those of
    NaCl at T and P, computed with the HKF equations (valid to 1000 °C and
    5 kb).

About `helgeson_nacl`:

- Both databases select it.
- It uses the parameters of NaCl for every ion, so it does not distinguish,
  say, CaCl₂ from NaCl. It warns when Na⁺ and Cl⁻ make less than half of
  the ionic strength (above 0.1 mol/kgw), and above an ionic strength of
  6 mol/kgw (the range over which it was compared with measurements).
- It cannot be used with the Pitzer or SIT models (an input error). It
  requires `-eos iapws95` and a density-based dielectric model (otherwise
  an error at the first calculation of activity coefficients).

## Databases

### hkf.dat

`database/hkf.dat` holds SUPCRT92's data (Johnson et al., 1992): 201
aqueous species (SUPCRT92's inorganic species and methane), 131 minerals and
16 gases. Every log K comes from the HKF data, except that of `H2O(g)`,
which comes from IAPWS-95; the `log_k` values written in the file are those
at 25 °C and 1 bar, for information only.

It selects IAPWS-95 water with the IAPWS dielectric constant (to reproduce
SUPCRT92, add `-dielectric johnson_norton_1991`), SUPCRT92's reference
values of water, and `helgeson_nacl`.

- **Names and master species** are those of `thermoddem.dat` where both
  have the species, so that an input runs with both. Carbonate's master
  species is HCO₃⁻, not CO₃⁻² as in `phreeqc.dat`: the log K of a carbonate
  mineral is written with it (calcite: CaCO₃ + H⁺ = Ca⁺² + HCO₃⁻), and is
  not comparable with `phreeqc.dat`'s.
- **Missing species.** SUPCRT92 (1991) lacks many species of everyday use,
  notably most hydroxide complexes (Al(OH)₄⁻ first), and gypsum:
  [missing_data.md](missing_data.md) lists what is missing against
  `phreeqc.dat`.
- **Additional species.** It has species `phreeqc.dat` has not (the NaCl ion
  pair, NaHSiO₃, CaCl⁺…), which change the results even where the data of
  the common species are the same (tutorial 6).
- **No ion sizes:** `-model database` gives PHREEQC's Davies equation.

### thermoddem.dat

`database/thermoddem.dat` is converted from Thermoddem (BRGM). It has HKF
data for the aqueous species and Maier-Kelley heat capacities for the
minerals where Thermoddem gives them, and log K polynomials otherwise (with
a warning when they are used, and another outside 0–300 °C).

It selects IAPWS-95 water, CODATA's reference values of water, and
`helgeson_nacl`.

### Other databases

- `CALCULISTO_WATER_MODEL` works with any of PHREEQC's databases, including
  LLNL-type ones (`llnl.dat`). With any `CALCULISTO_` keyword, their B-dot
  tables (A, B and Ḃ) are read at their nearest end beyond their
  temperatures, with a warning, instead of PHREEQC's error.
- HKF data can be added to any database whose reactions match them
  (`-supcrt` checks the composition).
  [examples/hkf_supcrt92.pqi](../examples/hkf_supcrt92.pqi) gives SUPCRT92's
  data for the species and phases of `phreeqc.dat` and `pitzer.dat` that
  have some (except sepiolite, written per half formula unit, and
  `H2O(g)`).

## Calculations at high temperature and pressure

### Give a redox state

PHREEQC's default pe of 4 is far too oxidizing at high temperature with HKF
data: at 300 °C and pH 7, it means about 10⁶ mol/kgw of O₂ with SUPCRT92's
log K of O₂. An initial solution without `pe` or a redox couple does not
converge above about 250 °C with `hkf.dat` (nor at 300 °C with
`thermoddem.dat`). Either:

- give a pe, or a redox couple (`pe` with `O(0)`, `S(6)/S(-2)`…) that fixes
  a realistic redox state; or
- define the solution at 25 °C, where the default pe is harmless, and bring
  it to temperature with `REACTION_TEMPERATURE`, `REACTION_PRESSURE`, or a
  `SOLUTION` reacted in a later simulation (see below).

### Reach extreme conditions in steps

Unless `INCREMENTAL_REACTIONS` is true, PHREEQC starts each reaction step
from the initial state of its reactants: the pH and pe of the solution, at
the solution's own temperature. Far from that state, the first iterations
can reach absurd concentrations. PHREEQC's own activity models recover from
them; `helgeson_nacl` may not. With `hkf.dat`, pure water heated by
`REACTION_TEMPERATURE` steps fails from about 740 °C at 5 kbar (where b_γ of
NaCl becomes negative). The program then warns, before PHREEQC's error:

```
WARNING: Activity model helgeson_nacl: the calculation did not converge
(T = 740 C, P = 4934 atm). PHREEQC starts each reaction step from the
initial state of its reactants [...]. Reach these conditions in steps that
each start from the previous one: INCREMENTAL_REACTIONS true, or SAVE and
USE between simulations.
```

The remedy is to go there in steps that each start from the previous one:

```
INCREMENTAL_REACTIONS true
SOLUTION 1
END
USE solution 1
EQUILIBRIUM_PHASES 1
    Quartz 0 20
REACTION_TEMPERATURE 1
    100 200 300 400 500 600 700 800
REACTION_PRESSURE 1
    4934
END
```

With `INCREMENTAL_REACTIONS true`, temperatures and pressures stay absolute,
but the amounts of `REACTION` and the time steps of `KINETICS` become
increments: check that your input means what you intend. For a closed
system, the results are those of the default mode. The alternative is one
simulation per step, with `SAVE` and `USE`. Example 5 uses
`INCREMENTAL_REACTIONS`.

Note also that `REACTION_TEMPERATURE` and `REACTION_PRESSURE` do not accept
PHREEQC's `n*value` shorthand: write each value, or use the form
`v1 v2 in n steps`.

### Supercritical water and pressure

Above the critical temperature of water, give the pressure. It is not
raised to a saturation pressure, and PHREEQC's default is 1 atm, where water
is a gas of low density: HKF then warns, and charged species are not
computed reliably below 0.35 g/cm³.

PHREEQC limits the pressure of a fixed-volume gas phase to 1500 atm, the
range of its own water model. With `-eos iapws95`, the limit is 6 GPa
(59 215 atm), the upper limit of the widest-ranging model available. It is
only a guard against runaway iterations, not a validity limit: the models'
own warnings say where they are extrapolated. Pressures given directly
(`-pressure`, `REACTION_PRESSURE`) were never limited.

### Mixing HKF data with a database's own data

When only some species have HKF data, the others keep the database's log K
(fallbacks, with a warning that names one of them). Beware of:

- **Species defined from a species with HKF data.** PHREEQC rewrites each
  reaction in terms of the master species, so the log K of a fallback
  includes the database's log K of the species it is made from, while that
  species gets HKF's. With `phreeqc.dat`'s CO₂ dimer (`2 CO2 = (CO2)2`), the
  dimer is shifted by twice the difference between the two log K of CO₂(aq):
  at 100 °C and 700 atm, 0.46 mol/kgw of dimer instead of 0.17, and too much
  CO₂ dissolved (example 4).
- **Activity parameters fitted with the database's log K**, such as Pitzer's
  interaction parameters (example 3): they compensate the database's own
  log K, not HKF's.
- **Fallbacks beyond their range**: the database's log K expressions are
  usually fitted from 0 to 300 °C along the saturation curve; a second
  warning says when they are used beyond it.

### How far the data hold

| Model | Range | Beyond it |
|---|---|---|
| PHREEQC's water model | 0–350 °C | held at its 350 °C values |
| IAPWS-95 | melting curve to 1000 °C, 1000 MPa | extrapolated, reasonably to much higher pressures |
| IAPWS dielectric constant (R8-97) | melting curve to 600 °C, 1000 MPa | extrapolated, erratic beyond a few GPa |
| Sverjensky et al. (2014) | 100–1200 °C, 1–60 kbar | not reliable (the authors' words) |
| HKF, aqueous species (SUPCRT92) | to 1000 °C and 5 kbar; charged species above 0.35 g/cm³ | extrapolated; quartz solubility 14 times too high at 20 kbar and 500 °C (example 5) |
| HKF, minerals and gases | to 10 kbar, and each to its Tmax | extrapolated |
| `helgeson_nacl` | to 1000 °C and 5 kb, I ≤ 6 mol/kgw, NaCl-dominated | b_γ extrapolated |
| Database log K expressions | usually 0–300 °C, saturation pressure | often wrong above about 300 °C |

For fluids beyond 5 kbar, the Deep Earth Water model (Sverjensky et al.,
2014) is planned. Its dielectric constant is already available, but its
species data are not, and the dielectric constant alone does not fix
SUPCRT92's data (example 5).

## Validity ranges and warnings

Nothing is refused because it is outside a validity range. Each time a
calculation leaves the range of a model in use, a warning says so, with the
conditions at that point (T, P, and the density of water for the
density-based models).

- Each warning is issued once per simulation, the first time its limit is
  exceeded, and again in the next simulation if the limit is still
  exceeded. The exception is the warning on a convergence failure, issued
  at each failure.
- The warnings on the composition of the solution (ionic strength, NaCl)
  are checked on the converged solution only.
- Without any `CALCULISTO_` keyword, none of them is issued.

| Model | Limit | Warning begins with |
|---|---|---|
| IAPWS-95 | above 1000 °C | `Temperature above the validity range of IAPWS-95` |
| IAPWS-95 | above 1000 MPa | `Pressure above the validity range of IAPWS-95` |
| IAPWS-95 | below the melting curve | `Supercooled water (T = ..., P = ...): metastable, and outside the validity range of IAPWS-95` |
| IAPWS-95 | below the saturation pressure of pure water | `Water properties are those of metastable liquid water` |
| IAPWS-95 | above the critical temperature | `Temperature above the critical temperature of water (T = ..., P = ...): there is no liquid-vapor equilibrium` |
| R8-97 dielectric | above 600 °C or 1000 MPa | `Outside the validity range of the IAPWS dielectric constant (R8-97)` |
| R8-97 dielectric | below the melting curve | `Supercooled water (T = ..., P = ...): the IAPWS dielectric constant (R8-97) only gives estimates` |
| Sverjensky et al. (2014) | outside 100–1200 °C, 1–60 kbar | `Outside the validity range of the dielectric constant of Sverjensky et al. (2014)` |
| Sverjensky et al. (2014) with HKF | always (reference state at 25 °C) | `HKF with the dielectric constant of Sverjensky et al. (2014): the Born functions of the reference state` |
| Johnson and Norton (1991) | outside 0–1000 °C, 1–5000 bar, 0.05–1.10 g/cm³ | `Outside the validity range of the dielectric constant of Johnson and Norton (1991)` |
| Uematsu and Franck (1980) | outside 0–550 °C, above 1.15 g/cm³ or about 500 MPa | `Outside the validity range of the dielectric constant of Uematsu and Franck (1980)` |
| PHREEQC's dielectric with IAPWS-95 | above 350 °C | `PHREEQC's dielectric constant of water (Bradley and Pitzer, 1979) is fitted up to 350 C` |
| HKF, aqueous species | beyond 1000 °C or 5 kbar | `HKF: aqueous species beyond 1000 C or 5 kbar` |
| HKF, charged species | water density below 0.35 g/cm³ | `HKF: density of water below 0.35 g/cm3` |
| HKF, charged species | 350–400 °C below 500 bar | `HKF: between 350 and 400 C below 500 bar` |
| HKF, neutral species | water density below 0.05 g/cm³ | `HKF: density of water below 0.05 g/cm3` |
| HKF, volumes of charged species | above 350 °C below 1000 bar | `HKF: volumes of charged species above 350 C below 1000 bar` |
| HKF, minerals and gases | above 10 kbar | `HKF: minerals and gases above 10 kbar` |
| HKF, a mineral or gas | above its Tmax | `HKF: NAME above the maximum temperature of its heat capacity coefficients` |
| Fallbacks | a reaction without HKF data is used | `HKF: some species or phases have no HKF data` |
| Fallbacks | outside 0–300 °C or above the saturation pressure | `HKF: log K of species or phases without HKF data, computed from the database's log K expressions` |
| `helgeson_nacl` | beyond 1000 °C or 5 kb | `Activity model helgeson_nacl beyond 1000 C or 5 kb` |
| `helgeson_nacl` | ionic strength above 6 mol/kgw | `Activity model helgeson_nacl at an ionic strength of` |
| `helgeson_nacl` | Na⁺ and Cl⁻ less than half of I | `Activity model helgeson_nacl: Na+ and Cl- make less than half of the ionic strength` |
| `helgeson_nacl` | Γ of the converged solution differs from its value for the composition | `Activity model helgeson_nacl: the term Gamma of the converged solution` |
| `helgeson_nacl` | convergence failure | `Activity model helgeson_nacl: the calculation did not converge` |
| B-dot tables (LLNL) | outside their temperatures | `Temperature (...) outside the range of the LLNL_AQUEOUS_MODEL_PARAMETERS tables` |

## Errors

The program stops with an error only when the input is invalid, or when a
calculation cannot be done.

Input errors:

- an unknown option or value, or a value that is not a number;
- in the HKF blocks: a wrong number of `-parameters`, data given twice or
  before the name of an entry, an entry without data, a SUPCRT92 name that
  does not exist or has no data, a species given as a phase or the reverse,
  `-supcrt` for `H2O` with another name than `H2O`, a Tmax not above
  298.15 K, `-hydration` given twice, on a phase or on `H2O`;
- a density-based dielectric model with `-eos phreeqc`;
- `helgeson_nacl` with the Pitzer or SIT models.

Errors during a calculation:

- a log K computed from HKF data, or activity coefficients from
  `helgeson_nacl`, with PHREEQC's water or dielectric model;
- `-supcrt` data whose composition or charge differs from the PHREEQC
  species' or phase's (with or without `-hydration`);
- conditions beyond IAPWS-95's liquid branch (its liquid spinodal, near the
  critical point), where no liquid water can be computed.

## PhreeqcRM

PhreeqcRM (USGS) runs PHREEQC on the cells of a transport model, in
several threads. Built with the option `PHREEQC_HKF_PHREEQCRM`
([documentation.md](documentation.md#phreeqcrm)), this project provides
PhreeqcRM with the new models: the static library `calculisto_phreeqcrm`,
installed as the CMake package `phreeqc_hkf` (target
`phreeqc_hkf::phreeqcrm`, headers in `include/phreeqc_hkf/phreeqcrm`).
Its interface is PhreeqcRM's own (version 3.9.0); the `CALCULISTO_`
keywords work as in the `phreeqc` program, the results are the program's
(within PHREEQC's convergence tolerance), and they do not depend on the
number of threads.

### An example

The brine of the README's first example, with quartz and calcite, in two
cells: one at 300 °C and 500 atm, the other at 400 °C and 1000 atm.
`CMakeLists.txt`:

```cmake
cmake_minimum_required (VERSION 3.25)
project (brine LANGUAGES CXX)
find_package (phreeqc_hkf 0.4 REQUIRED)
add_executable (brine brine.cpp)
target_link_libraries (brine PRIVATE phreeqc_hkf::phreeqcrm)
```

`brine.pqi`:

```
SOLUTION 1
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
SELECTED_OUTPUT 1
    -reset false
    -temperature true
    -pH true
    -totals Si
END
```

`brine.cpp`, run where `hkf.dat` and `brine.pqi` are:

```cpp
#include <cstdio>
#include <vector>

#include "PhreeqcRM.h"

int main ()
{
    // Two cells, computed by two threads (one without OpenMP).
    int const cells = 2;
    PhreeqcRM rm (cells, 2);
    rm.SetErrorHandlerMode (1);     // errors throw exceptions
    rm.SetSelectedOutputOn (true);
    // Every instance: the database, and the input (initial conditions and
    // selected output).
    rm.LoadDatabase ("hkf.dat");
    rm.RunFile (true, true, true, "brine.pqi");
    rm.FindComponents ();
    // Each cell starts from solution 1 and equilibrium phases 1: the first
    // two of the seven kinds of initial conditions, -1 for the others.
    std::vector <int> initial (7 * cells, -1);
    for (int i = 0; i < cells; ++i)
    {
        initial[i] = 1;
        initial[cells + i] = 1;
    }
    rm.InitialPhreeqc2Module (initial);
    // The temperature (°C) and pressure (atm) of each cell.
    rm.SetTemperature ({ 300, 400 });
    rm.SetPressure ({ 500, 1000 });
    rm.SetTimeStep (0);
    rm.RunCells ();
    // The selected output, column by column.
    std::vector <double> values;
    rm.GetSelectedOutput (values);
    for (int i = 0; i < cells; ++i)
        std::printf ("cell %d: Si %.6g mol/kgw\n", i, values[2 * cells + i]);
}
```

It prints the total silica of each cell (0.0123711 and 0.0285362 mol/kgw).
The library is built with OpenMP where the compiler has it; otherwise
PhreeqcRM computes the cells in one thread.

### Give the CALCULISTO_ settings to every worker

PhreeqcRM holds several PHREEQC instances, each with its own settings: one
worker per thread, which computes the cells, an initial instance, where
the initial conditions are defined, and a utility instance.
`LoadDatabase` gives the database's `CALCULISTO_` blocks to all of them,
but `RunFile` and `RunString` run an input only on the instances their
first three arguments select (workers, initial, utility), and
`InitialPhreeqc2Module` copies solutions, phases and the other reactants
from the initial instance to the cells, not settings.

**`CALCULISTO_` blocks in an input run on the initial instance only never
reach the workers**: they compute with the database's settings, without
an error or a warning. With `CALCULISTO_ACTIVITY_MODEL -model database` in
such an input, the example above computes with `hkf.dat`'s `helgeson_nacl`
(0.0123 mol/kgw of silica at 300 °C instead of 0.0105); only the initial
solution is computed with the input's model. To change the settings:

- write them in the database (a copy of `hkf.dat`, for example);
- or run the input that contains them on the workers too:
  `RunFile (true, true, true, file)`.

The same holds for PHREEQC's own settings, such as `SELECTED_OUTPUT`: a
worker without one gives no selected output.

### License

The library contains PHREEQC, PhreeqcRM and the extension, and is
distributed under the AGPL-3.0-or-later, like this project: a program
linked with it, if you distribute it or let others use it over a network,
must make its source available under the same license (GPLv3 code may be
combined with it, GPLv3 §13). PhreeqcRM's own terms (public domain and BSD
3-clause, `phreeqcrm/LICENSE`) require its notice with any binary
distribution: it is installed as `share/doc/phreeqc_hkf/PhreeqcRM_LICENSE`.

## Scope and limitations

- **Every use of log K follows the selected models**: the equilibria, the
  printed saturation indices, Basic functions such as `SI`, `LK_PHASE`,
  `LK_SPECIES` and `DELTA_H_PHASE`, the pe of redox couples, the parameters
  of solid solutions, and inverse modeling. The log K of
  `NAMED_EXPRESSIONS`, and of exchange and surface species, stay PHREEQC's.
- The `-add_logk` and `-add_constant` contributions of a reaction are
  ignored when its log K comes from HKF data.
- `DUMP` and the `_RAW` blocks do not save the extension's settings.
- Of PhreeqcRM, only the C++ interface is tested; the C interface is
  built, not tested; the Fortran modules, the Python interface, YAML input
  (which needs yaml-cpp) and MPI are left out. IPhreeqc is not built on
  its own.
- There are no Basic functions yet for the enthalpy, entropy, heat capacity
  or volume of reactions from the HKF data.

Open questions and planned work are listed in [TODO.md](TODO.md), and the
references in [bibliography.md](bibliography.md).
