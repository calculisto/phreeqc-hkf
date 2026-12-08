"""Figures of example 1 (see examples/run.py).

Usage: python3 -I -B plot.py WORK, where WORK is the directory of the runs,
with one subdirectory per model variant.

Columns of depth.sel: 1 P (atm), 2 depth (m), 3 pH, 4 density, 5 SI
calcite, 6 SI aragonite, 7 gamma Ca+2, 8 gamma CO3-2.
"""
import os
import sys

from matplotlib.ticker import MultipleLocator

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import style  # noqa: E402


def main():
    work = sys.argv[1]
    sel = {v: style.read(os.path.join(work, v, 'depth.sel'))
           for v in style.VARIANTS}
    fig, axes = style.figure(
        'Seawater at 2 °C: saturation of calcium carbonates with depth', 1, 3)
    for ax, column, name in ((axes[0], 5, 'Calcite'),
                             (axes[1], 6, 'Aragonite')):
        for v in style.VARIANTS:
            ax.plot(sel[v][:, column - 1], sel[v][:, 1], label=style.TITLE[v],
                    **style.LINE[v])
        ax.set_title(name)
        ax.set_xlabel('Saturation index')
        ax.xaxis.set_major_locator(MultipleLocator(0.2))
    axes[0].set_ylabel('Depth (m)')
    # The key in the second panel only, where the bottom right is free.
    axes[1].legend(loc='lower right', fontsize=8)
    p, i = sel['phreeqc'], sel['iapws95']
    ax = axes[2]
    ax.set_title('IAPWS-95 − PHREEQC')
    ax.plot(1000 * (i[:, 4] - p[:, 4]), p[:, 1], label='Calcite',
            marker='o', markersize=3, **style.LINE['iapws95'])
    ax.plot(1000 * (i[:, 5] - p[:, 5]), p[:, 1], label='Aragonite',
            marker='o', markersize=3, markerfacecolor='none',
            **dict(style.LINE['iapws95'], linewidth=1.2))
    ax.set_xlabel('Saturation index (10⁻³)')
    ax.legend(loc='lower right')
    for ax in axes:
        ax.set_ylim(6200, 0)
    style.save(fig, os.path.join(HERE, 'figures', 'depth.svg'))


if __name__ == '__main__':
    main()
