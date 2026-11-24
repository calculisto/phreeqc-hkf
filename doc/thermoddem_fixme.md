# Thermoddem: missing and inconsistent entries

This report lists the entries of the Thermoddem database that lack data needed by an HKF-based calculation, and the entries whose data are not internally consistent. It is intended for the Thermoddem team at the BRGM.

## Source

- File: `xml_thermoddem_lvl2_no-org_10jul26.xml`
- Origin: Thermoddem_MAJ2026, database version V1.10, created 2026-07-10T18:45:03
- Contents: 125 primary species entries (86 distinct names), 84 secondary species, 867 other aqueous species, 776 minerals, 23 gases.

## Conventions assumed

We interpreted the file as follows. All checks below depend on these interpretations; please tell us if any of them is wrong.

- `DeltaG` and `HF` are standard Gibbs energies and enthalpies of formation from the elements, in J/mol; `S` is in J/mol/K; `CP` in J/mol/K; `VolumeMolaire` in cm³/mol.
- The HKF parameters (`A1`…`A4`, `C1`, `C2`, `Omega`) are the SUPCRT92-scaled values (a₁×10, a₂×10⁻², a₄×10⁻⁴, c₂×10⁻⁴, ω×10⁻⁵) expressed in joules, that is the calorie values multiplied by `Cal_Joules` = 4.184.
- `Maier_Kelley` gives Cp = A + B·10⁻³·T + C·10⁵/T², in J/mol/K, up to `Tmax`, in K (for example 848 K for α-quartz, the α–β transition at 575 °C; 368.54 K for α-sulfur, its transition at 95.4 °C).
- Aqueous species: `ReactionChimique` is a formation reaction. A component with a negative coefficient is a reactant, and the species is a product: Σ νᵢ·Componentᵢ + Species = 0, with log K = −(ΔfG(Species) + Σ νᵢ·ΔfG(Componentᵢ)) / (RT ln 10).
- Minerals and gases: `ReactionChimique` is a dissolution reaction: Phase = Σ νᵢ·Componentᵢ, with log K = −(Σ νᵢ·ΔfG(Componentᵢ) − ΔfG(Phase)) / (RT ln 10).
- `Polynome` gives log K = A + B·T + C/T + D·log₁₀T + E/T², with T in K.

With these conventions, ΔfG reproduces the published log K at 25 °C, within 0.02, for all aqueous species and gases and for all but a few minerals (see section 1.1).

## Summary

| Check | Entries concerned |
|---|---|
| 1.1 ΔfG does not reproduce the published log K at 25 °C (deviation ≥ 0.02) | 16 |
| 1.2 Tabulated Cp° at 25 °C differs from the Cp° computed from the HKF parameters (deviation > 1 J/mol/K) | 185 |
| 1.3 The log K polynomial departs from the tabulated log K points (deviation > 0.05) | 112 |
| 1.4 Mineral Cp° at 25 °C negative or above the Dulong-Petit limit (3R per atom, +10 %) | 20 |
| 1.5 Tmax at or below 300 K (27 °C) | 8 |
| 2.1 Aqueous species without HKF parameters | 173 |
| 2.2 Minerals without Maier-Kelley Cp, S, ΔfH or molar volume | 234 |
| 2.3 Gases without molar volume | 14 |

Checks that found no problem are listed in section 3.

## 1. Inconsistent entries

### 1.1 ΔfG does not reproduce the published log K at 25 °C

log K (polynomial) is the value of `Polynome` at 298.15 K; log K (point) is the tabulated `LogK` at 25 °C when present; log K (ΔfG) is computed from the `DeltaG` values of the entry and of the components of its reaction. Sorted by decreasing deviation.

All entries concerned are minerals, and the deviations are small (at most 0.075). Most involve large stoichiometric coefficients, which suggests that `DeltaG` was rounded after log K was fixed, or the reverse.

| Entry | Type | Reaction | log K (polynomial) | log K (point) | log K (ΔfG) | Deviation | ΔfG reference |
|---|---|---|---:|---:|---:|---:|---|
| Connellite | minerals | Connellite + 62 H+ = 8 Cl- + 37 Cu+2 + 2 SO4-2 + 70 H2O | 188.071 | 188.071 | 187.997 | 0.075 | 00pui |
| Ettringite(Fe) | minerals | Ettringite(Fe) + 12 H+ = 6 Ca+2 + 2 Fe+3 + 3 SO4-2 + 38 H2O | 54.589 | 54.589 | 54.548 | 0.041 | 10bbla/bou |
| Ettringite | minerals | Ettringite + 12 H+ = 2 Al+3 + 6 Ca+2 + 3 SO4-2 + 38 H2O | 57.009 | 57.009 | 56.968 | 0.041 | 10bbla/bou |
| Ettringite(Cr) | minerals | Ettringite(Cr) + 12 H+ = 2 Al+3 + 6 Ca+2 + 3 CrO4-2 + 38 H2O | 60.279 | 60.279 | 60.238 | 0.040 | 00per/pal |
| Hemicarboaluminate | minerals | Hemicarboaluminate + 27 H+ = 4 Al+3 + HCO3- + 8 Ca+2 + 35 H2O | 183.696 | 183.696 | 183.659 | 0.037 | 10bbla/bou |
| Ferricopiapite | minerals | Ferricopiapite + 3 H+ = 5 Fe+3 + 6 SO4-2 + 22 H2O | -20.491 | -20.491 | -20.515 | 0.024 | Internal calculation |
| Copiapite | minerals | Copiapite + 2 H+ = 4 Fe+3 + 6 SO4-2 + Fe+2 + 22 H2O | -16.563 | -16.563 | -16.587 | 0.024 | Internal calculation |
| Bilinite | minerals | Bilinite = 2 Fe+3 + 4 SO4-2 + Fe+2 + 22 H2O | -16.343 | -16.343 | -16.368 | 0.024 | Internal calculation |
| Halotrichite | minerals | Halotrichite = 2 Al+3 + Fe+2 + 4 SO4-2 + 22 H2O | -8.239 | -8.239 | -8.263 | 0.024 | Internal calculation |
| Mg3(PO4)2:22H2O | minerals | Mg3(PO4)2:22H2O + 4 H+ = 3 Mg+2 + 2 H2PO4- + 22 H2O | 16.022 | 16.022 | 15.999 | 0.024 | 63tay/fra |
| Schwertmannite | minerals | Schwertmannite + 22 H+ = 8 Fe+3 + SO4-2 + 22 H2O | 8.982 | 8.982 | 8.959 | 0.024 | 04maj/nav |
| Hydrocalumnite(Cr) | minerals | Hydrocalumnite(Cr) + 12 H+ = 2 Al+3 + 4 Ca+2 + CrO4-2 + 21 H2O | 71.341 | 71.341 | 71.319 | 0.022 | 01per/pal |
| C4FH13 | minerals | C4FH13 + 14 H+ = 4 Ca+2 + 2 Fe+3 + 20 H2O | 95.142 | 95.142 | 95.121 | 0.021 | Internal calculation |
| C4AH13 | minerals | C4AH13 + 14 H+ = 2 Al+3 + 4 Ca+2 + 20 H2O | 103.670 | 103.670 | 103.649 | 0.021 | 10bbla/bou |
| Voltaite | minerals | Voltaite = 5 Fe+2 + 2 K+ + 12 SO4-2 + 4 Fe+3 + 18 H2O | -38.234 | -38.234 | -38.254 | 0.020 | Internal calculation |
| Hydroxichloride(Ca:13H2O) | minerals | Hydroxichloride(Ca:13H2O) + 6 H+ = 4 Ca+2 + 2 Cl- + 19 H2O | 68.749 | 68.749 | 68.729 | 0.020 | 84har/mol |

### 1.2 Tabulated Cp° differs from the HKF parameters

Cp° (HKF) is computed at 25 °C and 1 bar from the HKF parameters of the entry, with the revised HKF equations (Tanger and Helgeson 1988; Shock et al. 1992) and the properties of water from IAPWS-95 and IAPWS R8-97. The same calculation reproduces the tabulated molar volumes of all aqueous species with HKF parameters (section 3), so the difference is in the heat capacity data. Sorted by decreasing deviation.

