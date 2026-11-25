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

With B-dot, the expert confirmed that A and B can be computed from the water
model at T and P (`-use_phreeqc_dha_dhb true`) instead of being taken from the
tables, which are given only along the saturation curve. When no pressure is
given in the input, the pressure must default to the saturation pressure
(1 bar below 100 °C, liquid-vapor equilibrium above). PHREEQC already does
almost this (`calc_rho_0`, `utilities.cpp:165`): a solution's default pressure
is 1 atm (1.01325 bar), raised to the saturation pressure whenever it is lower,
so the switch occurs at 100 °C. Differences with the expert's convention:
1 atm rather than 1 bar below 100 °C (a negligible effect on log K), and a
saturation pressure multiplied by the water activity (the solution's vapor
pressure rather than pure water's). With a gas phase, the gas phase sets the
pressure.

PHREEQC's shift of the saturation pressure with the water activity
(`utilities.cpp:204–207`: `p_sat = exp(11.6702 - 3816.44 / (T - 46.13)) *
ah2o_x` when `ah2o_x` ≤ 1) is Raoult's law: ideal vapor, and no Poynting
correction. In the modified version, with IAPWS selected, the expert asks for
the liquid-vapor limit of the solution to be computed from the equality of the
chemical potentials of water in the solution and in the vapor:

μ_l(T, P) + RT·ln a_w = μ_v(T, P)

with both μ from IAPWS-95, which also describes metastable liquid water below
the saturation pressure of pure water, that is in the stability domain of the
vapor. The water properties (density, dielectric constant, A and B, HKF
properties) are then calculated for metastable liquid water down to that
pressure. Raoult's law is the limit of this equation for an ideal vapor and an
incompressible liquid. As in PHREEQC, a_w comes from the previous iteration
(`ah2o_x`).

- [x] Check how far into the vapor domain IAPWS-95 gives the metastable
      liquid, and what to do beyond: at 150 °C, IAPWS-95 gives metastable liquid
      down to at least 0.2 × the saturation pressure of pure water (with an
      explicit liquid starting point; see "Implementation notes" in `plan.md`),
      and a_w = 0.9 gives 0.8957 × the pure-water saturation pressure (Raoult's
      law: 0.9). Beyond the liquid branch (the liquid spinodal, near the critical
      point), the calculation stops with an error (see "Decisions taken").

Questions for the expert, raised when starting Phase 5 (the expert expected
this issue and may have a preferred approach):

- [x] Which activity model for `hkf.dat` (SUPCRT92) and `thermoddem.dat`:
      B-dot (`LLNL_AQUEOUS_MODEL_PARAMETERS`, what Thermoddem specifies, the
      EQ3/6 tradition), with A and B from the water model at T and P
      (`-use_phreeqc_dha_dhb true`) or from the tables; or another model.
- [x] Ion sizes for `hkf.dat`: SUPCRT92 gives none. Candidates: `llnl.dat`
      (EQ3/6 data0, B-dot, many of the same species), Thermoddem's
      `RayonIonique` for the shared species, or a default by charge.
- [x] Ḃ above 300 °C (both tables stop there), and for neutral species
      (EQ3/6 uses a separate treatment, e.g. CO₂ activity coefficient).

Decided (the expert chose option B, see "Activity model of the HKF
databases" in "Decisions taken"): the activity model of Helgeson, Kirkham and
Flowers (1981), revised by Oelkers and Helgeson (1990), for NaCl-dominated
solutions.

- [x] Model to use with each database: option B for both.
- [x] Whether `database/thermoddem.dat` sets `-use_phreeqc_dha_dhb true` (A and B
      from the water model) by default: A_γ and B_γ come from the water model
      in option B.
- [x] Whether to default to 1 bar below 100 °C (the SUPCRT convention) when HKF
      is selected, rather than PHREEQC's 1 atm: no, PHREEQC's 1 atm is kept
      (see "Decisions taken").
- [x] Whether Ḃ must be extrapolated beyond 300 °C, or calculations above 300 °C
      must be refused or warned about: warned about, with the value at the
      nearest end of the table (see "Validity ranges" in `plan.md`).

### 2. Thermoddem entries whose ΔG and log K disagree

16 minerals have a ΔG that does not reproduce their published log K at 25 °C,
by 0.02 to 0.075 log units (see section 1.1 of
[thermoddem_fixme.md](thermoddem_fixme.md)). HKF computes log K from ΔG.
The report also lists other inconsistencies to discuss with the BRGM: Cp° of 185
aqueous species that disagrees with their HKF parameters, 112 log K polynomials
that depart from their log K points, and 20 implausible mineral Cp° values.

- [ ] Decide with the BRGM, after they have reviewed the summary below, whether
      to compute log K from ΔG or keep Thermoddem's published log K.
- [ ] Ask the BRGM about the unit of `Tmax`: kelvin for almost all minerals
      (848 for α-quartz, 368.54 for α-sulfur), but 8 values at or below
      300 K (ferrihydrites 100, pyrrhotites 150 to 275, phillipsites 300)
      would limit the heat capacity to room temperature or less; they may be
      in °C (section 1.5 of the report). The converter uses them as kelvin
      and leaves out those at or below 298.15 K.
- [ ] Ask the BRGM about SO₂(g) and H₂S(g): with HKF, their log K agree with
      Thermoddem's points up to 100 °C (within the 0.0057 of the 1 atm
      standard state), then depart from them (−0.44 and +0.12 at 300 °C),
      while their aqueous partners (SO₃²⁻, HS⁻) agree within 0.001 and the
      other 21 gases within 0.02. Their Maier-Kelley coefficients, or the
      data used for the points, may differ.

### 3. Redistribution of the source databases

- [ ] Check the BRGM's terms of use for redistributing
      `assets/xml_thermoddem_lvl2_no-org_10jul26.xml`, and the conditions for
      `assets/sprons92.dat`, before the repository is published. Until then,
      `assets/` and `database/thermoddem.dat` (converted from the XML file)
      are not in git; the tests that need them are skipped without them.
      Committed files that still carry data from these sources:
      `database/hkf.dat` (SUPCRT92's log K at 25 °C, for information, and
      Thermoddem's names, alkalinities and gram formula weights),
      `doc/thermoddem_fixme.md` and `doc/missing_data.md` (Thermoddem's
      entries and some of their values), and the SUPCRT92 log K embedded in
      `tests/hkf_dat.py`; and `database/thermoddem.dat` is in the history of
      `main` (added by commit aee817a2, removed later).

### 4. IAPWS hook and the LLNL shortcut

Decided (see "Decisions taken"; the analysis is in "LLNL-type databases" in
`plan.md`).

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

Possible double counting: the partial molar volume of a species is
Vᵢ = ∂μᵢ/∂P = V°ᵢ + RT·∂ln γᵢ/∂P, and the limiting-law term ½·z²·A_v·√I is
exactly RT·∂ln γᵢ/∂P for the Debye-Hückel activity coefficient (A_v is
proportional to ∂A/∂P). When the activity coefficients are computed with A and B
at the actual T and P (PHREEQC's ion-association and Pitzer models, B-dot with
`-use_phreeqc_dha_dhb true`), the ionic-strength effect on the pressure
dependence of an equilibrium is already in γ; adding the ionic-strength terms to
the ΔV correction of log K would count it a second time. Conversely, with
tabulated A and B (B-dot without `-use_phreeqc_dha_dhb`), γ does not depend on
pressure.

Expert opinion:

- With HKF, no V·dP correction of log K is needed: log K comes from G at T and
  P, and the mass action law, through the activity coefficients, accounts for
  their pressure dependence. Decided (see "Decisions taken").
- PHREEQC's current treatment computes log K along the saturation curve, so the
  pressure effect requires the V·dP correction, which in turn requires the
  ionic-strength dependence of the molar volumes, Vᵢ = V°ᵢ + RT·∂ln γᵢ/∂P.
- The question remains open for the density of concentrated solutions.
- For the density, the limiting law is sufficient in the first place; the
  additional terms (`b_Av`, `vmi1`…`vmi4`) can be kept in the equation, with
  default values of 0, in case they prove useful later. Decided (see
  "Decisions taken").
- With B-dot and tabulated A and B (no pressure dependence of the activity
  coefficients): no ionic-strength ΔV term in log K, since there is no pressure
  effect to account for; and since ∂ln γᵢ/∂P cannot be calculated, the
  ionic-strength terms are not used for the density either. Decided (see
  "Decisions taken").

Double counting in upstream PHREEQC: confirmed by the expert. In PHREEQC, the
activity coefficients also depend on pressure (`k_temp` calls
`calc_dielectrics` at the actual pressure, `prep.cpp:5492`, so `DH_A` and `DH_B`
are pressure-dependent). The expert's derivation, for a reaction with
stoichiometric coefficients νᵢ (P° = 1 atm):

ΔG_R = Σ νᵢ·[μ°ᵢ(T, P) + RT·ln aᵢ]
     = Σ νᵢ·[μ°ᵢ(T, P°) + ∫ V°ᵢ dP + RT·ln γᵢ + RT·ln mᵢ]
     = Σ νᵢ·[μ°ᵢ(T, P°) + ∫ (V°ᵢ + RT·∂ln γᵢ/∂P) dP + RT·ln mᵢ]

(the integrals from P° to P; strictly, RT·ln γᵢ(P) = RT·ln γᵢ(P°) +
∫ RT·∂ln γᵢ/∂P dP, and only this pressure-dependent part is concerned). The
first three terms are −RT·ln 10·log K(T, P, I), the log K that PHREEQC
computes with the ionic-strength volumes Vᵢ = V°ᵢ + RT·∂ln γᵢ/∂P. That log K
must then be combined with molalities (or with γᵢ at P°), but PHREEQC applies
the mass action law with activities, whose γᵢ are evaluated at P: the
pressure dependence of γᵢ is counted twice.

The expert suggests that PHREEQC's authors may see these additional terms as a
convenient way to introduce fitting coefficients into the mass action
equations. Indeed, the `vmi` parameters were fitted to measured densities and
solubilities (Appelo et al. 2014), so they may partly absorb the double
counting: PHREEQC's treatment is then empirically consistent rather than
thermodynamically so. This does not affect our HKF models, which have no
ionic-strength ΔV term in log K.

- [x] Clarify with the expert whether upstream PHREEQC counts the pressure
      dependence of the activity coefficients twice: yes.
- [ ] Decide whether to report it upstream (USGS), and how (an issue on
      `phreeqc-dev/phreeqc3`, or a message to the authors).

### 8. Pitzer's A_φ with IAPWS

Decided (see "Decisions taken").

### 9. Saturation pressure of solutions near the critical point

Found with example 2 (`examples/02_geothermal_brine`). The saturation pressure
of a solution is computed with the properties of pure water at that pressure
(equality of chemical potentials, see question 1). Close to the critical
point, the liquid spinodal of pure water comes close to its saturation
pressure (0.83 × p_sat at 350 °C, 0.94 at 360 °C, 0.99 at 370 °C), and the
saturation pressure of moderately saline solutions falls beyond it: at
360 °C, from a water activity of about 0.97 (about 0.8 mol/kgw NaCl). The
calculation then stops with an error, as decided ("Decisions taken"), although
such a brine is a stable liquid: the approximation of the solvent by pure
water at the pressure of the solution breaks down there.

- [ ] Decide whether to keep the error, or to fall back (with a warning) to
      another rule near the critical point, for example the saturation
      pressure of pure water or Raoult's law.

### 10. PHREEQC's species properties near the critical point

Also found with example 2. Approaching the critical point, the
compressibility of water increases sharply, and with it the Debye-Hückel
limiting slope of the volumes and PHREEQC's molar volumes of ions (about
−1400 cm³/mol for Cl⁻ at 350 °C with IAPWS-95). PHREEQC's pressure correction
of log K then exceeds a log unit, and the speciation becomes meaningless above
about 330 °C, with either water model (more so with IAPWS-95, whose
compressibility is the more accurate).

- [ ] Decide whether to warn when PHREEQC's species properties (log K
      expressions and volume model) are used close to the critical point with
      IAPWS-95, until HKF (Phase 3) provides consistent log K there.

