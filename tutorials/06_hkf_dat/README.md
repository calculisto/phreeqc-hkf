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

- The same data for the species they share, but not the same species: the
  results differ because each database has species the other has not. At
  25 °C, `hkf.dat` dissolves twice as much silica: H₄SiO₄ is the same, but
  SUPCRT92 has the complex NaHSiO₃, which `phreeqc.dat` has not (see the
  distribution of species in `output.txt`). It also has the NaCl, CaCl⁺ and
  CaCl₂ ion pairs, and lacks NaHCO₃.
- No warning about missing HKF data: there are none.
- Warnings for minerals above the maximum temperature of their heat capacity
  coefficients (Tmax): PHREEQC computes the saturation index of every mineral
  of the database, so the warning concerns minerals that are not in the
  calculation too.
- SUPCRT92 (1991) lacks many species of everyday use, notably most hydroxide
  complexes (Al(OH)₄⁻ first): `doc/missing_data.md` lists them.
