"""Convert the Thermoddem XML database into a PHREEQC database with HKF data.

Usage: python3 -I -B thermoddem_to_dat.py THERMODDEM_XML OUTPUT_DAT

The output (database/thermoddem.dat) is an ordinary PHREEQC database
(SOLUTION_MASTER_SPECIES, SOLUTION_SPECIES, PHASES, with Thermoddem's log K
polynomials as -analytic expressions and its B-dot setup), followed by the
extension's blocks: the water model, the activity model, and the HKF data of
the aqueous species (HKF equation of state), minerals and gases (Maier-Kelley
heat capacity), in SI units. See doc/plan.md, "The Thermoddem database".
"""
import re
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                '..', 'databases'))
import gas_binary_parameters  # noqa: E402
import thermoddem  # noqa: E402

AQ = thermoddem.AQ
ATM_PER_BAR = 1 / 1.01325


def g(x):
    """A number, with enough digits to keep the data (and to balance
    reactions with fractional coefficients, such as 4/3)."""
    if x == 0:
        return '0'
    return '%.15g' % x


def phreeqc_name(name):
    """PHREEQC names cannot contain spaces."""
    return name.replace(' ', '_')


def species_name(name):
    """The name PHREEQC gives an aqueous species: a charge of 1 is written
    as its sign alone (BeF3-1 is BeF3-). The HKF data are looked up by this
    name."""
    return re.sub(r'([+-])1$', r'\1', name)


def term(coef, name):
    return name if coef == 1 else g(coef) + ' ' + name


def side(terms):
    return ' + '.join(term(c, n) for c, n in terms)


def species_equation(e):
    """Formation reaction: the components with a negative coefficient react,
    the species is the first product (PHREEQC's rule)."""
    left = [(-c, n) for c, n in e['reaction'] if c < 0]
    right = [(1.0, e['name'])] + [(c, n) for c, n in e['reaction'] if c > 0]
    return side(left) + ' = ' + side(right)


def phase_equation(e):
    """Dissolution reaction: the phase (its formula) and the components with a
    negative coefficient react."""
    left = [(1.0, e['formula'])] + [(-c, n) for c, n in e['reaction'] if c < 0]
    right = [(c, n) for c, n in e['reaction'] if c > 0]
    return side(left) + ' = ' + (side(right) if right else '')


def logk_25(e):
    for T, P, v in e['points']:
        if T == 25:
            return v
    return None


def log_k_lines(e, out):
    """log_k and delta_h at 25 C, and the polynomial as -analytic (which
    PHREEQC uses instead of log_k and delta_h when given)."""
    k = logk_25(e)
    if k is not None:
        out.append('    log_k     %s' % g(round(k, 6)))
    if e['HR'] is not None:
        out.append('    delta_h   %s kJ/mol' % g(e['HR'] / 1000))
    if e['poly'] is not None:
        out.append('    -analytic ' + ' '.join(g(a) for a in e['poly']))


def tmax(e):
    """Tmax in K; values at or below 298.15 cannot be kelvin (see
    doc/thermoddem_fixme.md) and are left out."""
    t = e['tmax']
    return t if t is not None and t > 298.15 else None


