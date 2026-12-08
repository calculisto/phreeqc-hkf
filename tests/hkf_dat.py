"""Validation of database/hkf.dat against SUPCRT92.

Usage: python3 -I -B tests/hkf_dat.py PHREEQC SOURCE_DIR WORK_DIR

Without the source databases in assets/ (not in git), the test is skipped
(exit code 77).

1. database/hkf.dat is what tools/supcrt92/supcrt92_to_dat.py makes of
   sprons92.dat and Thermoddem's XML (the generated file is up to date).
2. The log K of every reaction of the database at 25 C, 1 bar, against the
   log K from SUPCRT92's Gibbs energies (sprons92.dat): this checks the
   reactions the generator writes (stoichiometry, waters of hydration,
   electrons, standard state of gases). G(H2O) at 25 C, 1 bar is the
   extension's (IAPWS-95 with SUPCRT92's triple-point values), deduced from
   Kw; SUPCRT92's own water model gives 0.3 cal/mol less, 0.0002 in log K per
   H2O.
3. The log K of 22 reactions of the database from 25 to 600 C and up to
   5 kb, with -dielectric johnson_norton_1991, against those computed by
   SUPCRT92 itself (sup92d.f as distributed, the same data). The reactions
   are those of hkf.dat written with SUPCRT92's names (H4SiO4 = SiO2,aq +
   2 H2O, e- = 1/2 H2,g - H+), species and phases on the left: SUPCRT92's log
   K of a species' dissociation is minus PHREEQC's of its formation, and the
   standard state of gases is 1 atm in PHREEQC (log K higher by 0.0057). The
   tolerances, 0.02 up to 2 kb and 0.15 at 5 kb, are the differences of the
   water models (IAPWS-95 against Haar, Gallagher and Kell): at 500 C, 5 kb,
   the densities differ by 0.7 % (0.870 and 0.876 g/cm3).
"""
import filecmp
import math
import os
import subprocess
import sys

phreeqc, source, work = (os.path.abspath(a) for a in sys.argv[1:4])
sys.path.insert(0, os.path.join(source, 'tools', 'supcrt92'))
import supcrt92_to_dat  # noqa: E402

SPRONS = os.path.join(source, 'assets', 'sprons92.dat')
XML = os.path.join(source, 'assets', 'xml_thermoddem_lvl2_no-org_10jul26.xml')
SKIP = 77

# The source databases are not in git (see doc/documentation.md): without
# them, the test is skipped (SKIP_RETURN_CODE in tests/CMakeLists.txt).
for f in (SPRONS, XML):
    if not os.path.isfile(f):
        print('skipped: %s is missing' % os.path.relpath(f, source))
        sys.exit(SKIP)
DAT = os.path.join(source, 'database', 'hkf.dat')
GAS_1_ATM = math.log10(1.01325)
RT_LN10 = 1.9872 * 298.15 * math.log(10)       # cal/mol

# (T (C), P (bar)): one-phase points, above the saturation pressure.
POINTS = [(25, 1), (100, 5), (200, 20), (300, 100), (25, 500), (200, 500),
          (400, 500), (300, 1000), (500, 1000), (400, 2000), (600, 2000),
          (500, 5000)]
