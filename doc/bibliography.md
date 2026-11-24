# Bibliography

The papers this project relies on: what each one brings, how they relate to
and supersede each other, and what was implemented from them, in this
repository or in the calculisto libraries it uses (`external/calculisto/iapws`
and `external/calculisto/hkf`).

Each entry says how far the paper was read while working on the project:

- **studied**: the relevant sections were read and compared with the code;
- **consulted**: specific passages, tables or equations were checked;
- **skimmed**: abstract and introduction only;
- **not read**: known through other papers or the code only.

## Overview: the lines of work and what supersedes what

```
Water, equation of state
  Keenan et al. (1969) ──► Haar, Gallagher and Kell (1984), IAPS-84 ──► IAPWS-95 (Wagner and Pruß, 2002)
                            used by SUPCRT92                             used here

Water, dielectric constant
  Helgeson and Kirkham (1974a) ─┐
  Bradley and Pitzer (1979) ────┼─► PHREEQC's fit (-dielectric phreeqc)
  Uematsu and Franck (1980) ────┴─► Johnson and Norton (1991), SUPCRT92 ──► IAPWS R8-97 (Fernández et al., 1997)
  Pitzer (1983), Franck et al. (1990) ──► Sverjensky et al. (2014), to 60 kb

Aqueous species, standard states (the HKF model)
  Helgeson and Kirkham (1974a, b, 1976) ──► Helgeson, Kirkham and Flowers (1981)
    ──► Tanger and Helgeson (1988), revised equations of state
    ──► Shock et al. (1992), g function ──► Johnson et al. (1992), SUPCRT92

Minerals and gases
  Maier and Kelley (1932) heat capacity ──► Helgeson et al. (1978) ──► Johnson et al. (1992)

Activity coefficients
  Helgeson (1969), B-dot: EQ3/6, Thermoddem, PHREEQC's LLNL model
  Helgeson, Kirkham and Flowers (1981), b_γ ──► Oelkers and Helgeson (1990, 1991)
  Pitzer et al. (1984), Harvie and Weare (1980): PHREEQC's Pitzer model

NaCl-H₂O near the critical point
  Pitzer et al. (1984) to 300 °C ─ Pitzer and Li (1983, 1984) ─ Tanger and Pitzer (1989), near-critical
```

## Water

### Wagner and Pruß (2002): IAPWS-95

W. Wagner and A. Pruß, The IAPWS Formulation 1995 for the Thermodynamic
Properties of Ordinary Water Substance for General and Scientific Use,
J. Phys. Chem. Ref. Data 31, 387 (2002). Release IAPWS R6-95. *Consulted.*

- **Brings:** the Helmholtz energy of water over the whole fluid region,
  from the melting curve to 1273 K and 1000 MPa, which also describes
  metastable liquid water below the saturation pressure.
- **Supersedes:** IAPS-84 (Haar, Gallagher and Kell, 1984; Kestin et al.,
  1984), the equation SUPCRT92 uses (see the IAPWS note on obsolete
  recommendations, 2005).
- **Implemented:** the `iapws` library (`r6.hpp`, `r6_inverse.hpp`); used by
  `src/calculisto/water.cpp` (density, compressibility, saturation of pure
  water and of solutions, metastable liquid, log K of H₂O(g)), and by
  `hkf`'s `iapws_eos_t` (water properties for HKF). The water enthalpy and
  entropy anchor the Gibbs energy of water for HKF (`hkf_logk.cpp`, see
  Helgeson and Kirkham, 1974a). Its validity range gives the warnings of
  `check_iapws95` (`extension.cpp`).

### Wagner et al. (2011): IAPWS R14-08

W. Wagner, T. Riethmann, R. Feistel and A. H. Harvey, New Equations for the
Sublimation Pressure and Melting Pressure of H₂O Ice Ih, J. Phys. Chem. Ref.
Data 40, 043103 (2011). Release IAPWS R14-08(2011). *Not consulted.*

