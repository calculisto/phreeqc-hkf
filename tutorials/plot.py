"""Figures of the tutorials (see tutorials/run.py), in tutorials/figures.

Usage: python3 -I -B plot.py WORK, where WORK is the directory of the runs,
with one subdirectory per step (all of them: run.py does not regenerate the
figures when a step is skipped).

Columns of results.sel: 1 T, 2 P, 3 density of water, 4 density of the
solution, 5 dielectric constant, 6 log K calcite, 7 log K quartz, 8 Ca,
9 Si, 10 pH, 11 log gamma Na+. The first row is the initial solution (at
25 °C, before the equilibrium with the minerals): it is left out.
"""
import os
import sys

import matplotlib
import numpy
from matplotlib.figure import Figure
from matplotlib.ticker import MultipleLocator

HERE = os.path.dirname(os.path.abspath(__file__))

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
    'lines.markersize': 4,
    'savefig.facecolor': '#ffffff',
    # The same SVG at each run.
    'svg.hashsalt': 'calculisto',
})

# The steps: directory, title, and style (one color per step, the same in
# every figure).
STEPS = {
    1: ('01_phreeqc', '1. PHREEQC alone',
        dict(color='#1f5fa8', linewidth=1.6, linestyle='-', marker='o')),
    2: ('02_iapws_water', '2. IAPWS water',
        dict(color='#d9480f', linewidth=1.6, linestyle='--', marker='s')),
    3: ('03_hkf_data', '3. HKF data',
        dict(color='#2f9e44', linewidth=1.6, linestyle='-', marker='^')),
    4: ('04_dielectric', '4. Johnson-Norton dielectric',
        dict(color='#868e96', linewidth=1.3, linestyle=':', marker='v')),
    5: ('05_activity', '5. activity model',
        dict(color='#7048e8', linewidth=1.6, linestyle='-', marker='D')),
    6: ('06_hkf_dat', '6. hkf.dat',
        dict(color='#c2255c', linewidth=1.6, linestyle='-.', marker='o')),
    7: ('07_thermoddem_dat', '7. thermoddem.dat',
        dict(color='#e8a317', linewidth=1.6,
             linestyle=(0, (6, 2, 1, 2, 1, 2)), marker='s')),
}


def number(text):
    """The value of a field, NaN if it is not a number (or is empty)."""
    try:
        return float(text)
    except ValueError:
        return numpy.nan


def read(path, skip):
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


def title(step):
    return STEPS[step][1]


def line(step):
    return STEPS[step][2]


def figure(text, columns):
    """A figure of 1 x columns panels along the temperature, and its
    panels."""
    fig = Figure(figsize=(9, 5.6), layout='constrained')
    fig.suptitle(text)
    axes = list(fig.subplots(1, columns, squeeze=False).flat)
    for ax in axes:
        ax.set_xlabel('Temperature (°C)')
        ax.set_xlim(0, 410)
        ax.xaxis.set_major_locator(MultipleLocator(50))
    return fig, axes


def plot(ax, sel, step, column, label=None, **style):
    """Plots a column of a step's results against the temperature."""
    ax.plot(sel[step][:, 0], sel[step][:, column - 1],
            label=title(step) if label is None else label,
            **dict(line(step), **style))


def save(fig, name):
    """Saves the figure as SVG, without the date (the same file at each
    run)."""
    fig.savefig(os.path.join(HERE, 'figures', name),
                metadata={'Date': None})


def main():
    work = sys.argv[1]
    # Without the header and the initial solution.
    sel = {step: read(os.path.join(work, directory, 'results.sel'), 2)
           for step, (directory, _, _) in STEPS.items()}

    fig, axes = figure('Steps 1 and 2: the water model (500 atm)', 2)
    for step in (1, 2):
        plot(axes[0], sel, step, 3)
        plot(axes[1], sel, step, 5)
    axes[0].set_ylabel('Density of water (g/cm³)')
    axes[0].legend(loc='lower left')
    axes[1].set_ylabel('Dielectric constant of water')
    axes[1].legend(loc='upper right')
    save(fig, 'water.svg')

    fig, axes = figure(
        'Steps 2, 3 and 4: log K from the database or from HKF data', 2)
    for ax, column in zip(axes, (6, 7)):
        plot(ax, sel, 2, column, title(2) + ' (phreeqc.dat)')
        plot(ax, sel, 3, column)
        plot(ax, sel, 4, column)
    axes[0].set_ylabel('log K calcite (CaCO₃ = Ca²⁺ + CO₃²⁻)')
    axes[0].legend(loc='lower left')
    axes[1].set_ylabel('log K quartz (SiO₂ + 2 H₂O = H₄SiO₄)')
    axes[1].legend(loc='upper left')
    save(fig, 'logk.svg')

    fig, axes = figure('Steps 2 and 3: density of the solution, with the'
                       ' molar volumes of phreeqc.dat or of HKF', 1)
    ax = axes[0]
    plot(ax, sel, 2, 4, 'Solution, ' + title(2) + ' (phreeqc.dat)')
    plot(ax, sel, 3, 4, 'Solution, ' + title(3))
    ax.plot(sel[2][:, 0], sel[2][:, 2], label='Pure water (IAPWS-95)',
            color='#555555', linewidth=1.1, linestyle=':')
    ax.set_ylabel('Density (g/cm³)')
    ax.legend(loc='lower left')
    save(fig, 'density.svg')

    fig, axes = figure('Steps 3 and 5: the activity model', 2)
    plot(axes[0], sel, 3, 11, title(3) + ' (phreeqc.dat)')
    plot(axes[0], sel, 5, 11)
    axes[0].set_ylabel('log γ Na⁺')
    axes[0].legend(loc='lower left')
    for element, column, style in (('Ca', 8, {}),
                                   ('Si', 9, dict(linestyle='--'))):
        for step in (3, 5):
            plot(axes[1], sel, step, column, f'{element}, {title(step)}',
                 **style)
    axes[1].set_ylabel('Dissolved (mol/kgw)')
    axes[1].set_yscale('log')
    axes[1].legend(loc='lower left')
    save(fig, 'activity.svg')

    fig, axes = figure('All steps: solubility of calcite and quartz', 2)
    for step in (1, 2, 3, 5, 6, 7):
        plot(axes[0], sel, step, 8)
        plot(axes[1], sel, step, 9)
    axes[0].set_ylabel('Ca (mol/kgw), calcite')
    axes[0].legend(loc='lower left', fontsize=8.5)
    axes[1].set_ylabel('Si (mol/kgw), quartz')
    axes[1].legend(loc='lower right', fontsize=8.5)
    for ax in axes:
        ax.set_yscale('log')
    save(fig, 'solubility.svg')


if __name__ == '__main__':
    main()
