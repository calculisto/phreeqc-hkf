# Figures of example 2 (see examples/run.sh): `work` is the directory of the
# runs, with one subdirectory per water model.
#
# Columns of heating.sel: 1 T, 2 P, 3 pH, 4 a(H2O), 5 eps_r, 6 DH_A, 7 rho_0,
# 8 SI calcite, 9 SI anhydrite, 10 SI quartz, 11 SI H2O(g), 12 log K H2O(g).

load '../style.gp'
p = work . '/phreeqc/heating.sel'
i = work . '/iapws95/heating.sel'
set xlabel 'Temperature (°C)'
set xrange [0:360]
set xtics 50

set output 'figures/water.svg'
set multiplot layout 2,2 title 'Brine heated along its boiling curve: water properties'
set key top left
set ylabel 'Pressure (atm)'
plot p every ::1 using 1:2 with lines ls 1 title phreeqc_title, \
     i every ::1 using 1:2 with lines ls 2 title iapws_title
set ylabel 'Dielectric constant'
set key top right
plot p every ::1 using 1:5 with lines ls 1 title phreeqc_title, \
     i every ::1 using 1:5 with lines ls 2 title iapws_title
set ylabel 'Density of water (g/cm³)'
set key bottom left
plot p every ::1 using 1:7 with lines ls 1 title phreeqc_title, \
     i every ::1 using 1:7 with lines ls 2 title iapws_title
set ylabel 'Debye-Hückel A'
set key top left
plot p every ::1 using 1:6 with lines ls 1 title phreeqc_title, \
     i every ::1 using 1:6 with lines ls 2 title iapws_title
unset multiplot

set output 'figures/water_differences.svg'
set multiplot layout 1,1 title 'Brine heated along its boiling curve: water properties, IAPWS-95 relative to PHREEQC'
# Each line of a selected-output file ends with a tab (an empty 13th column):
# after paste, columns 1-12 are PHREEQC's, 14-25 IAPWS's.
both = '< paste ' . p . ' ' . i
rel (a, b) = 100 * (b - a) / a
set ylabel 'IAPWS-95 − PHREEQC (%)'
set key top left
plot both every ::1 using 1:(rel($2, $15)) with linespoints ls 2 pt 7 ps 0.5 title 'Pressure', \
     both every ::1 using 1:(rel($5, $18)) with linespoints ls 1 pt 5 ps 0.5 title 'Dielectric constant', \
     both every ::1 using 1:(rel($7, $20)) with linespoints ls 4 pt 9 ps 0.5 lc rgb '#2f9e44' title 'Density', \
     both every ::1 using 1:(rel($6, $19)) with linespoints ls 5 pt 11 ps 0.5 lc rgb '#7048e8' title 'Debye-Hückel A'
unset multiplot

set output 'figures/speciation.svg'
set multiplot layout 1,2 title 'Brine heated along its boiling curve: speciation'
set ylabel 'pH'
set key bottom left
plot p every ::1 using 1:3 with linespoints ls 1 pt 7 ps 0.5 title phreeqc_title, \
     i every ::1 using 1:3 with linespoints ls 2 pt 7 ps 0.5 title iapws_title
set ylabel 'Saturation index'
set key bottom left
plot p every ::1 using 1:8 with lines ls 1 title 'Calcite, '.phreeqc_title, \
     i every ::1 using 1:8 with lines ls 2 title 'Calcite, '.iapws_title, \
     p every ::1 using 1:9 with lines ls 4 title 'Anhydrite, '.phreeqc_title, \
     i every ::1 using 1:9 with lines ls 5 title 'Anhydrite, '.iapws_title
unset multiplot
