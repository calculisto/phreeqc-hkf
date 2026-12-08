# TODO

Open questions, decisions with their reasons, and work to do. The design
itself is in [plan.md](plan.md).

## Open questions

### 1. Which activity model do we use?

For both HKF databases (SUPCRT92 and Thermoddem), PHREEQC offers:

| Model | How it is selected in PHREEQC | Notes |
|---|---|---|
| Davies | default for species without ion size | simplest; low ionic strength |
| Extended Debye-Hückel / WATEQ | `-gamma a b` in `SOLUTION_SPECIES` | an ion size (and b) per species |
| B-dot (Helgeson 1969) | `LLNL_AQUEOUS_MODEL_PARAMETERS` + `-llnl_gamma` | used with HKF; Thermoddem gives A, B and Ḃ tables (0–300 °C) and an ion size per species (`RayonIonique`); with `-use_phreeqc_dha_dhb true`, A and B come from the water properties (from IAPWS when selected); Ḃ only to 300 °C |
| Pitzer | `PITZER` | high salinity; interaction parameters not in Thermoddem or SUPCRT92 |
| SIT | `SIT` | interaction parameters not in Thermoddem or SUPCRT92 |

With B-dot, the expert confirmed that A and B can come from the water model
at T and P (`-use_phreeqc_dha_dhb true`) rather than from the tables, given
along the saturation curve only. Without a pressure in the input, the
pressure must default to the saturation pressure (1 bar below 100 °C,
liquid-vapor equilibrium above). PHREEQC nearly does so (`calc_rho_0`,
`utilities.cpp:165`): 1 atm, raised to the saturation pressure when lower,
hence a switch at 100 °C; but 1 atm rather than 1 bar (negligible in log K),
and a saturation pressure multiplied by the water activity (the solution's
vapor pressure rather than pure water's). A gas phase sets the pressure.

That shift (`utilities.cpp:204–207`: `p_sat = exp(11.6702 - 3816.44 / (T -
46.13)) * ah2o_x` when `ah2o_x` ≤ 1) is Raoult's law: ideal vapor, no
Poynting correction. With IAPWS, the expert asks for the liquid-vapor limit
of the solution from the equality of the chemical potentials of water,
μ_l(T, P) + RT·ln a_w = μ_v(T, P), both from IAPWS-95, which also describes
the metastable liquid below pure water's saturation pressure (in the vapor's
stability domain); the water properties (density, dielectric constant, A and
B, HKF) are then those of metastable liquid water down to that pressure.
Raoult's law is its limit for an ideal vapor and an incompressible liquid.
As in PHREEQC, a_w is the previous iteration's (`ah2o_x`).

- [x] How far into the vapor domain IAPWS-95 gives the metastable liquid,
      and what to do beyond: at 150 °C, down to at least 0.2 × pure water's
      saturation pressure (with an explicit liquid starting point,
      "Implementation notes" in `plan.md`); a_w = 0.9 gives 0.8957 × that
      pressure (Raoult: 0.9). Beyond the liquid spinodal (near the critical
      point), an error.
- [x] Questions for the expert, raised when starting Phase 5: which model
      for `hkf.dat` and `thermoddem.dat` (B-dot, Thermoddem's choice and the
      EQ3/6 tradition, with A and B from the water model or the tables; or
      another); ion sizes for `hkf.dat`, which SUPCRT92 lacks (`llnl.dat`'s,
      Thermoddem's `RayonIonique`, or a default by charge); Ḃ above 300 °C
      and for neutral species (EQ3/6 treats them apart, e.g. CO₂).

Decided: option B, the model of Helgeson, Kirkham and Flowers (1981) revised
by Oelkers and Helgeson (1990), for NaCl-dominated solutions, for both
databases ("Activity model of the HKF databases" below). Also:

- [x] `thermoddem.dat` sets `-use_phreeqc_dha_dhb true`, as Thermoddem
      specifies (used with `-model database`); with option B, A_γ and B_γ
      come from the water model anyway.
- [x] Below 100 °C, PHREEQC's 1 atm is kept, not SUPCRT92's 1 bar.
- [x] B-dot beyond 300 °C: a warning, with the value at the nearest end of
      the table ("Validity ranges" in `plan.md`).

### 2. Thermoddem entries whose ΔG and log K disagree

16 minerals have a ΔG that misses their published log K at 25 °C by 0.02 to
0.075 (section 1.1 of [thermoddem_fixme.md](thermoddem_fixme.md)); HKF
computes log K from ΔG. Other inconsistencies to discuss with the BRGM: Cp°
of 185 aqueous species against their HKF parameters, 112 log K polynomials
off their log K points, 20 implausible mineral Cp°.

- [ ] Decide with the BRGM, after their review of the report, whether to
      compute log K from ΔG or keep Thermoddem's published log K.
- [ ] Ask the BRGM the unit of `Tmax`: kelvin for almost all minerals (848
      for α-quartz, 368.54 for α-sulfur), but 8 values at or below 300 K
      (ferrihydrites 100, pyrrhotites 150 to 275, phillipsites 300) would
      limit Cp to room temperature or less; maybe °C (section 1.5 of the
      report). The converter takes kelvin and leaves out those at or below
      298.15 K.
- [ ] Ask the BRGM about SO₂(g) and H₂S(g): their HKF log K agree with
      Thermoddem's points up to 100 °C (within the 0.0057 of the 1 atm
      standard state), then depart (−0.44 and +0.12 at 300 °C), while SO₃²⁻
      and HS⁻ agree within 0.001 and the other 21 gases within 0.02: their
      Maier-Kelley coefficients, or the data behind the points, may differ.