- **Brings:** the melting pressure of ice Ih as a function of temperature.
- **Implemented:** the `iapws` library (`r14.hpp`); used by
  `src/calculisto/water.cpp` (`melting_pressure_ice_ih`) for the lower limit
  of IAPWS-95's validity range, the melting curve (`check_iapws95`), and for
  supercooled water below 273.16 K.

### Haar, Gallagher and Kell (1984); Kestin et al. (1984): IAPS-84

L. Haar, J. S. Gallagher and G. S. Kell, NBS/NRC Steam Tables, Hemisphere
(1984); J. Kestin, J. V. Sengers, B. Kamgar-Parsi and J. M. H. Levelt
Sengers, Thermophysical Properties of Fluid H₂O, J. Phys. Chem. Ref. Data 13
(1984). *Kestin et al.: skimmed. Haar et al.: not read.*

- **Brings:** the equation of state of water used by SUPCRT92.
- **Superseded by:** IAPWS-95.
- **Implemented:** nothing. It is the main source of the differences between
  our results and SUPCRT92's: up to 1.5 % in density at 5000 bar (see
  `doc/models.md` in `hkf`).

### Wolery (2020): H2OI95

T. J. Wolery, H2OI95: A Stand-Alone Fortran Code for Evaluating the IAPWS-95
Equation-of-State Model for Water, LLNL-TR-805304 (2020). *Not read
(cited by the code).*

- **Brings:** an IAPWS-95 implementation for geochemistry, and (its
  appendix A) the conversion of IAPWS-95's enthalpy and entropy to the
  apparent standard properties of the HKF tradition, anchored on CODATA's
  values (Cox et al., 1989).