| Species | Charge | Cp° tabulated (J/mol/K) | Cp° from HKF (J/mol/K) | Deviation | Cp° reference |
|---|---:|---:|---:|---:|---|
| ZnHAsO4 | 0 | 3685.97 | 3491.95 | 194.02 | 07mar/acc |
| ZnBr2 | 0 | 450.25 | 602.98 | 152.73 | 18las/bla |
| CaCO3 | 0 | 108.57 | 41.69 | 66.88 | 97sve/sho, 21las/and |
| CO2 | 0 | 185.07 | 240.17 | 55.10 | 14app/par, 21dos/and |
| MgCO3 | 0 | -284.54 | -337.53 | 52.99 | 97sve/sho, 21las/and |
| HBr | 0 | 172.36 | 124.64 | 47.72 | 18las/bla |
| NaHCO3 | 0 | 65.25 | 24.39 | 40.86 | 21las/and |
| CuO | 0 | 22.61 | -2.83 | 25.44 | 97asho/sas |
| NaOH | 0 | 117.55 | 142.35 | 24.80 | 95pok/hel |
| H4P2O7 | 0 | 221.77 | 243.44 | 21.67 | 97asho/sas |
| HNbO3 | 0 | 113.22 | 129.45 | 16.23 | 97asho/sas |
| H2N2O2 | 0 | 145.93 | 161.34 | 15.41 | 97asho/sas |
| H2S2O4 | 0 | 139.82 | 154.71 | 14.89 | 97asho/sas |
| H2SeO3 | 0 | 131.37 | 145.58 | 14.21 | 97asho/sas |
| H2S2O3 | 0 | 101.90 | 113.66 | 11.76 | 97asho/sas |
| HClO2 | 0 | 101.90 | 113.66 | 11.76 | 97asho/sas |
| CF4 | 0 | 453.16 | 464.47 | 11.31 | 01sch/sho |
| H3PO3 | 0 | 92.67 | 103.70 | 11.03 | 97asho/sas |
| HNO3 | 0 | 63.49 | 74.05 | 10.56 | 97asho/sas |
| SmO2H | 0 | -539.64 | -529.30 | 10.34 | 95haa/sho |
| HAlO2 | 0 | 184.43 | 174.10 | 10.33 | 95pok/hel |
| EuO2H | 0 | -506.58 | -496.25 | 10.33 | 95haa/sho |
| HIO3 | 0 | 69.31 | 78.41 | 9.10 | 97asho/sas |
| SF6 | 0 | 602.62 | 611.58 | 8.96 | 01sch/sho |
| CH4 | 0 | 247.59 | 256.39 | 8.80 | 01sch/sho |
| He | 0 | 146.45 | 155.14 | 8.69 | 89bsho/hel, 01sch/sho |
| Ne | 0 | 156.58 | 165.19 | 8.61 | 89bsho/hel, 01sch/sho |
| N2 | 0 | 225.01 | 233.41 | 8.40 | 89bsho/hel, 01sch/sho |
| H2 | 0 | 157.76 | 166.06 | 8.30 | 89bsho/hel, 01sch/sho |
| NF3 | 0 | 337.26 | 345.55 | 8.29 | 01sch/sho |
| H3AsO4 | 0 | 113.15 | 104.92 | 8.23 | 08per/pok |
| CO | 0 | 260.84 | 269.00 | 8.16 | 93sho/mck, 01sch/sho |
| O2 | 0 | 225.42 | 233.45 | 8.03 | 89bsho/hel, 01sch/sho |
| Ar | 0 | 156.58 | 164.55 | 7.97 | 89bsho/hel, 01sch/sho |
| NO | 0 | 218.99 | 226.78 | 7.79 | 01sch/sho |
| Kr | 0 | 232.54 | 240.18 | 7.64 | 89bsho/hel, 01sch/sho |
| H3VO4 | 0 | 71.36 | 79.00 | 7.64 | 97asho/sas |
| H3PO4 | 0 | 90.26 | 97.84 | 7.58 | 89bsho/hel |
| H3PO2 | 0 | 50.56 | 58.10 | 7.54 | 97asho/sas |
| Xe | 0 | 333.69 | 341.01 | 7.32 | 89bsho/hel, 01sch/sho |
| PH3 | 0 | 203.58 | 210.55 | 6.97 | 01sch/sho |
| AsH3 | 0 | 178.66 | 185.58 | 6.92 | 01sch/sho |
| Rn | 0 | 333.69 | 340.58 | 6.89 | 89bsho/hel, 01sch/sho |
| CsCl | 0 | -92.71 | -99.59 | 6.88 | 97sve/sho |
| N2O | 0 | 21.42 | 27.77 | 6.35 | 01sch/sho |
| HClO | 0 | 31.39 | 37.36 | 5.97 | 97asho/sas |
| HBrO | 0 | 31.03 | 36.95 | 5.92 | 97asho/sas |
| HNO2 | 0 | 22.23 | 27.42 | 5.19 | 97asho/sas |
| H2S | 0 | 173.82 | 178.88 | 5.06 | 89bsho/hel, 01sch/sho |
| H4SiO4 | 0 | 158.36 | 153.88 | 4.48 | 24wal |
| As(OH)3 | 0 | 89.27 | 84.99 | 4.28 | 08per/pok |
| ClO2 | 0 | -52.40 | -48.15 | 4.25 | 01sch/sho |
| HCN | 0 | 166.00 | 169.83 | 3.83 | 93sho/mck |
| CsI | 0 | -98.23 | -101.68 | 3.45 | 97sve/sho |
| NaAlO2 | 0 | 168.00 | 171.44 | 3.44 | 95pok/hel |
| Ge(OH)4 | 0 | 212.78 | 209.68 | 3.10 | 05pok/rou |
| NH3 | 0 | 62.48 | 65.13 | 2.65 | 89bsho/hel, 01sch/sho |
| NaBr | 0 | 30.65 | 33.06 | 2.41 | 97sve/sho |
| Ti(OH)4 | 0 | 852.22 | 850.07 | 2.15 | 01ste |
| Hg | 0 | 408.04 | 409.89 | 1.85 | 05bes/app |
| KOH | 0 | 3.50 | 5.22 | 1.72 | 97apok/hel |
| KAlO2 | 0 | 16.14 | 17.86 | 1.72 | 97apok/hel |
| B(OH)3 | 0 | 108.30 | 106.68 | 1.62 | 06aki/vor |
| Sb(OH)3 | 0 | 279.58 | 277.99 | 1.59 | 03zot/shi |
| Hg(HS)2 | 0 | 145.70 | 147.01 | 1.31 | 05bes/app |
| Pb(HS)2 | 0 | 160.49 | 161.80 | 1.31 | 97sve/sho |
| MnSO4 | 0 | -87.66 | -86.35 | 1.31 | 97sve/sho |
| KH2AsO4 | 0 | 93.55 | 94.86 | 1.31 | 07mar/acc |
| NaH2AsO4 | 0 | 161.71 | 163.02 | 1.31 | 07mar/acc |
| PbF2 | 0 | 75.19 | 76.50 | 1.31 | 97sve/sho |
| SrHAsO4 | 0 | -34.58 | -33.27 | 1.31 | 07mar/acc |
| NiHAsO4 | 0 | -41.64 | -40.33 | 1.31 | 07mar/acc |
| FeHAsO4 | 0 | -25.38 | -24.07 | 1.31 | 07mar/acc |
| PbCl2 | 0 | 6.90 | 8.21 | 1.31 | 97sve/sho |
| MnHAsO4 | 0 | -9.12 | -7.81 | 1.31 | 07mar/acc |
| FeAsO4 | 0 | -362.88 | -361.57 | 1.31 | 07mar/acc |
| CaCl2 | 0 | 128.07 | 129.38 | 1.31 | 97sve/sho |
| CoHAsO4 | 0 | -24.95 | -23.64 | 1.31 | 07mar/acc |
| LiCl | 0 | 83.47 | 84.78 | 1.31 | 97sve/sho |
| AgNO3 | 0 | 129.41 | 130.72 | 1.31 | 97sve/sho |
| BeCl2 | 0 | 240.10 | 241.41 | 1.31 | 97sve/sho |
| BeF2 | 0 | 282.75 | 284.06 | 1.31 | 97sve/sho |
| AgH2AsO3 | 0 | 110.37 | 111.68 | 1.31 | 07mar/acc |
| AlAsO4 | 0 | -257.62 | -256.31 | 1.31 | 07mar/acc |
| CdF2 | 0 | 244.18 | 245.49 | 1.31 | 97sve/sho |
| FeCl2 | 0 | 120.71 | 122.02 | 1.31 | 97sve/sho |
| Hg(OH)2 | 0 | 71.32 | 72.63 | 1.31 | 05bes/app |
| CdCl2 | 0 | 201.53 | 202.84 | 1.31 | 97sve/sho |
| NaH2AsO3 | 0 | 121.54 | 122.85 | 1.31 | 07mar/acc |
| TlF | 0 | -69.92 | -68.61 | 1.31 | 97sve/sho |
| MgHAsO4 | 0 | -14.42 | -13.11 | 1.31 | 07mar/acc |
| CuCl2 | 0 | 225.41 | 226.72 | 1.31 | 97sve/sho |
| TlCl | 0 | -87.78 | -86.47 | 1.31 | 97sve/sho |
| CuHAsO4 | 0 | -15.96 | -14.65 | 1.31 | 07mar/acc |
| NaF | 0 | 45.40 | 46.71 | 1.31 | 97sve/sho |
| CaHAsO4 | 0 | -23.79 | -22.48 | 1.31 | 07mar/acc |
| BaCO3 | 0 | -145.39 | -144.08 | 1.31 | 97sve/sho |
| AgF | 0 | 43.99 | 45.29 | 1.30 | 97sve/sho |
| H3As3S6 | 0 | 437.19 | 438.49 | 1.30 | 05bes/app |
| HgCl2 | 0 | 304.35 | 305.65 | 1.30 | 97sve/sho |
| PbHAsO4 | 0 | -45.91 | -44.61 | 1.30 | 07mar/acc |
| Sr(CO3) | 0 | -137.65 | -136.35 | 1.30 | 97sve/sho |
| H2Sb2S4 | 0 | 296.44 | 297.74 | 1.30 | 05bes/app |
| LiOH | 0 | 27.29 | 28.33 | 1.04 | 97asho/sas |
| CsOH | 0 | -134.63 | -133.59 | 1.04 | 97asho/sas |
| HScO2 | 0 | -385.67 | -384.63 | 1.04 | 97asho/sas |
| PdCl2 | 0 | 156.99 | 158.03 | 1.04 | 98sas/sho |
| BeO | 0 | 53.65 | 54.69 | 1.04 | 97asho/sas |
| PrCl3 | 0 | -326.35 | -325.31 | 1.04 | 95haa/sho |
| RbOH | 0 | -116.22 | -115.18 | 1.04 | 97asho/sas |
| DyO2H | 0 | -474.37 | -473.33 | 1.04 | 95haa/sho |
| RhCl2 | 0 | 89.03 | 90.07 | 1.04 | 98sas/sho |
| FeO | 0 | -1.16 | -0.12 | 1.04 | 97asho/sas |
| NiO | 0 | 40.68 | 41.72 | 1.04 | 97asho/sas |
| TlOH | 0 | -118.73 | -117.69 | 1.04 | 97asho/sas |
| LaCl3 | 0 | -223.90 | -222.86 | 1.04 | 95haa/sho |
| PdSO4 | 0 | -85.09 | -84.05 | 1.04 | 98sas/sho |
| ErF3 | 0 | -62.41 | -61.37 | 1.04 | 95haa/sho |
| TmF3 | 0 | -62.41 | -61.37 | 1.04 | 95haa/sho |
| SnO | 0 | -136.72 | -135.68 | 1.04 | 97asho/sas |
| DyCl3 | 0 | -53.15 | -52.11 | 1.04 | 95haa/sho |
| GdCl3 | 0 | -183.54 | -182.50 | 1.04 | 95haa/sho |
| PrF3 | 0 | -254.89 | -253.85 | 1.04 | 95haa/sho |
| NdCl3 | 0 | -410.17 | -409.13 | 1.04 | 95haa/sho |
| LaF3 | 0 | -152.44 | -151.40 | 1.04 | 95haa/sho |
| LaO2H | 0 | -520.81 | -519.78 | 1.03 | 95haa/sho |
| YbO2H | 0 | -458.05 | -457.02 | 1.03 | 95haa/sho |
| PrO2H | 0 | -562.65 | -561.62 | 1.03 | 95haa/sho |
| TbO2H | 0 | -491.94 | -490.91 | 1.03 | 95haa/sho |
| NdO2H | 0 | -557.21 | -556.18 | 1.03 | 95haa/sho |
| EuCl3 | 0 | -205.27 | -204.24 | 1.03 | 95haa/sho |
| RhSO4 | 0 | -100.61 | -99.58 | 1.03 | 98sas/sho |
| GdF3 | 0 | -112.08 | -111.05 | 1.03 | 95haa/sho |
| HoCl3 | 0 | -102.82 | -101.79 | 1.03 | 95haa/sho |
| HInO2 | 0 | -360.98 | -359.95 | 1.03 | 97asho/sas |
| RhCl3 | 0 | -6.58 | -5.55 | 1.03 | 98sas/sho |
| CeCl3 | 0 | -267.36 | -266.33 | 1.03 | 95haa/sho |
| NdF3 | 0 | -338.71 | -337.68 | 1.03 | 95haa/sho |
| DyF3 | 0 | 18.31 | 19.34 | 1.03 | 95haa/sho |
| TmO2H | 0 | -436.71 | -435.68 | 1.03 | 95haa/sho |
| RuCl3 | 0 | 226.26 | 227.29 | 1.03 | 98sas/sho |
| HfO2 | 0 | 243.19 | 244.22 | 1.03 | 97asho/sas |
| LuCl3 | 0 | -62.46 | -61.43 | 1.03 | 95haa/sho |
| PdO | 0 | -20.82 | -19.79 | 1.03 | 98sas/sho |
| EuF3 | 0 | -133.81 | -132.78 | 1.03 | 95haa/sho |
| ErO2H | 0 | -433.78 | -432.75 | 1.03 | 95haa/sho |
| PtSO4 | 0 | -90.65 | -89.62 | 1.03 | 98sas/sho |
| RhO | 0 | 26.46 | 27.49 | 1.03 | 98sas/sho |
| HYO2 | 0 | -404.91 | -403.88 | 1.03 | 97asho/sas |
| EuF2 | 0 | 412.88 | 413.91 | 1.03 | 95haa/sho |
| CeF3 | 0 | -195.90 | -194.87 | 1.03 | 95haa/sho |
| UO2 | 0 | 78.76 | 79.79 | 1.03 | 97bsho/sas |
| HUO2 | 0 | -606.16 | -605.13 | 1.03 | 97bsho/sas |
| HFeO2 | 0 | -313.28 | -312.25 | 1.03 | 97asho/sas |
| CeO2H | 0 | -564.32 | -563.29 | 1.03 | 95haa/sho |
| RuCl2 | 0 | 103.73 | 104.76 | 1.03 | 98sas/sho |
| YbF3 | 0 | -127.60 | -126.57 | 1.03 | 95haa/sho |
| HoF3 | 0 | -31.36 | -30.33 | 1.03 | 95haa/sho |
| MgSO4 | 0 | -92.03 | -91.00 | 1.03 | 97mcc/sho |
| TbCl3 | 0 | -186.64 | -185.61 | 1.03 | 95haa/sho |
| EuCl2 | 0 | 371.90 | 372.93 | 1.03 | 95haa/sho |
| HCrO2 | 0 | -158.89 | -157.86 | 1.03 | 97asho/sas |
| KCl | 0 | 45.28 | 46.31 | 1.03 | 97bpok/hel |
| MnO | 0 | -54.29 | -53.26 | 1.03 | 97asho/sas |
| SmCl3 | 0 | -413.27 | -412.24 | 1.03 | 95haa/sho |
| UO2OH | 0 | 102.61 | 103.64 | 1.03 | 97bsho/sas |
| LuO2H | 0 | -360.14 | -359.11 | 1.03 | 95haa/sho |
| CoO | 0 | 18.93 | 19.96 | 1.03 | 97asho/sas |
| GdO2H | 0 | -561.39 | -560.36 | 1.03 | 95haa/sho |
| LuF3 | 0 | 9.00 | 10.03 | 1.03 | 95haa/sho |
| UO3 | 0 | -4.50 | -3.47 | 1.03 | 97bsho/sas |
| RuO | 0 | 16.42 | 17.45 | 1.03 | 98sas/sho |
| PtCl2 | 0 | 133.12 | 134.15 | 1.03 | 98sas/sho |
| PbO | 0 | -176.88 | -175.85 | 1.03 | 97asho/sas |
| RuSO4 | 0 | -97.30 | -96.27 | 1.03 | 98sas/sho |
| TbF3 | 0 | -115.18 | -114.15 | 1.03 | 95haa/sho |
| YbCl3 | 0 | -161.40 | -160.37 | 1.03 | 95haa/sho |
| HTlO2 | 0 | -608.25 | -607.22 | 1.03 | 97asho/sas |
| ZrO2 | 0 | 231.06 | 232.09 | 1.03 | 97asho/sas |
| CdO | 0 | -45.92 | -44.89 | 1.03 | 97asho/sas |
| SmF3 | 0 | -341.81 | -340.78 | 1.03 | 95haa/sho |
| PtO | 0 | -4.08 | -3.05 | 1.03 | 98sas/sho |
| HoO2H | 0 | -487.75 | -486.72 | 1.03 | 95haa/sho |
| ErCl3 | 0 | -133.86 | -132.83 | 1.03 | 95haa/sho |
| TmCl3 | 0 | -133.86 | -132.83 | 1.03 | 95haa/sho |

