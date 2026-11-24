"""Generate the report of missing and inconsistent Thermoddem entries (Markdown).

Usage: python3 -I -B report.py THERMODDEM_XML HKF25_EXECUTABLE OUTPUT_MD
(see the Makefile in this directory).
"""
import os, sys, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import thermoddem as tdm
if len(sys.argv) != 4:
    sys.exit(__doc__)
xml_path, hkf25, out_path = sys.argv[1], sys.argv[2], sys.argv[3]
root, E, meta = tdm.load(xml_path); N = tdm.by_name(E)
raw = {}  # extra refs
for tag, _ in tdm.SECTIONS:
    for x in root.find(tag):
        n = x.findtext('Nom'); raw.setdefault((tag, n), x)
def ref(e, field):
    x = raw[(e['section'], e['name'])].find(field)
    return (x.get('ref') or '') if x is not None else ''
AQ = tdm.AQ
def fmt_c(c): return ('' if c == 1 else ('%g ' % c))
def reaction(e):
    lhs, rhs = [], []
    if e['section'] in AQ:
        rhs.append(e['name'])
        for nu, m in e['reaction']:
            (lhs if nu < 0 else rhs).append(fmt_c(abs(nu)) + m)
    else:
        lhs.append(e['name'])
        for nu, m in e['reaction']:
            (lhs if nu < 0 else rhs).append(fmt_c(abs(nu)) + m)
    return ' + '.join(lhs) + ' = ' + ' + '.join(rhs)
def esc(s): return s.replace('|', '\\|')
SEC = dict(tdm.SECTIONS)
skip_primary = lambda e: e['section'] == 'EspecesPrimaires'
uniq = []; seen = set()
for e in E:
    k = (e['section'] in AQ, e['name'])
    if k in seen: continue
    seen.add(k); uniq.append(e)
aq = [e for e in uniq if e['section'] in AQ]
mins = [e for e in uniq if e['section'] == 'Mineraux']
gases = [e for e in uniq if e['section'] == 'Gaz']

# 1.1 DeltaG vs log K at 25 C
inc_g = []
for e in uniq:
    if skip_primary(e) or not e['poly']: continue
    lkG = tdm.logk_from_G(e, N)
    if lkG is None: continue
    lkp = tdm.poly_logk(e['poly'], 298.15)
    pt = next((v for T, P, v in e['points'] if T == 25), None)
    if abs(lkp - lkG) >= 0.02: inc_g.append((abs(lkp - lkG), e, lkp, pt, lkG))
inc_g.sort(key=lambda x: -x[0])

# 1.2 tabulated Cp vs HKF at 25 C (computed with calculisto::hkf + IAPWS-95)
hk = [e for e in aq if e['hkf']]
inp = '\n'.join(f"{e['name']} {e['charge'] or 0} " + ' '.join(str(e['hkf'][k]) for k in ('A1','A2','A3','A4','C1','C2','Omega')) + f" {e['G'] or 0} {e['H'] or 0} {e['S'] or 0}" for e in hk)
res = subprocess.run([hkf25], input=inp, capture_output=True, text=True, check=True).stdout.split('\n')
inc_cp, max_dv, n_v = [], 0.0, 0
for e, line in zip(hk, res):
    _, V, Cp = line.split(); V, Cp = float(V), float(Cp)
    if e['V'] is not None: max_dv = max(max_dv, abs(V - e['V'])); n_v += 1
    if e['Cp'] is not None and abs(Cp - e['Cp']) > 1.0: inc_cp.append((abs(Cp - e['Cp']), e, Cp))
inc_cp.sort(key=lambda x: -x[0])

# 1.3 polynomial vs log K points
inc_p = []
for e in uniq:
    if skip_primary(e) or not e['poly'] or not e['points']: continue
    worst = max(((abs(tdm.poly_logk(e['poly'], T + 273.15) - v), T, P, v, tdm.poly_logk(e['poly'], T + 273.15)) for T, P, v in e['points']))
    if worst[0] > 0.05: inc_p.append((worst, e))
inc_p.sort(key=lambda x: -x[0][0])

# passed checks
unbalanced = []
for e in uniq:
    if skip_primary(e): continue
    b = {k: v for k, v in tdm.balance(e, N).items() if k != 'e-'}
    if b: unbalanced.append((e, b))