- **Implemented:** in `hkf`'s `iapws_eos_t` (G, H and S of water). The
  extension does not use that G: it anchors water on the reference values
  of the database (see Helgeson and Kirkham, 1974a, and "Reference values of
  water" in `TODO.md`).

### Helgeson and Kirkham (1974a, b, 1976): HKF I-III

H. C. Helgeson and D. H. Kirkham, Theoretical prediction of the
thermodynamic behavior of aqueous electrolytes at high pressures and
temperatures: I. Summary of the thermodynamic/electrostatic properties of
the solvent, Am. J. Sci. 274, 1089-1198 (1974); II. Debye-Hückel parameters
for activity coefficients and relative partial molal properties, Am. J. Sci.
274, 1199-1261 (1974); III. Equation of state for aqueous species at
infinite dilution, Am. J. Sci. 276, 97-240 (1976). *Skimmed.*

- **Brings:** the electrostatic properties of water (dielectric constant,
  Born functions), Debye-Hückel parameters to 600 °C and 5 kb, the first HKF
  equation of state, and the triple-point values of water (U, S, H, A, G)
  on which SUPCRT92 anchors the properties of water.
- **Superseded by:** Helgeson, Kirkham and Flowers (1981), then Tanger and
  Helgeson (1988) for the equation of state; Johnson and Norton (1991) and
  IAPWS R8-97 for the dielectric constant.
- **Implemented:** the triple-point values, through SUPCRT92's code
  (`h2o92d.f`, `tpset` and `triple`): `-supcrt H2O` in
  `CALCULISTO_HKF_SPECIES` applies them to IAPWS-95's enthalpy and entropy
  (`hkf_logk.cpp`), so that water follows the convention with which
  SUPCRT92's species data were fitted.

## Dielectric constant of water

### Fernández et al. (1997): IAPWS R8-97

D. P. Fernández, A. R. H. Goodwin, E. W. Lemmon, J. M. H. Levelt Sengers and
R. C. Williams, A Formulation for the Static Permittivity of Water and Steam
at Temperatures from 238 K to 873 K at Pressures up to 1200 MPa, Including
Derivatives and Debye-Hückel Coefficients, J. Phys. Chem. Ref. Data 26, 1125
(1997). Release IAPWS R8-97. *Consulted (its review of previous
correlations).*

- **Brings:** the reference formulation of the dielectric constant, with
  its derivatives, from 238 to 873 K and up to 1200 MPa (the release states
  1000 MPa).
- **Supersedes:** the earlier correlations it reviews: Helgeson and Kirkham
  (1974a), Bradley and Pitzer (1979), Uematsu and Franck (1980), Archer and
  Wang (1990). It notes that Uematsu and Franck's temperature slope in the
  liquid is too small.
- **Implemented:** the `iapws` library (`r8.hpp`); `-dielectric iapws`, the
  default with `-eos iapws95` (`water.cpp`, `dielectric_iapws`), and the
  default dielectric model of `hkf`'s `iapws_eos_t`. Its range gives the
  warnings of `check_dielectric`.

### Bradley and Pitzer (1979)

D. J. Bradley and K. S. Pitzer, Thermodynamics of electrolytes. 12.
Dielectric properties of water and Debye-Hückel parameters to 350 °C and
1 kbar, J. Phys. Chem. 83, 1599-1603 (1979). *Not read.*

- **Brings:** PHREEQC's own dielectric constant (`calc_dielectrics`), a fit
  in T and P to 350 °C.
- **Implemented:** in PHREEQC; kept as `-dielectric phreeqc`. HKF does not
  accept it (no second derivatives).

### Uematsu and Franck (1980); Johnson and Norton (1991)

M. Uematsu and E. U. Franck, Static dielectric constant of water and steam,
J. Phys. Chem. Ref. Data 9, 1291 (1980), with the IAPS release of 1977.
*Consulted (eq. 1, Table 3, the release and its table).*
J. W. Johnson and D. Norton, Critical phenomena in hydrothermal systems:
state, thermodynamic, electrostatic, and transport properties of H₂O in the
critical region, Am. J. Sci. 291, 541 (1991). *Not read (its
coefficients are reproduced by Johnson et al., 1992, Table 1).*

- **Brings:** Uematsu and Franck: a polynomial in density and inverse
  temperature with ten coefficients, for the whole fluid region (to
  500 MPa, 273-823 K). Johnson and Norton: the same form, refitted so that
  the properties join those of Helgeson and Kirkham (1974a) below 350 °C and
  those of Pitzer (1983) above 550 °C; it is SUPCRT92's dielectric constant,
  valid from 0 to 1000 °C, 1 to 5000 bar and 0.05 to 1.10 g/cm³.
- **Implemented:** both, in `hkf`, with their ranges of validity in the
  warnings of `check_dielectric`:
  - Johnson and Norton: `dielectric_constant_johnson_norton_1991.hpp`,
    `-dielectric johnson_norton_1991`; first named after Uematsu and Franck
    (see "Findings" below);
  - Uematsu and Franck: `dielectric_constant_uematsu_franck_1980.hpp`,
    `-dielectric uematsu_franck_1980` (273.15-823.15 K, densities up to
    1150 kg/m³, about 500 MPa). Its test compares it with the release's
    table, computed with IFC-68 densities: within 0.3 % up to 100 MPa with
    IAPWS-95 densities; 1.1 % at 500 MPa, where the table used Juza's
    equation of state.

### Sverjensky et al. (2014)

D. A. Sverjensky, B. Harrison and D. Azzolini, Water in the deep Earth: The
dielectric constant and the solubilities of quartz and corundum to 60 kb and
1200 °C, Geochim. Cosmochim. Acta 129, 125-145 (2014). *Consulted (eq. 8,
Table 1, and the restriction of its use, p. 131).*

- **Brings:** an empirical dielectric constant, ε = exp(b₁T + b₂√T + b₃)
  ρ^(a₁T + a₂√T + a₃) (T in °C, ρ in g/cm³), fitted to the extrapolated
  equation of Franck et al. (1990) and to ab initio molecular dynamics, to
  extend HKF calculations to 60 kb and 1200 °C (the Deep Earth Water model).
  The authors state that it "is completely empirical and should only be used
  between 100 and 1200 °C when the pressure is at least 1.0 kb".
- **Extends:** Franck et al. (1990), Pitzer (1983).
- **Implemented:** `hkf`'s `dielectric_constant_sverjensky_2014.hpp` (eq. 8
  and Table 1, checked), `-dielectric sverjensky_2014`. The authors'
  restriction is quoted in the warnings of `check_dielectric` and
  `check_hkf` (`extension.cpp`), including for the reference state of HKF,
  25 °C and 1 bar, which is always outside its range.

