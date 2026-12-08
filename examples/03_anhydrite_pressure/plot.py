"""Figure of example 3 (see examples/run.py).

Usage: python3 -I -B plot.py WORK, where WORK is the directory of the runs,
with one subdirectory per model variant.

Columns of solubility.sel: 1 T, 2 P, 3 NaCl, 4 CaSO4 (mol/kgw).
Columns of data/anhydrite_*C.tsv: 1 NaCl, 2 saturation pressure,
3 493 atm, 4 987 atm.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import style  # noqa: E402


def series(sel, t, pressure):
    """The model values of one series (temperature t, pressure 0 for the
    saturation pressure, otherwise in atm), NaN elsewhere."""
    T, P, ca = sel[:, 0], sel[:, 1], sel[:, 3]
    at_pressure = P < 300 if pressure == 0 else abs(P - pressure) < 1
    return style.where((abs(T - t) < 0.5) & (ca > 0) & at_pressure, ca)


def main():
    work = sys.argv[1]
    sel = {v: style.read(os.path.join(work, v, 'solubility.sel'))
           for v in style.VARIANTS}
    fig, axes = style.figure(
        'Anhydrite solubility in NaCl solutions: models (lines) and Blount'
        ' and Dickson (1969) (points)', 1, 3)
    for ax, t in zip(axes, (100, 150, 200)):
        for pressure in (0, 493, 987):
            for v in style.VARIANTS:
                ax.plot(sel[v][:, 2], series(sel[v], t, pressure),
                        label=style.TITLE[v] if pressure == 0 else None,
                        **style.LINE[v])
        data = style.read(os.path.join(HERE, 'data', f'anhydrite_{t}C.tsv'))
        for column, label, marker in ((2, 'sat. P', 'o'),
                                      (3, '493 atm', 's'),
                                      (4, '987 atm', '^')):
            ax.plot(data[:, 0], data[:, column - 1], label=label,
                    **dict(style.DATA, marker=marker))
        ax.set_title(f'{t} °C')
        ax.set_xlabel('NaCl (mol/kgw)')
        ax.set_xlim(0, 6.5)
    axes[0].set_ylabel('CaSO₄ (mol/kgw)')
    # The key only in the last panel, where the bottom right is free.
    axes[2].legend(loc='lower right', fontsize=8)
    style.save(fig, os.path.join(HERE, 'figures', 'solubility.svg'))


if __name__ == '__main__':
    main()