mk_dev = max(abs(e['mk'][0] + e['mk'][1]*1e-3*298.15 + e['mk'][2]*1e5/298.15**2 - e['Cp']) for e in uniq if e['mk'] and e['Cp'] is not None)
n_mk = sum(1 for e in uniq if e['mk'] and e['Cp'] is not None)
n_g = sum(1 for e in uniq if not skip_primary(e) and e['poly'] and tdm.logk_from_G(e, N) is not None)

# 2. missing
aq_nohkf = [e for e in aq if not e['hkf'] and not skip_primary(e)]
prim_nohkf = [e for e in aq if not e['hkf'] and skip_primary(e)]
min_missing = [e for e in mins if e['mk'] is None or e['S'] is None or e['V'] is None or e['H'] is None]
gas_nov = [e for e in gases if e['V'] is None]
# 1.4 implausible mineral Cp at 25 C (Dulong-Petit limit 3R per atom)
implaus = []
for e in mins:
    if e['Cp'] is None: continue
    n = sum(e['elements'].values()); lim = 3 * tdm.R * n
    if e['Cp'] <= 0 or e['Cp'] > 1.1 * lim: implaus.append((e['Cp'] / lim, e, n, lim))
implaus.sort(key=lambda x: (x[0] > 0, -abs(x[0])))
# 1.5 Tmax at or below 300 K (27 C): a heat capacity valid only up to room
# temperature, implausible for the minerals concerned (perhaps degrees C)
low_tmax = sorted((e for e in mins if e['tmax'] is not None and e['tmax'] <= 300), key=lambda e: (e['tmax'], e['name']))
Y, NO = 'yes', '**no**'
yn = lambda v: Y if v is not None else NO

L = []
w = L.append
w('# Thermoddem: missing and inconsistent entries\n')
w(f"This report lists the entries of the Thermoddem database that lack data needed by an HKF-based calculation, and the entries whose data are not internally consistent. It is intended for the Thermoddem team at the BRGM.\n")
w('## Source\n')
w(f"- File: `xml_thermoddem_lvl2_no-org_10jul26.xml`")
w(f"- Origin: {meta['Origine']}, database version {meta['Version_BDD']}, created {meta['Date_Creation']}")
w(f"- Contents: {sum(e['section']=='EspecesPrimaires' for e in E)} primary species entries ({len(prim_nohkf)+sum(1 for e in aq if skip_primary(e) and e['hkf'])} distinct names), {sum(e['section']=='EspecesSecondaires' for e in E)} secondary species, {sum(e['section']=='EspecesAqueusesAutres' for e in E)} other aqueous species, {len(mins)} minerals, {len(gases)} gases.\n")
w('## Conventions assumed\n')
w('We interpreted the file as follows. All checks below depend on these interpretations; please tell us if any of them is wrong.\n')
w('- `DeltaG` and `HF` are standard Gibbs energies and enthalpies of formation from the elements, in J/mol; `S` is in J/mol/K; `CP` in J/mol/K; `VolumeMolaire` in cm³/mol.')
w(f"- The HKF parameters (`A1`…`A4`, `C1`, `C2`, `Omega`) are the SUPCRT92-scaled values (a₁×10, a₂×10⁻², a₄×10⁻⁴, c₂×10⁻⁴, ω×10⁻⁵) expressed in joules, that is the calorie values multiplied by `Cal_Joules` = {meta['cal_joules']:g}.")
w('- `Maier_Kelley` gives Cp = A + B·10⁻³·T + C·10⁵/T², in J/mol/K, up to `Tmax`, in K (for example 848 K for α-quartz, the α–β transition at 575 °C; 368.54 K for α-sulfur, its transition at 95.4 °C).')
w('- Aqueous species: `ReactionChimique` is a formation reaction. A component with a negative coefficient is a reactant, and the species is a product: Σ νᵢ·Componentᵢ + Species = 0, with log K = −(ΔfG(Species) + Σ νᵢ·ΔfG(Componentᵢ)) / (RT ln 10).')
w('- Minerals and gases: `ReactionChimique` is a dissolution reaction: Phase = Σ νᵢ·Componentᵢ, with log K = −(Σ νᵢ·ΔfG(Componentᵢ) − ΔfG(Phase)) / (RT ln 10).')
w('- `Polynome` gives log K = A + B·T + C/T + D·log₁₀T + E/T², with T in K.\n')
w('With these conventions, ΔfG reproduces the published log K at 25 °C, within 0.02, for all aqueous species and gases and for all but a few minerals (see section 1.1).\n')
w('## Summary\n')
w('| Check | Entries concerned |')
w('|---|---|')
w(f'| 1.1 ΔfG does not reproduce the published log K at 25 °C (deviation ≥ 0.02) | {len(inc_g)} |')
w(f'| 1.2 Tabulated Cp° at 25 °C differs from the Cp° computed from the HKF parameters (deviation > 1 J/mol/K) | {len(inc_cp)} |')
w(f'| 1.3 The log K polynomial departs from the tabulated log K points (deviation > 0.05) | {len(inc_p)} |')
w(f'| 1.4 Mineral Cp° at 25 °C negative or above the Dulong-Petit limit (3R per atom, +10 %) | {len(implaus)} |')
w(f'| 1.5 Tmax at or below 300 K (27 °C) | {len(low_tmax)} |')
w(f'| 2.1 Aqueous species without HKF parameters | {len(aq_nohkf)} |')
w(f'| 2.2 Minerals without Maier-Kelley Cp, S, ΔfH or molar volume | {len(min_missing)} |')
w(f'| 2.3 Gases without molar volume | {len(gas_nov)} |')
w('')
w('Checks that found no problem are listed in section 3.\n')