# log K computed by SUPCRT92 at POINTS: 'S', a species (its dissociation into
# hkf.dat's master species), or 'P', a phase (its dissolution).
SUPCRT92 = {
    'NaCl': ('S', [0.777, 0.474, -0.092, -0.996, 0.835, 0.026, -1.737, -0.452,
                   -2.262, -0.706, -1.97, -0.409]),
    'CaSO4': ('S', [-2.111, -2.51, -3.43, -5.15, -2.02, -3.195, -6.161, -3.97,
                    -6.999, -4.286, -6.444, -3.497]),
    'HS-': ('S', [-33.69, -25.28, -19.057, -15.889, -33.012, -18.527, -13.769,
                  -14.654, -12.269, -11.736, -10.227, -8.157]),
    'Fe+3': ('S', [13.011, 11.61, 10.665, 10.316, 12.837, 10.495, 9.438, 9.889,
                   9.082, 9.354, 9.104, 8.508]),
    'H3SiO4-': ('S', [9.953, 9.083, 8.838, 9.399, 9.743, 8.664, 10.086, 8.843,
                      10.741, 9.076, 10.774, 8.824]),
    'B(OH)4-': ('S', [9.245, 8.811, 8.769, 9.269, 8.783, 8.423, 9.601, 8.385,
                      9.828, 8.158, 9.245, 7.103]),
    'CO3-2': ('S', [10.329, 10.082, 10.462, 11.443, 10.074, 10.191, 12.067,
                    10.63, 12.678, 10.856, 12.612, 10.232]),
    'OH-': ('S', [13.995, 12.254, 11.282, 11.282, 13.806, 11.086, 11.356,
                  10.624, 11.463, 10.226, 10.927, 9.274]),
    'NO3-': ('S', [109.906, 84.412, 63.633, 50.8, 109.472, 63.302, 42.103,
                   49.97, 35.635, 40.507, 29.825, 32.509]),
    'AlOH+2': ('S', [5.011, 3.212, 1.722, 0.666, 4.995, 1.767, 0.607, 0.87,
                     0.323, 0.353, -0.256, 0.146]),
    'KCl': ('S', [1.495, 0.925, 0.216, -0.718, 1.574, 0.349, -1.488, -0.172,
                  -2.002, -0.434, -1.678, -0.138]),
    'H2SO3': ('S', [-5.443, -6.576, -8.852, -11.871, -4.925, -8.357, -14.518,
                    -10.38, -16.586, -11.784, -16.721, -11.476]),
    'O2': ('S', [86.003, 66.157, 49.232, 37.964, 85.954, 49.212, 29.767, 37.983,
                 23.651, 29.928, 19.055, 23.761]),
    'Calcite': ('P', [1.849, 0.776, -0.581, -2.193, 2.1, -0.334, -3.178, -1.356,
                      -4.046, -1.951, -4.106, -1.623]),
    'Quartz': ('P', [-3.999, -3.078, -2.437, -2.014, -3.944, -2.372, -1.686,
                     -1.876, -1.367, -1.417, -0.942, -0.814]),
    'K-feldspar': ('P', [-1.13, -2.306, -3.866, -5.286, -0.64, -3.354, -4.779,
                         -4.005, -4.718, -3.839, -4.653, -2.093]),
    'Kaolinite': ('P', [5.101, 0.05, -4.732, -8.566, 5.635, -4.113, -8.463,
                        -6.863, -9.339, -8.097, -10.888, -7.207]),
    'Pyrite': ('P', [-83.61, -65.473, -52.742, -47.509, -82.224, -51.479,
                     -43.957, -43.912, -41.661, -38.104, -37.043, -30.029]),
    'Albite': ('P', [1.91, -0.227, -2.502, -4.312, 2.413, -1.98, -3.979, -2.996,
                     -4.021, -3.013, -4.003, -1.336]),
    'CO2(g)': ('P', [-7.814, -8.358, -9.216, -10.328, -7.875, -9.195, -11.426,
                     -10.006, -12.234, -10.639, -12.268, -10.93]),
    'H2S(g)': ('P', [-41.665, -33.239, -27.332, -24.887, -41.167, -26.855,
                     -23.537, -23.432, -22.61, -20.907, -20.482, -17.558]),
    'Iron': ('P', [16.031, 12.76, 9.92, 7.853, 16.272, 10.137, 7.003, 8.404,
                   6.19, 7.399, 5.546, 7.263]),
}

failures = 0


def check(ok, what):
    global failures
    print(('ok:     ' if ok else 'FAILED: ') + what)
    if not ok:
        failures += 1


def run(name, functions, conditions, dielectric=None):
    """log K from PHREEQC: functions = [(Basic function, name)], one row per
    (T (C), P (bar)) of conditions."""
    lines = []
    if dielectric:
        lines += ['CALCULISTO_WATER_MODEL', '    -eos iapws95',
                  '    -dielectric ' + dielectric]
    lines += ['SELECTED_OUTPUT', '    -file %s.sel' % name, '    -reset false',
              '    -high_precision true', 'USER_PUNCH',
              '    -headings '
              + ' '.join('k%d' % i for i in range(len(functions)))]
    for i, (function, species) in enumerate(functions):
        lines.append('%d PUNCH %s("%s")' % (10 + 10 * i, function, species))
    for T, P in conditions:
        lines += ['SOLUTION 1', '    -temp %g' % T,
                  '    -pressure %.12g' % (P / 1.01325), '    pe -2', 'END']
    with open(os.path.join(work, name + '.in'), 'w') as f:
        f.write('\n'.join(lines) + '\n')
    result = subprocess.run([phreeqc, name + '.in', name + '.out', DAT,
                             name + '.log'], cwd=work,
                            stdin=subprocess.DEVNULL, capture_output=True)
    check(result.returncode == 0,
          '%s: PHREEQC runs with database/hkf.dat' % name)
    with open(os.path.join(work, name + '.sel')) as f:
        return [[float(x) for x in line.split()] for line in list(f)[1:]]


