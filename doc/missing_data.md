# Data missing from the HKF databases

Generated from the databases. The conclusions are in `TODO.md`.

A log K is computed from HKF data (aqueous species) and Maier-Kelley heat capacities (minerals, gases), valid to 1000 °C and 5 kb, when the species or phase and every species of its reaction have them; otherwise PHREEQC uses the database's log K expression: in `thermoddem.dat`, Thermoddem's polynomial, fitted from 0 to 300 °C along the saturation curve, without pressure dependence other than PHREEQC's own correction. The extension warns when this happens (see "Computing log K with HKF" in `plan.md`). `hkf.dat` has HKF data for all its entries.

## 1. Summary

| Database | Aqueous species | with HKF log K | Phases | with HKF log K |
|---|---:|---:|---:|---:|
| `hkf.dat` | 203 | 203 | 147 | 147 |
| `thermoddem.dat` | 1036 | 862 | 797 | 588 |

## 2. Coverage of phreeqc.dat's species and phases

phreeqc.dat's entries are taken as those of typical uses. Each is looked for by name, then by composition (and charge), then, for aqueous species, by composition up to waters of hydration. **HKF**: log K from HKF or Maier-Kelley data; *polynomial*: from the log K expression; —: absent. A different name follows the status; phases found by composition only may be other polymorphs.

### 2.1 Aqueous species (232)

| | `hkf.dat` | `thermoddem.dat` |
|---|---|---|
| with HKF log K | 69 | 138 |
| absent | 163 | 49 |

