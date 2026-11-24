"""Report of the data missing from the HKF databases (doc/missing_data.md).

Usage: python3 -I -B missing_data.py SOURCE_DIR OUTPUT_MD

For database/hkf.dat and database/thermoddem.dat: which species and phases
have HKF (aqueous species) or Maier-Kelley (minerals, gases) data, from
which their log K are computed at any temperature and pressure, and which
keep a log K expression (Thermoddem's polynomials, fitted from 0 to 300 C
along the saturation curve); and how well they cover the species and phases
of phreeqc.dat, taken as those of typical uses.
"""
import os
import re
import sys

here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(here, '..', 'supcrt92'))
import sprons92  # noqa: E402

KEYWORDS = {'SOLUTION_MASTER_SPECIES', 'SOLUTION_SPECIES', 'PHASES',
            'CALCULISTO_HKF_SPECIES', 'CALCULISTO_HKF_PHASES'}
MAJOR = ['Na', 'K', 'Ca', 'Mg', 'Fe', 'Mn', 'Al', 'Si', 'C', 'S', 'N', 'P',
         'Cl', 'F', 'Br', 'B', 'Li', 'Sr', 'Ba']


def split_charge(name):
    """Fe+3 -> ('Fe', 3); HCO3- -> ('HCO3', -1); CO2 -> ('CO2', 0)."""
    m = re.match(r'^(.*?)([+-])(\d*(?:\.\d+)?)$', name)
    if not m or not m.group(1):
        return name, 0
    n = float(m.group(3)) if m.group(3) else 1.0
    return m.group(1), n if m.group(2) == '+' else -n


def composition(formula):
    body, z = split_charge(formula)
    c = sprons92.formula_composition(body)
    return None if c is None else (tuple(sorted((k, round(v, 6))
                                                for k, v in c.items())), z)


def canonical(name):
    """PHREEQC's name of a species: a charge of 1 is written as its sign
    alone (BeF3-1 is BeF3-)."""
    return re.sub(r'([+-])1$', r'\1', name)


def terms(side):
    """'2 H2O + Ca+2' -> ['H2O', 'Ca+2'] (names only)."""
    out = []
    for t in re.split(r'\s+\+\s+', side.strip()):
        t = t.strip()
        m = re.match(r'^([\d.]+)\s+(\S+)$', t) or \
            re.match(r'^([\d.]+)([A-Za-z(].*)$', t)
        out.append(canonical(m.group(2) if m else t))
    return out


def is_keyword(word):
    """PHREEQC's keywords: upper case, with an underscore or one of the
    few without (species such as HF are upper case too)."""
    return word.isupper() and word.replace('_', '').isalpha() and (
        '_' in word or word in ('END', 'RATES', 'PITZER', 'SIT', 'TITLE',
                                'PRINT', 'ISOTOPES', 'SOLUTION'))


def read(path):
    """Species (name -> reaction components) and phases (name -> (formula,
    reaction components)) of a PHREEQC database, and the names of the
    CALCULISTO_HKF_ entries."""
    species, phases, hkf_species, hkf_phases = {}, {}, set(), set()
    block, phase = None, None
    for raw in open(path, encoding='latin-1'):
        line = raw.split('#')[0].rstrip()
        if not line.strip():
            continue
        word = line.split()[0]
        if not line[0].isspace() and word.upper() in KEYWORDS:
            block = word.upper()
            continue
        if not line[0].isspace() and is_keyword(word):
            block = None        # another keyword
            continue
        if block is None or line.strip().startswith('-'):
            continue
        text = line.strip()
        if block == 'SOLUTION_SPECIES' and '=' in text:
            left, right = text.split('=', 1)
            r = terms(right)
            species[r[0]] = terms(left) + r[1:]
        elif block == 'PHASES':
            if '=' in text and phase:
                left, right = text.split('=', 1)
                l = terms(left)
                phases[phase] = (l[0], l[1:] + terms(right))
                phase = None
            elif '=' not in text and not text[0].isdigit() and ' ' not in text \
                    and not re.match(r'^(log_k|delta_h|-)', text, re.I):
                phase = text
        elif block == 'CALCULISTO_HKF_SPECIES' and not line[0].isspace():
            hkf_species.add(canonical(word))
        elif block == 'CALCULISTO_HKF_PHASES' and not line[0].isspace():
            hkf_phases.add(word)
    return dict(species=species, phases=phases, hkf_species=hkf_species,
                hkf_phases=hkf_phases)


