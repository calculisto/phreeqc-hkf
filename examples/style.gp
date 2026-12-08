# Common style of the examples' figures (loaded by each plot.gp).
#
# One color per model variant (see examples/run.py), the same in every
# figure; measurements are black points.

set terminal svg size 900,560 dynamic enhanced font 'Helvetica,13' background '#ffffff'
set datafile separator "\t"
set grid lc rgb '#e2e2e2' lw 1
set border lc rgb '#555555'
set key opaque box lc rgb '#cccccc'
set tics nomirror

phreeqc_color = '#1f5fa8'   # PHREEQC's own water model
iapws_color   = '#d9480f'   # IAPWS (CALCULISTO_WATER_MODEL -eos iapws95)
hkf_color     = '#2f9e44'   # IAPWS and SUPCRT92's HKF data (variant hkf)
hkf_dat_color = '#7048e8'   # database/hkf.dat (variant hkf_dat)
hkf_sverjensky_color = '#0c8599' # hkf with Sverjensky et al.'s (2014) dielectric constant
data_color    = '#222222'   # measurements

set style line 1 lc rgb phreeqc_color lw 2.2 dt 1
set style line 2 lc rgb iapws_color   lw 2.2 dt 2
set style line 3 lc rgb data_color    pt 7 ps 0.7
set style line 6 lc rgb hkf_color     lw 2.2 dt 1
set style line 7 lc rgb hkf_dat_color lw 2.2 dt 4
set style line 8 lc rgb hkf_sverjensky_color lw 2.2 dt 3
# Secondary series (lighter), for figures with two quantities per model.
set style line 4 lc rgb phreeqc_color lw 1.6 dt 1
set style line 5 lc rgb iapws_color   lw 1.6 dt 2

phreeqc_title = 'PHREEQC'
iapws_title   = 'IAPWS-95'
hkf_title     = 'HKF'
hkf_dat_title = 'hkf.dat'
hkf_sverjensky_title = 'HKF, Sverjensky ε'

# The variants, in the order of the line styles 1, 2, 6, 7.
variants = 'phreeqc iapws95 hkf hkf_dat'
variant_title (k) = word (phreeqc_title.' '.iapws_title.' '.hkf_title.' '.hkf_dat_title, k)
variant_style (k) = word ('1 2 6 7', k) + 0
