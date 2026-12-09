"""Runs the tutorials and regenerates their results (tutorials/*/results.md,
with tables.py).

Usage: python3 -I -B tutorials/run.py PHREEQC [WORK_DIR]

  PHREEQC    the phreeqc executable built from this repository
  WORK_DIR   where the runs are made (default: build/tutorials)

Each step directory holds input.pqi (the complete input) and database (its
database, relative to the repository's root). When a step fails, the summary
(tutorials/results.md) is regenerated without it, and the figures
(tutorials/figures/*.svg, with plot.py), which need every step, are not.
"""
import glob
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit('Usage: tutorials/run.py PHREEQC [WORK_DIR]')
    phreeqc = os.path.abspath(sys.argv[1])
    work = os.path.abspath(sys.argv[2] if len(sys.argv) == 3
                           else os.path.join(ROOT, 'build', 'tutorials'))
    status = 0
    for step in sorted(glob.glob(os.path.join(ROOT, 'tutorials',
                                              '[0-9][0-9]_*', ''))):
        step = os.path.dirname(step)
        name = os.path.basename(step)
        # The database's name, without its trailing newlines, as
        # $(cat FILE) in a shell.
        with open(os.path.join(step, 'database')) as f:
            relative = f.read().rstrip('\n')
        database = os.path.join(ROOT, relative)
        directory = os.path.join(work, name)
        shutil.rmtree(directory, ignore_errors=True)
        if not os.path.isfile(database):
            print(f'{name}: FAILED ({relative} is missing)', flush=True)
            status = 1
            continue
        os.makedirs(directory)
        shutil.copy(os.path.join(step, 'input.pqi'), directory)
        run = subprocess.run(
            [phreeqc, 'input.pqi', 'output.txt', database, 'log.txt'],
            cwd=directory, stdin=subprocess.DEVNULL,
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        if run.returncode == 0:
            print(f'{name}: done', flush=True)
        else:
            output = os.path.join(directory, 'output.txt')
            print(f'{name}: FAILED (see {output})', flush=True)
            status = 1
    subprocess.run([sys.executable, '-I', '-B',
                    os.path.join(ROOT, 'tutorials', 'tables.py'), work,
                    os.path.join(ROOT, 'tutorials')], check=True)
    if status == 0:
        os.makedirs(os.path.join(ROOT, 'tutorials', 'figures'),
                    exist_ok=True)
        subprocess.run([sys.executable, '-I', '-B',
                        os.path.join(ROOT, 'tutorials', 'plot.py'), work],
                       check=True)
    else:
        print('figures not regenerated: some steps failed')
    return status


if __name__ == '__main__':
    sys.exit(main())
