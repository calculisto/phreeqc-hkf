"""Read SUPCRT92's sequential-access database, sprons92.dat (15 Feb 1991).

Entries: minerals without and with 1 to 3 phase transitions, gases and
aqueous species, each block of entries preceded by its title. An entry has
two lines of names and formulas, a reference line, then its data: G, H, S
(and V for minerals) in cal, cal/K, cm3; Maier-Kelley coefficients (one line
per phase, with the transition temperatures) and Tmax for minerals and
gases; a1-a4, c1, c2, omega and the charge for aqueous species.
"""
import re

MISSING_MINERAL = 999999.0       # missing values of minerals and gases
MISSING_AQUEOUS = 999.0          # missing a1-a4 of aqueous species

BLOCKS = [('minerals that do not undergo phase transitions', 'mineral', 0),
          ('minerals that undergo one phase transition', 'mineral', 1),
          ('minerals that undergo two phase transitions', 'mineral', 2),
          ('minerals that undergo three phase transitions', 'mineral', 3),
          ('gases', 'gas', 0),
          ('aqueous species', 'aqueous', 0)]


def composition(field):
    """Elements of an elemental formula such as Ca(1)C(1)O(3)+(0). A missing
    count is 1 (steam: H(2)O) and stray characters are ignored
    (Na(1)Al(1)Si(3))O(8)): typos of the file. A count that is not a number
    is an unspecified number of waters, which the data exclude (amorphous
    silica: Si(1)O(2)H(2N)O(N)): such terms are ignored."""
    body = re.split(r'[+-]\(', field)[0]
    c = {}
    for element, paren, n in re.findall(r'([A-Z][a-z]?)(\(([^)]*)\))?', body):
        if paren and not re.fullmatch(r'\d+(\.\d+)?', n):
            continue
        c[element] = c.get(element, 0) + (float(n) if paren else 1.0)
    return c


def formula_composition(formula):
    """Elements of a chemical formula with parentheses and waters of
    hydration (Ca(Al2Si4)O12:4H2O), or None if it cannot be read."""
    parts = formula.split(':')
    total = {}
    for i, part in enumerate(parts):
        factor = 1.0
        if i > 0:
            m = re.match(r'(\d+(?:\.\d+)?)', part)
            if m:
                factor = float(m.group(1))
                part = part[m.end():]
        stack = [{}]
        pos = 0
        while pos < len(part):
            ch = part[pos]
            if ch == '(':
                stack.append({})
                pos += 1
            elif ch == ')':
                m = re.match(r'\)(\d+(?:\.\d+)?)?', part[pos:])
                n = float(m.group(1)) if m.group(1) else 1.0
                pos += m.end()
                if len(stack) < 2:
                    return None
                inner = stack.pop()
                for k, v in inner.items():
                    stack[-1][k] = stack[-1].get(k, 0) + v * n
            else:
                m = re.match(r'([A-Z][a-z]?)(\d+(?:\.\d+)?)?', part[pos:])
                if not m:
                    return None
                stack[-1][m.group(1)] = stack[-1].get(m.group(1), 0) \
                    + (float(m.group(2)) if m.group(2) else 1.0)
                pos += m.end()
        if len(stack) != 1:
            return None
        for k, v in stack[0].items():
            total[k] = total.get(k, 0) + v * factor
    return total


def charge(field):
    m = re.search(r'([+-])\((\d+)\)\s*$', field)
    return 0 if m is None else (1 if m.group(1) == '+' else -1) * int(m.group(2))


def load(path):
    lines = open(path, encoding='latin-1').read().split('\n')
    starts = []
    for title, kind, transitions in BLOCKS:
        i = next(i for i, l in enumerate(lines) if l.strip() == title)
        starts.append((i + 2, kind, transitions))
    entries = []
    for i, kind, transitions in starts:
        size = 6 + transitions if kind == 'mineral' else 6
        while i < len(lines) and lines[i].startswith(' ') and lines[i].strip() \
                and not lines[i].startswith('*'):
            block = lines[i:i + size]
            first, second = block[0], block[1]
            numbers = block[3].split()
            e = dict(kind=kind, transitions=transitions, ref=block[2].split()[0])
            if kind == 'gas':
                # Formula first, then the name SUPCRT92 uses.
                e['name'] = first[21:].strip()
                e['formula'] = first[:20].strip()
                e['elemental'] = second[20:].strip()
            else:
                e['name'] = first[:20].strip()
                e['formula'] = first[21:].strip()
                e['elemental'] = second[20:].strip()
            e['elements'] = composition(e['elemental'])
            e['G'], e['H'], e['S'] = (float(x) for x in numbers[:3])
            if kind == 'aqueous':
                a = [float(x) for x in block[4].split()]
                c = [float(x) for x in block[5].split()]
                e['charge'] = int(round(c[3]))
                e['complete'] = MISSING_AQUEOUS not in a and e['G'] != MISSING_MINERAL
            else:
                e['charge'] = 0
                e['V'] = float(numbers[3])
                e['complete'] = e['G'] != MISSING_MINERAL
            entries.append(e)
            i += size
    return entries