### Franck et al. (1990)

E. U. Franck, S. Rosenzweig and M. Christoforakos, Calculation of the
dielectric constant of water to 1000 °C and very high pressures, Ber.
Bunsenges. Phys. Chem. 94, 199-203 (1990). *Skimmed.*

- **Brings:** a statistical-mechanical (dipolar hard sphere) extrapolation
  of the dielectric constant to 1000 °C and 1 g/cm³ (16 kbar).
- **Implemented:** in `hkf` (`franck_1990` in
  `dielectric_constant_sverjensky_2014.hpp`), not exposed by the extension.

## Aqueous species: the HKF model

### Tanger and Helgeson (1988)

J. C. Tanger IV and H. C. Helgeson, Calculation of the thermodynamic and
transport properties of aqueous species at high pressures and temperatures:
Revised equations of state for the standard partial molal properties of ions
and electrolytes, Am. J. Sci. 288, 19-98 (1988). *Skimmed.*

- **Brings:** the revised HKF equations of state (a₁-a₄, c₁, c₂, ω, with
  Θ = 228 K and Ψ = 2600 bar), with a nonsolvation term consistent with the
  pressure and temperature dependence of the solvent, and effective
  electrostatic radii that depend on T and P.
- **Supersedes:** the HKF equation of state of Helgeson, Kirkham and Flowers
  (1981) for the standard partial molal properties.
- **Implemented:** in `hkf` (`hkf.hpp`, aqueous species), through
  Johnson et al. (1992) and SUPCRT92's code.

### Shock et al. (1992): the g function

E. L. Shock, E. H. Oelkers, J. W. Johnson, D. A. Sverjensky and
H. C. Helgeson, Calculation of the thermodynamic properties of aqueous
species at high pressures and temperatures, J. Chem. Soc., Faraday Trans.
88, 803-826 (1992). *Not available; known through Johnson et al. (1992).*

- **Brings:** the solvent function g, which makes the effective radii of
  ions, hence their Born coefficients ω, depend on T and P. It was fitted to
  values retrieved from the supercritical dissociation constants of NaCl,
  available only for densities ≥ 0.35 g/cm³, which is why the properties of
  charged species are restricted to that range.
- **Implemented:** in `hkf` (`g` in `hkf.hpp`, SUPCRT92's `gShok2`). Its
  range gives the warnings of `check_hkf` (`extension.cpp`, see "Validity
  warnings of HKF" in `TODO.md`).

### Johnson, Oelkers and Helgeson (1992): SUPCRT92

J. W. Johnson, E. H. Oelkers and H. C. Helgeson, SUPCRT92: a software package
for calculating the standard molal thermodynamic properties of minerals,
gases, aqueous species, and reactions from 1 to 5000 bar and 0 to 1000 °C,
Computers & Geosciences 18, 899-947 (1992). *Studied.*

- **Brings:** the complete set of equations SUPCRT92 uses (water, Born
  functions, revised HKF equations, ω, g, minerals and gases), the ranges of
  validity of each, and the software and its database `sprons92.dat`.
- **Compiles:** Helgeson et al. (1978), Tanger and Helgeson (1988),
  Shock et al. (1992), Johnson and Norton (1991).
- **Implemented:**
  - in `hkf`: the aqueous species (eqs. 45, 59-62), ω (eqs. 55, 56, 63-65),
    the g function (eqs. 49-52, 66-76), minerals and gases following
    SUPCRT92's code (`getphr`, `getCpr`, `Cptrms`, `Vterms`, `pttrms`,
    `quartz`), checked against SUPCRT92's output on all its species (see
    `doc/models.md` in `hkf`);
  - in the extension: SUPCRT92's units and scale factors (`-units supcrt92`,
    `hkf_data.cpp`); its markers of missing values (999999, 999); its
    convention for water (`-supcrt H2O`); its gas constant
    (1.9872 cal/mol/K); its ranges of validity, as warnings (charged species
    below 0.35 g/cm³ and between 350 and 400 °C below 500 bar, neutral
    species below 0.05 g/cm³, beyond 1000 °C or 5 kb, minerals beyond 10 kb
    and their maximum temperature; volumes of charged species above 350 °C
    below 1000 bar, where SUPCRT92 computes only their Gibbs energy);
  - the reference values of the tests (`tests/hkf_logk.cpp`,
    `tests/hkf_volumes.cpp`), computed with SUPCRT92 built from its original
    sources.

