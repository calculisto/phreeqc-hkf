"""The installation: the installed phreeqc, with the installed hkf.dat, gives
the same output as the phreeqc of the build tree with the repository's
hkf.dat; thermoddem.dat is installed too.

Installs the project into WORK_DIR/prefix, then runs both executables on the
same input, which uses the extension (IAPWS water, HKF data, the activity
model helgeson_nacl). The outputs must be identical, apart from the name of
the database and the run time.

Usage: python3 -I -B tests/install.py CMAKE BUILD_DIR CONFIG BINDIR DATADIR
           PHREEQC SOURCE_DIR WORK_DIR
  CMAKE      the cmake executable
  BUILD_DIR  the build directory to install
  CONFIG     the configuration to install
  BINDIR, DATADIR
             where the executable and the databases are installed, relative
             to the prefix (CMAKE_INSTALL_BINDIR, CMAKE_INSTALL_DATADIR/
             PROJECT_NAME/database)
  PHREEQC    the phreeqc executable of the build tree
"""
import os
import re
import shutil
import subprocess
import sys

INPUT = """\
SOLUTION 1
    units    mol/kgw
    temp     150
    pressure 500
    Na       1
    Cl       1
EQUILIBRIUM_PHASES 1
    Quartz   0 10
    Calcite  0 10
END
"""

# The lines that may differ between the two runs: the run time, and the
# lines of dashes around it, whose length follows that of the time.
IGNORED = [re.compile(p) for p in (
    r'^End of Run after [0-9.e+-]* Seconds\.$',
    r'^-+$',
    r'^Database file: ',
)]


def kept(path):
    """The lines of an output file that must be identical."""
    with open(path) as f:
        return [l for l in f.read().splitlines()
                if not any(p.search(l) for p in IGNORED)]


def run(phreeqc, database, directory):
    """Runs phreeqc on the input in directory; the lines of its output."""
    os.makedirs(directory)
    with open(os.path.join(directory, 'input.pqi'), 'w') as f:
        f.write(INPUT)
    result = subprocess.run(
        [phreeqc, 'input.pqi', 'output.txt', database, 'log.txt'],
        cwd=directory, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL)
    if result.returncode != 0:
        sys.exit(f'{phreeqc}: exit status {result.returncode} (see '
                 f'{directory})')
    return kept(os.path.join(directory, 'output.txt'))


def main():
    (cmake, build, config, bindir, datadir, phreeqc, source,
     work) = sys.argv[1:9]
    work = os.path.abspath(work)
    shutil.rmtree(work, ignore_errors=True)
    prefix = os.path.join(work, 'prefix')
    subprocess.run([cmake, '--install', build, '--config', config,
                    '--prefix', prefix], check=True)
    installed = os.path.join(prefix, bindir,
                             os.path.basename(phreeqc))
    database = os.path.join(prefix, datadir, 'hkf.dat')
    for path in (installed, database,
                 os.path.join(prefix, datadir, 'thermoddem.dat')):
        if not os.path.isfile(path):
            sys.exit(f'not installed: {path}')
    expected = run(os.path.abspath(phreeqc),
                   os.path.join(os.path.abspath(source), 'database',
                                'hkf.dat'),
                   os.path.join(work, 'build_tree'))
    actual = run(installed, database, os.path.join(work, 'installed'))
    if actual != expected:
        sys.exit('the outputs differ: see ' + work)
    print('same output: installed and build tree')


if __name__ == '__main__':
    main()
