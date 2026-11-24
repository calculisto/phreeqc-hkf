"""Peng-Robinson binary interaction parameters for the generated databases.

Neither SUPCRT92 nor Thermoddem gives binary interaction parameters k_ij for
the Peng-Robinson equation of state of gas mixtures (PHREEQC's keyword
GAS_BINARY_PARAMETERS; without it, k_ij = 0), which matter for mixtures of
H2O with CO2, H2S, CH4, N2 or H2 at high pressure. Following the expert's
advice, database/hkf.dat and database/thermoddem.dat take phreeqc.dat's
values (PHREEQC 3, GAS_BINARY_PARAMETERS, fitted for its example 22), for
the pairs of gases they have (doc/TODO.md, "Gas binary parameters").
"""

SOURCE = "phreeqc.dat (PHREEQC 3), GAS_BINARY_PARAMETERS"

PARAMETERS = [
    ("H2O(g)", "CO2(g)", 0.19),
    ("H2O(g)", "H2(g)", -0.5),
    ("H2O(g)", "H2S(g)", 0.19),
    ("H2O(g)", "CH4(g)", 0.49),
    ("H2O(g)", "N2(g)", 0.49),
    ("H2O(g)", "Ethane(g)", 0.49),
    ("H2O(g)", "Propane(g)", 0.55),
]


def block(gases):
    """The GAS_BINARY_PARAMETERS block for the gases of a database (names),
    as lines; empty when no pair applies."""
    pairs = [(a, b, k) for a, b, k in PARAMETERS if a in gases and b in gases]
    if not pairs:
        return []
    lines = ["# Peng-Robinson binary interaction parameters k_ij, from " + SOURCE + ":",
             "# the source data of this database do not give them.",
             "GAS_BINARY_PARAMETERS"]
    lines += ["    %-8s %-12s %s" % (a, b, k) for a, b, k in pairs]
    return lines