### Helgeson, Kirkham and Flowers (1981): HKF IV

H. C. Helgeson, D. H. Kirkham and G. C. Flowers, Theoretical prediction of
the thermodynamic behavior of aqueous electrolytes by high pressures and
temperatures: IV. Calculation of activity coefficients, osmotic
coefficients, and apparent molal and standard and relative partial molal
properties to 600 °C and 5 kb, Am. J. Sci. 281, 1249-1516 (1981); errata in
Am. J. Sci. 282 (1982) and 285 (1985). *Consulted (appendix C, eqs. C-14
to C-17; Table 9).*

- **Brings:** the original HKF equation of state, and the activity model of
  the HKF tradition: a one-parameter extension of the Debye-Hückel equation,
  log γⱼ = −A_γ zⱼ² √Ī / (1 + å B_γ √Ī) + Γ_γ + b_γ Ī, with the ion size å
  and the extended term parameter b_γ of the dominant electrolyte.
- **Superseded by:** Tanger and Helgeson (1988) for the standard partial
  molal properties. The activity model was revised with the 1988 equations
  by Oelkers and Helgeson (1990, 1991).
- **Implemented:** the equation numbers of `hkf.hpp` refer to it. Its
  activity model, as revised by Oelkers and Helgeson (1990), for NaCl:
  `helgeson_nacl`. Its definitions of the extended term parameters (eqs.
  C-14 to C-17) and its b_H of NaCl at 25 °C (Table 9, 470 cal kg mol⁻²)
  served to correct Oelkers and Helgeson's eq. B-13 and Table A-1. Its
  mixture formulation and the parameters of other electrolytes are future
  work (`TODO.md`).

## Minerals and gases

### Helgeson et al. (1978)

H. C. Helgeson, J. M. Delany, H. W. Nesbitt and D. K. Bird, Summary and
critique of the thermodynamic properties of rock-forming minerals, Am. J.
Sci. 278-A, 1-229 (1978). *Consulted (eqs. 109-115, quartz and coesite).*

- **Brings:** the equations and data of minerals: Maier and Kelley (1932)
  heat capacities by temperature segment, phase transitions with their
  enthalpies, volumes and Clapeyron slopes, and the special treatment of
  quartz and coesite (eqs. 109-115), whose volume depends on temperature.
- **Implemented:** in `hkf`, through SUPCRT92's code. The derivation of
  eq. 111 shows that SUPCRT92's `Sstar` term is needed in either convention
  for the transitions crossed back by compression (question 11 in
  `TODO.md`).

## Activity coefficients

### Helgeson (1969): B-dot

H. C. Helgeson, Thermodynamics of hydrothermal systems at elevated
temperatures and pressures, Am. J. Sci. 267, 729-804 (1969). *Not read.*

- **Brings:** the B-dot model, log γⱼ = −A_γ zⱼ² √Ī / (1 + å B_γ √Ī) + Ḃ Ī,
  with Ḃ tabulated along the saturation curve to 300 °C and an ion size per
  species.
