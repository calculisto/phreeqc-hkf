# TODO

See [plan.md](plan.md) for the overall plan.

## Open questions

### 1. Which activity model do we use?

This question applies to both HKF databases (SUPCRT92 and Thermoddem). The
alternatives available in PHREEQC are:

| Model | How it is selected in PHREEQC | Notes |
|---|---|---|
| Davies | default for species without ion size parameters | simplest; limited to low ionic strength |
| Extended Debye-Hückel / WATEQ | `-gamma a b` in `SOLUTION_SPECIES` | needs an ion size (and b) per species |
| B-dot (Helgeson 1969) | `LLNL_AQUEOUS_MODEL_PARAMETERS` + `-llnl_gamma` | used with HKF; Thermoddem provides A, B and Ḃ tables (0–300 °C) and an ion size per species (`RayonIonique`). With `-use_phreeqc_dha_dhb true`, A and B are computed from the water properties (hence from IAPWS when it is selected). Ḃ is only tabulated up to 300 °C. |
| Pitzer | `PITZER` keyword | high salinity; needs its own interaction parameters, not provided by Thermoddem or SUPCRT92 |
| SIT | `SIT` keyword | needs its own interaction parameters, not provided by Thermoddem or SUPCRT92 |

To decide:

- [ ] Model to use with each database.
- [ ] Whether Ḃ must be extrapolated beyond 300 °C, or calculations above 300 °C
      must be refused or warned about.

### 2. Thermoddem entries whose ΔG and log K disagree

16 minerals have a ΔG that does not reproduce their published log K at 25 °C,
by 0.02 to 0.075 log units (see section 1.1 of
[thermoddem_fixme.md](thermoddem_fixme.md)). HKF computes log K from ΔG.
The report also lists other inconsistencies to discuss with the BRGM: Cp° of 185
aqueous species that disagrees with their HKF parameters, 112 log K polynomials
that depart from their log K points, and 20 implausible mineral Cp° values.

- [ ] Decide with the BRGM, after they have reviewed the summary below, whether
      to compute log K from ΔG or keep Thermoddem's published log K.

### 3. Redistribution of the source databases

- [ ] Check the BRGM's terms of use for redistributing
      `assets/xml_thermoddem_lvl2_no-org_10jul26.xml`, and the conditions for
      `assets/sprons92.dat`, before the repository is published.

### 4. IAPWS hook and the LLNL shortcut

`calc_rho_0`, `calc_dielectrics`, `calc_vm` and `calc_vm0` return immediately when
the database defines `LLNL_AQUEOUS_MODEL_PARAMETERS` (the B-dot setup used by
Thermoddem), unless `-use_phreeqc_dha_dhb true` is set. The LLNL activity model
takes A, B and Ḃ from tables in temperature (along the saturation curve) and log K
from fits without volumes, so it needs neither the water properties nor the
species volumes: the early returns reproduce an EQ3/6-like model without pressure
effects.

The rest of PHREEQC still reads these variables, and gets placeholder values:

| Variable | Value in LLNL mode | Consequence |
|---|---|---|
| `rho_0` | 1 g/cm³, by accident: the early return returns `OK` (= 1), which `k_temp` assigns to `rho_0` | water density fixed at 1 at every T and P |
| species volumes (`vm_tc`) | 0 | solutes take no volume: density = (1000 + solute mass per kg of water) / 1000; reaction ΔV = 0, so no pressure dependence of log K |
| `eps_r` | 78.5 (constructor constant) | surface double layer (`integrate.cpp`) uses the 25 °C value at every T |
| `DH_A`, `DH_B`, `DH_Av`, `kappa_0` | 0 | the `DH_B` terms of diffusion coefficients and specific conductance vanish (`basicsubs.cpp:343`); viscosity computed with `rho_0` = 1 |

`model.cpp:610–617` sets the activity model's A and B (`a_llnl`, `b_llnl`) from the
tables at every iteration, unless `-use_phreeqc_dha_dhb true` is set, in which case
it calls `calc_dielectrics`.

Consequences for the position of the hooks:

- after the early return: selecting IAPWS with such a database silently does
  nothing unless `-use_phreeqc_dha_dhb true` is also set; density, dielectric
  constant, volumes and pressure effects keep the placeholder values above;
