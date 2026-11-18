# Figures of example 3 (see examples/run.sh): `work` is the directory of the
# runs, with one subdirectory per water model.
#
# Columns of solubility.sel: 1 T, 2 P, 3 NaCl, 4 CaSO4 (mol/kgw).
# Columns of data/anhydrite_*C.tsv: 1 NaCl, 2 saturation pressure,
# 3 493 atm, 4 987 atm.

load '../style.gp'
p = work . '/phreeqc/solubility.sel'
i = work . '/iapws95/solubility.sel'

# Model values of one series (temperature t, pressure category c: 0 for the
# saturation pressure, otherwise the pressure in atm), undefined elsewhere.
in_series (t, pa, ca, c) = abs (column (1) - t) < 0.5 && ca > 0 \
    && (c == 0 ? pa < 300 : abs (pa - c) < 1)
y (t, c) = in_series (t, column (2), column (4), c) ? column (4) : NaN

set output 'figures/solubility.svg'
set multiplot layout 1,3 title "Anhydrite solubility in NaCl solutions: models (lines) and Blount and Dickson (1969) (points)"
set xlabel 'NaCl (mol/kgw)'
set xrange [0:6.5]
set key bottom right font ',10' spacing 0.9
do for [t in "100 150 200"] {
    # The key only in the last panel, where the bottom right is free.
    if (t eq "200") { set key } else { unset key }
    set title t . ' °C'
    set ylabel (t eq "100" ? 'CaSO₄ (mol/kgw)' : '')
    d = 'data/anhydrite_' . t . 'C.tsv'
    plot \
        p every ::1 using 3:(y(t+0, 0)) with lines ls 1 title phreeqc_title, \
        i every ::1 using 3:(y(t+0, 0)) with lines ls 2 title iapws_title, \
        p every ::1 using 3:(y(t+0, 493)) with lines ls 1 notitle, \
        i every ::1 using 3:(y(t+0, 493)) with lines ls 2 notitle, \
        p every ::1 using 3:(y(t+0, 987)) with lines ls 1 notitle, \
        i every ::1 using 3:(y(t+0, 987)) with lines ls 2 notitle, \
        d every ::1 using 1:2 with points ls 3 pt 7 title 'sat. P', \
        d every ::1 using 1:3 with points ls 3 pt 5 title '493 atm', \
        d every ::1 using 1:4 with points ls 3 pt 9 title '987 atm'
}
unset multiplot