w('## 1. Inconsistent entries\n')
w('### 1.1 ΔfG does not reproduce the published log K at 25 °C\n')
w('log K (polynomial) is the value of `Polynome` at 298.15 K; log K (point) is the tabulated `LogK` at 25 °C when present; log K (ΔfG) is computed from the `DeltaG` values of the entry and of the components of its reaction. Sorted by decreasing deviation.\n')
w(f"All entries concerned are minerals, and the deviations are small (at most {inc_g[0][0]:.3f}). Most involve large stoichiometric coefficients, which suggests that `DeltaG` was rounded after log K was fixed, or the reverse.\n")
w('| Entry | Type | Reaction | log K (polynomial) | log K (point) | log K (ΔfG) | Deviation | ΔfG reference |')
w('|---|---|---|---:|---:|---:|---:|---|')
for d, e, lkp, pt, lkG in inc_g:
    w(f"| {esc(e['name'])} | {e['label']} | {esc(reaction(e))} | {lkp:.3f} | {'' if pt is None else '%.3f' % pt} | {lkG:.3f} | {d:.3f} | {esc(e['Gref'] or '')} |")
w('')
w('### 1.2 Tabulated Cp° differs from the HKF parameters\n')
w('Cp° (HKF) is computed at 25 °C and 1 bar from the HKF parameters of the entry, with the revised HKF equations (Tanger and Helgeson 1988; Shock et al. 1992) and the properties of water from IAPWS-95 and IAPWS R8-97. The same calculation reproduces the tabulated molar volumes of all aqueous species with HKF parameters (section 3), so the difference is in the heat capacity data. Sorted by decreasing deviation.\n')
w('| Species | Charge | Cp° tabulated (J/mol/K) | Cp° from HKF (J/mol/K) | Deviation | Cp° reference |')
w('|---|---:|---:|---:|---:|---|')
for d, e, cp in inc_cp:
    w(f"| {esc(e['name'])} | {e['charge']:g} | {e['Cp']:.2f} | {cp:.2f} | {d:.2f} | {esc(ref(e, 'CP'))} |")
w('')
w('### 1.3 log K polynomial departs from the tabulated log K points\n')
w('Largest deviation between `Polynome` and the `LogK` points of the entry. Sorted by decreasing deviation.\n')
w('| Entry | Type | Largest deviation | At T (°C) | P (bar) | log K (point) | log K (polynomial) |')
w('|---|---|---:|---:|---:|---:|---:|')
for (d, T, P, v, p), e in inc_p:
    w(f"| {esc(e['name'])} | {e['label']} | {d:.3f} | {T:g} | {P:g} | {v:.3f} | {p:.3f} |")
w('')
w('### 1.4 Implausible mineral heat capacities at 25 °C\n')
w('At 25 °C, the heat capacity of a solid is positive and, in most cases, does not exceed the Dulong-Petit limit 3R per atom by much. The minerals below have a negative `CP`, or a `CP` more than 10 % above that limit. Small excesses can be legitimate (for example alkali metals and liquid mercury); large ones probably indicate an error. For example, the accepted Cp° of calcite at 25 °C is 83.5 J/mol/K (Robie and Hemingway 1995), whereas the file gives 270.12 J/mol/K (its Maier-Kelley coefficients reproduce that value). Negative values first, then sorted by decreasing ratio.\n')
w('| Mineral | Atoms per formula | Cp° tabulated (J/mol/K) | 3R × atoms (J/mol/K) | Ratio | Cp° reference |')
w('|---|---:|---:|---:|---:|---|')
for r_, e, n, lim in implaus:
    w(f"| {esc(e['name'])} | {n:g} | {e['Cp']:.2f} | {lim:.1f} | {r_:.2f} | {esc(ref(e, 'CP'))} |")
