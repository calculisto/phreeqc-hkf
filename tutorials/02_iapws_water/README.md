# Step 2: IAPWS water

Adds, at the top of the input:

```
CALCULISTO_WATER_MODEL
    -eos iapws95
```

The properties of water now come from the IAPWS formulations: the density
from IAPWS-95, the dielectric constant from IAPWS R8-97 (the default with
`-eos iapws95`), and from them the Debye-Hückel parameters, the
compressibility and the saturation pressure. Everything else, including the
log K and the molar volumes of `phreeqc.dat`, is unchanged.

## What to look at

In [results.md](results.md), next to step 1:

- Up to 300 °C, the two water models agree closely (the density within a few
  10⁻⁴, the dielectric constant within 0.5 %), and so do the solubilities.
- At 350 and 400 °C, IAPWS-95 gives the water its actual density (0.58 g/cm³
  at 400 °C and 500 atm, against 0.67 repeated from 350 °C).
- But the results do not improve: at 400 °C, the solubility of calcite jumps
  a thousandfold, and the density of the solution is 0.79 g/cm³, a third
  above that of the water (4 % at 25 °C, as expected for this brine).
- Why: near the critical point, IAPWS gives water its actual
  compressibility, and PHREEQC's molar volumes of ions then become very
  large and vary strongly with pressure. The density of the solution
  follows them. PHREEQC's pressure correction of log K, which takes the
  volumes at the final pressure as constant from 1 atm, no longer works:
  hence the jump. With PHREEQC's own water model, frozen at 350 °C, the
  problem was hidden. The species need a model valid at these conditions
  (step 3).
- At 400 °C, a warning says that the temperature is above the critical
  temperature of water: there is no boiling curve, and the pressure is used
  as given.