### 3. Redistribution of the source databases

- [ ] Check the BRGM's terms for redistributing
      `assets/xml_thermoddem_lvl2_no-org_10jul26.xml`, and those of
      `assets/sprons92.dat`, before the repository is published. Until then,
      `assets/` and `database/thermoddem.dat` are not in git, and the tests
      that need them are skipped. Committed files that still carry their
      data: `database/hkf.dat` (SUPCRT92's log K at 25 °C, Thermoddem's
      names, alkalinities and gram formula weights), `doc/thermoddem_fixme.md`
      and `doc/missing_data.md` (Thermoddem's entries and some values),
      `tests/hkf_dat.py` (SUPCRT92 log K), `tests/hkf_input.cpp`
      (`sprons92.dat` values), `tests/hkf_volumes.cpp` (SUPCRT92's results),
      the `hkf` library (`database_supcrt92_prons.hpp`, all of
      `sprons92.dat`); and `database/thermoddem.dat` is in `main`'s history
      (added by aee817a2, removed later).

### 4, 5 and 8. Decided

The IAPWS hook and the LLNL shortcut (4; analysis in "LLNL-type databases"
in `plan.md`), the lifetime of the `CALCULISTO_` settings (5) and Pitzer's
A_φ with IAPWS (8): see `plan.md`, "Decisions".

### 6. Library use (IPhreeqc, PhreeqcRM)

Only the `phreeqc` program is planned; using the new models from other
programs (IPhreeqc, PhreeqcRM, e.g. in a transport code) would require the
separate IPhreeqc repository, which embeds PHREEQC's sources.

- [ ] Decide whether library use is needed, and when.

### 7. Molar volumes with HKF: keep PHREEQC's ionic-strength terms?

PHREEQC's molar volume of an aqueous species (`calc_vm`, `prep.cpp:5326`):

V = V°(T, P) + ½·z²·A_v·√I / (1 + b_Av·B·√I) + bᵢ(T)·I^b₄

- V°: from the SUPCRT parameters of `-Vm` (simplified HKF: constant ω, no
  ∂ω/∂P) or Millero's polynomial;
- ½·z²·A_v·√I: the Debye-Hückel limiting law, A_v (`DH_Av`) from the
  dielectric constant and compressibility of water (IAPWS when selected);
  the extended form uses `b_Av` when given;
- bᵢ·I^b₄: an empirical correction, `vmi1`…`vmi4` fitted per species in
  `phreeqc.dat`.

The last two terms are not small (PHREEQC 3.9.0, `phreeqc.dat`): for Na⁺ at
25 °C, V° = −1.52 cm³/mol and V = +1.21 at I = 1 mol/kg, the limiting law
alone adding +0.94; 1 mol/kgw NaCl has a density of 1.0382 g/cm³ with V°
only, 1.0363 with the limiting law, 1.0361 with the full formula; the
ionic-strength ΔV shifts halite's log K by about −0.04 at 1000 bar (−0.03
with the limiting law alone). HKF gives only V°(T, P), more completely than
PHREEQC's formula, and neither SUPCRT92 nor Thermoddem gives `vmi1`…`vmi4`
or `b_Av`: without new fits, only the limiting law (z and A_v) is
available. The choice affects the density, `V_solutes` and `VM()`, and
PHREEQC's pressure effect on log K, whose ΔV includes these terms: that is
how PHREEQC accounts for the pressure dependence of the activity
coefficients (through log K, `mu_terms_in_logk`); HKF's log K does not use
ΔV.

Double counting: Vᵢ = ∂μᵢ/∂P = V°ᵢ + RT·∂ln γᵢ/∂P, and the limiting-law
term is exactly RT·∂ln γᵢ/∂P for the Debye-Hückel γ (A_v ∝ ∂A/∂P). When γ is
computed with A and B at the actual T and P (ion association, Pitzer, B-dot
with `-use_phreeqc_dha_dhb true`), the ionic-strength part of the pressure
dependence is already in γ, and the ionic-strength terms of ΔV count it
again; with tabulated A and B, γ does not depend on pressure.

Expert opinion (decisions in `plan.md`, "Decisions"):

- with HKF, no V·dP correction of log K: log K from G at T and P, the
  activity coefficients carrying their pressure dependence;
- PHREEQC's log K, along the saturation curve, needs the V·dP correction,
  hence the ionic-strength dependence of the volumes, Vᵢ = V°ᵢ + RT·∂ln
  γᵢ/∂P;
- for the density, the limiting law first, keeping `b_Av` and `vmi1`…`vmi4`
  with 0 by default, in case they prove useful; the question remains open
  for concentrated solutions;
- with tabulated A and B, no ionic-strength term, neither in log K (no
  pressure effect to account for) nor in the density (∂ln γᵢ/∂P cannot be
  calculated).

Double counting in upstream PHREEQC, confirmed by the expert: γ depends on
pressure (`k_temp` calls `calc_dielectrics` at the actual pressure,
`prep.cpp:5492`). For a reaction with coefficients νᵢ (P° = 1 atm):

ΔG_R = Σ νᵢ·[μ°ᵢ(T, P) + RT·ln aᵢ]
     = Σ νᵢ·[μ°ᵢ(T, P°) + ∫ V°ᵢ dP + RT·ln γᵢ + RT·ln mᵢ]
     = Σ νᵢ·[μ°ᵢ(T, P°) + ∫ (V°ᵢ + RT·∂ln γᵢ/∂P) dP + RT·ln mᵢ]

(integrals from P° to P; strictly RT·ln γᵢ(P) = RT·ln γᵢ(P°) + ∫ RT·∂ln
γᵢ/∂P dP, only the pressure-dependent part being concerned). The first three
terms are −RT·ln 10·log K(T, P, I), PHREEQC's log K with Vᵢ = V°ᵢ + RT·∂ln
γᵢ/∂P, to be combined with molalities (or γᵢ at P°); PHREEQC uses
activities with γᵢ at P, counting the pressure dependence twice. The expert
suggests PHREEQC's authors may see these terms as fitting coefficients in
the mass action equations: the `vmi` were fitted to measured densities and
solubilities (Appelo et al. 2014) and may absorb the double counting, making
PHREEQC empirically rather than thermodynamically consistent. Our HKF models
have no ionic-strength ΔV in log K.

- [x] Does upstream PHREEQC count the pressure dependence of γ twice? Yes
      (the expert).
- [ ] Decide whether to report it upstream (USGS), and how (an issue on
      `phreeqc-dev/phreeqc3`, or a message to the authors).

### 9. Saturation pressure of solutions near the critical point

Found with example 2. The solution's saturation pressure uses the properties
of pure water at that pressure (question 1). Near the critical point, pure
water's liquid spinodal approaches its saturation pressure (0.83 × p_sat at
350 °C, 0.94 at 360 °C, 0.99 at 370 °C), and moderately saline solutions
fall beyond it (at 360 °C, from a_w ≈ 0.97, about 0.8 mol/kgw NaCl): the
calculation stops with an error, although such a brine is a stable liquid;
the approximation of the solvent by pure water breaks down there.

