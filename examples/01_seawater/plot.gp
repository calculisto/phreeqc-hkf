# Figures of example 1 (see examples/run.sh): `work` is the directory of the
# runs, with one subdirectory per water model.

load '../style.gp'
p = work . '/phreeqc/depth.sel'
i = work . '/iapws95/depth.sel'
# Each line of a selected-output file ends with a tab (an empty 9th column):
# after paste, columns 1-8 are PHREEQC's, 10-17 IAPWS's.
both = '< paste ' . p . ' ' . i

set output 'figures/depth.svg'
set multiplot layout 1,2 title 'Seawater at 2 °C: saturation of calcium carbonates with depth'
set ylabel 'Depth (m)'
set yrange [6200:0]
set xlabel 'Saturation index'
set key bottom right
plot p every ::1 using 5:2 with lines ls 1 title 'Calcite, '.phreeqc_title, \
     i every ::1 using 5:2 with lines ls 2 title 'Calcite, '.iapws_title, \
     p every ::1 using 6:2 with lines ls 4 title 'Aragonite, '.phreeqc_title, \
     i every ::1 using 6:2 with lines ls 5 title 'Aragonite, '.iapws_title
set xlabel 'Saturation index, IAPWS − PHREEQC (10^{-3})'
unset ylabel
set key bottom right
plot both every ::1 using (1000*($14-$5)):2 with linespoints ls 2 pt 7 ps 0.5 title 'Calcite', \
     both every ::1 using (1000*($15-$6)):2 with linespoints ls 5 pt 6 ps 0.5 title 'Aragonite'
unset multiplot