### 1.3 log K polynomial departs from the tabulated log K points

Largest deviation between `Polynome` and the `LogK` points of the entry. Sorted by decreasing deviation.

| Entry | Type | Largest deviation | At T (°C) | P (bar) | log K (point) | log K (polynomial) |
|---|---|---:|---:|---:|---:|---:|
| ZnBr4-2 | other aqueous species | 0.416 | 250 | 39.76 | 13.479 | 13.895 |
| Voltaite | minerals | 0.379 | 250 | 39.76 | -80.364 | -80.743 |
| Connellite | minerals | 0.293 | 250 | 39.76 | 67.397 | 67.105 |
| ZnHCO3+ | other aqueous species | 0.273 | 250 | 39.76 | 5.884 | 6.156 |
| Chiolite | minerals | 0.212 | 250 | 39.76 | -98.744 | -98.956 |
| Fe11S12 | minerals | 0.210 | 250 | 39.76 | -78.726 | -78.936 |
| Fe10S11 | minerals | 0.192 | 250 | 39.76 | -71.972 | -72.165 |
| Antigorite | minerals | 0.190 | 250 | 39.76 | 221.550 | 221.360 |
| Ferricopiapite | minerals | 0.187 | 250 | 39.76 | -39.695 | -39.882 |
| Copiapite | minerals | 0.187 | 250 | 39.76 | -34.159 | -34.346 |
| Fe9S10 | minerals | 0.174 | 250 | 39.76 | -66.069 | -66.243 |
| Ni9S8 | minerals | 0.146 | 250 | 39.76 | -42.969 | -43.116 |
| Pentlandite | minerals | 0.141 | 250 | 39.76 | -67.148 | -67.289 |
| Fe7.016S8 | minerals | 0.139 | 250 | 39.76 | -54.396 | -54.535 |
| ZnHAsO4 | other aqueous species | 0.125 | 250 | 39.76 | 14.002 | 13.876 |
| Romerite | minerals | 0.123 | 250 | 39.76 | -20.290 | -20.414 |
| Glaserite | minerals | 0.123 | 250 | 39.76 | -7.560 | -7.683 |
| Bilinite | minerals | 0.123 | 250 | 39.76 | -12.952 | -13.075 |
| Halotrichite | minerals | 0.119 | 250 | 39.76 | -10.018 | -10.137 |
| H3As3S6 | other aqueous species | 0.118 | 250 | 39.76 | 73.649 | 73.767 |
| H2As3S6- | other aqueous species | 0.118 | 250 | 39.76 | 71.528 | 71.646 |
| Ettringite(Fe) | minerals | 0.114 | 250 | 39.76 | 24.683 | 24.569 |
| SF6 | other aqueous species | 0.114 | 250 | 39.76 | -17.063 | -16.949 |
| Ettringite | minerals | 0.111 | 250 | 39.76 | 23.570 | 23.459 |
| Ettringite(Cr) | minerals | 0.111 | 250 | 39.76 | 18.252 | 18.141 |
| ZnBr2 | other aqueous species | 0.105 | 250 | 39.76 | 10.524 | 10.629 |
| HAs3S6-2 | other aqueous species | 0.094 | 250 | 39.76 | 64.855 | 64.949 |
| Fe2(SO4)3 | minerals | 0.092 | 250 | 39.76 | -26.855 | -26.947 |
| Kornelite | minerals | 0.092 | 250 | 39.76 | -20.992 | -21.084 |
| Coquimbite | minerals | 0.092 | 250 | 39.76 | -19.216 | -19.308 |
| Cryolite | minerals | 0.092 | 250 | 39.76 | -36.495 | -36.587 |
| Cr2(SO4)3(s) | minerals | 0.091 | 250 | 39.76 | -25.608 | -25.699 |
| Malladrite | minerals | 0.090 | 250 | 39.76 | -31.706 | -31.795 |
| Hieratite | minerals | 0.089 | 250 | 39.76 | -28.907 | -28.996 |
| Ni(CN)5-3 | other aqueous species | 0.085 | 250 | 39.76 | 21.028 | 21.113 |
| Chlorapatite(Synth) | minerals | 0.076 | 250 | 39.76 | -10.900 | -10.977 |
| Fluorapatite(Natur) | minerals | 0.076 | 250 | 39.76 | -15.769 | -15.845 |
| CF4 | other aqueous species | 0.073 | 250 | 39.76 | -1.063 | -0.990 |
| Bornite(alpha) | minerals | 0.072 | 250 | 39.76 | -68.618 | -68.690 |
| SmF4- | other aqueous species | 0.070 | 250 | 39.76 | 8.787 | 8.857 |
| Hydromagnesite | minerals | 0.070 | 250 | 39.76 | 6.839 | 6.769 |
| Dypingite | minerals | 0.070 | 250 | 39.76 | 16.976 | 16.907 |
| Jarosite(Cr) | minerals | 0.070 | 250 | 39.76 | -28.668 | -28.738 |
| NdF4- | other aqueous species | 0.070 | 250 | 39.76 | 8.770 | 8.840 |
| Jarosite(Na) | minerals | 0.069 | 250 | 39.76 | -17.454 | -17.523 |
| Jarosite(K) | minerals | 0.069 | 250 | 39.76 | -24.555 | -24.623 |
| Ga(OH)4- | other aqueous species | 0.068 | 250 | 39.76 | -10.696 | -10.764 |
| Huntite | minerals | 0.068 | 250 | 39.76 | -6.630 | -6.699 |
| Doralcharite | minerals | 0.068 | 250 | 39.76 | -25.961 | -26.029 |
| Jarosite(H) | minerals | 0.068 | 250 | 39.76 | -25.253 | -25.320 |
| Greigite | minerals | 0.068 | 250 | 39.76 | -23.315 | -23.383 |
| Linnaeite | minerals | 0.067 | 250 | 39.76 | -37.804 | -37.871 |
| NdCl4- | other aqueous species | 0.067 | 250 | 39.76 | -0.646 | -0.579 |
| Ni(CN)4-2 | other aqueous species | 0.067 | 250 | 39.76 | 22.279 | 22.346 |
| SmCl4- | other aqueous species | 0.067 | 250 | 39.76 | -0.900 | -0.833 |
| ZnBr+ | other aqueous species | 0.066 | 250 | 39.76 | 4.318 | 4.384 |
| PrCl4- | other aqueous species | 0.066 | 250 | 39.76 | -0.115 | -0.049 |
| Orpiment | minerals | 0.065 | 250 | 39.76 | -44.029 | -44.095 |
| Alunite(Na) | minerals | 0.065 | 250 | 39.76 | -23.563 | -23.628 |
| Berthierite | minerals | 0.065 | 250 | 39.76 | -42.283 | -42.348 |
| CeCl4- | other aqueous species | 0.064 | 250 | 39.76 | 0.663 | 0.727 |
| Fluorpargasite | minerals | 0.064 | 250 | 39.76 | 18.986 | 18.922 |
| Glauberite | minerals | 0.064 | 250 | 39.76 | -2.225 | -2.289 |
| RuCl6-3 | other aqueous species | 0.064 | 250 | 39.76 | -12.346 | -12.283 |
| K2SO4.FeSO4:6H2O | minerals | 0.063 | 250 | 39.76 | 6.360 | 6.297 |
| TlCl4- | other aqueous species | 0.063 | 250 | 39.76 | 19.078 | 19.141 |
| Alunite(K) | minerals | 0.063 | 250 | 39.76 | -24.552 | -24.615 |
| Krausite(Cr) | minerals | 0.062 | 250 | 39.76 | -24.362 | -24.424 |
| Sr5(PO4)3(OH) | minerals | 0.062 | 250 | 39.76 | -14.355 | -14.417 |
| Hydroxyapatite(Natur) | minerals | 0.062 | 250 | 39.76 | -3.982 | -4.043 |
| Leonite | minerals | 0.062 | 250 | 39.76 | -4.242 | -4.303 |
| Picromerite | minerals | 0.062 | 250 | 39.76 | -2.169 | -2.231 |
| Yavapaiite | minerals | 0.061 | 250 | 39.76 | -15.485 | -15.546 |
| CoCl4-2 | other aqueous species | 0.061 | 250 | 39.76 | -2.184 | -2.122 |
| H2Sb2S4 | other aqueous species | 0.061 | 250 | 39.76 | 39.424 | 39.485 |
| Stibnite | minerals | 0.061 | 250 | 39.76 | -36.590 | -36.651 |
| BeF4-2 | other aqueous species | 0.059 | 250 | 39.76 | 32.948 | 33.007 |
| SiF6-2 | other aqueous species | 0.058 | 250 | 39.76 | 26.071 | 26.129 |
| Lammuchangite | minerals | 0.058 | 250 | 39.76 | -17.850 | -17.909 |
| NF3 | other aqueous species | 0.058 | 250 | 39.76 | -23.048 | -22.990 |
| VO4-3 | other aqueous species | 0.057 | 250 | 39.76 | -22.462 | -22.518 |
| Proustite | minerals | 0.057 | 250 | 39.76 | -53.572 | -53.629 |
| ZnBr3- | other aqueous species | 0.057 | 250 | 39.76 | 7.869 | 7.925 |
| RuCl5-2 | other aqueous species | 0.056 | 250 | 39.76 | -3.468 | -3.412 |
| LuF4- | other aqueous species | 0.055 | 250 | 39.76 | 11.560 | 11.614 |
| Thaumasite | minerals | 0.055 | 250 | 39.76 | 7.819 | 7.764 |
| ErF4- | other aqueous species | 0.054 | 250 | 39.76 | 11.101 | 11.155 |
| YbF4- | other aqueous species | 0.054 | 250 | 39.76 | 10.943 | 10.997 |
| TmF4- | other aqueous species | 0.054 | 250 | 39.76 | 11.158 | 11.212 |
| LaF4- | other aqueous species | 0.053 | 250 | 39.76 | 9.138 | 9.192 |
| PrF4- | other aqueous species | 0.053 | 250 | 39.76 | 9.185 | 9.238 |
| EuF4- | other aqueous species | 0.053 | 250 | 39.76 | 10.258 | 10.311 |
| Ga(OH)3 | other aqueous species | 0.053 | 250 | 39.76 | -6.479 | -6.532 |
| RhCl4- | other aqueous species | 0.053 | 250 | 39.76 | 0.938 | 0.991 |
| TbF4- | other aqueous species | 0.053 | 250 | 39.76 | 10.739 | 10.792 |
| HoF4- | other aqueous species | 0.053 | 250 | 39.76 | 11.439 | 11.492 |
| DyF4- | other aqueous species | 0.053 | 250 | 39.76 | 11.677 | 11.730 |
| GaOOH | minerals | 0.052 | 250 | 39.76 | 0.342 | 0.395 |
| CeF4- | other aqueous species | 0.052 | 250 | 39.76 | 9.762 | 9.814 |
| AlSO4+ | other aqueous species | 0.052 | 250 | 39.76 | 9.512 | 9.564 |
| GdF4- | other aqueous species | 0.052 | 250 | 39.76 | 10.570 | 10.623 |
| Svanbergite | minerals | 0.052 | 250 | 39.76 | -18.157 | -18.209 |
| Ga(OH)2+ | other aqueous species | 0.052 | 250 | 39.76 | -3.743 | -3.795 |
| Hemicarboaluminate | minerals | 0.052 | 250 | 39.76 | 93.509 | 93.457 |
| RuCl4- | other aqueous species | 0.051 | 250 | 39.76 | 3.231 | 3.283 |
| Monosulfate(Fe) | minerals | 0.051 | 250 | 39.76 | 28.298 | 28.247 |
| LuCl4- | other aqueous species | 0.051 | 250 | 39.76 | -0.947 | -0.897 |
| NdCl3 | other aqueous species | 0.050 | 250 | 39.76 | 2.761 | 2.811 |
| HSb2S4- | other aqueous species | 0.050 | 250 | 39.76 | 33.795 | 33.846 |
| SmCl3 | other aqueous species | 0.050 | 250 | 39.76 | 2.607 | 2.658 |
| LaCl4- | other aqueous species | 0.050 | 250 | 39.76 | 0.213 | 0.264 |
| Phosgenite | minerals | 0.050 | 250 | 39.76 | -8.663 | -8.713 |

