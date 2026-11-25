# Figures of the tutorials (see tutorials/run.sh): `work` is the directory of
# the runs, with one subdirectory per step (all of them: run.sh does not
# regenerate the figures when a step is skipped).
#
# Columns of results.sel: 1 T, 2 P, 3 density of water, 4 density of the
# solution, 5 dielectric constant, 6 log K calcite, 7 log K quartz, 8 Ca,
# 9 Si, 10 pH, 11 log gamma Na+. The first row is the initial solution (at
# 25 °C, before the equilibrium with the minerals): `every ::2` skips it and
# the header.

load 'style.gp'
s(n) = work . '/' . n . '/results.sel'
s1 = s('01_phreeqc'); s2 = s('02_iapws_water'); s3 = s('03_hkf_data')
s4 = s('04_dielectric'); s5 = s('05_activity'); s6 = s('06_hkf_dat')
s7 = s('07_thermoddem_dat')
set xlabel 'Temperature (°C)'
set xrange [0:410]
set xtics 50

set output 'figures/water.svg'
set multiplot layout 1,2 title 'Steps 1 and 2: the water model (500 atm)'
set ylabel 'Density of water (g/cm³)'
set key bottom left
plot s1 every ::2 using 1:3 with linespoints ls 1 title t1, \
     s2 every ::2 using 1:3 with linespoints ls 2 title t2
set ylabel 'Dielectric constant of water'
set key top right
plot s1 every ::2 using 1:5 with linespoints ls 1 title t1, \
     s2 every ::2 using 1:5 with linespoints ls 2 title t2
unset multiplot

set output 'figures/logk.svg'
set multiplot layout 1,2 title 'Steps 2, 3 and 4: log K from the database or from HKF data'
set ylabel 'log K calcite (CaCO_3 = Ca^{+2} + CO_3^{-2})'
set key bottom left
plot s2 every ::2 using 1:6 with linespoints ls 2 title t2.' (phreeqc.dat)', \
     s3 every ::2 using 1:6 with linespoints ls 3 title t3, \
     s4 every ::2 using 1:6 with linespoints ls 4 title t4
set ylabel 'log K quartz (SiO_2 + 2 H_2O = H_4SiO_4)'
set key top left
plot s2 every ::2 using 1:7 with linespoints ls 2 title t2.' (phreeqc.dat)', \
     s3 every ::2 using 1:7 with linespoints ls 3 title t3, \
     s4 every ::2 using 1:7 with linespoints ls 4 title t4
unset multiplot

set output 'figures/density.svg'
set multiplot layout 1,1 title 'Steps 2 and 3: density of the solution, with the molar volumes of phreeqc.dat or of HKF'
set ylabel 'Density (g/cm³)'
set key bottom left
plot s2 every ::2 using 1:4 with linespoints ls 2 title 'Solution, '.t2.' (phreeqc.dat)', \
     s3 every ::2 using 1:4 with linespoints ls 3 title 'Solution, '.t3, \
     s2 every ::2 using 1:3 with lines lc rgb '#555555' lw 1.5 dt 3 title 'Pure water (IAPWS-95)'
unset multiplot

set output 'figures/activity.svg'
set multiplot layout 1,2 title 'Steps 3 and 5: the activity model'
set ylabel 'log γ Na^+'
set key bottom left
plot s3 every ::2 using 1:11 with linespoints ls 3 title t3.' (phreeqc.dat)', \
     s5 every ::2 using 1:11 with linespoints ls 5 title t5
set ylabel 'Dissolved (mol/kgw)'
set logscale y
set format y '10^{%L}'
set key bottom left
plot s3 every ::2 using 1:8 with linespoints ls 3 title 'Ca, '.t3, \
     s5 every ::2 using 1:8 with linespoints ls 5 title 'Ca, '.t5, \
     s3 every ::2 using 1:9 with linespoints ls 3 dt 2 title 'Si, '.t3, \
     s5 every ::2 using 1:9 with linespoints ls 5 dt 2 title 'Si, '.t5
unset logscale y
set format y '%g'
unset multiplot

set output 'figures/solubility.svg'
set multiplot layout 1,2 title 'All steps: solubility of calcite and quartz'
set logscale y
set format y '10^{%L}'
set ylabel 'Ca (mol/kgw), calcite'
set key bottom left font ',11'
plot s1 every ::2 using 1:8 with linespoints ls 1 title t1, \
     s2 every ::2 using 1:8 with linespoints ls 2 title t2, \
     s3 every ::2 using 1:8 with linespoints ls 3 title t3, \
     s5 every ::2 using 1:8 with linespoints ls 5 title t5, \
     s6 every ::2 using 1:8 with linespoints ls 6 title t6, \
     s7 every ::2 using 1:8 with linespoints ls 7 title t7
set ylabel 'Si (mol/kgw), quartz'
set key bottom right font ',11'
plot s1 every ::2 using 1:9 with linespoints ls 1 title t1, \
     s2 every ::2 using 1:9 with linespoints ls 2 title t2, \
     s3 every ::2 using 1:9 with linespoints ls 3 title t3, \
     s5 every ::2 using 1:9 with linespoints ls 5 title t5, \
     s6 every ::2 using 1:9 with linespoints ls 6 title t6, \
     s7 every ::2 using 1:9 with linespoints ls 7 title t7
unset multiplot