IMPLICIT = {'H+', 'e-', 'H2O'}


def status(db, name, kind):
    """'HKF' if the entry and the species of its reaction have HKF data,
    'polynomial' otherwise (log K expression of the database)."""
    if kind == 'species':
        own = name in db['hkf_species'] or name in IMPLICIT
        components = db['species'].get(name, [])
    else:
        own = name in db['hkf_phases'] or name == 'H2O(g)'
        components = db['phases'][name][1]
    others = all(c in IMPLICIT or c in db['hkf_species'] or c == name
                 for c in components)
    return 'HKF' if own and others else 'polynomial'


def index(db):
    """Compositions of a database's species and phases."""
    sp, ph = {}, {}
    for name in db['species']:
        k = composition(name)
        if k:
            sp.setdefault(k, []).append(name)
    for name, (formula, _) in db['phases'].items():
        k = composition(formula)
        if k:
            ph.setdefault(k[0], []).append(name)
    return sp, ph


def find_species(db, idx, name):
    """The species of db that is phreeqc.dat's name: same name, same
    composition and charge, or same up to waters of hydration."""
    if name in db['species']:
        return name, ''
    k = composition(name)
    if k is None:
        return None, ''
    if k in idx[0]:
        return idx[0][k][0], ''
    elements, z = dict(k[0]), k[1]
    for (other, zz), names in idx[0].items():
        o = dict(other)
        heavy = {x: v for x, v in elements.items() if x not in 'HO'}
        if zz != z or {x: v for x, v in o.items() if x not in 'HO'} != heavy:
            continue
        dO = o.get('O', 0) - elements.get('O', 0)
        if dO and abs(o.get('H', 0) - elements.get('H', 0) - 2 * dO) < 1e-6:
            return names[0], ' (%+g H2O)' % dO
    return None, ''


def find_phase(db, idx, name, formula):
    for other in db['phases']:
        if other.lower() == name.lower():
            return other
    k = composition(formula)
    if k and k[0] in idx[1]:
        return '/'.join(idx[1][k[0]])
    return None