### 1.4 Implausible mineral heat capacities at 25 °C

At 25 °C, the heat capacity of a solid is positive and, in most cases, does not exceed the Dulong-Petit limit 3R per atom by much. The minerals below have a negative `CP`, or a `CP` more than 10 % above that limit. Small excesses can be legitimate (for example alkali metals and liquid mercury); large ones probably indicate an error. For example, the accepted Cp° of calcite at 25 °C is 83.5 J/mol/K (Robie and Hemingway 1995), whereas the file gives 270.12 J/mol/K (its Maier-Kelley coefficients reproduce that value). Negative values first, then sorted by decreasing ratio.

| Mineral | Atoms per formula | Cp° tabulated (J/mol/K) | 3R × atoms (J/mol/K) | Ratio | Cp° reference |
|---|---:|---:|---:|---:|---|
| Ikaite | 23 | -99.54 | 573.7 | -0.17 | 12dev/van |
| Lansfordite | 20 | -9.94 | 498.9 | -0.02 | 21las/and |
| Calcite | 5 | 270.12 | 124.7 | 2.17 | 21las/and |
| Vaterite | 5 | 269.97 | 124.7 | 2.16 | 21las/and |
| Stibnite | 5 | 225.19 | 124.7 | 1.81 | 03zot/shi |
| Chiolite | 22 | 895.44 | 548.8 | 1.63 | 04dol/bak |
| Miargyrite | 4 | 150.66 | 99.8 | 1.51 | 21sch/epp |
| Ulvospinel | 7 | 245.15 | 174.6 | 1.40 | 95rob/hem |
| CrO2(s) | 3 | 99.70 | 74.8 | 1.33 | 93bar |
| Rammelsbergite | 3 | 99.63 | 74.8 | 1.33 | 19sch/kre |
| Pyrargyrite | 7 | 226.79 | 174.6 | 1.30 | 21sch/epp |
| Krausite(Cr) | 18 | 563.94 | 449.0 | 1.26 | 98bar/pal |
| Ni5As2 | 7 | 215.99 | 174.6 | 1.24 | 05gam/bug |
| Realgar | 2 | 60.70 | 49.9 | 1.22 | 96pok/gou |
| NiS2 | 3 | 91.00 | 74.8 | 1.22 | 05gam/bug |
| K(element) | 1 | 29.60 | 24.9 | 1.19 | 89cox/wag |
| Na(element) | 1 | 28.23 | 24.9 | 1.13 | 89cox/wag |
| Langisite | 2 | 56.43 | 49.9 | 1.13 | 19sch/kre |
| Hg(l) | 1 | 27.98 | 24.9 | 1.12 | 98cha |
| K2O | 3 | 83.68 | 74.8 | 1.12 | 98cha |