- [ ] Keep the error, or fall back (with a warning) to another rule near
      the critical point, such as pure water's saturation pressure or
      Raoult's law?

### 10. PHREEQC's species properties near the critical point

Found with example 2. Near the critical point, the compressibility of water
rises sharply, and with it the limiting slope of the volumes and PHREEQC's
molar volumes of ions (about −1400 cm³/mol for Cl⁻ at 350 °C with
IAPWS-95): PHREEQC's pressure correction of log K exceeds a log unit, and
the speciation is meaningless above about 330 °C with either water model
(more so with IAPWS-95, whose compressibility is the more accurate).

- [ ] Warn when PHREEQC's species properties (log K expressions, volume
      model) are used near the critical point with IAPWS-95 (HKF data avoid
      the problem)?

### 11. Phase transitions crossed back by compression (HKF minerals)

Found checking `hkf` against SUPCRT92 (`doc/models.md` in `hkf`,
"Transitions crossed back by compression"). For quartz, ferrosilite and
enstatite, whose transition temperature depends on pressure, Johnson et al.
(1992, eqs. 78–80) and SUPCRT92's code (`pttrms`, `reac92d.f`) differ above
the 1-bar transition temperature when pressure brings back the
low-temperature phase: G from the paper is consistent (the code's jumps
across the boundary), S from the code is, neither H is. `hkf` follows the
code for now: up to 43 cal/mol in G (0.01 in log K) for quartz at 700 °C,
4850 bar; 290 cal/mol in H.

- [ ] Ask the expert: SUPCRT92's results (reproducibility), or the
      consistent form (G from eq. 78, S from the code, H corrected)?

### 12. HKF outside SUPCRT92's range of validity

SUPCRT92 reports nothing for aqueous species outside the range of its
equations (`blanks`, `rep92d.f`): for charged species, below 0.35 g/cm³ and
where P < 500 bar and 350 < T < 400 °C, and only G where P < 1000 bar and
T > 350 °C; for neutral species, below 0.05 g/cm³. It sets g to 0 above
1000 °C or 5000 bar. `hkf` computes everywhere and flags nothing; we warn,
never refuse ("Validity ranges" in `plan.md`). Decided: "Validity warnings
of HKF" below.

Expected differences with SUPCRT92, whose water models differ (IAPWS-95 and
R8-97 against Haar-Gallagher-Kell and Johnson-Norton): log K of single
species by up to 0.1–0.3 below 400 °C (worst: PO4-3), 1.7 between 400 and
600 °C, 4.7 up to 1000 °C at low density; much less for common ions. The
Phase 3 tests use tolerances that depend on the conditions, or compare the
HKF equations with `hkf` directly.

