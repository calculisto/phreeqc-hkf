# Figure of example 5 (see examples/run.sh): `work` is the directory of the
# runs, with one subdirectory per model variant (not PHREEQC's own models,
# see the file `variants`).
#
# Columns of quartz.sel: 1 T, 2 P (kbar), 3 SiO2 (mol/kgw), 4 density of
# water. Columns of data/quartz_manning_1994.tsv: 1 experiment, 2 T,
# 3 P (kbar), 4 SiO2 (mol/kg).

load '../style.gp'
sel (v) = work . '/' . v . '/quartz.sel'
d = 'data/quartz_manning_1994.tsv'

quartz_variants = 'iapws95 hkf hkf_sverjensky hkf_dat'
quartz_style (k) = word ('2 6 8 7', k) + 0
# Not with word (): a title contains spaces.
quartz_title (k) = k == 1 ? iapws_title : k == 2 ? hkf_title \
    : k == 3 ? hkf_sverjensky_title : hkf_dat_title

# Model values along isotherm t (from 5 kbar: the heating steps are left
# out), undefined elsewhere; measurements at t.
model (t) = abs (column (1) - t) < 0.5 && column (2) > 4.99 ? column (3) : NaN
measured (t) = abs (column (2) - t) < 0.5 ? column (4) : NaN

set terminal svg size 1000,640 dynamic enhanced font 'Helvetica,13' background '#ffffff'
set output 'figures/quartz.svg'
set multiplot layout 2,3 title 'Quartz solubility in water: models (lines) and Manning (1994) (points)'
set xrange [4:21]
set logscale y
set yrange [0.1:12]
set ytics (0.1, 0.2, 0.5, 1, 2, 5, 10)
unset key
do for [j=1:5] {
    t = word ("500 600 700 800 900", j)
    set title t . ' °C'
    set xlabel (j > 3 ? 'Pressure (kbar)' : '')
    set ylabel (j == 1 || j == 4 ? 'SiO₂ (mol/kgw)' : '')
    plot for [k=1:4] sel (word (quartz_variants, k)) every ::1 using 2:(model(t+0)) \
            with lines ls quartz_style (k) notitle, \
         d every ::1 using 3:(measured(t+0)) with points ls 3 notitle
}
# The sixth panel holds the key only.
unset title
unset xlabel
unset ylabel
unset border
unset tics
unset grid
unset logscale y
set xrange [0:1]
set yrange [0:1]
set key center center box font ',12'
plot for [k=1:4] NaN with lines ls quartz_style (k) title quartz_title (k), \
     NaN with points ls 3 title 'Manning (1994)'
unset multiplot
