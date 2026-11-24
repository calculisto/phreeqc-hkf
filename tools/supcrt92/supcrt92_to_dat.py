"""Generate database/hkf.dat, a PHREEQC database with SUPCRT92's HKF data.

Usage: python3 -I -B supcrt92_to_dat.py SPRONS92_DAT THERMODDEM_XML OUTPUT_DAT

The species, minerals and gases are SUPCRT92's (sprons92.dat, the data built
into the hkf library), given to PHREEQC by -supcrt in the CALCULISTO_HKF_
blocks. The conventions are Thermoddem's (doc/TODO.md, "Conventions of
hkf.dat"): its master species and names where SUPCRT92 has the species,
possibly with other waters of hydration (H4SiO4 is SiO2,aq + 2 H2O), and its
gram formula weights and alkalinities; SUPCRT92's own species and names for
the rest. SUPCRT92's organic species are left out. See doc/plan.md, "The HKF
database".
"""
import math
import os
import re
import sys

here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
sys.path.insert(0, os.path.join(here, '..', 'thermoddem'))
sys.path.insert(0, os.path.join(here, '..', 'databases'))
import gas_binary_parameters  # noqa: E402
import sprons92  # noqa: E402
import thermoddem  # noqa: E402

# SUPCRT92's water (h2o92d.f, Helgeson and Kirkham, 1974), cal/mol.
G_WATER = -56687.0
LN10 = math.log(10)
R_CAL = 1.9872                  # SUPCRT92's gas constant, cal/(mol K)
LOG_ATM_PER_BAR = math.log10(1.01325)
ACETATE = 'CH3COO'


def g(x):
    if x == 0:
        return '0'
    return '%.15g' % x


def organic(e):
    """SUPCRT92's organic species: Shock and Helgeson (1990), ref 4, except
    methane (carbon(-4), a master species in Thermoddem), and the acetate
    complexes."""
    if e['kind'] != 'aqueous':
        return False
    if e['name'] == 'METHANE,AQ':
        return False
    return e['ref'].split(',')[0] == 'ref:4' or ACETATE in e['formula']


def key(elements, charge=0):
    return (tuple(sorted((k, round(v, 6)) for k, v in elements.items())), charge)


def heavy(elements):
    return {k: v for k, v in elements.items() if k not in ('H', 'O')}


def mechanical_species_name(name):
    """CaCl2,aq -> CaCl2; Ca(CO3),aq -> Ca(CO3)."""
    return re.sub(r',(aq|AQ)$', '', name)


def mechanical_phase_name(name):
    """CALCITE -> Calcite; ALBITE,LOW -> Albite(low); K-FELDSPAR -> K-feldspar."""
    base, _, variant = name.partition(',')
    base = base[:1] + base[1:].lower()
    return base + ('(%s)' % variant.lower() if variant else '')


def phase_formula(e):
    """The formula of a mineral for PHREEQC: SUPCRT92's, with PHREEQC's
    notation of waters of hydration (CaSO4:2H2O, not CaSO4*2H2O) and its
    typos fixed (H20 for H2O), provided it has the elemental composition of
    the data; otherwise written from that composition (amorphous silica,
    SiO2*NH2O: the data exclude the waters)."""
    formula = e['formula'].replace('*', ':').replace('H20', 'H2O')
    c = sprons92.formula_composition(formula)
    if c is not None and key(c) == key(e['elements']):
        return formula
    order = sorted(e['elements'], key=lambda x: (x in ('H', 'O'), x == 'O', x))
    return ''.join(x + ('' if n == 1 else g(n)) for x, n in
                   ((x, e['elements'][x]) for x in order))


def term(coef, name):
    return name if coef == 1 else g(coef) + ' ' + name


def equation(left, right):
    return ' + '.join(term(c, n) for c, n in left) + ' = ' \
        + ' + '.join(term(c, n) for c, n in right)


