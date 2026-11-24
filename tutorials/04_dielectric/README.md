# Step 4: the dielectric model (a side step)

Changes the water model block of step 3 to:

```
CALCULISTO_WATER_MODEL
    -eos iapws95
    -dielectric johnson_norton_1991
```

The HKF equations of charged species depend on the dielectric constant of
water. The default with `-eos iapws95` is IAPWS R8-97, the current standard.
SUPCRT92's data were fitted with another one, Johnson and Norton's (1991):
choosing it reproduces SUPCRT92's own log K.

## What to look at

In [results.md](results.md), next to step 3:

- Below 200 °C, the two dielectric constants, and the log K, are nearly the
  same.
- Above 300 °C, they differ by 1 to 2 %, and the log K of calcite by a few
  tenths at 400 °C. The log K of quartz hardly changes: its reaction involves
  only neutral species, whose properties depend little on the dielectric
  constant.

Which one to use: R8-97 is the more accurate description of water;
Johnson and Norton's reproduces the log K that the data were fitted to
reproduce. The difference is a measure of the uncertainty of the
calculation at these conditions.

The next steps return to the default (R8-97): step 5 builds on step 3.
