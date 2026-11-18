# Figures of example 4 (see examples/run.sh): `work` is the directory of the
# runs, with one subdirectory per water model.
#
# Columns of co2.sel: 1 T, 2 P (atm), 3 CO2 (mol/kgw), 4 mole fraction of
# H2O in the gas. Columns of data/co2_solubility.tsv: 1 P (atm), then CO2
# (mol/kgw) at 2 25 C, 3 50 C, 4 75 C, 5 100 C.

load '../style.gp'
p = work . '/phreeqc/co2.sel'
i = work . '/iapws95/co2.sel'
d = 'data/co2_solubility.tsv'

# Model values at temperature t (rows with gas), undefined elsewhere.
at (t, v) = abs (column (1) - t) < 0.5 && column (2) > 1.5 ? v : NaN

set output 'figures/co2.svg'
set multiplot layout 1,2 title 'CO₂ and water at high pressure, 25-100 °C'
set xlabel 'Pressure (atm)'
set xrange [0:800]
set ylabel 'CO₂ dissolved (mol/kgw)'
set key bottom right font ',10'
plot for [t in "25 50 75 100"] p every ::1 using 2:(at(t+0, $3)) with lines ls 1 \
         title (t eq "25" ? phreeqc_title : ''), \
     for [t in "25 50 75 100"] i every ::1 using 2:(at(t+0, $3)) with lines ls 2 \
         title (t eq "25" ? iapws_title : ''), \
     for [k=2:5] d every ::1 using 1:k with points ls 3 pt (3+2*k) \
         title word("25 50 75 100", k-1) . ' °C (data)'
set ylabel 'H₂O in the gas (mole fraction)'
set key top right font ',10'
set logscale y
# The curves, from bottom to top: 25, 50, 75 and 100 C.
set label 1 '25 °C' at 790, 0.0047 right font ',10'
set label 2 '50 °C' at 790, 0.0088 right font ',10'
set label 3 '75 °C' at 790, 0.0155 right font ',10'
set label 4 '100 °C' at 790, 0.025 right font ',10'
plot for [t in "25 50 75 100"] p every ::1 using 2:(at(t+0, $4)) with lines ls 1 \
         title (t eq "25" ? phreeqc_title : ''), \
     for [t in "25 50 75 100"] i every ::1 using 2:(at(t+0, $4)) with lines ls 2 \
         title (t eq "25" ? iapws_title : '')
unset multiplot