os.makedirs(work, exist_ok=True)

# 1. The generated file is up to date.
fresh = os.path.join(work, 'hkf.dat')
db = supcrt92_to_dat.main(SPRONS, XML, fresh)
check(filecmp.cmp(fresh, DAT, shallow=False),
      'database/hkf.dat is up to date (tools/supcrt92/Makefile)')

# 2. Every reaction at 25 C, 1 bar against SUPCRT92's Gibbs energies.
items = []          # (Basic function, name, reaction, kind)
for e in db.aqueous:
    if e['phreeqc'] not in db.masters:
        items.append(('LK_SPECIES', e['phreeqc'],
                      db.decompose(e['phreeqc_elements'], e['charge']), e))
for e in db.minerals + db.gases:
    if e['phreeqc'] != 'H2O(g)':        # from IAPWS-95
        items.append(('LK_PHASE', e['phreeqc'],
                      db.decompose(e['elements'], 0), e))
row = run('logk25', [('LK_SPECIES', 'OH-')] + [(f, n) for f, n, _, _ in items],
          [(25, 1)])[0]
# Kw: G(OH-) - G(H2O) = -RT ln 10 log K(OH-) (formation from H2O, less H+).
G_OH = db.by_name['OH-']['G']
supcrt92_to_dat.G_WATER = G_OH + RT_LN10 * row[0]
check(abs(supcrt92_to_dat.G_WATER + 56687) < 1,
      'G(H2O) at 25 C, 1 bar: %.3f cal/mol (SUPCRT92: -56688)'
      % supcrt92_to_dat.G_WATER)
worst = (0, '')
for (function, name, reaction, e), value in zip(items, row[1:]):
    expected = (db.log_k_species(e, reaction) if function == 'LK_SPECIES'
                else db.log_k_phase(e, reaction))
    d = abs(value - expected)
    if d > 2e-4:
        check(False, '%s at 25 C: log K %.5f, from the Gibbs energies %.5f'
              % (name, value, expected))
    worst = max(worst, (d, name))
check(True, '%d reactions at 25 C, 1 bar: largest deviation %.1e (%s)'
      % (len(items), worst[0], worst[1]))

# 3. 22 reactions against SUPCRT92, with its dielectric constant.
names = list(SUPCRT92)
rows = run('supcrt92',
           [('LK_SPECIES' if SUPCRT92[n][0] == 'S' else 'LK_PHASE', n)
            for n in names], POINTS, 'johnson_norton_1991')
worst = {}
for (T, P), row in zip(POINTS, rows):
    tolerance = 0.02 if P <= 2000 else 0.15
    for name, value in zip(names, row):
        kind, values = SUPCRT92[name]
        ref = values[POINTS.index((T, P))]
        expected = (-ref if kind == 'S' else ref) \
            + (GAS_1_ATM if name.endswith('(g)') else 0)
        d = abs(value - expected)
        if d > tolerance:
            check(False, '%s at %g C, %g bar: log K %.4f, SUPCRT92 %.4f '
                  '(tolerance %g)' % (name, T, P, value, expected, tolerance))
        key = 'up to 2 kb' if P <= 2000 else 'at 5 kb'
        worst[key] = max(worst.get(key, (0, '')), (d, '%s at %g C, %g bar'
                                                   % (name, T, P)))
for key, (d, what) in sorted(worst.items(), reverse=True):
    check(True, '%d reactions against SUPCRT92 %s: largest deviation %.4f (%s)'
          % (len(names), key, d, what))

print('%d failure(s)' % failures)
sys.exit(1 if failures else 0)