| phreeqc.dat | `hkf.dat` | `thermoddem.dat` |
|---|---|---|
| `Li+` | **HKF** | **HKF** |
| `Na+` | **HKF** | **HKF** |
| `K+` | **HKF** | **HKF** |
| `Mg+2` | **HKF** | **HKF** |
| `Ca+2` | **HKF** | **HKF** |
| `Sr+2` | **HKF** | **HKF** |
| `Ba+2` | **HKF** | **HKF** |
| `Fe+2` | **HKF** | **HKF** |
| `Mn+2` | **HKF** | **HKF** |
| `Al+3` | **HKF** | **HKF** |
| `H4SiO4` | **HKF** | **HKF** |
| `Cl-` | **HKF** | **HKF** |
| `CO3-2` | **HKF** | **HKF** |
| `SO4-2` | **HKF** | **HKF** |
| `NO3-` | **HKF** | **HKF** |
| `H3BO3` | **HKF** (`B(OH)3`) | **HKF** (`B(OH)3`) |
| `PO4-3` | **HKF** | **HKF** |
| `F-` | **HKF** | **HKF** |
| `Br-` | **HKF** | **HKF** |
| `Zn+2` | **HKF** | **HKF** |
| `Cd+2` | **HKF** | **HKF** |
| `Pb+2` | **HKF** | **HKF** |
| `Cu+2` | **HKF** | **HKF** |
| `Hdg` | — | — |
| `Oxg` | — | — |
| `Mtg` | — | — |
| `Ntg` | — | — |
| `H2Sg` | — | — |
| `OH-` | **HKF** | **HKF** |
| `O2` | **HKF** | **HKF** |
| `H2` | **HKF** | **HKF** |
| `HCl` | — | **HKF** |
| `HCO3-` | **HKF** | **HKF** |
| `CO2` | **HKF** | **HKF** |
| `(CO2)2` | — | — |
| `CH4` | **HKF** | **HKF** |
| `HSO4-` | **HKF** | **HKF** |
| `S-2` | — | *polynomial* |
| `HS-` | **HKF** | **HKF** |
| `H2S` | **HKF** | **HKF** |
| `(H2S)2` | — | — |
| `HSg-` | — | — |
| `(H2Sg)2` | — | — |
| `NO2-` | **HKF** | **HKF** |
| `N2` | **HKF** | **HKF** |
| `NH4+` | **HKF** | **HKF** |
| `NH3` | **HKF** | **HKF** |
| `NH4SO4-` | — | — |
| `H2BO3-` | **HKF** (`B(OH)4-` (+1 H2O)) | **HKF** (`B(OH)4-` (+1 H2O)) |
| `BF(OH)3-` | — | — |
| `BF2(OH)2-` | — | — |
| `BF3OH-` | — | — |
| `BF4-` | **HKF** | **HKF** |
| `HPO4-2` | **HKF** | **HKF** |
| `H2PO4-` | **HKF** | **HKF** |
| `H3PO4` | **HKF** | **HKF** |
| `HF` | **HKF** | **HKF** |
| `HF2-` | **HKF** | **HKF** |
| `CaOH+` | — | **HKF** |
| `CaCO3` | **HKF** | **HKF** |
| `CaHCO3+` | **HKF** (`Ca(HCO3)+`) | **HKF** (`Ca(HCO3)+`) |
| `CaSO4` | **HKF** | *polynomial* |
| `CaHSO4+` | — | — |
| `CaPO4-` | — | *polynomial* |
| `CaHPO4` | — | *polynomial* |
| `CaH2PO4+` | — | *polynomial* |
| `MgOH+` | — | **HKF** |
| `MgCO3` | **HKF** | **HKF** |
| `MgHCO3+` | **HKF** (`Mg(HCO3)+`) | **HKF** (`Mg(HCO3)+`) |
| `MgSO4` | — | **HKF** |
| `Mg(SO4)2-2` | — | — |
| `MgPO4-` | — | *polynomial* |
| `MgHPO4` | — | *polynomial* |
| `MgH2PO4+` | — | *polynomial* |
| `MgF+` | **HKF** | **HKF** |
| `NaHCO3` | — | **HKF** |
| `NaSO4-` | — | **HKF** |
| `Na2SO4` | — | — |
| `NaHPO4-` | — | *polynomial* |
| `NaF` | **HKF** | **HKF** |
| `KF` | — | — |
| `KHCO3` | — | — |
| `KSO4-` | **HKF** | **HKF** |
| `KHPO4-` | — | *polynomial* |
| `FeOH+` | — | **HKF** |
| `Fe(OH)3-` | — | **HKF** (`HFeO2-` (-1 H2O)) |
| `FeCl+` | **HKF** | **HKF** |
| `FeCO3` | — | *polynomial* |
| `FeHCO3+` | — | *polynomial* |
| `FeSO4` | — | *polynomial* |
| `FeHSO4+` | — | *polynomial* |
| `Fe(HS)2` | — | *polynomial* |
| `Fe(HS)3-` | — | — |
| `FeHPO4` | — | *polynomial* |
| `FeH2PO4+` | — | *polynomial* |
| `FeF+` | — | **HKF** |
| `Fe+3` | **HKF** | **HKF** |
| `FeOH+2` | — | **HKF** |
| `Fe(OH)2+` | — | **HKF** (`FeO+` (-1 H2O)) |
| `Fe(OH)3` | — | **HKF** (`HFeO2` (-1 H2O)) |
| `Fe(OH)4-` | — | **HKF** |
| `Fe(OH)2` | — | **HKF** (`FeO` (-1 H2O)) |
| `Fe2(OH)2+4` | — | *polynomial* |
| `Fe3(OH)4+5` | — | — |
| `FeCl+2` | — | **HKF** |
| `FeCl2+` | — | *polynomial* |
| `FeCl3` | — | — |
| `FeSO4+` | — | *polynomial* |
| `FeHSO4+2` | — | *polynomial* |
| `Fe(SO4)2-` | — | — |
| `FeHPO4+` | — | *polynomial* |
| `FeH2PO4+2` | — | *polynomial* |
| `FeF+2` | — | **HKF** |
| `FeF2+` | — | — |
| `FeF3` | — | — |
| `MnOH+` | — | **HKF** |
| `Mn(OH)3-` | — | **HKF** (`HMnO2-` (-1 H2O)) |
| `MnCl+` | **HKF** | **HKF** |
| `MnCl2` | — | — |
| `MnCl3-` | — | — |
| `MnCO3` | — | — |
| `MnHCO3+` | — | — |
| `MnSO4` | **HKF** | **HKF** |
| `Mn(NO3)2` | — | — |
| `MnF+` | — | **HKF** |
| `Mn+3` | — | **HKF** |
| `AlOH+2` | **HKF** | **HKF** |
| `Al(OH)2+` | — | **HKF** |
| `Al(OH)3` | — | **HKF** (`HAlO2` (-1 H2O)) |
| `Al(OH)4-` | — | **HKF** (`AlO2-` (-2 H2O)) |
| `AlSO4+` | — | **HKF** |
| `Al(SO4)2-` | — | — |
| `AlHSO4+2` | — | — |
| `AlF+2` | — | **HKF** |
| `AlF2+` | — | **HKF** |
| `AlF3` | — | **HKF** |
| `AlF4-` | — | **HKF** |
| `H3SiO4-` | **HKF** | **HKF** |
| `H2SiO4-2` | — | **HKF** |
| `SiF6-2` | **HKF** | **HKF** |
| `BaOH+` | — | **HKF** |
| `BaCO3` | **HKF** | **HKF** |
| `BaHCO3+` | — | **HKF** (`Ba(HCO3)+`) |
| `SrOH+` | — | **HKF** |
| `SrHCO3+` | — | **HKF** (`Sr(HCO3)+`) |
| `SrCO3` | **HKF** (`Sr(CO3)`) | **HKF** (`Sr(CO3)`) |
| `SrSO4` | — | *polynomial* |
| `LiSO4-` | — | — |
| `Cu+` | **HKF** | **HKF** |
| `CuCl2-` | — | **HKF** |
| `CuCl3-2` | — | **HKF** |
| `CuCO3` | — | *polynomial* |
| `Cu(CO3)2-2` | — | — |
| `CuHCO3+` | — | *polynomial* |
| `CuCl+` | — | **HKF** |
| `CuCl2` | — | **HKF** |
| `CuCl3-` | — | **HKF** |
| `CuCl4-2` | — | **HKF** |
| `CuF+` | — | **HKF** |
| `CuOH+` | — | **HKF** |
| `Cu(OH)2` | — | **HKF** (`CuO` (-1 H2O)) |
| `Cu(OH)3-` | — | **HKF** (`HCuO2-` (-1 H2O)) |
| `Cu(OH)4-2` | — | **HKF** (`CuO2-2` (-2 H2O)) |
| `Cu2(OH)2+2` | — | *polynomial* |
| `CuSO4` | — | *polynomial* |
| `Cu(HS)3-` | — | — |
| `ZnOH+` | — | **HKF** |
| `Zn(OH)2` | — | **HKF** (`ZnO` (-1 H2O)) |
| `Zn(OH)3-` | — | **HKF** (`HZnO2-` (-1 H2O)) |
| `Zn(OH)4-2` | — | **HKF** (`ZnO2-2` (-2 H2O)) |
| `ZnCl+` | **HKF** | **HKF** |
| `ZnCl2` | **HKF** | **HKF** |
| `ZnCl3-` | **HKF** | **HKF** |
| `ZnCl4-2` | **HKF** | **HKF** |
| `ZnOHCl` | — | — |
| `Zn(HS)2` | — | **HKF** |
| `Zn(HS)3-` | — | **HKF** |
| `ZnCO3` | — | *polynomial* |
| `Zn(CO3)2-2` | — | — |
| `ZnHCO3+` | — | **HKF** |
| `ZnSO4` | — | *polynomial* |
| `Zn(SO4)2-2` | — | — |
| `ZnBr+` | — | **HKF** |
| `ZnBr2` | — | **HKF** |
| `ZnF+` | — | **HKF** |
| `CdOH+` | — | **HKF** |
| `Cd(OH)2` | — | **HKF** (`CdO` (-1 H2O)) |
| `Cd(OH)3-` | — | **HKF** (`HCdO2-` (-1 H2O)) |
| `Cd(OH)4-2` | — | **HKF** (`CdO2-2` (-2 H2O)) |
| `Cd2OH+3` | — | *polynomial* |
| `CdOHCl` | — | — |
| `CdNO3+` | — | — |
| `CdCl+` | — | **HKF** |
| `CdCl2` | — | **HKF** |
| `CdCl3-` | — | **HKF** |
| `CdCO3` | — | *polynomial* |
| `Cd(CO3)2-2` | — | *polynomial* |
| `CdHCO3+` | — | *polynomial* |
| `CdSO4` | — | *polynomial* |
| `Cd(SO4)2-2` | — | *polynomial* |
| `CdBr+` | — | — |
| `CdBr2` | — | — |
| `CdF+` | — | **HKF** |
| `CdF2` | — | **HKF** |
| `CdHS+` | — | *polynomial* |
| `Cd(HS)2` | — | *polynomial* |
| `Cd(HS)3-` | — | — |
| `Cd(HS)4-2` | — | — |
| `PbOH+` | — | **HKF** |
| `Pb(OH)2` | — | **HKF** (`PbO` (-1 H2O)) |
| `Pb(OH)3-` | — | **HKF** (`HPbO2-` (-1 H2O)) |
| `Pb(OH)4-2` | — | *polynomial* |
| `Pb2OH+3` | — | *polynomial* (`Pb2(OH)+3`) |
| `PbCl+` | **HKF** | **HKF** |
| `PbCl2` | **HKF** | **HKF** |
| `PbCl3-` | **HKF** | **HKF** |
| `PbCl4-2` | **HKF** | **HKF** |
| `PbCO3` | — | *polynomial* (`Pb(CO3)`) |
| `Pb(CO3)2-2` | — | *polynomial* |
| `PbHCO3+` | — | *polynomial* |
| `PbSO4` | — | *polynomial* |
| `Pb(SO4)2-2` | — | *polynomial* |
| `Pb(HS)2` | — | **HKF** |
| `Pb(HS)3-` | — | **HKF** |
| `Pb3(OH)4+2` | — | — |
| `PbNO3+` | — | — |
| `PbBr+` | — | — |
| `PbBr2` | — | — |
| `PbF+` | — | **HKF** |
| `PbF2` | — | **HKF** |
| `PbF3-` | — | — |
| `PbF4-2` | — | — |

