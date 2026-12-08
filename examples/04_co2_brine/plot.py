"""Figures of example 4 (see examples/run.py).

Usage: python3 -I -B plot.py WORK, where WORK is the directory of the runs,
with one subdirectory per model variant.

Columns of co2.sel: 1 T, 2 P (atm), 3 CO2 (mol/kgw), 4 mole fraction of
H2O in the gas. Columns of data/co2_solubility.tsv: 1 P (atm), then CO2
(mol/kgw) at 2 25 C, 3 50 C, 4 75 C, 5 100 C.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import style  # noqa: E402

TEMPERATURES = (25, 50, 75, 100)


def at(sel, t, column, pressure):
    """The model values at temperature t (rows with gas), up to the
    pressure (the range of the figure, to which the vertical axis adapts),
    NaN elsewhere."""
    P = sel[:, 1]
    return style.where((abs(sel[:, 0] - t) < 0.5) & (P > 1.5)
                       & (P <= pressure), sel[:, column - 1])


def main():
    work = sys.argv[1]
    sel = {v: style.read(os.path.join(work, v, 'co2.sel'))
           for v in style.VARIANTS}
    data = style.read(os.path.join(HERE, 'data', 'co2_solubility.tsv'))

    fig, axes = style.figure('CO₂ dissolved in water: models (lines) and'
                             ' measurements (points)', 2, 2)
    for j, (ax, t) in enumerate(zip(axes, TEMPERATURES)):
        for v in style.VARIANTS:
            ax.plot(sel[v][:, 1], at(sel[v], t, 3, 800),
                    label=style.TITLE[v], **style.LINE[v])
        ax.plot(data[:, 0], data[:, j + 1], label='measured', **style.DATA)
        ax.set_title(f'{t} °C')
        ax.set_xlabel('Pressure (atm)')
        ax.set_xlim(0, 800)
        ax.set_ylabel('CO₂ dissolved (mol/kgw)')
    axes[0].legend(loc='lower right', fontsize=8)
    style.save(fig, os.path.join(HERE, 'figures', 'co2.svg'))

    fig, axes = style.figure(
        'Water in the CO₂-rich gas (no measurements included)', 2, 2)
    for ax, t in zip(axes, TEMPERATURES):
        for v in style.VARIANTS:
            ax.plot(sel[v][:, 1], at(sel[v], t, 4, 1550),
                    label=style.TITLE[v], **style.LINE[v])
        ax.set_title(f'{t} °C')
        ax.set_xlabel('Pressure (atm)')
        ax.set_xlim(0, 1550)
        ax.set_ylabel('H₂O in the gas (mole fraction)')
    axes[0].legend(loc='lower right', fontsize=8)
    style.save(fig, os.path.join(HERE, 'figures', 'gas.svg'))


if __name__ == '__main__':
    main()