- **Implemented:** in PHREEQC (`LLNL_AQUEOUS_MODEL_PARAMETERS`,
  `-llnl_gamma`), the model of EQ3/6's data0, `llnl.dat` and Thermoddem
  (whose Ḃ table is data0's). The extension computes A_γ and B_γ from the
  selected water model, and reads the tables at their nearest end beyond
  their temperatures, with a warning (`llnl_temperature`). Option A of
  question 1 in `TODO.md`.

### Oelkers and Helgeson (1990)

E. H. Oelkers and H. C. Helgeson, Triple-ion anions and polynuclear
complexing in supercritical electrolyte solutions, Geochim. Cosmochim. Acta
54, 727-738 (1990). *Studied (activity coefficients and appendices A, B).*

- **Brings:**
  - the activity model of Helgeson, Kirkham and Flowers (1981) revised with
    the equations of Tanger and Helgeson (1988): b_γ of NaCl computed at T
    and P from an HKF-type equation using the Born functions (eqs. B-8 to
    B-13, Table A-1), up to 1000 °C and 5 kb (Table A-2); å of NaCl from
    the effective radii of Na⁺ and Cl⁻; the Γ_γ term; the Setchenow form
    for neutral species (eqs. A-14, A-15). Validated against Pitzer et al.
    (1984) for NaCl to 300 °C, 1 kb and about 2 mol/kg;
  - the predominance of triple ions (Na₂Cl⁺, NaCl₂⁻) and polynuclear
    complexes above the critical point at concentrations above about 0.5 to
    1 mol/kg: a speciation limited to ion pairs is then wrong, whatever the
    activity model.
- **Implemented:** the activity model `helgeson_nacl`
  (`CALCULISTO_ACTIVITY_MODEL`, chosen by the expert; `hkf_logk.cpp`,
  `nacl_activity`, and the hook `gammas` in `extension.cpp`), with its
  b_γ of NaCl at T and P (eq. B-12), å from the effective radii, Γ_γ, and
  γ = 1 apart from Γ_γ for neutral species. Three misprints were
  corrected, by reproducing Table A-2 (see "Findings" below). Its b_γ (0.064
  at 25 °C, −0.029 at 300 °C along the saturation curve) and the tabulated Ḃ
  of Helgeson (1969) (0.041 and 0) are two different parameter sets.

### Pitzer et al. (1984)

K. S. Pitzer, J. C. Peiper and R. H. Busey, Thermodynamic properties of
aqueous sodium chloride solutions, J. Phys. Chem. Ref. Data 13, 1-102
(1984). *Skimmed.*

- **Brings:** the reference equation for NaCl(aq) from 273 to 573 K,
  saturation pressure to 1 kbar, 0 to 6 mol/kg.
- **Implemented:** nothing; the reference against which Oelkers and
  Helgeson (1990) validate their b_γ, and a candidate for validating the
  activity model.

## NaCl-H₂O near the critical point

### Tanger and Pitzer (1989)

J. C. Tanger IV and K. S. Pitzer, Thermodynamics of NaCl-H₂O: A new
equation of state for the near-critical region and comparisons with other
equations for adjoining regions, Geochim. Cosmochim. Acta 53, 973-987
(1989). *Skimmed.*

- **Brings:** an equation of state for NaCl-H₂O from 250 to 600 °C,
  expanded around the critical point of water (with Haar, Gallagher and
  Kell's water), fitted to the vapor-liquid coexistence surface, and a
  review of the ranges of the other equations (Pitzer et al., 1984, to
  300 °C and 1 kb; Pitzer and Li, 1983, to 550 °C but not near the critical
  point).
- **Implemented:** nothing. It confirms that no ion-interaction activity
  model covers the near-critical region, and its coexistence curves could
  serve to check our saturation pressure of brines where it fails (question
  9 in `TODO.md`).

## Findings from the sources

- **`uematsu_1980` was Johnson and Norton (1991).** The coefficients of
  `hkf`'s `dielectric_constant_uematsu_1980.hpp` were those of Johnson et
  al. (1992, Table 1), "modified from Johnson and Norton (1991, table 19)":
  the functional form of Uematsu and Franck (1980) refitted by Johnson and
  Norton, that is, SUPCRT92's dielectric constant (which explains why it
  reproduced SUPCRT92's ε at 25 °C, 78.24 against 78.25), with Johnson and
  Norton's range (0-1000 °C, 1-5000 bar, 0.05-1.10 g/cm³), not the
  0-550 °C and 500 MPa its warning used. Renamed `johnson_norton_1991`, with
  the right range. Uematsu and Franck's own formulation was added as
  `uematsu_franck_1980`.
- **`hkf`'s Johnson and Norton coefficient a₄** was 19.55210925 instead of
  19.55210915 (Johnson et al., 1992, Table 1; SUPCRT92's `h2o92d.for`).
  Corrected; the effect was negligible.
- **Johnson et al. (1992), eqs. 59 and 60:** the c₁ terms are misprinted;
  SUPCRT92's code is right (`doc/models.md` in `hkf`).
- **Johnson et al. (1992), eqs. 78-80** and SUPCRT92's code differ for the
  transitions crossed back by compression (question 11 in `TODO.md`).
- **Oelkers and Helgeson (1990), appendix B:** eq. B-13 must read
  b_γ = −b_G / (2(2.303)RT) (as Helgeson et al., 1981, eqs. C-14 to C-17,
  imply), not −2(2.303) b_G / RT; in Table A-1, â₄ is 2.0302 × 10⁴ (the
  factor 10⁴ is missing), the value given as b_G at 25 °C (0.064) is b_γ,
  and b_S is 2.162 cal kg mol⁻² K⁻¹ (from b_H = 470, Helgeson et al., 1981,
  Table 9), not −22.0. Established by reproducing their Table A-2 within
  0.005 up to 300 °C and 5 kb.
- **SUPCRT92's data** are not always consistent between ΔfG, ΔfH and S
  (calcite dissolution: ΔG + TΔS = −2622.9 cal/mol, ΔH = −2633 cal/mol).
- **SUPCRT92's constants:** 41.84004 cm³ bar/cal (hkf: 41.84, from
  4.184 J/cal), molar mass of water 18.0152 g/mol, gas constant
  1.9872 cal/mol/K.
- **`hkf`'s Sverjensky et al. (2014)**: a comment gave its lower pressure
  limit as 0.1 kbar; the paper says 1.0 kb (the code itself does not use
  it). Corrected.

## Available but not yet read

In the project's library, relevant to the open questions:

- Oelkers and Helgeson (1991), Calculation of activity coefficients and
  degrees of formation of neutral ion pairs in supercritical electrolyte
  solutions, Geochim. Cosmochim. Acta 55: the Setchenow coefficients b_γ of
  neutral ion pairs used by Oelkers and Helgeson (1990); for question 1
  (neutral species).
- Helgeson, Kirkham and Flowers (1981), in full, and its errata (1982,
  1985): the parameters of electrolytes other than NaCl; for question 1.
- G. D. Miron, A. M. M. Leal and A. Yapparova, Thermodynamic properties of
  aqueous species calculated using the HKF model: how do different
  thermodynamic and electrostatic models for solvent water affect calculated
  aqueous properties?, Geofluids 2019, 5750390: the same question as our
  comparison of IAPWS and SUPCRT92's water models.
- A. N. Awolayo and B. M. Tutolo, PyGeochemCalc: a Python package for
  geochemical thermodynamic calculations from ambient to deep Earth
  conditions, Chem. Geol. 606, 120984 (2022): a comparable implementation.
- T. J. Wolery and C. F. Jové-Colón, Chemical thermodynamic data. 1. The
  concept of links to the chemical elements and the historical development
  of key thermodynamic data, Geochim. Cosmochim. Acta (2017): the key values
  (CODATA) on which databases are anchored, hence the reference values of
  water.
- Z. Zhang and Z. Duan, Prediction of the PVT properties of water over wide
  range of temperatures and pressures from molecular dynamics simulation,
  Phys. Earth Planet. Inter. 149, 335-354 (2005): implemented in `hkf`
  (`eos_h2o_zhang_duan_2005.hpp`), not used by the extension.
- C. E. Harvie and J. H. Weare (1980), C. E. Harvie et al. (1984),
  L. N. Plummer et al. (1988, PHRQPITZ): PHREEQC's Pitzer model.

Not in the library, cited by the project: Johnson and Norton (1991,
available but scanned without text, not read),
Shock et al. (1992), Helgeson (1969), Bradley and Pitzer (1979), Cox et al.
(1989, CODATA key values), Maier and Kelley (1932), Huber et al. (2009,
viscosity of water, IAPWS R12-08, used by PHREEQC), Appelo et al. (2014,
PHREEQC's molar volumes), Blanc et al. (2012, Thermoddem), Drummond (1981,
activity coefficient of CO₂ in data0).
