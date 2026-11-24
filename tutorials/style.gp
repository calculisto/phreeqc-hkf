# Common style of the tutorials' figures (loaded by plot.gp): one color per
# step, the same in every figure.

set terminal svg size 900,560 dynamic enhanced font 'Helvetica,13' background '#ffffff'
set datafile separator "\t"
set grid lc rgb '#e2e2e2' lw 1
set border lc rgb '#555555'
set key opaque box lc rgb '#cccccc'
set tics nomirror

set style line 1 lc rgb '#1f5fa8' lw 2.2 dt 1 pt 7 ps 0.6   # 1. PHREEQC alone
set style line 2 lc rgb '#d9480f' lw 2.2 dt 2 pt 5 ps 0.6   # 2. IAPWS water
set style line 3 lc rgb '#2f9e44' lw 2.2 dt 1 pt 9 ps 0.7   # 3. HKF data
set style line 4 lc rgb '#868e96' lw 1.8 dt 3 pt 11 ps 0.7  # 4. dielectric model
set style line 5 lc rgb '#7048e8' lw 2.2 dt 1 pt 13 ps 0.7  # 5. activity model
set style line 6 lc rgb '#c2255c' lw 2.2 dt 4 pt 7 ps 0.6   # 6. hkf.dat
set style line 7 lc rgb '#e8a317' lw 2.2 dt 5 pt 5 ps 0.6   # 7. thermoddem.dat

t1 = '1. PHREEQC alone'
t2 = '2. IAPWS water'
t3 = '3. HKF data'
t4 = '4. Johnson-Norton dielectric'
t5 = '5. activity model'
t6 = '6. hkf.dat'
t7 = '7. thermoddem.dat'