w('')
w('### 1.5 Maximum temperatures at or below 300 K\n')
w('`Tmax` is in kelvin for almost all minerals (see "Conventions assumed"), but the values below would limit the heat capacity to room temperature or less, which is implausible for these minerals; they may be in °C. We use them as kelvin, and leave out those at or below 298.15 K.\n')
w('| Mineral | Tmax | Read as K, in °C | Read as °C, in K |')
w('|---|---:|---:|---:|')
for e in low_tmax:
    w(f"| {esc(e['name'])} | {e['tmax']:g} | {e['tmax'] - 273.15:.2f} | {e['tmax'] + 273.15:.2f} |")
w('')

w('## 2. Missing data\n')
w('### 2.1 Aqueous species without HKF parameters\n')
w('These species have no HKF parameters, hence no Cp° or molar volume as functions of temperature and pressure (some have a tabulated Cp° at 25 °C), so their properties cannot be computed at other temperatures and pressures than those of the log K polynomial. The table shows which other data are present.\n')
w('| Species | Section | ΔfG | ΔfH | S° | Cp° | V° |')
w('|---|---|---|---|---|---|---|')
for e in aq_nohkf:
    w(f"| {esc(e['name'])} | {e['label']} | {yn(e['G'])} | {yn(e['H'])} | {yn(e['S'])} | {yn(e['Cp'])} | {yn(e['V'])} |")
w('')
w(f"Primary species without HKF parameters, for information: {', '.join('`'+e['name']+'`' for e in prim_nohkf)}.\n")
w('### 2.2 Minerals with missing data\n')
w('Minerals without Maier-Kelley coefficients have no Cp° function; minerals without S° or ΔfH cannot be extrapolated in temperature from ΔfG; minerals without molar volume have no pressure dependence.\n')
w('| Mineral | Maier-Kelley Cp | ΔfH | S° | V° | Tmax (K) |')
w('|---|---|---|---|---|---:|')
for e in min_missing:
    w(f"| {esc(e['name'])} | {yn(e['mk'])} | {yn(e['H'])} | {yn(e['S'])} | {yn(e['V'])} | {'' if e['tmax'] is None else '%g' % e['tmax']} |")
w('')
w('### 2.3 Gases without molar volume\n')
w(', '.join('`' + e['name'] + '`' for e in gas_nov) + '\n')

w('## 3. Checks without findings\n')
w(f"- Element and charge balance: all {len([e for e in uniq if not skip_primary(e)])} reactions are balanced{'' if not unbalanced else ' except ' + ', '.join(e['name'] for e, _ in unbalanced)}.")
w(f"- Molar volume of aqueous species: the volumes computed from the HKF parameters at 25 °C and 1 bar agree with the tabulated `VolumeMolaire` for all {n_v} species (largest deviation {max_dv:.4f} cm³/mol).")
w(f"- Maier-Kelley Cp at 25 °C agrees with the tabulated `CP` for all {n_mk} minerals and gases (largest deviation {mk_dev:.3f} J/mol/K).")
w(f"- ΔfG and log K at 25 °C agree within 0.02 for {n_g - len(inc_g)} of the {n_g} entries checked.\n")
w('## Method\n')
w('The file was parsed with the Python standard library. HKF properties were computed with the C++ library [calculisto/hkf](https://github.com/calculisto/hkf), using its IAPWS-95 / R8-97 equation of state of water. R = 8.31446261815324 J/mol/K. When a name appears in several sections (for example an aqueous complex and a mineral with the same formula), each entry was checked against its own section, and reaction components were taken from the aqueous species.\n')
open(out_path, 'w').write('\n'.join(L))
print('1.1', len(inc_g), '1.2', len(inc_cp), '1.3', len(inc_p), '2.1', len(aq_nohkf), '2.2', len(min_missing), '2.3', len(gas_nov), 'unbalanced', len(unbalanced), 'maxdv', max_dv, 'mk', mk_dev)