- before the early return: selecting IAPWS always takes effect (`rho_0`, `eps_r`,
  `kappa_0`, `DH_Av` and the HKF volumes get physical values, so density,
  conductance, double layer and pressure effects become meaningful), while the
  activity coefficients still use the tabulated A and B unless
  `-use_phreeqc_dha_dhb true` is set, because `model.cpp` overwrites `a_llnl` and
  `b_llnl` from the tables after the hook.

Recommendation: place the hooks before the early return, in `calc_rho_0`,
`calc_dielectrics`, `calc_vm` and `calc_vm0`. The choice of A and B for B-dot stays
separate and explicit, through `-use_phreeqc_dha_dhb`.

- [ ] Accept or amend the recommendation.

### 5. Lifetime of the CALCULISTO_ settings

Decided (see "Decisions taken").

### 6. Library use (IPhreeqc, PhreeqcRM)

Only the `phreeqc` program is planned. Using the new models from other programs
(IPhreeqc, PhreeqcRM, for example in a transport code) would require the separate
IPhreeqc repository, which embeds PHREEQC's sources.

- [ ] Decide whether library use is needed, and when.

### 7. Molar volumes with HKF: keep PHREEQC's ionic-strength terms?

PHREEQC computes the molar volume of each aqueous species in solution (`calc_vm`,
`prep.cpp:5326`) as

V = V°(T, P) + ½·z²·A_v·√I / (1 + b_Av·B·√I) + bᵢ(T)·I^b₄

- V°: the standard molar volume (infinite dilution), from the SUPCRT parameters of
  `-Vm` (simplified HKF: constant ω, no ∂ω/∂P term) or from Millero's polynomial;
- ½·z²·A_v·√I: the Debye-Hückel limiting law for volumes; A_v (`DH_Av`) comes
  from the dielectric constant and the compressibility of water (from IAPWS when it
  is selected); the extended form uses `b_Av` when the database gives it;
- bᵢ·I^b₄: an empirical correction, with parameters `vmi1`…`vmi4` fitted per
  species in `phreeqc.dat`.

The last two terms are not small. For Na⁺ at 25 °C, V° = −1.52 cm³/mol and
V = +1.21 cm³/mol at I = 1 mol/kg; the pure limiting law alone would add
+0.94 cm³/mol. For 1 mol/kgw NaCl, the density is 1.0382 g/cm³ with V° only,
1.0363 with V° plus the limiting law, and 1.0361 with PHREEQC's full formula.
The ionic-strength ΔV shifts halite's log K by about −0.04 at 1000 bar (−0.03
for the limiting law alone). (Values computed with PHREEQC 3.9.0 and
`phreeqc.dat`.)

HKF only gives V°(T, P), more completely than PHREEQC's simplified formula.

What depends on the choice:

1. the solution density, `V_solutes` and the Basic `VM()` function;
2. the pressure effect on log K: PHREEQC's reaction volume ΔV includes the
   ionic-strength terms, which is how PHREEQC accounts for the pressure dependence
   of activity coefficients (through log K, tracked by `mu_terms_in_logk`). With
   HKF, log K comes from G and no longer uses ΔV.

Neither SUPCRT92 nor Thermoddem provides `vmi1`…`vmi4` or `b_Av`; the only
ionic-strength term available for them without new fitted parameters is the
Debye-Hückel limiting law, which needs only z and A_v.

Possible double counting (to be confirmed by an expert): the partial molar
volume of a species is Vᵢ = ∂μᵢ/∂P = V°ᵢ + RT·∂ln γᵢ/∂P, and the limiting-law
term ½·z²·A_v·√I is exactly RT·∂ln γᵢ/∂P for the Debye-Hückel activity
coefficient (A_v is proportional to ∂A/∂P). When the activity coefficients are
computed with A and B at the actual T and P (PHREEQC's ion-association and
Pitzer models, B-dot with `-use_phreeqc_dha_dhb true`), the ionic-strength
effect on the pressure dependence of an equilibrium is already in γ; adding the
ionic-strength terms to the ΔV correction of log K counts it a second time.
If this is right, it also applies to upstream PHREEQC, at least for the
limiting-law part (the fitted `vmi` terms may compensate). Conversely, with
tabulated A and B (B-dot without `-use_phreeqc_dha_dhb`), γ does not depend on
pressure, and dropping the ΔV terms removes that effect entirely.

Recommendation:

- volumes and density: V = V°(HKF) + ½·z²·A_v·√I, plus the `b_Av` and `vmi` terms
  whenever a database provides them;