### 1.5 Maximum temperatures at or below 300 K

`Tmax` is in kelvin for almost all minerals (see "Conventions assumed"), but the values below would limit the heat capacity to room temperature or less, which is implausible for these minerals; they may be in °C. We use them as kelvin, and leave out those at or below 298.15 K.

| Mineral | Tmax | Read as K, in °C | Read as °C, in K |
|---|---:|---:|---:|
| Ferrihydrite(2L) | 100 | -173.15 | 373.15 |
| Ferrihydrite(6L) | 100 | -173.15 | 373.15 |
| Fe11S12 | 150 | -123.15 | 423.15 |
| Fe10S11 | 200 | -73.15 | 473.15 |
| Fe9S10 | 275 | 1.85 | 548.15 |
| Phillipsite(Ca) | 300 | 26.85 | 573.15 |
| Phillipsite(K) | 300 | 26.85 | 573.15 |
| Phillipsite(Na) | 300 | 26.85 | 573.15 |

## 2. Missing data

### 2.1 Aqueous species without HKF parameters

These species have no HKF parameters, hence no Cp° or molar volume as functions of temperature and pressure (some have a tabulated Cp° at 25 °C), so their properties cannot be computed at other temperatures and pressures than those of the log K polynomial. The table shows which other data are present.

| Species | Section | ΔfG | ΔfH | S° | Cp° | V° |
|---|---|---|---|---|---|---|
| (CH3Hg)2OH+ | other aqueous species | yes | yes | yes | **no** | **no** |
| AlH2PO4+2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| AlHPO4+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CaCrO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CaH2PO4+ | other aqueous species | yes | yes | yes | **no** | **no** |
| CaHPO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| CaP2O7-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CaPO4- | other aqueous species | yes | yes | yes | **no** | **no** |
| CaSO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| Cd(CO3)2-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Cd(H2PO4)+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Cd(HS)2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Cd(SO4)2-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Cd2OH+3 | other aqueous species | yes | yes | yes | **no** | **no** |
| Cd4(OH)4+4 | other aqueous species | yes | yes | yes | **no** | **no** |
| CdCO3 | other aqueous species | yes | yes | yes | **no** | **no** |
| CdHCO3+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CdHPO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CdHS+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CdP2O7-2 | other aqueous species | yes | **no** | yes | **no** | **no** |
| CdS2O3 | other aqueous species | yes | yes | yes | **no** | **no** |
| CdSO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| CH3Hg+ | other aqueous species | yes | yes | yes | **no** | **no** |
| CH3HgCl | other aqueous species | yes | yes | yes | **no** | **no** |
| CH3HgOH | other aqueous species | yes | yes | yes | **no** | **no** |
| CH3HgS- | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CH3HgSH | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Co(HS)2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Co2OH+3 | other aqueous species | yes | yes | yes | **no** | **no** |
| Co4(OH)4+4 | other aqueous species | yes | yes | yes | **no** | **no** |
| CoCl2 | other aqueous species | yes | yes | yes | **no** | **no** |
| CoCl3- | other aqueous species | yes | yes | yes | **no** | **no** |
| CoCl4-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| CoCO3 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CoHCO3+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CoHPO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CoHS+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CoS2O3 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CoSO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| Cr(OH)3(H2PO4)- | other aqueous species | yes | yes | yes | **no** | **no** |
| Cr(OH)3(HPO4)-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Cr(OH)3(PO4)-3 | other aqueous species | yes | yes | yes | **no** | **no** |
| Cr(OH)4(HPO4)(H2PO4)-4 | other aqueous species | yes | yes | yes | **no** | **no** |
| Cr(OH)Cl2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Cr2(OH)2+4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Cr3(OH)4+5 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CrBr+2 | other aqueous species | yes | yes | yes | **no** | **no** |
| CrCl+ | other aqueous species | yes | yes | yes | **no** | **no** |
| CrCl+2 | other aqueous species | yes | yes | yes | **no** | **no** |
| CrCl2+ | other aqueous species | yes | yes | yes | **no** | **no** |
| CrH2PO4+2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CrHPO4+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| CrO3Cl- | other aqueous species | yes | yes | yes | **no** | **no** |
| Cu(NH3)4+2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Cu2(OH)+3 | other aqueous species | yes | yes | yes | **no** | **no** |
| Cu2(OH)2+2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Cu2S(HS)2-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Cu3(OH)4+2 | other aqueous species | yes | yes | yes | **no** | **no** |
| CuCO3 | other aqueous species | yes | yes | yes | **no** | **no** |
| CuH2PO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| CuH2PO4+ | other aqueous species | yes | yes | yes | **no** | **no** |
| CuHCO3+ | other aqueous species | yes | yes | yes | **no** | **no** |
| CuHPO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| CuNO2+ | other aqueous species | yes | yes | yes | **no** | **no** |
| CuNO3+ | other aqueous species | yes | yes | yes | **no** | **no** |
| CuSO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| Fe(CO3)2- | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Fe(CO3)2-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Fe(HS)2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Fe2(OH)2+4 | other aqueous species | yes | yes | yes | **no** | **no** |
| FeCl2+ | other aqueous species | yes | yes | yes | **no** | **no** |
| FeCO3+ | other aqueous species | yes | yes | yes | **no** | **no** |
| FeCO3 | other aqueous species | yes | yes | yes | **no** | **no** |
| FeCO3OH- | other aqueous species | yes | **no** | **no** | **no** | **no** |
| FeCrO4+ | other aqueous species | yes | yes | yes | **no** | **no** |
| FeH2PO4+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| FeH2PO4+2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| FeHCO3+ | other aqueous species | yes | yes | yes | **no** | **no** |
| FeHPO4+ | other aqueous species | yes | yes | yes | **no** | **no** |
| FeHPO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| FeHSO4+ | other aqueous species | yes | yes | yes | **no** | **no** |
| FeHSO4+2 | other aqueous species | yes | yes | yes | **no** | **no** |
| FePO4- | other aqueous species | yes | **no** | **no** | **no** | **no** |
| FeSO4+ | other aqueous species | yes | yes | yes | **no** | **no** |
| FeSO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| H2CrO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| H2PO3F | other aqueous species | yes | **no** | **no** | **no** | **no** |
| H2SO3 | other aqueous species | yes | yes | yes | **no** | **no** |
| Hg(OH)CO3- | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Hg2(OH)+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Hg2(OH)+3 | other aqueous species | yes | yes | yes | **no** | **no** |
| Hg3(OH)3+3 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| HgCO3 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| HgHCO3+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| HgHPO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| HgOHCl | other aqueous species | yes | yes | yes | **no** | **no** |
| HgPO4- | other aqueous species | yes | **no** | **no** | **no** | **no** |
| HgS2-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| HgSO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| HPO3F- | other aqueous species | yes | **no** | **no** | **no** | **no** |
| KH2PO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| KHPO4- | other aqueous species | yes | yes | yes | **no** | **no** |
| KP2O7-3 | other aqueous species | yes | yes | yes | **no** | **no** |
| KPO4-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Mg4(OH)4+4 | other aqueous species | yes | yes | yes | **no** | **no** |
| MgH2PO4+ | other aqueous species | yes | yes | yes | **no** | **no** |
| MgHPO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| MgP2O7-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| MgPO4- | other aqueous species | yes | yes | yes | **no** | **no** |
| MnH2PO4+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| MnHPO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| MnPO4- | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Na2P2O7-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| NaH2PO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| NaHP2O7-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| NaHPO4- | other aqueous species | yes | yes | yes | **no** | **no** |
| NaP2O7-3 | other aqueous species | yes | yes | yes | **no** | **no** |
| NaPO4-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Ni(CN)4-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Ni(CN)5-3 | other aqueous species | yes | yes | yes | **no** | **no** |
| NiCO3 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| NiHP2O7- | other aqueous species | yes | **no** | **no** | **no** | **no** |
| NiHPO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| NiHS+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| NiNO3+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| NiP2O7-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| NiSO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| Pb(CO3) | other aqueous species | yes | yes | yes | **no** | **no** |
| Pb(CO3)2-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Pb(H2PO4)+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Pb(OH)4-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Pb(SO4)2-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Pb2(OH)+3 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| Pb4(OH)4+4 | other aqueous species | yes | yes | yes | **no** | **no** |
| Pb6(OH)8+4 | other aqueous species | yes | yes | yes | **no** | **no** |
| PbH2PO4+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| PbHCO3+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| PbHPO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| PbP2O7-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| PbSO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| PO3F-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| S-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Si2O2(OH)5- | other aqueous species | yes | yes | yes | **no** | **no** |
| Si2O3(OH)4-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Si3O5(OH)5-3 | other aqueous species | yes | yes | yes | **no** | **no** |
| Si3O6(OH)3-3 | other aqueous species | yes | yes | yes | **no** | **no** |
| Si4O12H4-4 | other aqueous species | yes | yes | yes | **no** | **no** |
| Si4O6(OH)6-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| Si4O7(OH)6-4 | other aqueous species | yes | yes | yes | **no** | **no** |
| Si4O8(OH)4-4 | other aqueous species | yes | yes | yes | **no** | **no** |
| Si6O15-6 | other aqueous species | yes | yes | yes | **no** | **no** |
| SrH2PO4+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| SrHPO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| SrP2O7-2 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| SrPO4- | other aqueous species | yes | **no** | **no** | **no** | **no** |
| SrSO4 | other aqueous species | yes | yes | yes | **no** | **no** |
| Tl(OH)2+ | other aqueous species | yes | yes | yes | **no** | **no** |
| Tl(SO4)+ | other aqueous species | yes | yes | yes | **no** | **no** |
| TlCl2+ | other aqueous species | yes | yes | yes | **no** | **no** |
| TlCl2- | other aqueous species | yes | yes | yes | **no** | **no** |
| TlCl3 | other aqueous species | yes | yes | yes | **no** | **no** |
| TlCl4- | other aqueous species | yes | yes | yes | **no** | **no** |
| TlCO3- | other aqueous species | yes | yes | yes | **no** | **no** |
| TlHCO3 | other aqueous species | yes | yes | yes | **no** | **no** |
| TlHS | other aqueous species | yes | yes | yes | **no** | **no** |
| TlPO4-2 | other aqueous species | yes | yes | yes | **no** | **no** |
| TlSO4- | other aqueous species | yes | yes | yes | **no** | **no** |
| Zn2OH+3 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| ZnCO3 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| ZnH2PO4+ | other aqueous species | yes | **no** | **no** | **no** | **no** |
| ZnHPO4 | other aqueous species | yes | **no** | **no** | **no** | **no** |
| ZnPO4- | other aqueous species | yes | **no** | **no** | **no** | **no** |
| ZnSO4 | other aqueous species | yes | yes | yes | **no** | **no** |