def main(xml_path, out_path):
    root, entries, meta = thermoddem.load(xml_path)
    params = root.find('Parametres_Thermo')

    def table(tag, sub):
        return [(float(x.get('temperature')), float(x.get('value')))
                for x in params.find(tag).findall(sub)]

    aqueous = {}            # name -> entry (first occurrence)
    masters = []            # (element, species, alk, gfw_formula, element_gfw)
    for e in entries:
        if e['section'] not in AQ:
            continue
        if e['name'] == 'Alkalinity':
            masters.append(('Alkalinity', e['formula'], 1.0, e['gfw_formula'],
                            e['element_gfw']))
            continue
        aqueous.setdefault(e['name'], e)
        if e['section'] in ('EspecesPrimaires', 'EspecesSecondaires'):
            masters.append((e['elt'], e['name'], e['alk'] or 0.0,
                            e['gfw_formula'], e['element_gfw']))
    minerals = [e for e in entries if e['section'] == 'Mineraux']
    gases = [e for e in entries if e['section'] == 'Gaz']

    L = []
    w = L.append
    w('# Thermoddem %s (%s, created %s), BRGM: https://thermoddem.brgm.fr/'
      % (meta['Version_BDD'], meta['Origine'], meta['Date_Creation']))
    w('# Converted by tools/thermoddem/thermoddem_to_dat.py for PHREEQC with the')
    w('# calculisto extension (IAPWS water, HKF species properties).')
    w('#')
    w('# Log K: from the HKF data (aqueous species) and the Maier-Kelley heat')
    w('# capacities (minerals, gases) in the CALCULISTO_HKF_ blocks at the end,')
    w('# when every species and phase of a reaction has them; otherwise from')
    w("# Thermoddem's log K polynomials (-analytic), fitted from 0 to 300 C along")
    w('# the saturation curve (the extension warns when they are used).')
    w('#')
    w('# Water: IAPWS-95, with the default dielectric model, IAPWS R8-97, with')
    w("# which Thermoddem's published log K were computed (they are reproduced")
    w('# within 0.015 up to 250 C, 0.03 at 300 C, for 99 % of the entries).')
    w('# Gases: standard state 1 atm, as in PHREEQC (Thermoddem: 1 bar; log K')
    w('# higher by 0.0057).')
    w('#')
    w('# Activity model: helgeson_nacl (Helgeson et al., 1981; Oelkers and')
    w("# Helgeson, 1990), for NaCl-dominated solutions. Thermoddem's own B-dot")
    w('# model (LLNL_AQUEOUS_MODEL_PARAMETERS, -llnl_gamma) is kept, and')
    w('# restored with')
    w('#     CALCULISTO_ACTIVITY_MODEL')
    w('#         -model database')
    w('')

    # B-dot model.
    temps = [t for t, _ in table('ADH_s', 'ADH')]
    w('LLNL_AQUEOUS_MODEL_PARAMETERS')
    w('    -temperatures ' + ' '.join(g(t) for t in temps))
    for opt, tag, sub in (('-dh_a', 'ADH_s', 'ADH'), ('-dh_b', 'BDH_s', 'BDH'),
                          ('-bdot', 'Bdot_s', 'Bdot')):
        values = dict(table(tag, sub))
        w('    %s ' % opt + ' '.join(g(values[t]) for t in temps))
    w('    # Drummond (1981), as in llnl.dat')
    w('    -co2_coefs -1.0312 0.0012806 255.9 0.4445 -0.00161')
    if '-use_phreeqc_dha_dhb true' in (params.findtext('phr_A_B_DH') or ''):
        w('    -use_phreeqc_dha_dhb true')
    w('')

    w('SOLUTION_MASTER_SPECIES')
    w('#   element     species     alk     gfw_formula     element_gfw')
    seen = set()
    for elt, sp, alk, gfw_f, gfw in masters:
        if elt in seen:
            continue
        seen.add(elt)
        w('    %-12s %-12s %-6s %-16s %s' % (elt, sp, g(alk), gfw_f or '0',
                                           g(gfw or 0)))
    w('')

    w('SOLUTION_SPECIES')
    primaries = {e['name'] for e in entries if e['section'] == 'EspecesPrimaires'}
    for name, e in aqueous.items():
        if name in primaries:
            w('%s = %s' % (name, name))
            w('    log_k     0')
        else:
            w(species_equation(e))
            log_k_lines(e, L)
        if e['radius'] is not None:
            w('    -llnl_gamma %s' % g(e['radius']))
    w('')

    w('PHASES')
    for e in minerals + gases:
        w(phreeqc_name(e['name']))
        w('    ' + phase_equation(e))
        log_k_lines(e, L)
        if e['section'] == 'Mineraux' and e['V'] is not None:
            w('    -Vm %s' % g(e['V']))
        if e['section'] == 'Gaz' and None not in (e['tc'], e['pc'], e['acentric']):
            w('    -T_c %s' % g(e['tc']))
            w('    -P_c %s' % g(e['pc'] * ATM_PER_BAR))
            w('    -Omega %s' % g(e['acentric']))
    w('')
    binary = gas_binary_parameters.block({phreeqc_name(e['name']) for e in gases})
    if binary:
        L.extend(binary)
        w('')

    w('CALCULISTO_WATER_MODEL')
    w('    -eos iapws95')
    w('')
    w('CALCULISTO_ACTIVITY_MODEL')
    w('    -model helgeson_nacl')
    w('')

    def complete(e):
        return None not in (e['G'], e['H'], e['S'])

    # Thermoddem's HKF parameters are SUPCRT92's printed values times
    # Cal_Joules (4.184), with SUPCRT92's scale factors and the bar: written
    # here in plain SI (doc/plan.md, "Keywords").
    cal = meta['cal_joules']
    assert cal == 4.184
    w('CALCULISTO_HKF_SPECIES')
    w('    -units si')
    water = aqueous['H2O']
    w('# Reference values of water: CODATA (Cox et al., 1989), as Thermoddem.')
    w('H2O')
    w('    -parameters %s %s %s' % (g(water['G']), g(water['H']), g(water['S'])))
    for name, e in aqueous.items():
        if e['hkf'] is None or not complete(e):
            continue
        h = e['hkf']
        values = (e['G'], e['H'], e['S'], h['A1'] * 1e-6, h['A2'] * 1e2,
                  h['A3'] * 1e-5, h['A4'] * 1e4, h['C1'], h['C2'] * 1e4,
                  h['Omega'] * 1e5)
        w(species_name(name))
        w('    -parameters ' + ' '.join(g(v) for v in values))
    w('')

    w('CALCULISTO_HKF_PHASES')
    w('    -units si')
    w('# H2O(g) is not given: its log K comes from IAPWS-95.')
    for e in minerals + gases:
        if e['mk'] is None or not complete(e) or e['name'] == 'H2O(g)':
            continue
        a, b, c = e['mk']
        t = tmax(e)
        w(phreeqc_name(e['name']))
        if e['section'] == 'Mineraux':
            # Without a molar volume, the mineral's G does not depend on P.
            V = (e['V'] or 0.0) * 1e-6
            values = [e['G'], e['H'], e['S'], V, a, b * 1e-3, c * 1e5]
            option = '-parameters'
        else:
            values = [e['G'], e['H'], e['S'], a, b * 1e-3, c * 1e5]
            option = '-gas_parameters'
        if t is not None:
            values.append(t)
        w('    %s %s' % (option, ' '.join(g(v) for v in values)))
    w('')
    w('END')

    with open(out_path, 'w') as f:
        f.write('\n'.join(L) + '\n')


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit('Usage: thermoddem_to_dat.py THERMODDEM_XML OUTPUT_DAT')
    main(sys.argv[1], sys.argv[2])