## Decisions taken

The decisions are in `plan.md` ("Decisions" and the sections it points to).
Below, their reasons and the alternatives rejected.

- **Combinations of `-eos` and `-dielectric`:** another dielectric model
  than the default with `-eos iapws95`, such as PHREEQC's, is kept as a
  diagnostic (the effect of the equation of state alone) and for databases
  whose activity parameters were fitted with PHREEQC's dielectric constant.
  `iapws` was preferred to `r8_97` (the release's code) for readability, and
  to `iapws97`, which would be confused with IAPWS-IF97.
- **Molar volumes with HKF** (confirmed by an expert): no fitting of `b_Av`
  and `vmi1`…`vmi4` is planned for the HKF databases.
- **Dielectric constant used by HKF:** the one of `-dielectric`, so that the
  Born functions and the Debye-Hückel parameters describe the same water;
  `hkf` gives each model with the derivatives the Born functions need (ε,
  ∂ε/∂ρ, ∂ε/∂T and second derivatives). Rejected: always R8-97 (what
  `hkf::iapws_eos_t` did), with a warning when `-dielectric` differs.
  `-dielectric phreeqc`, a fit in T and P without second derivatives, is an
  error with HKF.
- **HKF requires IAPWS-95:** HKF's water (Gibbs energy, Born functions, g)
  comes from IAPWS-95; next to PHREEQC's density, A and B it would mix two
  water models in one calculation.
- **Pressure below 100 °C with HKF:** PHREEQC's 1 atm is kept, so that the
  pressure does not depend on the species model; SUPCRT92's 1 bar differs
  by 0.013 bar, less than 10⁻³ in log K. Comparisons with SUPCRT92 at 1 bar
  are made at 1 bar (`-pressure 0.986923`, or with `hkf` directly).
- **Units of inline HKF data:** `supcrt92` lets users copy SUPCRT92's
  values, but `si` is the default, to steer users towards it. SUPCRT92's
  sources (`sup92d.f`, `reac92d.f`) confirm its units, not CGS (whose energy
  unit is the erg), and scale factors. `-units` goes back to `si` in each
  block, so that a database's choice does not carry over into the user's
  blocks.
- **Activity model of the HKF databases** (question 1, option B, chosen by
  the expert): Helgeson, Kirkham and Flowers (1981) revised with Tanger and
  Helgeson's (1988) equations by Oelkers and Helgeson (1990, appendix B);
  equations in `plan.md`, "Activity model". Neutral species: γ = 1 apart
  from Γ_γ (to be refined if needed). NaCl-dominated solutions only; more
  complex brines are future work ("Things to do"). Chosen over B-dot with
  Thermoddem's and data0's Ḃ table, which stops at 300 °C, ignores pressure,
  and needs an ion size per species that SUPCRT92 does not give. Corrections
  to the paper, established by reproducing its Table A-2 (rms 0.0012 up to
  300 °C and 5 kb with IAPWS-95 and Johnson and Norton's dielectric
  constant): eq. B-13 must read b_γ = −b_G / (2(2.303)RT), as eqs. C-14 to
  C-17 of Helgeson et al. (1981) imply; in Table A-1, â₄ is 2.0302 × 10⁴
  (the factor 10⁴ is missing), the value given as b_G at 25 °C, 1 bar
  (0.064) is b_γ, and the consistent b_S is 2.162 cal kg mol⁻² K⁻¹, from b_H
  = 470 cal kg mol⁻² (Helgeson et al., 1981, Table 9) and b_G = b_H − T b_S
  (eq. B-11), not −22.0.
- **Dielectric model of the HKF databases:** R8-97 (`iapws`), the default
  with `-eos iapws95`: `hkf.dat` and `thermoddem.dat` select `-eos iapws95`
  and the activity model, not the dielectric model. A user adding the models
  one at a time (the tutorials) must see one change per step, and a block
  with `-eos iapws95` alone resets the dielectric model to its default,
  which would silently undo another database default. SUPCRT92's parameters
  were fitted with Johnson and Norton's (1991) dielectric constant:
  `hkf.dat`'s header says that `-dielectric johnson_norton_1991` reproduces
  SUPCRT92, a tutorial step shows the difference, and the validation of
  `hkf.dat` selects it. Thermoddem's log K were computed with R8-97: with
  it, `thermoddem.dat` reproduces them within 0.015 for 99 % of the entries
  up to 250 °C (median 0.0006), against 0.075 at 200 °C and 0.43 at 300 °C
  with Johnson and Norton's. With SUPCRT92's data, R8-97 minus
  Johnson-Norton: at most 0.02 below 200 °C (calcite); at saturation at
  300 °C, −0.04 (Kw), −0.10 (calcite); at 400 °C, 500 atm, −0.10 and −0.26;
  at 600 °C, 2000 atm, −0.19 and −0.51; neutral species (quartz) at most
  0.014.
- **Conventions of `hkf.dat`** (the expert's advice, November 2026):
  `thermoddem.dat`'s master species and names where SUPCRT92 has the
  species (`H4SiO4` from `SiO2,aq` with `-hydration 2`, `HCO3-`, `Calcite`,
  `CO2(g)`), SUPCRT92's own for the other elements, so that an input works
  with both. SUPCRT92's organic species (Shock and Helgeson, 1990, about 70)
  are left out for now ("Things to do"). The data are SUPCRT92's, validated
  against SUPCRT92; later compilations (slop98, slop07, slop16) are a
  possible extension.
- **Gas binary parameters** (the expert's advice, November 2026): the
  Peng-Robinson k_ij (`GAS_BINARY_PARAMETERS`), which neither SUPCRT92 nor
  Thermoddem gives, are `phreeqc.dat`'s (fitted for PHREEQC's example 22:
  H2O with CO2 0.19, H2S 0.19, CH4 0.49, N2 0.49, H2 −0.5), in both
  databases for the pairs of gases they have
  (`tools/databases/gas_binary_parameters.py`); before, such mixtures at high
  pressure had k_ij = 0. Rejected: leaving them out (less accurate
  mixtures), or other published values (none recommended).
- **Pressure limit of fixed-volume gas phases** (November 2026, "Pressure
  limit" in `plan.md`): 6 GPa with IAPWS-95, a guard against runaway
  iterations, validity being left to the models' warnings. Rejected: no
  limit (the iterations reach pressures where the dielectric constant is
  meaningless, and the run stops with an error instead), or a limit per
  dielectric model (a validity limit in disguise).
- **Reference values of water with HKF:** found while testing Phase 3:
  `hkf`'s water is CODATA's, 9.2 cal/mol above SUPCRT92's in G at 25 °C,
  which shifted log K by 0.0067 per H₂O with SUPCRT92's data (Kw −13.988
  instead of −13.995); SUPCRT92's data were fitted with its own values,
  Thermoddem's with CODATA's. Hence per database (entry `H2O`). Rejected:
  always SUPCRT92's (Thermoddem would be off), or always CODATA's (SUPCRT92's
  data would be off).
- **Validity warnings of HKF** (question 12): the reasons for SUPCRT92's
  limits (Johnson et al., 1992, pp. 905–906 and 920–921) tell which still
  apply with IAPWS water:
  - g of charged species (Shock et al., 1992) was fitted to values from
    supercritical dissociation constants of NaCl, which exist only above
    0.35 g/cm³: applies (`hkf` has the same g);
  - near the critical point, g's derivatives are too uncertain: nothing for
    charged species between 350 and 400 °C below 500 bar, and only G below
    1000 bar above 350 °C: applies (same g); the second region concerns the
    derivative properties (V, H, S, Cp), not log K, hence a warning for
    volumes only (`hkf_volume`, Phase 4);
  - 0.05–1.10 g/cm³ for neutral species, 1000 °C and 5 kbar: the range of
    Johnson and Norton's dielectric constant, replaced (each dielectric model
    has its own warning); 1000 °C and 5 kbar remain as the range of the data
    the parameters were fitted to, and below 0.05 g/cm³ the continuum
    picture of the solvent fails as well;
  - minerals and gases: no limit in SUPCRT92, but extrapolations beyond
    10 kbar and beyond the maximum temperature of the Maier-Kelley
    coefficients (Helgeson et al., 1978).
  Underlying all of these, the Born model treats water as a continuous
  dielectric, which fails at low density, and near the critical point the
  compressibility, and the volumes and heat capacities of ions, diverge.
  The warnings (`check_hkf`, `hkf_volume`) are listed in `plan.md`,
  "Validity ranges"; the volume warning applies above 0.35 g/cm³, below
  which the log K warning does. SUPCRT92's g = 0 above 1000 °C or 5000 bar,
  where Shock et al.'s coefficients stop, is not followed: `hkf`'s g stays
  continuous, with the warning.
- **Thermoddem entries without HKF or Cp data** (173 of 1076 aqueous species
  without HKF parameters, 72 of them also without S; 204 of 776 minerals
  without Maier-Kelley Cp; 123 minerals without S; 128 minerals and 14 of 23
  gases without molar volume): Thermoddem's log K polynomial (0 to 300 °C
  along the saturation curve), with the warnings.