Primary species without HKF parameters, for information: `Alkalinity`, `e-`, `H+`, `H2O`.

### 2.2 Minerals with missing data

Minerals without Maier-Kelley coefficients have no Cp° function; minerals without S° or ΔfH cannot be extrapolated in temperature from ΔfG; minerals without molar volume have no pressure dependence.

| Mineral | Maier-Kelley Cp | ΔfH | S° | V° | Tmax (K) |
|---|---|---|---|---|---:|
| 2K2SO4.Fe2(SO4)3:14H2O | **no** | **no** | **no** | **no** |  |
| 2KCl.FeCl3:H2O | **no** | **no** | **no** | **no** |  |
| Adamite | **no** | **no** | **no** | yes |  |
| Alunite(Na) | yes | yes | yes | **no** |  |
| Antarcticite | **no** | yes | yes | yes |  |
| Aplowite | **no** | yes | yes | yes |  |
| Argutite(beta) | yes | **no** | **no** | **no** | 1389.15 |
| Arsenocrandallite | **no** | **no** | **no** | **no** |  |
| Arsenoflorencite(Ce) | **no** | **no** | **no** | **no** |  |
| Arsenoflorencite(La) | **no** | **no** | **no** | **no** |  |
| Arsenogorceixite | **no** | **no** | **no** | **no** |  |
| Arsenogoyazite | **no** | **no** | **no** | **no** |  |
| Augelite | **no** | **no** | **no** | yes |  |
| Austinite | **no** | **no** | **no** | yes |  |
| Ba3(AsO4)2 | **no** | **no** | **no** | **no** |  |
| BaHAsO4:H2O | **no** | **no** | **no** | **no** |  |
| BaHPO4 | **no** | yes | yes | **no** |  |
| Beudantite | **no** | **no** | **no** | **no** |  |
| Bilinite | **no** | yes | yes | yes |  |
| Bloedite | **no** | **no** | **no** | yes |  |
| Bobbierite | **no** | **no** | **no** | yes |  |
| Burkeite | **no** | **no** | **no** | yes |  |
| C2AH8 | **no** | yes | yes | yes |  |
| Ca3(AsO4)2:3.66H2O | **no** | **no** | **no** | **no** |  |
| Ca4(OH)2(AsO4)2:4H2O | **no** | **no** | **no** | **no** |  |
| Ca4H(PO4)3:2.5H2O | **no** | **no** | **no** | **no** |  |
| Ca4H(PO4)3:3H2O | **no** | **no** | **no** | **no** |  |
| Ca5(AsO4)3OH | **no** | **no** | **no** | **no** |  |
| CaAlH(PO4)2:6H2O | **no** | **no** | **no** | **no** |  |
| CaCl2:2H2O | **no** | yes | yes | yes |  |
| CaCl2:4H2O | **no** | yes | yes | yes |  |
| CaCl2:H2O | **no** | yes | yes | yes |  |
| CaCrO4(s) | **no** | yes | yes | yes |  |
| CaHAsO3 | **no** | **no** | **no** | **no** |  |
| CaHAsO4:H2O | **no** | **no** | **no** | **no** |  |
| Carbonate(K) | **no** | yes | yes | **no** |  |
| Carnallite | **no** | yes | yes | yes |  |
| Cd3(PO4)2 | **no** | yes | yes | **no** |  |
| Cd5(PO4)3Cl | **no** | **no** | **no** | **no** |  |
| Cd5(PO4)3OH | **no** | **no** | **no** | **no** |  |
| CdCl2:2.5H2O | **no** | yes | yes | yes |  |
| CdCl2:H2O | **no** | yes | yes | yes |  |
| CdSiO3 | yes | yes | yes | **no** |  |
| Chlorapatite(Pp) | yes | **no** | **no** | yes |  |
| Cinnabar(beta) | yes | **no** | **no** | **no** |  |
| Clinoclase | **no** | **no** | **no** | yes |  |
| Co(OH)2(blue) | **no** | **no** | **no** | yes |  |
| Co(OH)2(pink-pc) | **no** | yes | yes | yes |  |
| Co(OH)2(pink-wc) | **no** | yes | yes | yes |  |
| Co3(PO4)2 | **no** | **no** | **no** | **no** |  |
| CoCl2:6H2O | **no** | yes | yes | yes |  |
| CoHPO4 | **no** | **no** | **no** | **no** |  |
| Conichalcite | **no** | **no** | **no** | yes |  |
| Copiapite | **no** | yes | yes | yes |  |
| Coquimbite | **no** | yes | yes | yes |  |
| Corkite | **no** | **no** | **no** | yes |  |
| Cornetite | **no** | **no** | **no** | yes |  |
| CoS(alpha) | **no** | yes | yes | yes |  |
| CoS(beta) | **no** | **no** | **no** | yes |  |
| Cr(OH)2(s) | **no** | yes | yes | **no** |  |
| Cr(OH)3(s) | **no** | yes | yes | **no** |  |
| Crandallite | **no** | **no** | **no** | yes |  |
| Cristobalite(beta) | yes | **no** | **no** | yes | 1996 |
| CrPO4(green) | **no** | **no** | **no** | **no** |  |
| CrPO4(purple) | **no** | **no** | **no** | **no** |  |
| Cu3(PO4)2 | yes | yes | yes | **no** |  |
| Cu3(PO4)2:3H2O | yes | yes | yes | **no** |  |
| Cu4(NO3)2(OH)6 | yes | yes | yes | **no** |  |
| CuCO3 | yes | yes | yes | **no** |  |
| Duftite | **no** | **no** | **no** | yes |  |
| Faustite | **no** | **no** | **no** | yes |  |
| FeCl2:2H2O | **no** | yes | yes | yes |  |
| FeCl2:4H2O | **no** | yes | yes | **no** |  |
| FeCl2:H2O | **no** | yes | yes | **no** |  |
| FeCl3:6H2O | **no** | yes | yes | yes |  |
| Ferricopiapite | **no** | yes | yes | yes |  |
| Ferrite(Mn) | **no** | yes | yes | yes |  |
| Ferrohexahydrite | **no** | yes | yes | yes |  |
| FeS(am) | **no** | yes | yes | yes |  |
| Florencite(La) | **no** | **no** | **no** | **no** |  |
| Gallobeudantite | **no** | **no** | **no** | **no** |  |
| Gaylussite | **no** | yes | yes | yes |  |
| Gibbsite(am) | **no** | yes | yes | yes |  |
| Gibbsite(mc) | **no** | yes | yes | yes |  |
| Glaserite | **no** | yes | yes | yes |  |
| Glauberite | **no** | yes | yes | yes |  |
| Gorceixite | **no** | **no** | **no** | **no** |  |
| Greenrust(Cl) | **no** | **no** | **no** | **no** |  |
| Greenrust(CO3) | **no** | **no** | **no** | **no** |  |
| Greenrust(OH) | **no** | **no** | **no** | **no** |  |
| Greenrust(SO3) | **no** | **no** | **no** | **no** |  |
| Greenrust2(SO4) | **no** | **no** | **no** | **no** |  |
| Greigite | **no** | yes | yes | yes |  |
| Guerinite | **no** | **no** | **no** | yes |  |
| Halotrichite | **no** | yes | yes | yes |  |
| Hemihydroxichloride(Ca) | **no** | **no** | **no** | **no** |  |
| Hg3(OH)3PO4 | **no** | **no** | **no** | **no** |  |
| Hg3(PO4)2 | **no** | **no** | **no** | **no** |  |
| HgCO3.2HgO | **no** | **no** | **no** | **no** |  |
| HgHPO4 | **no** | **no** | **no** | **no** |  |
| Hilgenstockite | **no** | **no** | **no** | **no** |  |
| Hinsdalite | **no** | **no** | **no** | yes |  |
| Hopeite(alpha) | **no** | yes | yes | yes |  |
| Hopeite(beta) | **no** | yes | yes | yes |  |
| Hydrocalumnite(Cr) | **no** | yes | yes | **no** |  |
| Hydrocerussite | **no** | yes | yes | yes |  |
| Hydroxichloride(Ca) | yes | yes | yes | **no** | 1000 |
| Hydroxichloride(Ca:13H2O) | **no** | yes | yes | **no** |  |
| Hydroxichloride(Ca:H2O) | yes | yes | yes | **no** |  |
| Hydroxichloride(Mg:4H2O) | **no** | yes | yes | **no** |  |
| Imogolite | **no** | yes | yes | yes |  |
| Jarosite(Ag) | **no** | **no** | **no** | **no** |  |
| Jarosite(Cr) | **no** | yes | yes | **no** |  |
| Jarosite(NH4) | **no** | **no** | **no** | **no** |  |
| Jarosite(Pb) | **no** | **no** | **no** | **no** |  |
| K2SO4.FeSO4:6H2O | **no** | yes | yes | **no** |  |
| Kainite | **no** | yes | yes | yes |  |
| Kalsilite(beta) | **no** | **no** | **no** | **no** | 1800 |
| KCl.MgCl2:6H2O | **no** | **no** | **no** | yes |  |
| KH2PO4 | yes | yes | yes | **no** |  |
| Kornelite | **no** | yes | yes | yes |  |
| Krausite(Cr) | yes | yes | yes | **no** |  |
| La2O3glass | **no** | **no** | **no** | **no** |  |
| Lanarkite | **no** | yes | yes | yes |  |
| Larnite(beta) | **no** | **no** | **no** | **no** | 1710 |
| Larnite(gamma) | **no** | **no** | **no** | **no** | 2000 |
| Laurionite | **no** | yes | yes | yes |  |
| Leonhardtite | **no** | yes | yes | yes |  |
| Leonite | **no** | yes | yes | yes |  |
| Libenthenite | **no** | **no** | **no** | yes |  |
| Mackinawite | **no** | yes | yes | yes |  |
| Mansfieldite | **no** | **no** | **no** | yes |  |
| Melanterite | **no** | yes | yes | yes |  |
| Mg3(PO4)2:22H2O | **no** | **no** | **no** | yes |  |
| MgCl2.FeCl2:8H2O | **no** | **no** | **no** | **no** |  |
| MgHPO4 | **no** | **no** | **no** | **no** |  |
| Mimetite | **no** | **no** | **no** | yes |  |
| Mn3(PO4)2 | **no** | **no** | **no** | **no** |  |
| MnHPO4 | **no** | **no** | **no** | **no** |  |
| Monohydrocalcite | **no** | yes | yes | yes |  |
| Moorhouseite | **no** | yes | yes | yes |  |
| Na2CO3:7H2O | **no** | yes | yes | **no** |  |
| Na2SO4.FeSO4:4H2O | **no** | **no** | **no** | **no** |  |
| Na3PO4 | yes | yes | yes | **no** |  |
| NaFeS2 | yes | yes | yes | **no** |  |
| NaH2PO4 | yes | yes | yes | **no** |  |
| Natron | yes | yes | yes | **no** |  |
| Newberyite | **no** | **no** | **no** | yes |  |
| Ni11As8 | yes | yes | yes | **no** | 800 |
| Ni3(AsO3)2 | **no** | **no** | **no** | **no** |  |
| Ni3(AsO4)2:8H2O | **no** | yes | yes | **no** |  |
| Ni5As2 | yes | yes | yes | **no** |  |
| Ni9S8 | yes | yes | yes | **no** | 640 |
| NiCl2:2H2O | yes | yes | yes | **no** |  |
| NiCl2:4H2O | **no** | yes | yes | **no** |  |
| NiCl2:6H2O | **no** | yes | yes | **no** |  |
| NiS2 | yes | yes | yes | **no** |  |
| Olivenite | **no** | **no** | **no** | yes |  |
| Pb(H2PO4)2 | **no** | **no** | **no** | **no** |  |
| Pb(OH)2 | **no** | yes | yes | **no** |  |
| Pb4O(PO4)2 | **no** | **no** | **no** | **no** |  |
| PbHPO4 | **no** | yes | yes | **no** |  |
| Pentahydrite | **no** | yes | yes | yes |  |
| Philipsbornite | **no** | **no** | **no** | **no** |  |
| Phosgenite | **no** | yes | yes | yes |  |
| Picromerite | **no** | yes | yes | yes |  |
| Pirssonite | **no** | yes | yes | yes |  |
| Plumbogummite | **no** | **no** | **no** | yes |  |
| Plumbonacrite | **no** | **no** | **no** | yes |  |
| Polyhalite | **no** | **no** | **no** | yes |  |
| Pseudomalachite | **no** | **no** | **no** | yes |  |
| Pyromorphite | **no** | **no** | **no** | yes |  |
| Pyromorphite(Br) | **no** | **no** | **no** | yes |  |
| Pyromorphite(Cl) | **no** | **no** | **no** | yes |  |
| Pyromorphite(F) | **no** | **no** | **no** | yes |  |
| Quartz(beta) | yes | **no** | **no** | **no** | 1696 |
| Rh2O(s) | yes | yes | yes | **no** | 1273 |
| Rockbridgite(Zn) | **no** | **no** | **no** | **no** |  |
| Romerite | **no** | yes | yes | yes |  |
| Rozenite | **no** | yes | yes | yes |  |
| S(beta) | yes | **no** | **no** | **no** | 388.36 |
| S(gamma) | yes | **no** | **no** | **no** | 882.11 |
| Scholzite | **no** | **no** | **no** | yes |  |
| Schultenite | **no** | **no** | **no** | yes |  |
| Schwertmannite | **no** | **no** | **no** | yes |  |
| Scorodite(am) | **no** | **no** | **no** | yes |  |
| Siderotil | **no** | yes | yes | yes |  |
| Sn(beta) | **no** | **no** | **no** | **no** | 3000 |
| Spencerite | **no** | **no** | **no** | yes |  |
| Spingcreekite | **no** | **no** | **no** | **no** |  |
| Sr(OH)2:8H2O | **no** | yes | yes | **no** |  |
| Sr2SiO4 | **no** | **no** | **no** | **no** |  |
| Sr3(AsO4)2 | **no** | **no** | **no** | **no** |  |
| Sr3(PO4)2 | **no** | yes | yes | **no** |  |
| Sr5(PO4)3(OH) | **no** | yes | yes | **no** |  |
| SrCl2:6H2O | **no** | yes | yes | yes |  |
| SrCrO4 | **no** | yes | yes | **no** |  |
| SrHPO4 | **no** | yes | yes | **no** |  |
| SrS | **no** | yes | yes | yes |  |
| Sterlinghillite | **no** | **no** | **no** | yes |  |
| Symplesite | **no** | **no** | **no** | yes |  |
| Syngenite | **no** | **no** | **no** | yes |  |
| Szomolnokite | **no** | yes | yes | yes |  |
| Tachyhydrite | **no** | **no** | **no** | yes |  |
| Tarbuttite | **no** | **no** | **no** | yes |  |
| Tl(OH)3 | **no** | **no** | **no** | **no** |  |
| Trona(K) | **no** | **no** | **no** | **no** |  |
| Tsumebite | **no** | **no** | **no** | yes |  |
| Vivianite | **no** | **no** | **no** | yes |  |
| Voltaite | **no** | yes | yes | **no** |  |
| Wavellite | **no** | **no** | **no** | yes |  |
| Waylandite | **no** | **no** | **no** | **no** |  |
| Weillite | **no** | **no** | **no** | yes |  |
| Woodhouseite | **no** | **no** | **no** | **no** |  |
| Yavapaiite | **no** | yes | yes | yes |  |
| Zairite | **no** | **no** | **no** | **no** |  |
| Zn3(PO4)2 | **no** | yes | yes | **no** |  |
| Zn3(PO4)2:2H2O | **no** | yes | yes | **no** |  |
| Zn3(PO4)2:H2O | **no** | yes | yes | **no** |  |
| Zn5(PO4)3Cl | **no** | **no** | **no** | **no** |  |
| Zn5(PO4)3OH | **no** | **no** | **no** | **no** |  |
| ZnHPO4 | **no** | yes | yes | **no** |  |
| ZnSiO3glass | **no** | yes | yes | **no** |  |
| Zn(OH)2_e | **no** | yes | yes | **no** |  |
| Zn(OH)2_b1 | **no** | **no** | **no** | **no** |  |
| Zn(OH)2_b2 | **no** | **no** | **no** | **no** |  |
| Zn(OH)2_g | **no** | **no** | **no** | **no** |  |
| Zn(OH)2_d | **no** | **no** | **no** | **no** |  |
| Hopeite(para) | **no** | yes | yes | yes |  |
| Ikaite | yes | yes | yes | **no** | 330 |
| CaCO3(am) | yes | yes | yes | **no** | 373 |
| Dyscrasite | **no** | yes | yes | yes |  |
| Allargentum | **no** | yes | yes | yes |  |
| Kogarkoite | yes | yes | yes | **no** |  |