### 11. Phase transitions crossed back by compression (HKF minerals)

Found while checking `hkf` against SUPCRT92 (`doc/models.md` in `hkf`,
"Transitions crossed back by compression"). For quartz, ferrosilite and
enstatite, whose transition temperature depends on pressure, Johnson et al.
(1992, eqs. 78–80) and SUPCRT92's code (`pttrms`, `reac92d.f`) differ above
the 1-bar transition temperature when pressure brings back the
low-temperature phase. The analysis in `hkf` shows that G from the paper is
the consistent one (the code's G jumps across the phase boundary), S from the
code is, and neither H is. `hkf` follows SUPCRT92's code for now. Effect: up
to 43 cal/mol in G (0.01 in log K) for quartz at 700 °C, 4850 bar; 290 cal/mol
in H.

- [ ] Ask the expert: keep SUPCRT92's results (reproducibility), or switch to
      the consistent form (G from eq. 78, S from the code, H corrected)?

### 12. HKF outside SUPCRT92's range of validity

SUPCRT92 doesn't report the properties of aqueous species outside the range
of its equations (`blanks`, `rep92d.f`): for charged species, none where the
density of water is below 0.35 g/cm³, nor where P < 500 bar and
350 < T < 400 °C, and only G where P < 1000 bar and T > 350 °C; for neutral
species, none below 0.05 g/cm³. It also sets the g-function to 0 above
1000 °C or 5000 bar. `hkf` computes everywhere and flags nothing: the client
applies the limits. Our principle is to warn, never refuse ("Validity
ranges" in `plan.md`).

Decided (see "Decisions taken", "Validity warnings of HKF").

Note on expected differences with SUPCRT92: the water models differ (IAPWS-95
and R8-97 against Haar-Gallagher-Kell and Johnson-Norton). End to end, log K
of single species differ by up to 0.1–0.3 below 400 °C (worst: PO4-3),
up to 1.7 between 400 and 600 °C and 4.7 up to 1000 °C at low density;
common ions differ much less. The Phase 3 tests against SUPCRT92 use
tolerances that depend on the conditions, or compare the HKF equations with
`hkf` directly.

## Decisions taken

- **Lifetime of the `CALCULISTO_` settings:** they persist across simulations: a
  setting given in one simulation (or in the database file) stays in effect for all
  the following simulations of the run, until another `CALCULISTO_` block changes
  it, as for `KNOBS`. They are reset when a new database is loaded (including
  IPhreeqc's `LoadDatabase`).
- **Position of the hooks relative to the LLNL shortcut** (confirmed by an
  expert): the hooks in `calc_rho_0`, `calc_dielectrics`, `calc_vm` and
  `calc_vm0` are placed before the early return taken with
  `LLNL_AQUEOUS_MODEL_PARAMETERS` databases. Selecting IAPWS or HKF therefore
  always takes effect, also with the B-dot setup used by Thermoddem: water
  density, compressibility, dielectric constant and Debye-Hückel parameters
  get physical values instead of PHREEQC's placeholders, and so do the
  volumes of the species with HKF data (the `calc_vm` and `calc_vm0` hooks
  act only when HKF data are present; the other species keep PHREEQC's
  volume of 0). The A
  and B of the B-dot activity coefficients still come from the database's tables
  unless `-use_phreeqc_dha_dhb true` is set: that choice stays separate and
  explicit. Without any `CALCULISTO_` keyword, the early returns are unchanged.
  The expert also confirmed that nothing in the LLNL / EQ3/6 tradition requires
  the water properties to stay "switched off" when a water model is explicitly
  chosen: the calculated water properties can be used.
- **Log K with HKF** (confirmed by an expert): log K comes from the HKF Gibbs
  energies at T and P only, with no V·dP correction and no ionic-strength ΔV
  term; the pressure dependence of the activity coefficients is accounted for by
  the activity model, through the mass action law.
- **Validity ranges:** users may calculate outside the validity range of any
  model; every time a calculation leaves the range of a model in use, a warning
  is issued (once per model, limit and simulation, with the conditions reached).
  Errors are kept only for calculations that cannot be done at all, such as
  liquid water beyond IAPWS-95's liquid spinodal. PHREEQC's error outside the
  B-dot table's temperatures becomes a warning when the extension is active
  (see "Validity ranges" in `plan.md`). Entering a metastable region
  (metastable liquid water below the saturation pressure of pure water) is
  also reported by a warning, at the same frequency, which says that the
  water properties are those of metastable liquid water.
- **Pitzer's A_φ with IAPWS:** when the Pitzer database defines `APHI`, A0
  keeps coming from that fit, since the database's interaction parameters were
  fitted with it; otherwise A0 is computed from the selected water model, as
  PHREEQC does from its own.
- **Log K of `H2O(g)` with IAPWS:** when IAPWS is selected, the log K of the
  `H2O(g)` phase is computed from IAPWS through the log K hook, whatever the
  database gives, so that PHREEQC's equilibrium vapor pressure agrees with the
  IAPWS saturation pressure.
- **Beyond the metastable liquid:** if the saturation pressure of the solution
  falls where IAPWS-95 has no liquid branch (beyond the liquid spinodal, near
  the critical point), the calculation stops with an error.
- **Combinations of `-eos` and `-dielectric`:** `phreeqc` or `iapws95` for the
  equation of state; `phreeqc`, `iapws` (the IAPWS R8-97 release),
  `sverjensky_2014`, `johnson_norton_1991` or `uematsu_franck_1980` for the
  dielectric constant. The
  dielectric model follows the equation of state unless it is given
  explicitly: `-eos iapws95` selects `-dielectric iapws`, `-eos phreeqc`
  selects `-dielectric phreeqc`. With `-eos iapws95`, every dielectric model
  is allowed; another one than the default, such as PHREEQC's dielectric
  constant, must be requested with `-dielectric`. It is kept as a diagnostic
  (the effect of the equation of state alone) and for databases whose
  activity parameters were fitted with PHREEQC's dielectric constant. With
  `-eos phreeqc`, only `-dielectric phreeqc` is allowed (input error
  otherwise): the density-based models with PHREEQC's density were allowed in
  Phase 2, then removed, since PHREEQC's density is held at its 350 °C value
  above 350 °C, the saturation pressure stayed PHREEQC's, the dielectric
  models were fitted with other densities, and `-eos iapws95` gives nearly
  the same result within PHREEQC's range. The value `iapws` was preferred to
  `r8_97` (the release's code) for readability, and to `iapws97`, which would
  be confused with IAPWS-IF97.
- **Molar volumes with HKF** (confirmed by an expert): V = V°(HKF) +
  ½·z²·A_v·√I, keeping PHREEQC's additional terms (the extended form with `b_Av`
  and the `vmi1`…`vmi4` terms) in the equation, with default values of 0 when the
  database does not provide them, which reduces it to the limiting law. No
  fitting of these parameters is planned for the HKF databases. Exception: with
  B-dot and tabulated A and B (an `LLNL_AQUEOUS_MODEL_PARAMETERS` database
  without `-use_phreeqc_dha_dhb true`), the activity coefficients do not depend
  on pressure, so ∂ln γᵢ/∂P = 0 and V = V°(HKF) alone. These volumes give the
  solution density, `V_solutes` and the Basic `VM()` function; they do not enter
  log K.
- **Dielectric constant used by HKF:** the one selected by `-dielectric`
  (`iapws`, `sverjensky_2014`, `johnson_norton_1991` or
  `uematsu_franck_1980`), so that HKF's Born functions
  and PHREEQC's Debye-Hückel parameters describe the same water. Rejected
  alternative: always R8-97 (what `hkf::iapws_eos_t` did), with a warning
  when `-dielectric` differs. `hkf` provides the three models with the
  derivatives the Born functions need (ε, ∂ε/∂ρ, ∂ε/∂T and their second
  derivatives); `iapws_eos_t` takes the choice of model in its constructor
  (`hkf::dielectric_model_t`, done before Phase 3).
  `-dielectric phreeqc` (allowed with `-eos iapws95`) is a fit in T and P
  only, without the second derivatives the Born functions need: HKF with it is
  an error, as with `-eos phreeqc` below.
- **HKF requires IAPWS-95:** computing a log K with HKF data while `-eos
  phreeqc` is selected is an error. HKF's water properties (Gibbs energy of
  water, Born functions, g-function) come from IAPWS-95; using them next to
  PHREEQC's density, A and B would mix two water models in one calculation.
  The error is raised when a log K is computed, not when the HKF data are read,
  since the settings may change between simulations. The HKF databases
  (`hkf.dat`, `thermoddem.dat`) select `-eos iapws95` themselves, in a
  `CALCULISTO_WATER_MODEL` block.
- **Pressure below 100 °C with HKF:** PHREEQC's default is kept: 1 atm, raised
  to the saturation pressure of the solution when it is lower. SUPCRT92's
  convention is 1 bar; the difference (0.013 bar) changes log K by less than
  10⁻³, and keeping PHREEQC's convention avoids a pressure that would depend
  on the selected species model. Comparisons with SUPCRT92 values at 1 bar
  are made at 1 bar (`-pressure 0.986923` in PHREEQC inputs, or directly with
  `hkf`).
- **Input for the Phase 3 tests:** `database/hkf.dat` is only written in
  Phase 5, so the Phase 3 tests use `phreeqc.dat`'s reactions with
  `CALCULISTO_HKF_SPECIES` and `CALCULISTO_HKF_PHASES` blocks taking their data
  from SUPCRT92 (`-supcrt`). A reaction for which any species lacks HKF data
  keeps PHREEQC's log K (see "Patches to PHREEQC" in `plan.md`).
- **Units of the HKF data given inline** (`-parameters`): an option `-units`
  in `CALCULISTO_HKF_SPECIES` and `CALCULISTO_HKF_PHASES`, with two values:
  `si` (the default: plain SI, without scale factors) and `supcrt92`
  (SUPCRT92's printed values: calorie, bar, cm³, with its scale factors).
  Users familiar with SUPCRT92 can copy its values, but SI is the default, to
  steer users towards it. The Thermoddem converter writes SI; `hkf.dat` takes
  all its data from `-supcrt` and needs no units. SUPCRT92's source code (`sup92d.f`, `reac92d.f`)
  confirms its units, which are not CGS (whose energy unit is the erg), and
  its scale factors. The option applies to the entries that follow it, and
  goes back to `si` in each block, so that a database's choice does not
  carry over into the user's blocks.

- **Activity model of the HKF databases** (question 1, option B, chosen by
  the expert): the model of Helgeson, Kirkham and Flowers (1981), revised
  with the equations of Tanger and Helgeson (1988) by Oelkers and Helgeson
  (1990, appendix B):
  log γⱼ = −A_γ zⱼ² √Ī / (1 + å B_γ √Ī) + Γ_γ + b_γ Ī for charged species,
  with A_γ and B_γ from the water model; b_γ of NaCl at T and P from their
  eq. B-12 (Born functions of the selected water model); å = rₑ(Na⁺) +
  rₑ(Cl⁻) at T and P (rₑ = rₑ,ref + |z| g, 3.72 Å at 25 °C);
  Γ_γ = −log(1 + 0.0180153 m*). Neutral species: γ = 1 apart from Γ_γ
  (to be refined if needed). For NaCl-dominated solutions only; more complex
  brines are future work (see "Things to do"). Chosen over B-dot with
  Thermoddem's and data0's Ḃ table, which stops at 300 °C, ignores pressure,
  and needs an ion size per species that SUPCRT92 does not give.
  Corrections to the paper, established by reproducing its Table A-2 (rms
  0.0012 up to 300 °C and 5 kb with IAPWS-95 and Johnson and Norton's
  dielectric constant): eq. B-13 must read b_γ = −b_G / (2(2.303)RT), as
  eqs. C-14 to C-17 of Helgeson et al. (1981) imply; in Table A-1, â₄ is
  2.0302 × 10⁴ (the factor 10⁴ is missing), the value given as b_G at
  25 °C, 1 bar (0.064) is b_γ there, and the consistent b_S is
  2.162 cal kg mol⁻² K⁻¹, from b_H = 470 cal kg mol⁻² (Helgeson et al.,
  1981, Table 9) and b_G = b_H − T b_S (eq. B-11), not −22.0.

- **Dielectric model of the HKF databases:** R8-97 (`iapws`), the default
  with `-eos iapws95`, everywhere: `hkf.dat` and `thermoddem.dat` select
  `-eos iapws95` and the activity model, not the dielectric model. Reason:
  a user who adds the new models one at a time (the planned tutorials:
  IAPWS water, then HKF data inline, then the activity model, then a
  standalone database) must see one change per step; and a
  `CALCULISTO_WATER_MODEL` block with `-eos iapws95` alone resets the
  dielectric model to its default, so a database default other than the
  global one would be undone silently by such a block. The HKF parameters
  of SUPCRT92 were fitted with SUPCRT92's dielectric constant (Johnson and
  Norton, 1991): `hkf.dat`'s header says that `-dielectric
  johnson_norton_1991` reproduces SUPCRT92's log K, a tutorial step shows
  the difference, and the validation of `hkf.dat` against SUPCRT92 selects
  it explicitly. Thermoddem's published log K, on the other hand, were
  computed with R8-97: with it, `thermoddem.dat` reproduces them within
  0.015 for 99 % of the entries up to 250 °C (median 0.0006), against 0.075
  at 200 °C and 0.43 at 300 °C with Johnson and Norton's.
  Measured with SUPCRT92's data (R8-97 minus Johnson-Norton): below 200 °C,
  at most 0.02 (calcite); at the saturation pressure at 300 °C, −0.04
  (Kw), −0.10 (calcite); at 400 °C, 500 atm, −0.10 and −0.26; at 600 °C,
  2000 atm, −0.19 and −0.51; neutral species (quartz) at most 0.014.
- **Conventions of `hkf.dat`** (the expert's advice, November 2026): the
  master species and names of `thermoddem.dat` where SUPCRT92 has the
  species (`H4SiO4` from `SiO2,aq` with `-hydration 2`, `HCO3-`, `Calcite`,
  `CO2(g)`), SUPCRT92's own species for the other elements, so that an
  input works with both databases. SUPCRT92's organic species (Shock and
  Helgeson, 1990, about 70) are left out for now (see "Things to do"). The
  data are SUPCRT92's (`sprons92.dat`), validated against SUPCRT92 itself;
  later compilations (slop98, slop07, slop16) are a possible extension.
- **Gas binary parameters** (the expert's advice, November 2026): the
  Peng-Robinson binary interaction parameters k_ij (`GAS_BINARY_PARAMETERS`),
  which neither SUPCRT92 nor Thermoddem gives, are those of `phreeqc.dat`
  (fitted for PHREEQC's example 22: H2O with CO2 0.19, H2S 0.19, CH4 0.49,
  N2 0.49, H2 −0.5) in `hkf.dat` and `thermoddem.dat`, for the pairs of
  gases they have (`tools/databases/gas_binary_parameters.py`). Without
  them, mixtures of H2O with these gases at high pressure were computed with
  k_ij = 0. Rejected: leaving them out (less accurate mixtures), or other
  published values (none recommended).
- **Pressure limit of fixed-volume gas phases** (November 2026): PHREEQC's
  1500 atm limit (`MAX_P_NONLLNL`) becomes 6 GPa with an equation of state
  for water other than PHREEQC's: the project targets deep crustal fluids,
  and will include the DEW model (to 6 GPa). The limit is only a guard
  against runaway iterations; validity is left to the models' warnings. See
  "Pressure limit" in `plan.md`. Rejected: removing the limit (the
  iterations then reach pressures where the dielectric constant is
  meaningless, and the run stops with an error instead of the limit), or a
  limit per dielectric model (a validity limit in disguise).
- **Reference values of water with HKF:** per database, given by the entry
  `H2O` of `CALCULISTO_HKF_SPECIES`: `-supcrt H2O` for SUPCRT92's convention
  (Helgeson and Kirkham's triple-point values applied to IAPWS-95's enthalpy
  and entropy), or `-parameters G H S` at 25 °C, 1 bar (G and S are used, H
  is not); CODATA's (Cox et al.,
  1989) by default. Found while testing Phase 3: `hkf`'s water is CODATA's,
  9.2 cal/mol above SUPCRT92's in G at 25 °C, which shifted log K by 0.0067
  per H₂O with SUPCRT92's data (Kw −13.988 instead of −13.995). SUPCRT92's
  species data were fitted with its values, Thermoddem's with CODATA's.
  Rejected alternatives: always SUPCRT92's (Thermoddem would be off), or
  keeping CODATA's (SUPCRT92's data would be off).
- **Standard state of gases with HKF:** 1 atm, the unit of PHREEQC's partial
  pressures, as for `H2O(g)` with IAPWS: SUPCRT92's Gibbs energy (1 bar) +
  RT·ln(1.01325), +0.0057 in log K. The electron keeps SUPCRT92's convention
  (the hydrogen electrode with H₂ at 1 bar).

- **Validity warnings of HKF** (question 12): the reasons for SUPCRT92's limits
  (Johnson et al., 1992, pp. 905–906 and 920–921) decide which ones still
  apply with IAPWS water:
  - the g function of charged species (Shock et al., 1992) was fitted to
    values retrieved from supercritical dissociation constants of NaCl, which
    exist only for densities ≥ 0.35 g/cm³: still applies (`hkf` uses the same
    g);
  - near the critical point, the uncertainties of g's derivatives are too
    large: SUPCRT92 computes nothing for charged species between 350 and
    400 °C below 500 bar, and only G below 1000 bar above 350 °C: still
    applies (same g). The second region concerns the derivative properties
    only (V, H, S, Cp), so not log K; for the volumes, a warning is issued
    (`hkf_volume`, Phase 4);
  - 0.05–1.10 g/cm³ for neutral species, 1000 °C and 5 kbar: the range of
    Johnson and Norton's (1991) dielectric constant, which we replaced (each
    dielectric model has its own warning). 1000 °C and 5 kbar remain as the
    range of the data the species' parameters were fitted to; below
    0.05 g/cm³, the continuum picture of the solvent fails as well;
  - minerals and gases: no limit in SUPCRT92, but extrapolations beyond
    10 kbar and beyond the maximum temperature of the Maier-Kelley
    coefficients (Helgeson et al., 1978).
  Underlying all of these, the Born model treats water as a continuous
  dielectric, which fails at low density, and near the critical point the
  compressibility, and with it the volumes and heat capacities of ions,
  diverge.
  Warnings for log K, once per simulation (`extension.cpp`, `check_hkf`):
  charged species below 0.35 g/cm³, and between 350 and 400 °C below
  500 bar; neutral species below 0.05 g/cm³; aqueous species beyond 1000 °C
  or 5 kbar; minerals and gases above 10 kbar, and each phase above its
  maximum temperature. Warning for volumes (`hkf_volume`): charged species
  above 350 °C below 1000 bar. SUPCRT92's g = 0 above 1000 °C or 5000 bar, where
  Shock et al.'s coefficients stop, is not followed: `hkf`'s g stays
  continuous, with the warning.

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
- [ ] The Deep Earth Water model (DEW, Sverjensky et al., 2014), for fluids
      up to 6 GPa and 1200 °C: its dielectric constant is implemented
      (`-dielectric sverjensky_2014`); the species parameters refitted for it
      are needed, as a database. Above 5 kbar, SUPCRT92's data are
      extrapolated, and do not hold: against the quartz solubilities of
      Manning (1994), example 5, they are within 10 % at 5 kbar, but 2.6
      times too high at 10 kbar and 14 times at 20 kbar (500 °C). The
      dielectric constant of Sverjensky et al. alone does not help (about
      10 % more silica everywhere); DEW also refits aqueous silica (monomer
      and dimer, on Manning's solubilities and Mysen's, 2010, speciation).
      Example 5 is its test.
- [ ] Species without HKF data defined from a species that has some (found
      with `phreeqc.dat`'s CO₂ dimer, `2 CO2 = (CO2)2`, in example 4): PHREEQC
      rewrites the reaction in terms of the master species, so the fallback
      log K includes the database's log K of the species with HKF data
      (CO₂(aq)), which itself gets HKF's: the dimer is shifted by twice the
      difference (with SUPCRT92's data and `phreeqc.dat` at 100 °C and
      700 atm, 0.46 mol/kgw of dimer instead of 0.17, and 47 % more CO₂
      dissolved). Consider computing such log K from the reaction as written
      in the database (the dimerization constant) plus the HKF log K of its
      species, or at least naming this case in the warning.
- [ ] PHREEQC's default pe (4) is far too oxidizing at high temperature with
      HKF: with SUPCRT92's log K of O₂ (−38.0 at 300 °C, against −51.3 for
      `phreeqc.dat`'s fit, which levels off above 250 °C), pe 4 at pH 7 means
      about 10⁶ mol/kgw of O₂, and an initial solution without `pe` or a
      redox couple does not converge above about 250 °C with `hkf.dat`.
      Documented in the user guide; consider a warning. The same bad start
      affects reaction steps: unless `INCREMENTAL_REACTIONS` is true, each
      step starts from the initial solution's pH and pe, and with
      `helgeson_nacl` pure water heated by steps fails from 740 °C at 5 kb
      (a warning now explains it and gives the remedy; see "Activity model"
      in `plan.md`). The user guide recommends incremental steps, or SAVE
      and USE, for such paths.
- [ ] Report upstream (USGS) that `calc_lk_phase` (`prep.cpp:5263`) calls
      `calc_rho_0` without assigning the result, which leaves `rho_0` in kg/m³
      instead of g/cm³ (see "Side effects of the hooked functions" in `plan.md`).
      Check first with a test case that it has a visible effect.
- [ ] Report upstream (USGS): in `SOLID_SOLUTIONS`, `-temp` and `-tempc` add
      298.15 instead of 273.15 to the temperature (`read.cpp`,
      `read_solid_solutions`, `Set_tk(dummy + 298.15)`): `-temp 80` gives
      378.15 K, as the printed description of the solid solution shows.
      `-tempk` is right.
- [ ] Report upstream (USGS) two memory issues found by AddressSanitizer while
      testing the extension's lifetime: `clean_up` (`structures.cpp`) deletes
      `user_print` without resetting the pointer, so a second `clean_up` (for
      example by the destructor) deletes it again unless the instance has been
      reinitialized; and `InternalCopy` (`Phreeqc.cpp`) overwrites the
      `user_print` allocated by `initialize` with a copy, which leaks it (copy
      constructor and `operator=`).
- [x] The dielectric constant of Sverjensky et al. (2014) should not be used
      outside its range of validity. The authors say so explicitly (p. 131,
      just after eq. 8): the equation "is completely empirical and should only
      be used between 100 and 1200 °C when the pressure is at least 1.0 kb";
      no extrapolation was made below 1 kb or above 60 kb. Decided: a warning
      only, following the rule "warn, never refuse" ("Validity ranges" in
      `plan.md`), which says that the authors state explicitly that the model
      should not be used there (`extension.cpp`, `check_dielectric`; tested in
      `tests/water.cpp`). With HKF, the reference Born functions of aqueous
      species are always evaluated at 25 °C, 1 bar, outside that range (see
      `doc/models.md` in `hkf`), whatever the conditions of the calculation:
      a second warning says so, once per simulation, when a log K is
      computed with HKF data and this model (`check_hkf`; tested in
      `tests/hkf_logk.cpp`).
- [x] HKF databases we provide (`hkf.dat`, `thermoddem.dat`, Phase 5): check
      which data are missing (species and phases without HKF or Maier-Kelley
      data, which keep a log K polynomial or PHREEQC's log K, and their
      volumes), and how important they are for typical uses (major species,
      common minerals and gases), to decide what must be completed.
      Done: [missing_data.md](missing_data.md) (`make -C tools/databases`),
      with phreeqc.dat's species and phases as those of typical uses.
      Findings:
  - `hkf.dat` has HKF data for all its entries, but SUPCRT92 (1991) lacks
    most of the complexes typical uses need: of phreeqc.dat's 232 aqueous
    species, 69 are in `hkf.dat` and 163 are absent, among them all the
    hydroxide complexes but AlOH⁺² (`Al(OH)4-`, without which aluminosilicates
    cannot be computed at neutral and alkaline pH; `Fe(OH)x`, `CaOH+`,
    `MgOH+`), the sulfate and carbonate ion pairs of Mg and Na (`MgSO4`,
    `NaSO4-`, `NaHCO3`) and the phosphate complexes; of its 70 phases, 28
    are absent (gypsum, goethite, ferrihydrite, the Na and Mg sulfates,
    apatite, the Mn oxides, montmorillonite, illite). `hkf.dat` suits
    simple systems (silica, carbonates, NaCl brines, quartz-feldspar-mica
    assemblages in acid fluids); a later compilation is needed for general
    use (see the item on slop files below).
  - `thermoddem.dat`: 862 of its 1036 aqueous species and 588 of its 797
    phases get their log K from HKF or Maier-Kelley data. Of phreeqc.dat's
    entries, 138 aqueous species and 53 phases do; 49 species and 13 phases
    are absent (mostly complexes phreeqc.dat has and Thermoddem does not:
    `CaHSO4+`, `Mg(SO4)2-2`, `KHCO3`, ...; witherite, the Mn oxides,
    montmorillonite, illite); the others keep Thermoddem's polynomial,
    valid to 300 °C only. The important ones: `CaSO4` (the main complex of
    Ca in sulfate waters and brines), the carbonate and sulfate complexes of
    Fe(II) (`FeCO3`, `FeHCO3+`, `FeSO4`), `SrSO4`, all the phosphate
    complexes, and the carbonate and sulfate complexes of Cu, Zn, Cd and
    Pb; mackinawite, vivianite, melanterite. Section 3 of the report lists
    them by element.
- [ ] Ask the BRGM whether HKF parameters exist, or can be estimated (with
      the correlations of Shock and Helgeson, 1988, and Sverjensky et al.,
      1997, as in the slop files), for Thermoddem's important entries
      without them (see above: `CaSO4`, the Fe(II) and Sr complexes, the
      phosphate complexes).
- [x] `-dielectric uematsu_1980` was Johnson and Norton (1991), not Uematsu and
      Franck (1980): `hkf`'s model used the coefficients of Johnson et al.
      (1992, Table 1), "modified from Johnson and Norton (1991)", that is,
      SUPCRT92's dielectric constant (see "Findings" in `bibliography.md`).
  - [x] Renamed `johnson_norton_1991` (in `hkf` too). Its validity range is Johnson and Norton's
        (0-1000 °C, 1-5000 bar, 0.05-1.10 g/cm³). `hkf`'s comment on the
        range of Sverjensky et al. (2014) corrected (1 kb, not 0.1 kbar).
  - [x] Uematsu and Franck's (1980) original formulation added as
        `uematsu_franck_1980` (coefficients from the paper's Table 3 and the
        release, checked against the release's table to 0.3 % up to
        100 MPa).
  - [x] `hkf`'s Johnson and Norton coefficient a₄ corrected: 19.55210925
        instead of 19.55210915 (Johnson et al., 1992, Table 1, and
        SUPCRT92's `h2o92d.for`); negligible effect.
- [ ] Activity model for more complex brines (future work; the HKF activity
      model is limited to NaCl-dominated solutions for now). Options, by
      increasing originality:
  - the mixture formulation of Helgeson, Kirkham and Flowers (1981): b_γ
    of the solution as a sum over the electrolytes weighted by their
    ionic-strength fractions (eq. A-1 of Oelkers and Helgeson, 1990), with
    the extended-term parameters of HKF IV for KCl, CaCl₂, MgCl₂, NaOH…
    (to 600 °C and 5 kb). Published, but those parameters belong to the
    original 1981 equations; only NaCl's were recomputed with the revised
    ones (Oelkers and Helgeson, 1990): mixing both versions needs care;
  - recomputing the other electrolytes' parameters with the revised
    equations, as Oelkers and Helgeson did for NaCl: regression of
    experimental data, that is, research (ask the expert);
  - Pitzer's model, available in PHREEQC, for complex brines at lower
    temperature (≤ 250-300 °C); it needs its own interaction parameters,
    which neither SUPCRT92 nor Thermoddem provides.
- [ ] `hkf.dat`: SUPCRT92's organic species (Shock and Helgeson, 1990),
      left out of the first version. To include them, decouple them from
      carbon's redox chemistry with pseudo-elements, as `llnl.dat` does
      (otherwise they are in redox equilibrium with carbonate at the pe of
      the solution).
- [ ] `hkf.dat`: consider a later compilation of HKF data (slop98, slop07,
      slop16: more species, notably metal complexes, and revised
      parameters), once the first version is validated against SUPCRT92.
      Needed for general use (see the findings of `missing_data.md` above:
      SUPCRT92 lacks the hydroxide complexes, `Al(OH)4-` first, and the
      major ion pairs). Ask the expert which compilation to use.
- [ ] New Basic functions for H, S, Cp and V of species and reactions from
      the HKF data (Phase 6 of `plan.md`, skipped for now): they need a
      patch to PHREEQC's Basic interpreter (`PBasic`), the only larger
      change to PHREEQC.
- [x] Tutorials: step-by-step guides that show users what the extension
      brings, one feature at a time: IAPWS water against PHREEQC's fits, the
      dielectric models, HKF log K at high temperature and pressure (with
      SUPCRT92's data, then inline data), the reference values of water, the
      validity warnings, and the standalone databases. Each step runs as is
      and compares with PHREEQC's original results. After the phases, with
      the documentation (Phase 7).
      Done: `tutorials/` (Phase 7), seven steps on one calculation (a NaCl
      brine with calcite and quartz, 25–400 °C at 500 atm), each compared
      with the previous one, with the warnings of each run.
- [x] Examples (`examples/`): add example 5 (quartz solubility at high
      temperature and pressure, compared with Manning, 1994) once HKF is
      available, and the HKF variants of examples 1 to 4.
      Done (Phase 7).
- [ ] Examples: find published data for the examples that lack them, to
      replace synthetic inputs and to compare with measurements: a published
      geothermal fluid analysis for example 2 (its brine is synthetic), and
      measured water contents of compressed CO₂ for example 4 (for example
      those compiled by Spycher et al., 2003). After all the phases are done.
- [x] Complete the Thermoddem section of `plan.md` once the activity model is chosen.
      Done: activity model, dielectric model, reactions with O₂ kept,
      `-analytic` for every entry.
- [x] `hkf`: checked against SUPCRT92 (its source code and its output on all
      its species) and fixed during Phase 3; see `doc/models.md` in `hkf` for
      the models, the comparison and the remaining differences:
  - minerals: the heat capacity was not integrated beyond Tmax (aragonite
    off by 7.9 kcal/mol at 1000 °C), and the segments and transition terms
    across phase transitions were wrong (albite, 26 kcal/mol at 900 °C);
    all 133 minerals with data now agree within 1 cal/mol;
  - aqueous species: the a3/a4 term of H was wrong (up to 17 kcal/mol; G and
    log K were not affected); the reference Born terms Z and Y at 25 °C,
    1 bar were SUPCRT92's constants (Johnson-Norton dielectric constant)
    whatever the water model, so that G ≠ ΔG°f at 25 °C, 1 bar (up to
    15 cal/mol with R8-97, 280 cal/mol with Sverjensky et al., 2014): they
    now come from the selected dielectric model;
  - SUPCRT92's missing a1–a4 markers (`HNO3,aq`) are now recognised by
    `get_aqueous_species`, which replaces them by 0 as SUPCRT92 does; the
    extension still rejects such species (`hkf_data.cpp`, raw data);
  - not relevant to us: SUPCRT92 computes STEAM (`H2O,g`) from its own water
    equation of state above 99.63 °C, hkf from its Maier-Kelley coefficients.
- [ ] `hkf`: the Gibbs energy of water of `iapws_eos_t` is anchored on CODATA's
      values (G = −237.140 kJ/mol at 25 °C), while SUPCRT92's data, built
      into `hkf`, were fitted with −56687 cal/mol (9.2 cal/mol lower). The
      extension doesn't use it (it computes G of water from IAPWS-95's h and
      s with the reference values of the database, see "Computing log K with
      HKF" in `plan.md`), but `hkf`'s reaction code does. Consider taking the
      reference values as a parameter in `hkf`. Minor: its G uses
      s + 3.51562 kJ/kg/K and its S s + 3.515615 (a difference of
      9·10⁻⁵ J/mol/K, negligible).
- [x] HKF data of gases given inline: `-parameters` in
      `CALCULISTO_HKF_PHASES` describes a mineral, so a gas given that way
      gets no conversion of its standard state to 1 atm (0.0057 in log K).
      Needed for Thermoddem's gases (Phase 5): add a way to mark an entry as
      a gas (an option, or the phase's critical constants in PHREEQC).
      Done: `-gas_parameters G H S a b c [Tmax]`.
- [x] `-supcrt` maps a PHREEQC name to a SUPCRT92 name without checking that
      they are the same chemical formula. A species written differently
      (phreeqc.dat's `H4SiO4` against SUPCRT92's `SiO2,aq`, which differ by
      2 H₂O) gives a wrong log K silently. Consider checking the elemental
      composition and charge against SUPCRT92's formula.
      Done: the elemental composition is checked the first time the entry is
      used (the charge was already checked); `-hydration n` gives a species
      the data of one written with n fewer waters (`H4SiO4` from `SiO2,aq`),
      and the error suggests it when the difference is n H₂O.
- [ ] Check systematically the mismatches between the databases we use
      (phreeqc.dat, llnl.dat, Thermoddem, SUPCRT92 and its successors): the
      same species or phase written with other formulas (waters of hydration:
      `H4SiO4`/`SiO2,aq`, `H3SiO4-`/`HSiO3-`, `Al(OH)3`/`HAlO2,aq`,
      `B(OH)4-`/`BO2-`; minerals per other formula units), other names for
      the same entry, and the same name for different entries. A tool that
      lists, for each database pair, the entries matched by name or formula
      and the differences, to build and check the `-supcrt` mappings and
      `-hydration` of the generated databases (Phase 5).
- [ ] The extension should warn when an entry of `CALCULISTO_HKF_SPECIES`
      or `CALCULISTO_HKF_PHASES` matches no species or phase: its data are
      then never used, silently. Found with Thermoddem's `BeF3-1`, which
      PHREEQC names `BeF3-` (a charge of 1 is written as its sign alone);
      the converter writes PHREEQC's name, but a user could make the same
      mistake.
- [ ] Clarify the jump of calcite's solubility between 350 and 400 °C at
      500 atm with `thermoddem.dat` (step 7 of the tutorials: 150 times more
      Ca at 400 °C, against a slight rise with `hkf.dat`). All the species
      involved have HKF data; the difference with SUPCRT92 is mostly that
      HCO₃⁻ + H⁺ = CO₂ + H₂O strengthens faster with Thermoddem's data for
      CO₂(aq) and HCO₃⁻ (log K +1.7 between 350 and 400 °C, against +0.9),
      which lowers the pH and dissolves calcite (its Ca as CaCl⁺); and
      Thermoddem's heat capacity of calcite, implausible at 25 °C (section
      1.4 of `thermoddem_fixme.md`), is extrapolated beyond its Tmax
      (327 °C). Compare both databases with measurements (dissociation
      constants of carbonic acid, calcite solubility in NaCl brines near the
      critical point) to tell an error of the data from their uncertainty
      there; possibly a question for the BRGM.
- [ ] Thermoddem at high temperature: with PHREEQC's default pe of 4, a
      solution at 300 °C does not converge, with our conversion as with the
      one shipped with PHREEQC (`PHREEQC_ThermoddemV1.10_15Dec2020.dat`):
      O₂'s log K makes O₂ absurdly concentrated, as with SUPCRT92's O₂ in
      Phase 3. Give a lower pe; say so in the documentation and tutorials.
- [ ] Note for the Phase 3 tests and the examples: `phreeqc.dat`'s log K of
      `O2` (`2 H2O = O2 + 4 H+ + 4 e-`) at high temperature is far from
      SUPCRT92's (−51.3 against −37.95 at 300 °C; its analytical expression
      contradicts its own ΔH, which gives about −37.4). With SUPCRT92's O₂,
      PHREEQC's default pe of 4 makes O₂ absurdly concentrated above about
      250 °C, and the calculation fails to converge: give a lower pe.
- [ ] Compare our Thermoddem conversion with the one shipped with PHREEQC,
      `phreeqc3/database/PHREEQC_ThermoddemV1.10_15Dec2020.dat` (Thermoddem
      MAJ2020, converted by the BRGM's ThermoBridge 1.0.3.4): choice of master
      species, reaction writing (e⁻ versus O₂), activity model setup, and log K
      values. Note that it is built from the 2020 release, ours from the 2026 one.
- [ ] Write the validation tests (see the phases in `plan.md`):
  - [x] non-regression: the outputs of `phreeqc3/examples` and `phreeqc3/mytest`
        stay byte-identical when no `CALCULISTO_` keyword is used
        (`tools/regression/regression.sh`), and when `CALCULISTO_` keywords
        select PHREEQC's own models (`tests/same_outputs.sh`);
  - [x] IAPWS water: density, compressibility, dielectric constant, Debye-Hückel
        parameters and saturation pressure against IAPWS reference values, and
        against PHREEQC's own fit within its range; consistency of `p_sat` with
        the `H2O(g)` log K; saturation pressure of solutions against Raoult's
        law at low salinity (`tests/water.cpp`);
  - [ ] saturation pressure of brines against measured vapor pressures;
  - [x] HKF: log K of reactions and molar volumes against SUPCRT92 reference
        values, with tolerances for the different water models
        (`tests/hkf_logk.cpp`, `tests/hkf_volumes.cpp`, `tests/hkf_dat.py`;
        the data read against SUPCRT92's in `tests/hkf_input.cpp`); H, S and
        Cp would come with the Basic functions of Phase 6;
  - [x] consistency: the equilibrium, the printed saturation indices, the Basic
        `SI()` and `LK_PHASE()` functions, the solid-solution calculations and
        inverse modeling all use the same log K (`tests/hkf_logk.cpp`, with
        also `LK_SPECIES`, `DELTA_H_PHASE` and the pe of redox couples);
  - [x] volumes: solution density and Basic `VM()` with HKF volumes
        (`tests/hkf_volumes.cpp`);
  - [x] databases: `database/hkf.dat` against SUPCRT92 for a set of reactions,
        `database/thermoddem.dat` against Thermoddem's log K points (0–300 °C, at
        the pressures given with the points) (`tests/hkf_dat.py`,
        `tests/thermoddem.py`);
  - [ ] warnings: each validity-range and fallback warning is issued when expected,
        and only then;
  - [x] instances: copying, resetting and reloading the database behave as
        specified (`tests/lifetime.cpp`).
