# Step 5: the activity model

Adds, to the input of step 3:

```
CALCULISTO_ACTIVITY_MODEL
    -model helgeson_nacl
```

The activity coefficients now come from the model of Helgeson, Kirkham and
Flowers (1981), revised by Oelkers and Helgeson (1990), for NaCl-dominated
solutions. It has the form of the B-dot equation, with parameters of NaCl
computed at the temperature and pressure (with the HKF equations), up to
1000 °C and 5 kb, instead of `phreeqc.dat`'s extended Debye-Hückel equations
with parameters fitted at 25 °C. It needs the IAPWS water model. `-model
database` returns to the database's activity model.

## What to look at

In [results.md](results.md), next to step 3:

- The activity coefficients of ions are lower, increasingly so with
  temperature: log γ of Na⁺ is −0.17 instead of −0.13 at 25 °C, and −0.85
  instead of −0.61 at 400 °C.
- Lower activity coefficients mean higher solubilities: calcite dissolves
  1.6 to 3 times as much up to 300 °C, more above.
- Quartz dissolves about 30 % more, through its neutral species H₄SiO₄,
  whose activity quartz fixes: `phreeqc.dat` gives neutral species a
  salting-out term (log γ = 0.1 I), which lowers their concentration in
  brines, while `helgeson_nacl` gives them only Γ, the conversion from mole
  fractions to molalities (−0.016 here).
- The model warns when the solution is not NaCl-dominated, or above an
  ionic strength of 6 mol/kgw: neither applies here.
