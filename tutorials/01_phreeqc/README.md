# Step 1: PHREEQC alone

The reference: the calculation with PHREEQC's own models and `phreeqc.dat`,
without any `CALCULISTO_` keyword. [input.pqi](input.pqi) defines the brine
(`SOLUTION`), puts it in equilibrium with calcite and quartz
(`EQUILIBRIUM_PHASES`), and heats it from 25 to 400 °C at 500 atm
(`REACTION_TEMPERATURE`, `REACTION_PRESSURE`); `USER_PUNCH` writes the
quantities followed to `results.sel`.

## What to look at

In [results.md](results.md):

- Up to 300 °C, everything is in PHREEQC's range, and the results are those
  any PHREEQC user knows.
- At 400 °C, the density and the dielectric constant of water are those of
  350 °C: PHREEQC's water model is a fit from 0 to 350 °C, and stops there.
  The only sign is the warning "Fitting range for dielectric constant of pure
  water is 0-350 C".
- The log K of calcite and quartz at 350 and 400 °C come from `phreeqc.dat`'s
  analytical expressions, fitted at lower temperatures: they are extrapolated,
  without any warning.

The next steps replace these models one at a time.