def main(source, out_path):
    path = lambda *p: os.path.join(source, *p)
    ref = read(path('phreeqc3', 'database', 'phreeqc.dat'))
    dbs = {'hkf.dat': read(path('database', 'hkf.dat')),
           'thermoddem.dat': read(path('database', 'thermoddem.dat'))}
    idx = {n: index(d) for n, d in dbs.items()}

    L = []
    w = L.append
    w('# Data missing from the HKF databases\n')
    w('Generated by `tools/databases/missing_data.py` (`make -C tools/databases`).'
      ' The conclusions are in `TODO.md`.\n')
    w('A log K is computed from HKF data (aqueous species) and Maier-Kelley heat '
      'capacities (minerals, gases), valid to 1000 °C and 5 kb, when the species '
      'or phase and every species of its reaction have them; otherwise PHREEQC '
      "uses the database's log K expression: in `thermoddem.dat`, Thermoddem's "
      'polynomial, fitted from 0 to 300 °C along the saturation curve, without '
      'pressure dependence other than PHREEQC\'s own correction. The extension '
      'warns when this happens (see "Computing log K with HKF" in `plan.md`). '
      '`hkf.dat` has HKF data for all its entries.\n')

    w('## 1. Summary\n')
    w('| Database | Aqueous species | with HKF log K | Phases | with HKF log K |')
    w('|---|---:|---:|---:|---:|')
    for n, d in dbs.items():
        s = [status(d, x, 'species') for x in d['species']]
        p = [status(d, x, 'phase') for x in d['phases']]
        w('| `%s` | %d | %d | %d | %d |' % (n, len(s), s.count('HKF'), len(p),
                                           p.count('HKF')))
    w('')

    w("## 2. Coverage of phreeqc.dat's species and phases\n")
    w("phreeqc.dat's entries are taken as those of typical uses. Each is looked "
      'for by name, then by composition (and charge), then, for aqueous species, '
      'by composition up to waters of hydration. **HKF**: log K from HKF or '
      'Maier-Kelley data; *polynomial*: from the log K expression; —: absent. '
      'A different name follows the status; phases found by composition only '
      'may be other polymorphs.\n')

    def cell(d, name, st):
        if name is None:
            return '—'
        return ('**HKF**' if st == 'HKF' else '*polynomial*')

    def counts(rows):
        return {n: sum(1 for r in rows if r[n] == 'HKF') for n in dbs}, \
               {n: sum(1 for r in rows if r[n] is None) for n in dbs}

    for kind in ('species', 'phases'):
        names = [x for x in ref[kind] if x not in IMPLICIT]
        rows = []
        for name in names:
            row = {'name': name}
            for n, d in dbs.items():
                if kind == 'species':
                    other, note = find_species(d, idx[n], name)
                    st = status(d, other, 'species') if other else None
                else:
                    other = find_phase(d, idx[n], name, ref['phases'][name][0])
                    note = ''
                    st = None
                    if other:
                        sts = [status(d, o, 'phase') for o in other.split('/')]
                        st = 'HKF' if 'HKF' in sts else 'polynomial'
                row[n] = st
                row[n + ' text'] = cell(d, other, st) + (
                    '' if other in (None, name) else ' (`%s`%s)' % (other, note)
                    if kind == 'species' or '/' in other or other.lower() != name.lower()
                    else '')
            rows.append(row)
        hk, ab = counts(rows)
        w('### 2.%d %s (%d)\n' % (1 if kind == 'species' else 2,
                                   'Aqueous species' if kind == 'species' else 'Phases',
                                   len(rows)))
        w('| | ' + ' | '.join('`%s`' % n for n in dbs) + ' |')
        w('|---|' + '---|' * len(dbs))
        w('| with HKF log K | ' + ' | '.join(str(hk[n]) for n in dbs) + ' |')
        w('| absent | ' + ' | '.join(str(ab[n]) for n in dbs) + ' |')
        w('')
        w('| phreeqc.dat | ' + ' | '.join('`%s`' % n for n in dbs) + ' |')
        w('|---|' + '---|' * len(dbs))
        for r in rows:
            w('| `%s` | %s |' % (r['name'], ' | '.join(r[n + ' text'] for n in dbs)))
        w('')

    w('## 3. thermoddem.dat: entries of the major elements without HKF log K\n')
    w('Major elements: %s. An entry is listed under each of its elements.\n'
      % ', '.join(MAJOR))
    d = dbs['thermoddem.dat']
    w('| Element | Aqueous species | Phases |')
    w('|---|---|---|')
    for x in MAJOR:
        def has(name, formula):
            k = composition(formula)
            return k is not None and x in dict(k[0])
        sp = [s for s in d['species'] if has(s, s) and status(d, s, 'species') != 'HKF']
        ph = [p for p, (f, _) in d['phases'].items()
              if has(p, f) and status(d, p, 'phase') != 'HKF']
        w('| %s | %s | %s |' % (x, ', '.join('`%s`' % s for s in sp) or '—',
                                ', '.join('`%s`' % p for p in ph) or '—'))
    w('')
    with open(out_path, 'w') as f:
        f.write('\n'.join(L) + '\n')


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit('Usage: missing_data.py SOURCE_DIR OUTPUT_MD')
    main(*sys.argv[1:])