### 2.2 Phases (70)

| | `hkf.dat` | `thermoddem.dat` |
|---|---|---|
| with HKF log K | 42 | 53 |
| absent | 28 | 13 |

| phreeqc.dat | `hkf.dat` | `thermoddem.dat` |
|---|---|---|
| `Calcite` | **HKF** | **HKF** |
| `Aragonite` | **HKF** | **HKF** |
| `Dolomite` | **HKF** | **HKF** |
| `Siderite` | **HKF** | **HKF** |
| `Rhodochrosite` | **HKF** | **HKF** |
| `Strontianite` | **HKF** | **HKF** |
| `Witherite` | **HKF** | — |
| `Gypsum` | — | **HKF** |
| `Anhydrite` | **HKF** | **HKF** |
| `Celestite` | **HKF** | **HKF** |
| `Barite` | **HKF** | **HKF** |
| `Arcanite` | — | **HKF** |
| `Mirabilite` | — | **HKF** |
| `Thenardite` | — | **HKF** |
| `Epsomite` | — | **HKF** |
| `Hexahydrite` | — | **HKF** |
| `Kieserite` | — | **HKF** |
| `Hydroxyapatite` | — | **HKF** (`Hydroxyapatite(Natur)`) |
| `Fluorite` | **HKF** | **HKF** |
| `SiO2(a)` | **HKF** (`Amorphous-silica/Chalcedony/Cristobalite(alpha)/Cristobalite(beta)/Coesite/Cristobalite/Quartz`) | **HKF** (`Amorphous_silica/Chalcedony/Coesite(alpha)/Cristobalite(alpha)/Cristobalite(beta)/Quartz(alpha)/Quartz(beta)`) |
| `Chalcedony` | **HKF** | **HKF** |
| `Quartz` | **HKF** | **HKF** (`Amorphous_silica/Chalcedony/Coesite(alpha)/Cristobalite(alpha)/Cristobalite(beta)/Quartz(alpha)/Quartz(beta)`) |
| `Gibbsite` | **HKF** | **HKF** |
| `Al(OH)3(a)` | **HKF** (`Gibbsite`) | **HKF** (`Gibbsite/Gibbsite(am)/Gibbsite(mc)`) |
| `Kaolinite` | **HKF** | **HKF** |
| `Albite` | **HKF** | **HKF** (`Albite(low)`) |
| `Anorthite` | **HKF** | **HKF** |
| `K-feldspar` | **HKF** | **HKF** (`Microcline/Sanidine`) |
| `K-mica` | **HKF** (`Muscovite`) | **HKF** (`Muscovite(disordered)/Muscovite(ordered)`) |
| `Chlorite(14A)` | **HKF** (`Clinochlore(14a)/Clinochlore(7a)`) | **HKF** (`Clinochlore`) |
| `Ca-Montmorillonite` | — | — |
| `Talc` | **HKF** | **HKF** |
| `Illite` | — | — |
| `Chrysotile` | **HKF** | **HKF** |
| `Sepiolite` | **HKF** | **HKF** |
| `Sepiolite(d)` | — | — |
| `Hematite` | **HKF** | **HKF** |
| `Goethite` | — | **HKF** |
| `Fe(OH)3(a)` | — | **HKF** (`Ferrihydrite(2L)/Ferrihydrite(6L)`) |
| `Pyrite` | **HKF** | **HKF** |
| `FeS(ppt)` | **HKF** (`Pyrrhotite`) | **HKF** (`FeS(am)/Mackinawite/Pyrrhotite/Troilite`) |
| `Mackinawite` | **HKF** (`Pyrrhotite`) | *polynomial* |
| `Sulfur` | — | **HKF** (`S(alpha)/S(beta)/S(gamma)`) |
| `Vivianite` | — | *polynomial* |
| `Pyrolusite` | — | — |
| `Hausmannite` | — | — |
| `Manganite` | — | — |
| `Pyrochroite` | — | — |
| `Halite` | **HKF** | **HKF** |
| `Sylvite` | **HKF** | **HKF** |
| `CO2(g)` | **HKF** | **HKF** |
| `H2O(g)` | **HKF** | **HKF** |
| `O2(g)` | **HKF** | **HKF** |
| `H2(g)` | **HKF** | **HKF** |
| `N2(g)` | **HKF** | **HKF** |
| `H2S(g)` | **HKF** | **HKF** |
| `CH4(g)` | **HKF** | **HKF** |
| `NH3(g)` | **HKF** | **HKF** |
| `Oxg(g)` | — | — |
| `Hdg(g)` | — | — |
| `Ntg(g)` | — | — |
| `Mtg(g)` | — | — |
| `H2Sg(g)` | — | — |
| `Melanterite` | — | *polynomial* |
| `Alunite` | **HKF** | **HKF** (`Alunite(K)`) |
| `Jarosite-K` | — | **HKF** (`Jarosite(K)`) |
| `Zn(OH)2(e)` | — | *polynomial* (`Zn(OH)2_e/Zn(OH)2_b1/Zn(OH)2_b2/Zn(OH)2_g/Zn(OH)2_d`) |
| `Smithsonite` | **HKF** | **HKF** |
| `Sphalerite` | **HKF** | **HKF** |
| `Cd(OH)2` | — | **HKF** |

