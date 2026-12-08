"""Runs the examples with each water model, and regenerates their results:
the figures (examples/*/figures/*.svg, with plot.py) and the tables
(examples/*/results.md, with tables.py).

Usage: python3 -I -B examples/run.py PHREEQC [WORK_DIR]

  PHREEQC    the phreeqc executable built from this repository
  WORK_DIR   where the runs are made (default: build/examples)

Each example directory holds input.pqi (the input, without any CALCULISTO_
keyword), database (the name of its database, in phreeqc3/database), plot.py,
and optionally variants (the model variants to run, one per line, when not
the default ones). Each model variant runs the same input, preceded by the
keywords that select the model, with the example's database or the variant's
own; the selected-output files of variant V are in WORK_DIR/EXAMPLE/V/.
"""
import glob
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(path):
    """The content of a file without its trailing newlines, as $(cat FILE)
    in a shell."""
    with open(path) as f:
        return f.read().rstrip('\n')


# The model variants: name, the keywords that select the model, and the
# database when it is not the example's:
#   phreeqc   PHREEQC's own models, the example's database;
#   iapws95   IAPWS water, the example's database;
#   hkf       IAPWS water and SUPCRT92's HKF data (hkf_supcrt92.pqi) for the
#             species and phases of the example's database that have them;
#   hkf_dat   database/hkf.dat (IAPWS water, HKF data for every entry, and
#             the activity model helgeson_nacl);
#   hkf_sverjensky
#             hkf, with the dielectric constant of water of Sverjensky et
#             al. (2014), that of the DEW model (not run by default).
DEFAULT_VARIANTS = ['phreeqc', 'iapws95', 'hkf', 'hkf_dat']
IAPWS = 'CALCULISTO_WATER_MODEL\n    -eos iapws95\n'
HKF_DATA = read(os.path.join(ROOT, 'examples', 'hkf_supcrt92.pqi'))
HEADER = {
    'phreeqc': '',
    'iapws95': IAPWS + 'END\n',
    'hkf': IAPWS + HKF_DATA + '\nEND\n',
    'hkf_sverjensky': IAPWS + '    -dielectric sverjensky_2014\n' + HKF_DATA
    + '\nEND\n',
    'hkf_dat': '',
}
OWN_DATABASE = {
    'hkf_dat': os.path.join(ROOT, 'database', 'hkf.dat'),
}


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit('Usage: examples/run.py PHREEQC [WORK_DIR]')
    phreeqc = os.path.abspath(sys.argv[1])
    work = os.path.abspath(sys.argv[2] if len(sys.argv) == 3
                           else os.path.join(ROOT, 'build', 'examples'))
    status = 0
    for example in sorted(glob.glob(os.path.join(ROOT, 'examples',
                                                 '[0-9][0-9]_*', ''))):
        example = os.path.dirname(example)
        name = os.path.basename(example)
        variants = DEFAULT_VARIANTS
        if os.path.isfile(os.path.join(example, 'variants')):
            with open(os.path.join(example, 'variants')) as f:
                variants = f.read().splitlines()
        for variant in variants:
            database = OWN_DATABASE.get(variant) or os.path.join(
                ROOT, 'phreeqc3', 'database',
                read(os.path.join(example, 'database')))
            directory = os.path.join(work, name, variant)
            shutil.rmtree(directory, ignore_errors=True)
            os.makedirs(directory)
            with open(os.path.join(example, 'input.pqi'), 'rb') as f:
                text = HEADER[variant].encode() + f.read()
            with open(os.path.join(directory, 'input.pqi'), 'wb') as f:
                f.write(text)
            run = subprocess.run(
                [phreeqc, 'input.pqi', 'output.txt', database, 'log.txt'],
                cwd=directory, stdin=subprocess.DEVNULL,
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            if run.returncode == 0:
                print(f'{name}, {variant}: done', flush=True)
            else:
                output = os.path.join(directory, 'output.txt')
                print(f'{name}, {variant}: FAILED (see {output})', flush=True)
                status = 1
        os.makedirs(os.path.join(example, 'figures'), exist_ok=True)
        subprocess.run([sys.executable, '-I', '-B',
                        os.path.join(example, 'plot.py'),
                        os.path.join(work, name)], check=True)
    subprocess.run([sys.executable, '-I', '-B',
                    os.path.join(ROOT, 'examples', 'tables.py'), work,
                    os.path.join(ROOT, 'examples')], check=True)
    return status


if __name__ == '__main__':
    sys.exit(main())