- **Source databases** in `assets/`:
  `xml_thermoddem_lvl2_no-org_10jul26.xml`, Thermoddem V1.10 (BRGM, 10 July
  2026); `sprons92.dat`, SUPCRT92's database (last updated 15 February
  1991), from which `hkf`'s `database_supcrt92_prons.hpp` was generated.

## Things to do

### Data and databases

- [ ] Submit [thermoddem_fixme.md](thermoddem_fixme.md), the summary of
      Thermoddem's missing and inconsistent entries, to the BRGM.
- [ ] Ask the BRGM whether HKF parameters exist, or can be estimated (with
      the correlations of Shock and Helgeson, 1988, and Sverjensky et al.,
      1997, as in the slop files), for Thermoddem's important entries
      without them (`CaSO4`, the Fe(II) and Sr complexes, the phosphate
      complexes; see below).
- [ ] The Deep Earth Water model (DEW, Sverjensky et al., 2014), for fluids
      to 6 GPa and 1200 °C: its dielectric constant is implemented
      (`-dielectric sverjensky_2014`); its refitted species parameters are
      needed, as a database. Above 5 kbar, SUPCRT92's data are extrapolated
      and do not hold: against Manning's (1994) quartz solubilities (example
      5, its test), within 10 % at 5 kbar, 2.6 times too high at 10 kbar and
      14 times at 20 kbar (500 °C). Sverjensky et al.'s dielectric constant
      alone does not help (about 10 % more silica everywhere); DEW also
      refits aqueous silica (monomer and dimer, on Manning's solubilities and
      Mysen's, 2010, speciation).
- [ ] `hkf.dat`: SUPCRT92's organic species (Shock and Helgeson, 1990),
      decoupled from carbon's redox chemistry by pseudo-elements, as in
      `llnl.dat` (otherwise in redox equilibrium with carbonate at the
      solution's pe).
- [ ] `hkf.dat`: a later compilation (slop98, slop07, slop16: more species,
      notably metal complexes, revised parameters), needed for general use
      (SUPCRT92 lacks the hydroxide complexes, `Al(OH)4-` first, and the
      major ion pairs). Ask the expert which one.
- [ ] Check systematically the mismatches between our databases
      (phreeqc.dat, llnl.dat, Thermoddem, SUPCRT92 and successors): other
      formulas for the same entry (waters of hydration: `H4SiO4`/`SiO2,aq`,
      `H3SiO4-`/`HSiO3-`, `Al(OH)3`/`HAlO2,aq`, `B(OH)4-`/`BO2-`; other
      formula units of minerals), other names, the same name for different
      entries: a tool listing, for each pair, the entries matched by name or
      formula and their differences, to build and check the `-supcrt`
      mappings and `-hydration`. Partly done: `missing_data.py` matches
      `phreeqc.dat`'s entries with both databases' by name, then composition
      and charge, then up to waters of hydration; missing: the other pairs,
      and the check of the mappings.
- [ ] Clarify the jump of calcite's solubility between 350 and 400 °C at
      500 atm with `thermoddem.dat` (tutorial 7: 150 times more Ca at 400 °C,
      a slight rise with `hkf.dat`). All the species involved have HKF data;
      mostly, HCO₃⁻ + H⁺ = CO₂ + H₂O strengthens faster with Thermoddem's
      CO₂(aq) and HCO₃⁻ (log K +1.7 between 350 and 400 °C, against +0.9),
      which lowers the pH and dissolves calcite (its Ca as CaCl⁺); and
      Thermoddem's Cp of calcite, implausible at 25 °C (section 1.4 of
      `thermoddem_fixme.md`), is extrapolated beyond its Tmax (327 °C).
      Compare both with measurements (carbonic acid dissociation, calcite
      solubility in NaCl brines near the critical point) to tell an error
      from the data's uncertainty; possibly a question for the BRGM.
- [ ] Compare our Thermoddem conversion with PHREEQC's,
      `phreeqc3/database/PHREEQC_ThermoddemV1.10_15Dec2020.dat` (Thermoddem
      MAJ2020, by the BRGM's ThermoBridge 1.0.3.4; ours is from the 2026
      release): master species, reactions (e⁻ or O₂), activity model, log K.
- [x] Data missing from our databases, against `phreeqc.dat`'s species and
      phases as those of typical uses: [missing_data.md](missing_data.md)
      (`make -C tools/databases`). Findings:
  - `hkf.dat` has HKF data for all its entries, but SUPCRT92 (1991) lacks
    most complexes of typical uses: of phreeqc.dat's 232 aqueous species,
    69 are in `hkf.dat`, 163 absent, among them all the hydroxide complexes
    but AlOH⁺² (`Al(OH)4-`, without which aluminosilicates cannot be
    computed at neutral and alkaline pH; `Fe(OH)x`, `CaOH+`, `MgOH+`), the
    sulfate and carbonate ion pairs of Mg and Na (`MgSO4`, `NaSO4-`,
    `NaHCO3`) and the phosphate complexes; of its 70 phases, 28 are absent
    (gypsum, goethite, ferrihydrite, the Na and Mg sulfates, apatite, the Mn
    oxides, montmorillonite, illite). It suits simple systems (silica,
    carbonates, NaCl brines, quartz-feldspar-mica assemblages in acid
    fluids); general use needs a later compilation (above).
  - `thermoddem.dat`: 862 of its 1036 aqueous species and 588 of its 797
    phases get their log K from HKF or Maier-Kelley data; of phreeqc.dat's
    entries, 138 aqueous species and 53 phases do, 49 species and 13 phases
    are absent (mostly complexes Thermoddem lacks: `CaHSO4+`, `Mg(SO4)2-2`,
    `KHCO3`, ...; witherite, the Mn oxides, montmorillonite, illite), and the
    others keep Thermoddem's polynomial, valid to 300 °C only. The
    important ones: `CaSO4` (the main Ca complex in sulfate waters and
    brines), the carbonate and sulfate complexes of Fe(II) (`FeCO3`,
    `FeHCO3+`, `FeSO4`), `SrSO4`, the phosphate complexes, the carbonate and
    sulfate complexes of Cu, Zn, Cd and Pb; mackinawite, vivianite,
    melanterite. Section 3 of the report lists them by element.

### Models and code

- [ ] Species without HKF data defined from a species that has some
      (`phreeqc.dat`'s CO₂ dimer, `2 CO2 = (CO2)2`, example 4): rewritten in
      terms of the master species, the fallback log K includes the database's
      log K of CO₂(aq), which itself gets HKF's, so the dimer is shifted by
      twice the difference (SUPCRT92's data with `phreeqc.dat` at 100 °C and
      700 atm: 0.46 mol/kgw of dimer instead of 0.17, 47 % more CO₂
      dissolved). Compute such log K from the reaction as written (the
      dimerization constant) plus the HKF log K of its species, or at least
      name this case in the warning.
- [ ] PHREEQC's default pe (4) is far too oxidizing at high temperature with
      HKF: with SUPCRT92's log K of O₂ (−37.95 at 300 °C, against −51.3 for
      `phreeqc.dat`'s fit, which levels off above 250 °C and contradicts its
      own ΔH, which gives about −37.4), pe 4 at pH 7 means about 10⁶ mol/kgw
      of O₂, and an initial solution without `pe` or a redox couple does not
      converge above about 250 °C with `hkf.dat`; nor at 300 °C with
      Thermoddem, our conversion or PHREEQC's
      (`PHREEQC_ThermoddemV1.10_15Dec2020.dat`). Documented in the user
      guide; the Phase 3 tests and example 1 give a pe. Consider a warning.
      Reaction steps start from the same state unless `INCREMENTAL_REACTIONS`
      is true: with `helgeson_nacl`, pure water heated by steps fails from
      740 °C at 5 kb (a warning gives the cause and the remedy, "Activity
      model" in `plan.md`; the user guide recommends incremental steps, or
      SAVE and USE).
- [ ] Warn when an entry of `CALCULISTO_HKF_SPECIES` or
      `CALCULISTO_HKF_PHASES` matches no species or phase: its data are then
      silently unused. Found with Thermoddem's `BeF3-1`, which PHREEQC names
      `BeF3-` (a charge of 1 is its sign alone); the converter writes
      PHREEQC's name, but a user could make the same mistake.
- [ ] Activity model for more complex brines (`helgeson_nacl` is for
      NaCl-dominated solutions). Options, by increasing originality:
  - the mixture formulation of Helgeson, Kirkham and Flowers (1981): b_γ of
    the solution as a sum over the electrolytes weighted by their
    ionic-strength fractions (eq. A-1 of Oelkers and Helgeson, 1990), with
    HKF IV's extended-term parameters for KCl, CaCl₂, MgCl₂, NaOH… (to
    600 °C and 5 kb); published, but those parameters belong to the 1981
    equations, and only NaCl's were recomputed with the revised ones: mixing
    both needs care;
  - recomputing the other electrolytes' parameters with the revised
    equations, as Oelkers and Helgeson did for NaCl: regression of
    experimental data, that is, research (ask the expert);
  - Pitzer's model, in PHREEQC, for complex brines at lower temperature
    (≤ 250-300 °C), with its own interaction parameters, which neither
    SUPCRT92 nor Thermoddem gives.