class Database:
    def __init__(self, sprons_path, xml_path):
        entries = sprons92.load(sprons_path)
        self.left_out = {'no data': [e['name'] for e in entries if not e['complete']],
                         'organic': [e['name'] for e in entries if organic(e)]}
        entries = [e for e in entries if e['complete'] and not organic(e)]
        self.aqueous = [e for e in entries if e['kind'] == 'aqueous']
        self.minerals = [e for e in entries if e['kind'] == 'mineral']
        self.gases = [e for e in entries if e['kind'] == 'gas']
        self.root, self.thermoddem, self.meta = thermoddem.load(xml_path)
        self.name_species()
        self.choose_masters()
        self.name_phases()

    # Aqueous species: Thermoddem's name for the same species (same
    # composition and charge), or for the same species with other waters of
    # hydration; SUPCRT92's name otherwise.
    def name_species(self):
        td = {}
        for t in self.thermoddem:
            if t['section'] in thermoddem.AQ and t['name'] != 'Alkalinity':
                td.setdefault(key(t['elements'], t['charge']), []).append(t['name'])
        self.td_aqueous = td
        used = set()
        for e in self.aqueous:
            e['hydration'] = 0
            names = td.get(key(e['elements'], e['charge']), [])
            if len(names) == 1 and names[0] not in used:
                e['phreeqc'] = names[0]
                used.add(names[0])
        for e in self.aqueous:
            if 'phreeqc' in e:
                continue
            candidates = []
            for k, names in td.items():
                elements, z = dict(k[0]), k[1]
                if z != e['charge'] or heavy(elements) != heavy(e['elements']):
                    continue
                dO = elements.get('O', 0) - e['elements'].get('O', 0)
                dH = elements.get('H', 0) - e['elements'].get('H', 0)
                if dO != 0 and abs(dH - 2 * dO) < 1e-9 and dO == int(dO):
                    candidates += [(n, int(dO)) for n in names if n not in used]
            if len(candidates) == 1:
                e['phreeqc'], e['hydration'] = candidates[0]
                used.add(candidates[0][0])
            else:
                e['phreeqc'] = mechanical_species_name(e['name'])
        names = [e['phreeqc'] for e in self.aqueous]
        duplicates = {n for n in names if names.count(n) > 1}
        assert not duplicates, duplicates
        # The PHREEQC composition of each species (with its hydration).
        for e in self.aqueous:
            c = dict(e['elements'])
            if e['hydration']:
                c['H'] = c.get('H', 0) + 2 * e['hydration']
                c['O'] = c.get('O', 0) + e['hydration']
            e['phreeqc_elements'] = {k: v for k, v in c.items() if v != 0}

    # Master species: Thermoddem's for each element when hkf.dat has it;
    # otherwise the simplest SUPCRT92 species of the element (one atom of
    # it, and the fewest other atoms).
    def choose_masters(self):
        by_name = {e['phreeqc']: e for e in self.aqueous}
        self.by_name = by_name
        primary, secondary = {}, {}
        for t in self.thermoddem:
            if t['section'] == 'EspecesPrimaires' and t['elt'] and '(' not in t['elt']:
                primary.setdefault(t['elt'], t)
        for t in self.thermoddem:
            if t['section'] in ('EspecesPrimaires', 'EspecesSecondaires') \
                    and t['elt'] and '(' in t['elt']:
                secondary.setdefault(t['elt'], t)
        gfw = {}
        for t in self.thermoddem:
            if t['section'] in ('EspecesPrimaires', 'EspecesSecondaires') \
                    and t['gfw_formula'] and t['element_gfw']:
                gfw.setdefault(t['gfw_formula'], t['element_gfw'])
        elements = sorted({k for e in self.aqueous for k in e['phreeqc_elements']
                           if k not in ('H', 'O')})
        self.master = {}        # element -> species name
        self.master_lines = []  # (element, species, alk, gfw formula, gfw)
        for x in elements:
            t = primary.get(x)
            if t is not None and t['name'] in by_name:
                self.master[x] = t['name']
                self.master_lines.append((x, t['name'], t['alk'] or 0.0, x, gfw[x]))
                continue
            options = [e for e in self.aqueous
                       if heavy(e['phreeqc_elements']) == {x: 1.0}]
            options.sort(key=lambda e: (sum(e['phreeqc_elements'].values()),
                                        abs(e['charge']), e['phreeqc']))
            assert options, x
            self.master[x] = options[0]['phreeqc']
            self.master_lines.append((x, options[0]['phreeqc'], 0.0, x, gfw[x]))
        # Valence states, Thermoddem's when hkf.dat has the species.
        for elt, t in sorted(secondary.items()):
            x = elt.split('(')[0]
            if x in self.master and t['name'] in by_name:
                self.master_lines.append((elt, t['name'], t['alk'] or 0.0, x, gfw[x]))
        self.master_lines.sort(key=lambda m: (m[0].split('(')[0], m[0]))
        self.masters = set(self.master.values())

    # Minerals: Thermoddem's name for the same mineral (same composition and
    # the same name, ignoring case and the form of variants); gases:
    # Thermoddem's gas of the same composition. SUPCRT92's names otherwise.
    def name_phases(self):
        td_minerals = {}
        td_gases = {}
        for t in self.thermoddem:
            if t['section'] == 'Mineraux':
                td_minerals.setdefault(t['name'].lower(), t)
            elif t['section'] == 'Gaz':
                td_gases.setdefault(key(t['elements']), t)
        aqueous_elements = set(self.master)
        self.left_out['element without aqueous species'] = []
        kept = []
        for e in self.minerals:
            if not set(heavy(e['elements'])) <= aqueous_elements:
                self.left_out['element without aqueous species'].append(e['name'])
                continue
            name = mechanical_phase_name(e['name'])
            t = td_minerals.get(name.lower())
            if t is not None and key(t['elements']) == key(e['elements']):
                name = t['name']
            e['phreeqc'] = name.replace(' ', '_')
            e['thermoddem'] = t
            kept.append(e)
        self.minerals = kept
        for e in self.gases:
            t = td_gases.get(key(e['elements']))
            e['phreeqc'] = t['name'] if t else e['formula'].replace(',g', '(g)')
            e['thermoddem'] = t
        names = [e['phreeqc'] for e in self.minerals + self.gases]
        duplicates = {n for n in names if names.count(n) > 1}
        assert not duplicates, duplicates

    # The reaction of a species or phase with the master species, H+, H2O
    # and e-: name = sum (c_i master_i) + h H+ + w H2O + n e-.
    def decompose(self, elements, charge):
        coef = {}
        for x, n in heavy(elements).items():
            m = self.by_name[self.master[x]]
            assert heavy(m['phreeqc_elements']) == {x: 1.0}, m['phreeqc']
            coef[m['phreeqc']] = coef.get(m['phreeqc'], 0) + n
        O = sum(c * self.by_name[m]['phreeqc_elements'].get('O', 0) for m, c in coef.items())
        H = sum(c * self.by_name[m]['phreeqc_elements'].get('H', 0) for m, c in coef.items())
        z = sum(c * self.by_name[m]['charge'] for m, c in coef.items())
        w = elements.get('O', 0) - O
        h = elements.get('H', 0) - H - 2 * w
        n = z + h - charge
        for name, c in (('H+', h), ('H2O', w), ('e-', n)):
            if abs(c) > 1e-9:
                coef[name] = coef.get(name, 0) + c
        return coef

    def gibbs(self, name):
        """G (cal/mol) at 25 C, 1 bar of a species of hkf.dat."""
        if name in ('H+', 'e-'):
            return 0.0
        if name == 'H2O':
            return G_WATER
        e = self.by_name[name]
        return e['G'] + e['hydration'] * G_WATER

    def log_k_species(self, e, coef):
        """Formation: sum (c_i master_i) = species."""
        dG = self.gibbs(e['phreeqc']) - sum(c * self.gibbs(m) for m, c in coef.items())
        return -dG / (R_CAL * 298.15 * LN10)

    def log_k_phase(self, e, coef):
        """Dissolution: phase = sum (c_i master_i), gases at 1 atm."""
        dG = sum(c * self.gibbs(m) for m, c in coef.items()) - e['G']
        k = -dG / (R_CAL * 298.15 * LN10)
        return k + (LOG_ATM_PER_BAR if e['kind'] == 'gas' else 0)

    def write(self, out_path):
        L = []
        w = L.append
        w('# SUPCRT92 (sprons92.dat, 15 Feb 1991; Johnson, Oelkers and Helgeson,')
        w('# 1992) for PHREEQC with the calculisto extension (IAPWS water, HKF species')
        w('# properties). Generated by tools/supcrt92/supcrt92_to_dat.py.')
        w('#')
        w('# Log K: from the HKF data of the aqueous species and the Maier-Kelley')
        w('# heat capacities of the minerals and gases, given by -supcrt in the')
        w('# CALCULISTO_HKF_ blocks at the end (log_k below: the value at 25 C,')
        w('# 1 bar, for information). Names and master species: those of')
        w("# thermoddem.dat where SUPCRT92 has the species (H4SiO4 is SUPCRT92's")
        w("# SiO2,aq with 2 more H2O); SUPCRT92's otherwise. SUPCRT92's organic")
        w('# species are not included.')
        w('#')
        w('# Water: IAPWS-95, with the default dielectric model, IAPWS R8-97.')
        w("# SUPCRT92's parameters were fitted with Johnson and Norton's (1991)")
        w("# dielectric constant: to reproduce SUPCRT92's log K (above about 300 C")
        w('# the difference reaches tenths of a log unit), add')
        w('#     CALCULISTO_WATER_MODEL')
        w('#         -eos iapws95')
        w('#         -dielectric johnson_norton_1991')
        w("# Reference values of water: SUPCRT92's (Helgeson and Kirkham, 1974).")
        w('# Gases: standard state 1 atm, as in PHREEQC (SUPCRT92: 1 bar).')
        w('#')
        w('# Activity model: helgeson_nacl (Helgeson et al., 1981; Oelkers and')
        w('# Helgeson, 1990), for NaCl-dominated solutions.')
        w('')
        w('SOLUTION_MASTER_SPECIES')
        w('#   element     species     alk     gfw_formula     element_gfw')
        w('    %-12s %-12s %-6s %-16s %s' % ('E', 'e-', '0', '0', '0'))
        w('    %-12s %-12s %-6s %-16s %s' % ('H', 'H+', '-1', 'H', '1.008'))
        w('    %-12s %-12s %-6s %-16s %s' % ('H(0)', 'H2', '0', 'H', '1.008'))
        w('    %-12s %-12s %-6s %-16s %s' % ('H(1)', 'H+', '-1', 'H', '1.008'))
        w('    %-12s %-12s %-6s %-16s %s' % ('O', 'H2O', '0', 'O', '15.999'))
        w('    %-12s %-12s %-6s %-16s %s' % ('O(0)', 'O2', '0', 'O', '15.999'))
        w('    %-12s %-12s %-6s %-16s %s' % ('O(-2)', 'H2O', '0', 'O', '15.999'))
        w('    %-12s %-12s %-6s %-16s %s' % ('Alkalinity', 'HCO3-', '1', 'Ca0.5(CO3)0.5', '50.05'))
        for elt, sp, alk, gf, gw in self.master_lines:
            w('    %-12s %-12s %-6s %-16s %s' % (elt, sp, g(alk), gf, g(gw)))
        w('')
        w('SOLUTION_SPECIES')
        for name in ('H+', 'e-', 'H2O'):
            w('%s = %s' % (name, name))
            w('    log_k     0')
        for e in self.aqueous:
            name = e['phreeqc']
            if name in self.masters:
                w('%s = %s' % (name, name))
                w('    log_k     0')
                continue
            coef = self.decompose(e['phreeqc_elements'], e['charge'])
            left = [(c, m) for m, c in coef.items() if c > 0]
            right = [(1, name)] + [(-c, m) for m, c in coef.items() if c < 0]
            w(equation(left, right))
            w('    log_k     %.4f' % self.log_k_species(e, coef))
        w('')
        w('PHASES')
        for e in self.minerals + self.gases:
            coef = self.decompose(e['elements'], 0)
            formula = phase_formula(e) if e['kind'] == 'mineral' else \
                e['formula'].replace(',g', '')
            left = [(1, formula)] + [(-c, m) for m, c in coef.items() if c < 0]
            right = [(c, m) for m, c in coef.items() if c > 0]
            w(e['phreeqc'])
            w('    ' + equation(left, right))
            if e['phreeqc'] == 'H2O(g)':
                w('    # log K from IAPWS-95')
            else:
                w('    log_k     %.4f' % self.log_k_phase(e, coef))
            t = e['thermoddem']
            if e['kind'] == 'gas' and t and None not in (t['tc'], t['pc'], t['acentric']):
                w('    -T_c %s' % g(t['tc']))
                w('    -P_c %s' % g(t['pc'] / 1.01325))
                w('    -Omega %s' % g(t['acentric']))
        w('')
        binary = gas_binary_parameters.block({e['phreeqc'] for e in self.gases})
        if binary:
            L.extend(binary)
            w('')
        w('CALCULISTO_WATER_MODEL')
        w('    -eos iapws95')
        w('')
        w('CALCULISTO_ACTIVITY_MODEL')
        w('    -model helgeson_nacl')
        w('')
        w('CALCULISTO_HKF_SPECIES')
        w('H2O')
        w('    -supcrt H2O')
        for e in self.aqueous:
            w(e['phreeqc'])
            w('    -supcrt %s' % e['name'])
            if e['hydration']:
                w('    -hydration %d' % e['hydration'])
        w('')
        w('CALCULISTO_HKF_PHASES')
        w('# H2O(g) is not given: its log K comes from IAPWS-95.')
        for e in self.minerals + self.gases:
            if e['phreeqc'] == 'H2O(g)':
                continue
            w(e['phreeqc'])
            w('    -supcrt %s' % e['name'])
        w('')
        w('END')
        with open(out_path, 'w') as f:
            f.write('\n'.join(L) + '\n')


def main(sprons_path, xml_path, out_path):
    db = Database(sprons_path, xml_path)
    db.write(out_path)
    return db


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit('Usage: supcrt92_to_dat.py SPRONS92_DAT THERMODDEM_XML OUTPUT_DAT')
    main(*sys.argv[1:])
