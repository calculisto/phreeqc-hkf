"""Figures of example 2 (see examples/run.py).

Usage: python3 -I -B plot.py WORK, where WORK is the directory of the runs,
with one subdirectory per model variant. The water properties are those of
PHREEQC and IAPWS-95 (the HKF variants use IAPWS water too).

Columns of heating.sel: 1 T, 2 P, 3 pH, 4 a(H2O), 5 eps_r, 6 DH_A, 7 rho_0,
8 SI calcite, 9 SI anhydrite, 10 SI quartz, 11 SI H2O(g), 12 log K H2O(g).
"""
import os
import sys

from matplotlib.ticker import MultipleLocator

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import style  # noqa: E402

TITLE = 'Brine heated along its boiling curve'


def temperature_axis(ax):
    ax.set_xlabel('Temperature (°C)')
    ax.set_xlim(0, 360)
    ax.xaxis.set_major_locator(MultipleLocator(50))


def main():
    work = sys.argv[1]
    sel = {v: style.read(os.path.join(work, v, 'heating.sel'))
           for v in style.VARIANTS}
    p, i = sel['phreeqc'], sel['iapws95']

    fig, axes = style.figure(TITLE + ': water properties', 2, 2)
    for ax, column, label, key in (
            (axes[0], 2, 'Pressure (atm)', 'upper left'),
            (axes[1], 5, 'Dielectric constant', 'upper right'),
            (axes[2], 7, 'Density of water (g/cm³)', 'lower left'),
            (axes[3], 6, 'Debye-Hückel A', 'upper left')):
        for v in ('phreeqc', 'iapws95'):
            ax.plot(sel[v][:, 0], sel[v][:, column - 1], label=style.TITLE[v],
                    **style.LINE[v])
        temperature_axis(ax)
        ax.set_ylabel(label)
        ax.legend(loc=key)
    style.save(fig, os.path.join(HERE, 'figures', 'water.svg'))

    fig, axes = style.figure(
        TITLE + ': water properties, IAPWS-95 relative to PHREEQC', 1, 1)
    ax = axes[0]
    for column, label, marker, line in (
            (2, 'Pressure', 'o', style.LINE['iapws95']),
            (5, 'Dielectric constant', 's', style.LINE['phreeqc']),
            (7, 'Density', '^', dict(style.LINE['phreeqc'], linewidth=1.2,
                                     color=style.HKF_COLOR)),
            (6, 'Debye-Hückel A', 'v',
             dict(style.LINE['iapws95'], linewidth=1.2,
                  color=style.HKF_DAT_COLOR))):
        a, b = p[:, column - 1], i[:, column - 1]
        ax.plot(p[:, 0], 100 * (b - a) / a, label=label, marker=marker,
                markersize=3, **line)
    temperature_axis(ax)
    ax.set_ylabel('IAPWS-95 − PHREEQC (%)')
    ax.legend(loc='upper left')
    style.save(fig, os.path.join(HERE, 'figures', 'water_differences.svg'))

    fig, axes = style.figure(TITLE + ': speciation', 2, 2)
    for ax, column, label in ((axes[0], 3, 'pH'),
                              (axes[1], 8, 'SI calcite'),
                              (axes[2], 9, 'SI anhydrite'),
                              (axes[3], 10, 'SI quartz')):
        for v in style.VARIANTS:
            ax.plot(sel[v][:, 0], sel[v][:, column - 1], label=style.TITLE[v],
                    **style.LINE[v])
        temperature_axis(ax)
        ax.set_ylabel(label)
    axes[0].legend(loc='lower left', fontsize=8)
    style.save(fig, os.path.join(HERE, 'figures', 'speciation.svg'))


if __name__ == '__main__':
    main()