### 2.3 Gases without molar volume

`Br2(g)`, `Cl2(g)`, `F2(g)`, `H2O(g)`, `HCl(g)`, `He(g)`, `Hg(CH3)2(g)`, `Hg(g)`, `I2(g)`, `Kr(g)`, `Ne(g)`, `NH3(g)`, `S2(g)`, `Xe(g)`

## 3. Checks without findings

- Element and charge balance: all 1750 reactions are balanced.
- Molar volume of aqueous species: the volumes computed from the HKF parameters at 25 °C and 1 bar agree with the tabulated `VolumeMolaire` for all 860 species (largest deviation 0.0003 cm³/mol).
- Maier-Kelley Cp at 25 °C agrees with the tabulated `CP` for all 595 minerals and gases (largest deviation 0.005 J/mol/K).
- ΔfG and log K at 25 °C agree within 0.02 for 1734 of the 1750 entries checked.

## Method

The file was parsed with the Python standard library. HKF properties were computed with the C++ library [calculisto/hkf](https://github.com/calculisto/hkf), using its IAPWS-95 / R8-97 equation of state of water. R = 8.31446261815324 J/mol/K. When a name appears in several sections (for example an aqueous complex and a mineral with the same formula), each entry was checked against its own section, and reaction components were taken from the aqueous species.