- [ ] New Basic functions for H, S, Cp and V of species and reactions from
      the HKF data (Phase 6, skipped for now): a patch to PHREEQC's Basic
      interpreter (`PBasic`), the only larger change to PHREEQC.
- [ ] `hkf`: the Gibbs energy of water of `iapws_eos_t` is CODATA's (G =
      −237.140 kJ/mol at 25 °C), while SUPCRT92's data, built into `hkf`,
      were fitted with −56687 cal/mol (9.2 cal/mol lower). The extension does
      not use it ("Computing log K with HKF" in `plan.md`), but `hkf`'s
      reaction code does: take the reference values as a parameter in `hkf`.
      (Its G and S now use the same entropy offset, 3.5156150 kJ/kg/K, since
      hkf 0.1.0; the offsets of water are to be checked across the
      calculisto projects, `doc/models.md` in `hkf`.)

### Upstream reports (USGS)

- [ ] `calc_lk_phase` (`prep.cpp:5263`) calls `calc_rho_0` without
      assigning the result, leaving `rho_0` in kg/m³ instead of g/cm³ ("Side
      effects of the hooked functions" in `plan.md`). Check first with a
      test case that it has a visible effect.
- [ ] In `SOLID_SOLUTIONS`, `-temp` and `-tempc` add 298.15 instead of
      273.15 (`read_solid_solutions` in `read.cpp`, `Set_tk(dummy +
      298.15)`): `-temp 80` gives 378.15 K, as the printed description shows;
      `-tempk` is right.
- [ ] Two memory issues found by AddressSanitizer while testing the
      extension's lifetime: `clean_up` (`structures.cpp`) deletes
      `user_print` without resetting the pointer, so a second `clean_up`
      (e.g. by the destructor) deletes it again unless the instance was
      reinitialized; `InternalCopy` (`Phreeqc.cpp`) overwrites the
      `user_print` allocated by `initialize` with a copy, leaking it (copy
      constructor and `operator=`).
- [ ] The double counting of question 7.

### Examples and validation

- [ ] Examples: published data to replace synthetic inputs and compare with
      measurements: a geothermal fluid analysis for example 2 (its brine is
      synthetic), and measured water contents of compressed CO₂ for example
      4 (e.g. compiled by Spycher et al., 2003).
- [ ] Validation tests not yet written: the saturation pressure of brines
      against measured vapor pressures; the warnings `iapws95.T`,
      `iapws95.supercooled`, `iapws_dielectric.range`,
      `iapws_dielectric.supercooled` and `uematsu_franck_1980.range`. The
      others are written (described in [documentation.md](documentation.md)):
      non-regression with and without `CALCULISTO_` keywords; IAPWS water
      against IAPWS reference values, PHREEQC's fits and Raoult's law at low
      salinity, and `p_sat` against the `H2O(g)` log K; HKF log K, volumes and
      data against SUPCRT92; the consistency of every use of log K; density
      and `VM()`; both databases; the other warnings; the instances' lifetime.
      H, S and Cp would come with the Basic functions of Phase 6.

### Done

- [x] Sverjensky et al.'s (2014) dielectric constant outside its range (the
      authors, p. 131, just after eq. 8: "is completely empirical and should
      only be used between 100 and 1200 °C when the pressure is at least
      1.0 kb"; no extrapolation below 1 kb or above 60 kb): a warning only,
      by the rule "warn, never refuse", saying that the authors state it
      should not be used there (`check_dielectric`, tested in
      `tests/water.cpp`); with HKF, the reference Born functions are always
      at 25 °C, 1 bar, outside that range (`doc/models.md` in `hkf`): a
      second warning, once per simulation, when a log K uses HKF data with
      this model (`check_hkf`, tested in `tests/hkf_logk.cpp`).
- [x] `-dielectric uematsu_1980` was Johnson and Norton (1991), not Uematsu
      and Franck (1980): the coefficients of Johnson et al. (1992, Table 1),
      "modified from Johnson and Norton (1991)", that is, SUPCRT92's
      dielectric constant ("Findings" in `bibliography.md`). Renamed
      `johnson_norton_1991` (in `hkf` too), with Johnson and Norton's range
      (0-1000 °C, 1-5000 bar, 0.05-1.10 g/cm³); `hkf`'s comment on the range
      of Sverjensky et al. (2014) corrected (1 kb, not 0.1 kbar); Uematsu and
      Franck's own formulation added as `uematsu_franck_1980` (the paper's
      Table 3 and the release, within 0.3 % of the release's table up to
      100 MPa); `hkf`'s a₄ corrected to 19.55210915 (was 19.55210925;
      Johnson et al., 1992, Table 1, and SUPCRT92's `h2o92d.for`),
      negligible.
