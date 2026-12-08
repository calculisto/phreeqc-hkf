# Figures of example 1 (see examples/run.py): `work` is the directory of the
# runs, with one subdirectory per model variant.
#
# Columns of depth.sel: 1 P (atm), 2 depth (m), 3 pH, 4 density, 5 SI
# calcite, 6 SI aragonite, 7 gamma Ca+2, 8 gamma CO3-2.

load '../style.gp'
sel (v) = work . '/' . v . '/depth.sel'
p = sel ('phreeqc')
i = sel ('iapws95')
# Each line of a selected-output file ends with a tab (an empty 9th column):
# after paste, columns 1-8 are PHREEQC's, 10-17 IAPWS's.
both = '< paste ' . p . ' ' . i

set output 'figures/depth.svg'
set multiplot layout 1,3 title 'Seawater at 2 °C: saturation of calcium carbonates with depth'
set ylabel 'Depth (m)'
set yrange [6200:0]
set xtics 0.2
set key bottom right font ',10'
do for [c in "5 6"] {
    set title (c eq "5" ? 'Calcite' : 'Aragonite')
    set xlabel 'Saturation index'
    # The key in the second panel only, where the bottom right is free.
    if (c eq "6") { unset ylabel; set key } else { unset key }
    plot for [k=1:4] sel (word (variants, k)) every ::1 using (column (c+0)):2 \
        with lines ls variant_style (k) title variant_title (k)
}
set title 'IAPWS-95 − PHREEQC'
set xtics autofreq
set xlabel 'Saturation index (10^{-3})'
set key bottom right
plot both every ::1 using (1000*($14-$5)):2 with linespoints ls 2 pt 7 ps 0.5 title 'Calcite', \
     both every ::1 using (1000*($15-$6)):2 with linespoints ls 5 pt 6 ps 0.5 title 'Aragonite'
unset multiplot
