"""Validation of database/thermoddem.dat against Thermoddem itself.

Usage: python3 -I -B tests/thermoddem.py PHREEQC SOURCE_DIR WORK_DIR

The database is not in git until Thermoddem's redistribution terms are
checked: the test converts the XML (assets/, not in git either) into WORK_DIR
and validates that file. Without the XML, the test is skipped (exit code 77,
SKIP_RETURN_CODE in tests/CMakeLists.txt).

1. If database/thermoddem.dat exists (made by tools/thermoddem/Makefile), it
   is what the converter makes of the XML (it is up to date).
2. Every log K computed by PHREEQC with the database, at the temperatures and
   pressures of Thermoddem's log K points (0 to 300 C, 1 bar or the saturation
   pressure), against those points:
   - reactions whose species and phases all have HKF or Maier-Kelley data
     (log K from the HKF data): within 0.025 up to 200 C and 0.035 above,
     with the exceptions listed in EXCEPTIONS; the gases' standard state is
     1 atm in PHREEQC and 1 bar in Thermoddem (log K higher by 0.0057);
   - the others (log K from Thermoddem's polynomial, -analytic): against the
     polynomial itself, within 0.001, from 0 to 100 C (at higher temperatures
     PHREEQC adds its pressure correction, and Thermoddem's polynomials depart
     from their own points, see doc/thermoddem_fixme.md).
"""
import filecmp
import math
import os
import subprocess
import sys

phreeqc, source, work = (os.path.abspath(a) for a in sys.argv[1:4])
sys.path.insert(0, os.path.join(source, 'tools', 'thermoddem'))
import thermoddem  # noqa: E402
import thermoddem_to_dat  # noqa: E402

XML = os.path.join(source, 'assets', 'xml_thermoddem_lvl2_no-org_10jul26.xml')
DAT = os.path.join(source, 'database', 'thermoddem.dat')
GAS_1_ATM = math.log10(1.01325)
SKIP = 77

if not os.path.isfile(XML):
    print('skipped: %s is missing (the source databases are not in git, see '
          'doc/documentation.md)' % os.path.relpath(XML, source))
    sys.exit(SKIP)

# Entries with HKF or Maier-Kelley data that do not reproduce Thermoddem's
# points within the tolerances: name -> (tolerance, maximum temperature (C)
# of the check, reason).
INCONSISTENT_G = ('their DeltaG does not reproduce their published log K '
                  'at 25 C (doc/thermoddem_fixme.md, 1.1)')
EXCEPTIONS = {
    'Connellite': (0.13, 300, INCONSISTENT_G),
    'Ettringite': (0.06, 300, INCONSISTENT_G),
    'Ettringite(Cr)': (0.06, 300, INCONSISTENT_G),
    'Ettringite(Fe)': (0.06, 300, INCONSISTENT_G),
    'Hemicarboaluminate': (0.06, 300, INCONSISTENT_G),
    # 70 H2O in the reaction: the difference between the water models.
    'Antigorite': (0.1, 300, 'large stoichiometric coefficient of H2O'),
    'Staurolite': (0.05, 300, 'water models at 300 C'),
    # Their log K depart from the points above 100 C (0.44 and 0.12 at
    # 300 C), unlike the other gases: to be checked with the BRGM.
    'SO2(g)': (0.025, 100, 'departs from its points above 100 C (BRGM)'),
    'H2S(g)': (0.025, 100, 'departs from its points above 100 C (BRGM)'),
}

failures = 0


def check(ok, what):
    global failures
    print(('ok:     ' if ok else 'FAILED: ') + what)
    if not ok:
        failures += 1


os.makedirs(work, exist_ok=True)

# 1. The converted file, if any, is up to date.
fresh = os.path.join(work, 'thermoddem.dat')
thermoddem_to_dat.main(XML, fresh)
if os.path.isfile(DAT):
    check(filecmp.cmp(fresh, DAT, shallow=False),
          'database/thermoddem.dat is up to date (tools/thermoddem/Makefile)')
else:
    print('note:   database/thermoddem.dat not made '
          '(tools/thermoddem/Makefile)')