- [x] `hkf` checked against SUPCRT92 (its code and its output on all its
      species) and fixed during Phase 3 (`doc/models.md` in `hkf`):
  - minerals: Cp was not integrated beyond Tmax (aragonite 7.9 kcal/mol off
    at 1000 °C), and the segments and transition terms across phase
    transitions were wrong (albite, 26 kcal/mol at 900 °C); all 133
    minerals with data now agree within 1 cal/mol;
  - aqueous species: the a3/a4 term of H was wrong (up to 17 kcal/mol; G
    and log K unaffected); the reference Born terms Z and Y at 25 °C, 1 bar
    were SUPCRT92's constants (Johnson-Norton) whatever the water model, so
    that G ≠ ΔG°f at 25 °C, 1 bar (up to 15 cal/mol with R8-97, 280 cal/mol
    with Sverjensky et al., 2014): they now come from the selected
    dielectric model;
  - SUPCRT92's missing a1–a4 markers (`HNO3,aq`) are recognised by
    `get_aqueous_species`, which replaces them by 0 as SUPCRT92 does; the
    extension still rejects such species (`hkf_data.cpp`, raw data);
  - not relevant to us: SUPCRT92 computes STEAM (`H2O,g`) from its water
    equation of state above 99.63 °C, `hkf` from its Maier-Kelley
    coefficients.
- [x] Gases given inline, which `-parameters` would treat as minerals,
      without the conversion of their standard state to 1 atm (0.0057 in
      log K), needed for Thermoddem's gases: `-gas_parameters G H S a b c
      [Tmax]`.
- [x] `-supcrt` did not check that the PHREEQC entry has SUPCRT92's formula
      (`H4SiO4` against `SiO2,aq` gave a wrong log K silently): the elemental
      composition is now checked the first time the entry is used (the
      charge already was), and `-hydration n` gives a species the data of
      one with n fewer waters, which the error suggests for a difference of
      n H₂O.
- [x] The tutorials (seven steps on one calculation, a NaCl brine with
      calcite and quartz, 25–400 °C at 500 atm, each compared with the
      previous one, with its warnings), the examples' HKF variants and
      example 5 (quartz against Manning, 1994), and the Thermoddem section of
      `plan.md` (activity model, dielectric model, reactions with O₂ kept,
      `-analytic` for every entry): Phase 7.
