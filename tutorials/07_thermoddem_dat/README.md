# Step 7: the thermoddem.dat database

Runs the input of step 6 with `database/thermoddem.dat`, converted from
Thermoddem (BRGM). The only change to the input: Thermoddem names quartz
`Quartz(alpha)` (its β form is a separate mineral).

`thermoddem.dat` is not in the repository until Thermoddem's redistribution
terms are checked: `make -C tools/thermoddem` makes it from Thermoddem's XML
file (see `doc/documentation.md`).

Like `hkf.dat`, it selects IAPWS water and `helgeson_nacl` itself. Most of its
entries have HKF or Maier-Kelley data; the others keep Thermoddem's log K
polynomials, fitted from 0 to 300 °C, with the warnings of step 3.

## What to look at

In [results.md](results.md), next to step 6:

- Another compilation of data: the solubilities differ from SUPCRT92's by
  tens of percent, more for calcite above 250 °C.
- At 400 °C, calcite dissolves much more (150 times more than at 350 °C).
  The jump reflects the uncertainty of the data in that region, near the
  critical point: with Thermoddem's data, HCO₃⁻ + H⁺ = CO₂ + H₂O strengthens
  much faster than with SUPCRT92's, so the pH drops and calcite dissolves,
  its Ca held as CaCl⁺. Calcite's heat capacity is also extrapolated beyond
  its maximum temperature, 600 K (327 °C), as a warning says. Read such
  warnings before trusting a result.
- The warning about the `LLNL_AQUEOUS_MODEL_PARAMETERS` tables above 300 °C:
  Thermoddem's own activity model (B-dot) is kept in the database for
  `-model database`. With `helgeson_nacl`, the tables still serve the
  exchange species and the Basic functions that read them, not the aqueous
  species.
