"""Figure of example 5 (see examples/run.py).

Usage: python3 -I -B plot.py WORK, where WORK is the directory of the runs,
with one subdirectory per model variant (not PHREEQC's own models, see the
file `variants`).

Columns of quartz.sel: 1 T, 2 P (kbar), 3 SiO2 (mol/kgw), 4 density of
water. Columns of data/quartz_manning_1994.tsv: 1 experiment, 2 T,
3 P (kbar), 4 SiO2 (mol/kg).
"""
import os
import sys

from matplotlib.ticker import MultipleLocator, NullFormatter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import style  # noqa: E402

VARIANTS = ['iapws95', 'hkf', 'hkf_sverjensky', 'hkf_dat']
TICKS = [0.1, 0.2, 0.5, 1, 2, 5, 10]


def main():
    work = sys.argv[1]
    sel = {v: style.read(os.path.join(work, v, 'quartz.sel'))
           for v in VARIANTS}
    data = style.read(os.path.join(HERE, 'data', 'quartz_manning_1994.tsv'))
    fig, axes = style.figure('Quartz solubility in water: models (lines) and'
                             ' Manning (1994) (points)', 2, 3, size=(10, 6.4))
    for j, (ax, t) in enumerate(zip(axes, (500, 600, 700, 800, 900))):
        # The model values along the isotherm, from 5 kbar (the heating
        # steps are left out).
        for v in VARIANTS:
            T, P = sel[v][:, 0], sel[v][:, 1]
            ax.plot(P, style.where((abs(T - t) < 0.5) & (P > 4.99),
                                   sel[v][:, 2]),
                    label=style.TITLE[v], **style.LINE[v])
        ax.plot(data[:, 2], style.where(abs(data[:, 1] - t) < 0.5,
                                        data[:, 3]),
                label='Manning (1994)', **style.DATA)
        ax.set_title(f'{t} °C')
        if j > 2:
            ax.set_xlabel('Pressure (kbar)')
        if j in (0, 3):
            ax.set_ylabel('SiO₂ (mol/kgw)')
        ax.set_xlim(4, 21)
        ax.xaxis.set_major_locator(MultipleLocator(2))
        ax.set_yscale('log')
        ax.set_ylim(0.1, 12)
        ax.set_yticks(TICKS, [f'{y:g}' for y in TICKS])
        ax.yaxis.set_minor_formatter(NullFormatter())
    # The sixth panel holds the key only.
    axes[5].axis('off')
    axes[5].legend(*axes[0].get_legend_handles_labels(), loc='center')
    style.save(fig, os.path.join(HERE, 'figures', 'quartz.svg'))


if __name__ == '__main__':
    main()