## 3. thermoddem.dat: entries of the major elements without HKF log K

Major elements: Na, K, Ca, Mg, Fe, Mn, Al, Si, C, S, N, P, Cl, F, Br, B, Li, Sr, Ba. An entry is listed under each of its elements.

| Element | Aqueous species | Phases |
|---|---|---|
| Na | `Na2P2O7-2`, `NaH2PO4`, `NaHP2O7-2`, `NaHPO4-`, `NaP2O7-3`, `NaPO4-2` | `Bloedite`, `Burkeite`, `Gaylussite`, `Glaserite`, `Glauberite`, `Na2CO3:7H2O`, `Na2SO4.FeSO4:4H2O`, `Pirssonite`, `Trona(K)` |
| K | `KH2PO4`, `KHPO4-`, `KP2O7-3`, `KPO4-2` | `Carbonate(K)`, `Carnallite`, `Glaserite`, `Jarosite(Cr)`, `K2SO4.FeSO4:6H2O`, `Kainite`, `Kalsilite(beta)`, `KCl.MgCl2:6H2O`, `Leonite`, `Picromerite`, `Polyhalite`, `Syngenite`, `Trona(K)`, `Voltaite`, `Yavapaiite` |
| Ca | `CaCrO4`, `CaH2AsO3+`, `CaH2PO4+`, `CaHPO4`, `CaP2O7-2`, `CaPO4-`, `CaSO4` | `Antarcticite`, `Arsenocrandallite`, `Austinite`, `C2AH8`, `Ca3(AsO4)2:3.66H2O`, `Ca4(OH)2(AsO4)2:4H2O`, `Ca4H(PO4)3:2.5H2O`, `Ca4H(PO4)3:3H2O`, `Ca5(AsO4)3OH`, `CaAlH(PO4)2:6H2O`, `CaCl2:2H2O`, `CaCl2:4H2O`, `CaCl2:H2O`, `CaCrO4(s)`, `CaHAsO3`, `CaHAsO4:H2O`, `Chlorapatite(Pp)`, `Conichalcite`, `Crandallite`, `Gaylussite`, `Glauberite`, `Guerinite`, `Hemihydroxichloride(Ca)`, `Hilgenstockite`, `Hydrocalumnite(Cr)`, `Hydroxichloride(Ca:13H2O)`, `Larnite(beta)`, `Larnite(gamma)`, `Monohydrocalcite`, `Pirssonite`, `Polyhalite`, `Scholzite`, `Syngenite`, `Tachyhydrite`, `Weillite`, `Woodhouseite` |
| Mg | `Mg4(OH)4+4`, `MgH2PO4+`, `MgHPO4`, `MgP2O7-2`, `MgPO4-` | `Bloedite`, `Bobbierite`, `Carnallite`, `Hydroxichloride(Mg:4H2O)`, `Kainite`, `KCl.MgCl2:6H2O`, `Leonhardtite`, `Leonite`, `Mg3(PO4)2:22H2O`, `MgCl2.FeCl2:8H2O`, `MgHPO4`, `Newberyite`, `Pentahydrite`, `Picromerite`, `Polyhalite`, `Tachyhydrite` |
| Fe | `Fe(CO3)2-`, `Fe(CO3)2-2`, `Fe(HS)2`, `Fe2(OH)2+4`, `FeCl2+`, `FeCO3+`, `FeCO3`, `FeCO3OH-`, `FeCrO4+`, `FeH2PO4+`, `FeH2PO4+2`, `FeHCO3+`, `FeHPO4+`, `FeHPO4`, `FeHSO4+`, `FeHSO4+2`, `FePO4-`, `FeSO4+`, `FeSO4` | `Beudantite`, `Bilinite`, `Copiapite`, `Coquimbite`, `Corkite`, `FeCl2:2H2O`, `FeCl2:4H2O`, `FeCl2:H2O`, `FeCl3:6H2O`, `Ferricopiapite`, `Ferrite(Mn)`, `Ferrohexahydrite`, `FeS(am)`, `Greenrust(Cl)`, `Greenrust(CO3)`, `Greenrust(OH)`, `Greenrust(SO3)`, `Greenrust2(SO4)`, `Greigite`, `Halotrichite`, `Jarosite(Ag)`, `Jarosite(Cr)`, `Jarosite(NH4)`, `Jarosite(Pb)`, `K2SO4.FeSO4:6H2O`, `Kornelite`, `Mackinawite`, `Melanterite`, `MgCl2.FeCl2:8H2O`, `Na2SO4.FeSO4:4H2O`, `Rockbridgite(Zn)`, `Romerite`, `Rozenite`, `Schwertmannite`, `Scorodite(am)`, `Siderotil`, `Symplesite`, `Szomolnokite`, `Vivianite`, `Voltaite`, `Yavapaiite`, `Zairite` |
| Mn | `MnH2PO4+`, `MnHPO4`, `MnPO4-` | `Ferrite(Mn)`, `Mn3(PO4)2`, `MnHPO4`, `Sterlinghillite` |
| Al | `AlH2PO4+2`, `AlHPO4+` | `Arsenocrandallite`, `Arsenoflorencite(Ce)`, `Arsenoflorencite(La)`, `Arsenogorceixite`, `Arsenogoyazite`, `Augelite`, `C2AH8`, `CaAlH(PO4)2:6H2O`, `Crandallite`, `Faustite`, `Florencite(La)`, `Gibbsite(am)`, `Gibbsite(mc)`, `Gorceixite`, `Halotrichite`, `Hinsdalite`, `Hydrocalumnite(Cr)`, `Imogolite`, `Kalsilite(beta)`, `Mansfieldite`, `Philipsbornite`, `Plumbogummite`, `Wavellite`, `Waylandite`, `Woodhouseite` |
| Si | `Si2O2(OH)5-`, `Si2O3(OH)4-2`, `Si3O5(OH)5-3`, `Si3O6(OH)3-3`, `Si4O12H4-4`, `Si4O6(OH)6-2`, `Si4O7(OH)6-4`, `Si4O8(OH)4-4`, `Si6O15-6` | `Cristobalite(beta)`, `Imogolite`, `Kalsilite(beta)`, `Larnite(beta)`, `Larnite(gamma)`, `Quartz(beta)`, `Sr2SiO4`, `ZnSiO3glass` |
| C | `(CH3Hg)2OH+`, `Cd(CO3)2-2`, `CdCO3`, `CdHCO3+`, `CH3Hg+`, `CH3HgCl`, `CH3HgOH`, `CH3HgS-`, `CH3HgSH`, `CoCO3`, `CoHCO3+`, `CuCO3`, `CuHCO3+`, `Fe(CO3)2-`, `Fe(CO3)2-2`, `FeCO3+`, `FeCO3`, `FeCO3OH-`, `FeHCO3+`, `Hg(OH)CO3-`, `HgCO3`, `HgHCO3+`, `Ni(CN)4-2`, `Ni(CN)5-3`, `NiCO3`, `Pb(CO3)`, `Pb(CO3)2-2`, `PbHCO3+`, `TlCO3-`, `TlHCO3`, `ZnCO3` | `Burkeite`, `Carbonate(K)`, `Gaylussite`, `Greenrust(CO3)`, `HgCO3.2HgO`, `Hydrocerussite`, `Monohydrocalcite`, `Na2CO3:7H2O`, `Phosgenite`, `Pirssonite`, `Plumbonacrite`, `Trona(K)` |
| S | `CaSO4`, `Cd(HS)2`, `Cd(SO4)2-2`, `CdHS+`, `CdS2O3`, `CdSO4`, `CH3HgS-`, `CH3HgSH`, `Co(HS)2`, `CoHS+`, `CoS2O3`, `CoSO4`, `Cu2S(HS)2-2`, `CuSO4`, `Fe(HS)2`, `FeHSO4+`, `FeHSO4+2`, `FeSO4+`, `FeSO4`, `H2SO3`, `HgS2-2`, `HgSO4`, `NiHS+`, `NiSO4`, `Pb(SO4)2-2`, `PbSO4`, `S-2`, `SrSO4`, `Tl(SO4)+`, `TlHS`, `TlSO4-`, `ZnSO4` | `Aplowite`, `Bilinite`, `Bloedite`, `Burkeite`, `Cinnabar(beta)`, `Copiapite`, `Coquimbite`, `Corkite`, `CoS(alpha)`, `CoS(beta)`, `Ferricopiapite`, `Ferrohexahydrite`, `FeS(am)`, `Gallobeudantite`, `Glaserite`, `Glauberite`, `Greenrust(SO3)`, `Greenrust2(SO4)`, `Greigite`, `Halotrichite`, `Hinsdalite`, `Jarosite(Ag)`, `Jarosite(NH4)`, `Jarosite(Pb)`, `K2SO4.FeSO4:6H2O`, `Kainite`, `Kornelite`, `Lanarkite`, `Leonhardtite`, `Leonite`, `Mackinawite`, `Melanterite`, `Moorhouseite`, `Na2SO4.FeSO4:4H2O`, `Pentahydrite`, `Picromerite`, `Polyhalite`, `Romerite`, `Rozenite`, `S(beta)`, `S(gamma)`, `Schwertmannite`, `Siderotil`, `SrS`, `Syngenite`, `Szomolnokite`, `Tsumebite`, `Voltaite`, `Woodhouseite`, `Yavapaiite` |
| N | `Cu(NH3)4+2`, `CuNO2+`, `CuNO3+`, `Ni(CN)4-2`, `Ni(CN)5-3`, `NiNO3+` | `Jarosite(NH4)` |
| P | `AlH2PO4+2`, `AlHPO4+`, `CaH2PO4+`, `CaHPO4`, `CaP2O7-2`, `CaPO4-`, `Cd(H2PO4)+`, `CdHPO4`, `CdP2O7-2`, `CoHPO4`, `Cr(OH)3(H2PO4)-`, `Cr(OH)3(HPO4)-2`, `Cr(OH)3(PO4)-3`, `Cr(OH)4(HPO4)(H2PO4)-4`, `CrH2PO4+2`, `CrHPO4+`, `CuH2PO4`, `CuH2PO4+`, `CuHPO4`, `FeH2PO4+`, `FeH2PO4+2`, `FeHPO4+`, `FeHPO4`, `FePO4-`, `H2PO3F`, `HgHPO4`, `HgPO4-`, `HPO3F-`, `KH2PO4`, `KHPO4-`, `KP2O7-3`, `KPO4-2`, `MgH2PO4+`, `MgHPO4`, `MgP2O7-2`, `MgPO4-`, `MnH2PO4+`, `MnHPO4`, `MnPO4-`, `Na2P2O7-2`, `NaH2PO4`, `NaHP2O7-2`, `NaHPO4-`, `NaP2O7-3`, `NaPO4-2`, `NiHP2O7-`, `NiHPO4`, `NiP2O7-2`, `Pb(H2PO4)+`, `PbH2PO4+`, `PbHPO4`, `PbP2O7-2`, `PO3F-2`, `SrH2PO4+`, `SrHPO4`, `SrP2O7-2`, `SrPO4-`, `TlPO4-2`, `ZnH2PO4+`, `ZnHPO4`, `ZnPO4-` | `Augelite`, `BaHPO4`, `Bobbierite`, `Ca4H(PO4)3:2.5H2O`, `Ca4H(PO4)3:3H2O`, `CaAlH(PO4)2:6H2O`, `Cd3(PO4)2`, `Cd5(PO4)3Cl`, `Cd5(PO4)3OH`, `Chlorapatite(Pp)`, `Co3(PO4)2`, `CoHPO4`, `Corkite`, `Cornetite`, `Crandallite`, `CrPO4(green)`, `CrPO4(purple)`, `Faustite`, `Florencite(La)`, `Gorceixite`, `Hg3(OH)3PO4`, `Hg3(PO4)2`, `HgHPO4`, `Hilgenstockite`, `Hinsdalite`, `Hopeite(alpha)`, `Hopeite(beta)`, `Libenthenite`, `Mg3(PO4)2:22H2O`, `MgHPO4`, `Mn3(PO4)2`, `MnHPO4`, `Newberyite`, `Pb(H2PO4)2`, `Pb4O(PO4)2`, `PbHPO4`, `Plumbogummite`, `Pseudomalachite`, `Pyromorphite`, `Pyromorphite(Br)`, `Pyromorphite(Cl)`, `Pyromorphite(F)`, `Rockbridgite(Zn)`, `Scholzite`, `Spencerite`, `Spingcreekite`, `Sr3(PO4)2`, `Sr5(PO4)3(OH)`, `SrHPO4`, `Tarbuttite`, `Tsumebite`, `Vivianite`, `Wavellite`, `Waylandite`, `Woodhouseite`, `Zairite`, `Zn3(PO4)2`, `Zn3(PO4)2:2H2O`, `Zn3(PO4)2:H2O`, `Zn5(PO4)3Cl`, `Zn5(PO4)3OH`, `ZnHPO4`, `Hopeite(para)` |
| Cl | `CH3HgCl`, `CoCl2`, `CoCl3-`, `CoCl4-2`, `Cr(OH)Cl2`, `CrCl+`, `CrCl+2`, `CrCl2+`, `CrO3Cl-`, `FeCl2+`, `HgOHCl`, `TlCl2+`, `TlCl2-`, `TlCl3`, `TlCl4-` | `Antarcticite`, `CaCl2:2H2O`, `CaCl2:4H2O`, `CaCl2:H2O`, `Carnallite`, `Cd5(PO4)3Cl`, `CdCl2:2.5H2O`, `CdCl2:H2O`, `Chlorapatite(Pp)`, `CoCl2:6H2O`, `FeCl2:2H2O`, `FeCl2:4H2O`, `FeCl2:H2O`, `FeCl3:6H2O`, `Greenrust(Cl)`, `Hemihydroxichloride(Ca)`, `Hydroxichloride(Ca:13H2O)`, `Hydroxichloride(Mg:4H2O)`, `Kainite`, `KCl.MgCl2:6H2O`, `Laurionite`, `MgCl2.FeCl2:8H2O`, `Mimetite`, `NiCl2:4H2O`, `NiCl2:6H2O`, `Phosgenite`, `Pyromorphite(Cl)`, `SrCl2:6H2O`, `Tachyhydrite`, `Zn5(PO4)3Cl` |
| F | `H2PO3F`, `HPO3F-`, `PO3F-2` | `Pyromorphite(F)` |
| Br | `CrBr+2` | `Pyromorphite(Br)` |
| B | — | — |
| Li | — | — |
| Sr | `SrH2PO4+`, `SrHPO4`, `SrP2O7-2`, `SrPO4-`, `SrSO4` | `Arsenogoyazite`, `Sr(OH)2:8H2O`, `Sr2SiO4`, `Sr3(AsO4)2`, `Sr3(PO4)2`, `Sr5(PO4)3(OH)`, `SrCl2:6H2O`, `SrCrO4`, `SrHPO4`, `SrS` |
| Ba | — | `Arsenogorceixite`, `Ba3(AsO4)2`, `BaHAsO4:H2O`, `BaHPO4`, `Gorceixite`, `Spingcreekite` |