- log K: HKF's G only, with no ionic-strength ΔV term. Non-ideality belongs to the
  activity model; when A and B are computed from IAPWS at T and P (B-dot with
  `-use_phreeqc_dha_dhb true`), the activity coefficients already depend on
  pressure, and adding the ΔV term would count that effect twice (see above).

- [ ] Get an expert opinion on the double counting.
- [ ] Accept or amend the recommendation.
- [ ] If the double counting is confirmed, report it upstream (USGS).

### 8. Pitzer's A_φ with IAPWS

When the Pitzer database defines `APHI`, PHREEQC takes A0 from that fit rather
than from the dielectric constant.

- [ ] Choose, when IAPWS is selected with a Pitzer database: keep the database's
      `APHI` fit, or compute A_φ from IAPWS (the database's interaction parameters
      were fitted with its own A_φ).

## Decisions taken

- **Lifetime of the `CALCULISTO_` settings:** they persist across simulations: a
  setting given in one simulation (or in the database file) stays in effect for all
  the following simulations of the run, until another `CALCULISTO_` block changes
  it, as for `KNOBS`. They are reset when a new database is loaded (including
  IPhreeqc's `LoadDatabase`).

- **Thermoddem entries without HKF or Cp data** (173 of 1076 aqueous species
  without HKF parameters, 73 of them also without S; 204 of 776 minerals without
  Maier-Kelley Cp; 123 minerals without S; 128 minerals and 14 of 23 gases without
  molar volume): use Thermoddem's log K polynomial, which is valid along the
  saturation curve from 0 to 300 °C. Warn when such an entry is used, and warn
  again when it is used outside 0–300 °C or away from the saturation pressure.
- **Source databases** are kept for reference in `assets/`:
  - `xml_thermoddem_lvl2_no-org_10jul26.xml`: Thermoddem V1.10 (BRGM, 10 July 2026);
  - `sprons92.dat`: the original SUPCRT92 database (last updated 15 February
    1991), from which `hkf`'s `database_supcrt92_prons.hpp` was generated.

## Things to do

- [x] Produce a summary of the missing and inconsistent Thermoddem entries:
      [thermoddem_fixme.md](thermoddem_fixme.md).
- [ ] Submit it to the BRGM.
- [ ] Report upstream (USGS) that `calc_lk_phase` (`prep.cpp:5263`) calls
      `calc_rho_0` without assigning the result, which leaves `rho_0` in kg/m³
      instead of g/cm³ (see "Side effects of the hooked functions" in `plan.md`).
      Check first with a test case that it has a visible effect.
- [ ] Complete the Thermoddem section of `plan.md` once the activity model is chosen.
- [ ] Compare our Thermoddem conversion with the one shipped with PHREEQC,
      `phreeqc3/database/PHREEQC_ThermoddemV1.10_15Dec2020.dat` (Thermoddem
      MAJ2020, converted by the BRGM's ThermoBridge 1.0.3.4): choice of master
      species, reaction writing (e⁻ versus O₂), activity model setup, and log K
      values. Note that it is built from the 2020 release, ours from the 2026 one.
- [ ] Write the validation tests (see the phases in `plan.md`):
  - [ ] non-regression: the outputs of `phreeqc3/examples` and `phreeqc3/mytest`
        stay byte-identical when no `CALCULISTO_` keyword is used;
  - [ ] IAPWS water: density, compressibility, dielectric constant, Debye-Hückel
        parameters and saturation pressure against IAPWS reference values, and
        against PHREEQC's own fit within its range; consistency of `p_sat` with
        the `H2O(g)` log K;
  - [ ] HKF: standard properties of species and log K of reactions against SUPCRT92
        reference values, with tolerances for the different water models;
  - [ ] consistency: the equilibrium, the printed saturation indices, the Basic
        `SI()` and `LK_PHASE()` functions, the solid-solution calculations and
        inverse modeling all use the same log K;
  - [ ] volumes: solution density and Basic `VM()` with HKF volumes;
  - [ ] databases: `database/hkf.dat` against SUPCRT92 for a set of reactions,
        `database/thermoddem.dat` against Thermoddem's log K points (0–300 °C, at
        the pressures given with the points);
  - [ ] warnings: each validity-range and fallback warning is issued when expected,
        and only then;
  - [ ] instances: copying, resetting and reloading the database behave as specified.
