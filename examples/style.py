"""Common style of the examples' figures (imported by each plot.py).

One color per model variant (see run.py), the same in every figure;
measurements are black points.
"""
import matplotlib
import numpy
from matplotlib.figure import Figure

matplotlib.rcParams.update({
    'font.size': 9.5,
    'axes.titlesize': 'medium',
    'figure.titlesize': 'medium',
    'axes.edgecolor': '#555555',
    'axes.grid': True,
    'grid.color': '#e2e2e2',
    'grid.linewidth': 0.8,
    'legend.edgecolor': '#cccccc',
    'legend.fancybox': False,
    'legend.framealpha': 1,
    'savefig.facecolor': '#ffffff',
    # The same SVG at each run.
    'svg.hashsalt': 'calculisto',
})
# The comparisons with NaN (missing values) are false, without a warning.
numpy.seterr(invalid='ignore')

# PHREEQC's own water model.
PHREEQC_COLOR = '#1f5fa8'
# IAPWS (CALCULISTO_WATER_MODEL -eos iapws95).
IAPWS_COLOR = '#d9480f'
# IAPWS and SUPCRT92's HKF data (variant hkf).
HKF_COLOR = '#2f9e44'
# database/hkf.dat (variant hkf_dat).
HKF_DAT_COLOR = '#7048e8'
# hkf with Sverjensky et al.'s (2014) dielectric constant.
HKF_SVERJENSKY_COLOR = '#0c8599'
# Measurements.
DATA_COLOR = '#222222'

# The lines of the model variants.
LINE = {
    'phreeqc': dict(color=PHREEQC_COLOR, linewidth=1.6, linestyle='-'),
    'iapws95': dict(color=IAPWS_COLOR, linewidth=1.6, linestyle='--'),
    'hkf': dict(color=HKF_COLOR, linewidth=1.6, linestyle='-'),
    'hkf_dat': dict(color=HKF_DAT_COLOR, linewidth=1.6, linestyle='-.'),
    'hkf_sverjensky': dict(color=HKF_SVERJENSKY_COLOR, linewidth=1.6,
                           linestyle=':'),
}
# The measurements.
DATA = dict(color=DATA_COLOR, marker='o', markersize=4, linestyle='none')

TITLE = {
    'phreeqc': 'PHREEQC',
    'iapws95': 'IAPWS-95',
    'hkf': 'HKF',
    'hkf_dat': 'hkf.dat',
    'hkf_sverjensky': 'HKF, Sverjensky ε',
}

# The variants run by default, in the order of the keys.
VARIANTS = ['phreeqc', 'iapws95', 'hkf', 'hkf_dat']


def number(text):
    """The value of a field, NaN if it is not a number (or is empty)."""
    try:
        return float(text)
    except ValueError:
        return numpy.nan


def read(path, skip=1):
    """The rows of a tab-separated file without its first skip lines (the
    header) and without its comment lines (#), as an array (column k of
    the file is [:, k - 1]); NaN where a value is missing (the rows can
    have different lengths)."""
    with open(path) as f:
        rows = [line.rstrip('\r\n').split('\t') for line in f
                if not line.startswith('#')][skip:]
    width = max(len(row) for row in rows)
    return numpy.array([[number(field) for field in row]
                        + [numpy.nan] * (width - len(row)) for row in rows])


def where(condition, values):
    """The values where the condition holds, NaN elsewhere (which breaks
    the lines)."""
    return numpy.where(condition, values, numpy.nan)


def figure(title, rows, columns, size=(9, 5.6)):
    """A figure of rows x columns panels, and its panels in a flat list."""
    fig = Figure(figsize=size, layout='constrained')
    fig.suptitle(title)
    return fig, list(fig.subplots(rows, columns, squeeze=False).flat)


def save(fig, path):
    """Saves the figure as SVG, without the date (the same file at each
    run)."""
    fig.savefig(path, metadata={'Date': None})
