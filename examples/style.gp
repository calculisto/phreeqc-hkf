# Common style of the examples' figures (loaded by each plot.gp).
#
# One color per water model, the same in every figure; measurements are
# black points.

set terminal svg size 900,560 dynamic enhanced font 'Helvetica,13' background '#ffffff'
set datafile separator "\t"
set grid lc rgb '#e2e2e2' lw 1
set border lc rgb '#555555'
set key opaque box lc rgb '#cccccc'
set tics nomirror

phreeqc_color = '#1f5fa8'   # PHREEQC's own water model
iapws_color   = '#d9480f'   # IAPWS (CALCULISTO_WATER_MODEL -eos iapws95)
data_color    = '#222222'   # measurements

set style line 1 lc rgb phreeqc_color lw 2.2 dt 1
set style line 2 lc rgb iapws_color   lw 2.2 dt 2
set style line 3 lc rgb data_color    pt 7 ps 0.7
# Secondary series (lighter), for figures with two quantities per model.
set style line 4 lc rgb phreeqc_color lw 1.6 dt 1
set style line 5 lc rgb iapws_color   lw 1.6 dt 2

phreeqc_title = 'PHREEQC'
iapws_title   = 'IAPWS-95'