# 2. log K against Thermoddem.
root, entries, meta = thermoddem.load(XML)
aqueous = {}
for e in entries:
    if e['section'] in thermoddem.AQ:
        aqueous.setdefault(e['name'], e)


def has_data(e):
    if e['name'] in ('H2O', 'H+', 'e-', 'H2O(g)'):
        return True
    if None in (e['G'], e['H'], e['S']):
        return False
    return (e['hkf'] if e['section'] in thermoddem.AQ else e['mk']) is not None


items = []          # (Basic function, PHREEQC name, entry, log K from HKF)
seen = set()
for e in entries:
    if e['name'] in seen or e['name'] == 'Alkalinity' or not e['points']:
        continue
    seen.add(e['name'])
    if e['section'] == 'EspecesPrimaires':
        continue
    hkf = has_data(e) and all(has_data(aqueous[c]) for _, c in e['reaction'])
    if e['section'] in thermoddem.AQ:
        items.append(('LK_SPECIES', thermoddem_to_dat.species_name(e['name']),
                      e, hkf))
    else:
        items.append(('LK_PHASE', thermoddem_to_dat.phreeqc_name(e['name']),
                      e, hkf))

conditions = sorted({(T, P) for _, _, e, _ in items for T, P, _ in e['points']})
lines = ['SELECTED_OUTPUT', '    -file %s' % os.path.join(work, 'logk.sel'),
         '    -reset false', 'USER_PUNCH',
         '    -headings T ' + ' '.join('k%d' % i for i in range(len(items))),
         '10 PUNCH TC']
for i, (function, name, _, _) in enumerate(items):
    lines.append('%d PUNCH %s("%s")' % (20 + 10 * i, function, name))
for T, P in conditions:
    lines += ['SOLUTION 1', '    -temp %g' % T,
              '    -pressure %.10g' % (P / 1.01325), '    pe -2', 'END']
with open(os.path.join(work, 'logk.in'), 'w') as f:
    f.write('\n'.join(lines) + '\n')
run = subprocess.run([phreeqc, 'logk.in', 'logk.out', fresh, 'logk.log'],
                     cwd=work, stdin=subprocess.DEVNULL, capture_output=True)
check(run.returncode == 0, 'PHREEQC runs with the converted database')
with open(os.path.join(work, 'logk.sel')) as f:
    rows = [[float(x) for x in line.split()] for line in list(f)[1:]]

worst = {}          # class -> (deviation, what)
counts = {'HKF': 0, 'polynomial': 0}
for row, (T, P) in zip(rows, conditions):
    for (function, name, e, hkf), value in zip(items, row[1:]):
        point = [v for TT, _, v in e['points'] if TT == T]
        if not point:
            continue
        what = '%s at %g C' % (name, T)
        if hkf:
            expected = point[0] + (GAS_1_ATM if e['section'] == 'Gaz' else 0)
            tolerance = 0.025 if T <= 200 else 0.035
            if name in EXCEPTIONS:
                tolerance, t_max, _ = EXCEPTIONS[name]
                if T > t_max:
                    continue
            kind = 'HKF'
        else:
            if T > 100:
                continue
            expected = (thermoddem.poly_logk(e['poly'], T + 273.15)
                        if e['poly'] else point[0])
            tolerance = 0.001
            kind = 'polynomial'
        d = abs(value - expected)
        counts[kind] += 1
        if d > tolerance:
            check(False, '%s: log K %.4f, expected %.4f (tolerance %g)'
                  % (what, value, expected, tolerance))
        if d > worst.get(kind, (-1, ''))[0]:
            worst[kind] = (d, what)
for kind, (d, what) in sorted(worst.items()):
    check(True, '%d log K from %s data, largest deviation %.4f (%s)'
          % (counts[kind], kind, d, what))
for name, (tolerance, t_max, reason) in sorted(EXCEPTIONS.items()):
    print('note:   %s: tolerance %g up to %g C: %s'
          % (name, tolerance, t_max, reason))

print('%d failure(s)' % failures)
sys.exit(1 if failures else 0)
