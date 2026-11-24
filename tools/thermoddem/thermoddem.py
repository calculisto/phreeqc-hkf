"""Load Thermoddem XML and run consistency checks. Library used by the report generator."""
import xml.etree.ElementTree as ET, math, re
from collections import defaultdict, Counter

SECTIONS = [('EspecesPrimaires','primary aqueous species'),('EspecesSecondaires','secondary aqueous species'),
            ('EspecesAqueusesAutres','other aqueous species'),('Mineraux','minerals'),('Gaz','gases')]
AQ = {'EspecesPrimaires','EspecesSecondaires','EspecesAqueusesAutres'}
R = 8.31446261815324
LN10 = math.log(10)
# Born functions of water at 25 C, 1 bar (SUPCRT92 / Johnson et al. 1992)
Q25, X25, Y25 = 5.903e-7, -3.090e-7, -5.802e-5
PSI, THETA = 2600.0, 228.0

def num(e, path, attr='value'):
    x = e.find(path)
    if x is None: return None
    v = x.get(attr) if attr else (x.text or '').strip()
    if v in (None, ''): return None
    try: return float(v)
    except ValueError: return None

def load(path):
    root = ET.parse(path).getroot()
    entries = []
    for tag, label in SECTIONS:
        for e in root.find(tag):
            d = dict(section=tag, label=label, name=e.findtext('Nom'), formula=e.findtext('FormuleChimique'),
                     charge=num(e,'Valence',None), G=num(e,'DeltaG'), Gref=(e.find('DeltaG').get('ref') if e.find('DeltaG') is not None else None),
                     H=num(e,'HF'), S=num(e,'S'), Cp=num(e,'CP'), V=num(e,'VolumeMolaire'),
                     tmax=num(e,'Tmax',None), elt=e.findtext('ELEMENT_PHREEQC'),
                     HR=num(e,'HR'), alk=num(e,'Alk',None), gfw_formula=e.findtext('GFW_Formula'),
                     element_gfw=num(e,'Element_GFW',None), radius=num(e,'RayonIonique'),
                     tc=num(e,'TCrit',None), pc=num(e,'PCrit',None), acentric=num(e,'FacteurAcentrique',None))
            d['reaction'] = [(float(c.get('stoechio')), c.get('Nom')) for c in e.find('ReactionChimique')]
            d['elements'] = {x.get('Nom'): float(x.get('stoechio')) for x in e.findall('Elemental_Formula/Element')}
            h = e.find('HKF')
            d['hkf'] = None if h is None or h.find('A1') is None else {k: float(h.findtext(k)) for k in ('A1','A2','A3','A4','C1','C2','Omega')}
            mk = e.find('Maier_Kelley')
            d['mk'] = None if mk is None or mk.get('A') in (None,'') else (float(mk.get('A')), float(mk.get('B')), float(mk.get('C')))
            p = e.find('CalculLogK/Polynome')
            d['poly'] = None if p is None or p.find('Constante') is None else [float(p.findtext(k)) for k in ('Constante','Coeff_T','Coef_1sT','Coef_LogT','Coef_1sT2')]
            d['points'] = [(float(x.get('temperature')), float(x.get('pression')), float(x.get('value'))) for x in e.findall('CalculLogK/Points/LogK')]
            entries.append(d)
    meta = {k: root.findtext('Source/'+k) for k in ('Date_Creation','Origine','Version_BDD')}
    meta['cal_joules'] = float(root.find('Parametres_Thermo/Cal_Joules').get('value'))
    return root, entries, meta

def poly_logk(a, TK):
    return a[0] + a[1]*TK + a[2]/TK + a[3]*math.log10(TK) + a[4]/TK**2

def by_name(entries):
    d = {}
    for e in entries: d.setdefault(e['name'], e)
    return d

def logk_from_G(e, names):
    """log K at 25 C from DeltaG. Aqueous: formation reaction; minerals, gases: dissolution."""
    try: s = sum(nu * names[m]['G'] for nu, m in e['reaction'])
    except (KeyError, TypeError): return None
    if e['G'] is None: return None
    dG = (e['G'] + s) if e['section'] in AQ else (s - e['G'])
    return -dG / (R * 298.15 * LN10)

def balance(e, names):
    """Element and charge balance of the reaction. Returns dict of non-zero residuals."""
    res = defaultdict(float)
    sign = 1.0 if e['section'] in AQ else -1.0   # aqueous: species + sum(nu comp) = 0 ; minerals: sum(nu comp) - species = 0
    for k, v in e['elements'].items(): res[k] += sign * v
    res['charge'] += sign * (e['charge'] or 0.0)
    for nu, m in e['reaction']:
        c = names.get(m)
        if c is None: res['?'+m] += 1; continue
        for k, v in c['elements'].items(): res[k] += nu * v
        res['charge'] += nu * (c['charge'] or 0.0)
    return {k: round(v, 6) for k, v in res.items() if abs(v) > 1e-6}

def hkf_V_Cp_25(h, z):
    """V (cm3/mol) and Cp (J/mol/K) at 25 C, 1 bar from HKF parameters given in Thermoddem units (SUPCRT x 4.184)."""
    T, P = 298.15, 1.0
    a1, a2, a3, a4 = h['A1']*0.1, h['A2']*1e2, h['A3'], h['A4']*1e4
    c1, c2, w = h['C1'], h['C2']*1e4, h['Omega']*1e5
    V = a1 + a2/(PSI+P) + (a3 + a4/(PSI+P))/(T-THETA) - w*Q25          # J/bar
    Cp = c1 + c2/(T-THETA)**2 + w*T*X25                                  # J/mol/K
    return V*10.0, Cp
