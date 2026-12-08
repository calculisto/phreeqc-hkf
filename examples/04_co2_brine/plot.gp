# Figures of example 4 (see examples/run.py): `work` is the directory of the
# runs, with one subdirectory per model variant.
#
# Columns of co2.sel: 1 T, 2 P (atm), 3 CO2 (mol/kgw), 4 mole fraction of
# H2O in the gas. Columns of data/co2_solubility.tsv: 1 P (atm), then CO2
# (mol/kgw) at 2 25 C, 3 50 C, 4 75 C, 5 100 C.

load '../style.gp'
sel (v) = work . '/' . v . '/co2.sel'
d = 'data/co2_solubility.tsv'

# Model values at temperature t (rows with gas), undefined elsewhere.
at (t, v) = abs (column (1) - t) < 0.5 && column (2) > 1.5 ? v : NaN

set output 'figures/co2.svg'
set multiplot layout 2,2 title 'CO₂ dissolved in water: models (lines) and measurements (points)'
set xlabel 'Pressure (atm)'
set xrange [0:800]
set ylabel 'CO₂ dissolved (mol/kgw)'
set key bottom right font ',10'
do for [j=1:4] {
    t = word ("25 50 75 100", j)
    set title t . ' °C'
    if (j == 1) { set key } else { unset key }
    plot for [k=1:4] sel (word (variants, k)) every ::1 using 2:(at(t+0, $3)) \
            with lines ls variant_style (k) title variant_title (k), \
         d every ::1 using 1:(column (j+1)) with points ls 3 title 'measured'
}
unset multiplot

set output 'figures/gas.svg'
set multiplot layout 2,2 title 'Water in the CO₂-rich gas (no measurements included)'
set xrange [0:1550]
set ylabel 'H₂O in the gas (mole fraction)'
set key bottom right font ',10'
do for [j=1:4] {
    t = word ("25 50 75 100", j)
    set title t . ' °C'
    if (j == 1) { set key } else { unset key }
    plot for [k=1:4] sel (word (variants, k)) every ::1 using 2:(at(t+0, $4)) \
            with lines ls variant_style (k) title variant_title (k)
}
unset multiplot
