# Step 6: the hkf.dat database

Removes all the `CALCULISTO_` blocks, and runs the input of step 1 with
`database/hkf.dat` instead of `phreeqc.dat`:

```sh
phreeqc input.pqi output.txt ../../database/hkf.dat
```

`hkf.dat` holds SUPCRT92's species, minerals and gases with their HKF data,
and selects the models of step 5 itself: IAPWS water (with R8-97), SUPCRT92's
reference values of water, and `helgeson_nacl`. The names and master species
are those of `thermoddem.dat` (step 7), so the same input runs with both.
Every log K comes from HKF data.

## What to look at

In [results.md](results.md), next to step 5:

- Step 6 is not step 5 in a database: step 5 runs with `phreeqc.dat`'s
  species, 17 of which are given HKF data (the others keep `phreeqc.dat`'s
  log K), and step 6 with SUPCRT92's. Where they share species, the data
  are the same: the log K of quartz agree to every digit. The results differ
  because each database has species the other has not (see the
  distribution of species in `output.txt`):
  - the NaCl ion pair, mainly: it holds 6 % of the sodium at 25 °C, 58 % at
    400 °C. The ionic strength falls accordingly (0.43 instead of
    1.01 mol/kgw at 400 °C), and with it the activity coefficients of
    `helgeson_nacl` change (log γ of a monovalent ion −0.67 instead of
    −0.85). Calcium, which depends on doubly charged ions, is the most
    affected: 5 times less calcite dissolves at 300 °C;
  - the complex NaHSiO₃: at 25 °C, `hkf.dat` dissolves twice as much
    silica, with the same H₄SiO₄;
  - the CaCl⁺ and CaCl₂ ion pairs, in `hkf.dat` only; NaHCO₃ and H₂SiO₄⁻²,
    in `phreeqc.dat` only.
- No warning about missing HKF data: there are none.
- Warnings for minerals above the maximum temperature of their heat capacity
  coefficients (Tmax): PHREEQC computes the saturation index of every mineral
  of the database, so the warning concerns minerals that are not in the
  calculation too.
- SUPCRT92 (1991) lacks many species of everyday use, notably most hydroxide
  complexes (Al(OH)₄⁻ first): `doc/missing_data.md` lists them.
