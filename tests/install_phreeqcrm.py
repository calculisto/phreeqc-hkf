"""The installation of PhreeqcRM (option PHREEQC_HKF_PHREEQCRM): a project
using the installed package phreeqc_hkf (tests/phreeqcrm_consumer) builds the
driver tests/phreeqcrm_run.cpp against it, and gets, with the installed
hkf.dat, the same output as the driver of the build tree with the
repository's hkf.dat.

Installs the project into WORK_DIR/prefix, checks the installed files,
configures and builds the consumer project with the settings of the build
(the initial cache CACHE_FILE, written by tests/CMakeLists.txt), then runs
both drivers on tests/phreeqcrm_input.pqi, at two cells and two threads.

Usage: python3 -I -B tests/install_phreeqcrm.py CMAKE BUILD_DIR CONFIG
           GENERATOR TOOLSET PLATFORM CACHE_FILE LIBDIR INCLUDEDIR DATADIR
           DOCDIR DRIVER SOURCE_DIR WORK_DIR
  CMAKE      the cmake executable
  BUILD_DIR  the build directory to install
  CONFIG     the configuration to install and build
  GENERATOR, TOOLSET, PLATFORM
             the generator of the build, its toolset and platform (may be
             empty)
  LIBDIR, INCLUDEDIR, DATADIR, DOCDIR
             where the library, the headers, the databases and the
             documentation are installed, relative to the prefix
  DRIVER     the driver of the build tree
"""
import glob
import os
import shutil
import subprocess
import sys

CELLS = ['300', '500', '400', '1000']
THREADS = '2'


def run(driver, database, input_file, directory):
    """Runs the driver; its standard output."""
    os.makedirs(directory)
    result = subprocess.run(
        [driver, database, input_file, THREADS] + CELLS, cwd=directory,
        stdin=subprocess.DEVNULL, capture_output=True, text=True)
    if result.returncode != 0:
        sys.exit(f'{driver}: exit status {result.returncode}:\n'
                 + result.stderr)
    return result.stdout


def main():
    (cmake, build, config, generator, toolset, platform, cache, libdir,
     includedir, datadir, docdir, driver, source, work) = sys.argv[1:15]
    work = os.path.abspath(work)
    shutil.rmtree(work, ignore_errors=True)
    prefix = os.path.join(work, 'prefix')
    subprocess.run([cmake, '--install', build, '--config', config,
                    '--prefix', prefix], check=True)

    database = os.path.join(prefix, datadir, 'hkf.dat')
    for path in (
            os.path.join(prefix, libdir, 'cmake', 'phreeqc_hkf',
                         'phreeqc_hkfConfig.cmake'),
            os.path.join(prefix, includedir, 'phreeqc_hkf', 'phreeqcrm',
                         'PhreeqcRM.h'),
            os.path.join(prefix, docdir, 'PhreeqcRM_LICENSE'),
            database):
        if not os.path.isfile(path):
            sys.exit(f'not installed: {path}')
    if not glob.glob(os.path.join(prefix, libdir, '*calculisto_phreeqcrm*')):
        sys.exit(f'not installed: the library in {prefix}/{libdir}')

    consumer = os.path.join(work, 'consumer')
    configure = [cmake, '-S', os.path.join(source, 'tests',
                                           'phreeqcrm_consumer'),
                 '-B', consumer, '-G', generator, '-C', cache,
                 '-DCMAKE_PREFIX_PATH=' + prefix]
    if toolset:
        configure += ['-T', toolset]
    if platform:
        configure += ['-A', platform]
    subprocess.run(configure, check=True)
    subprocess.run([cmake, '--build', consumer, '--config', config],
                   check=True)
    built = [p for p in glob.glob(os.path.join(consumer, '**',
                                               'phreeqcrm_run*'),
                                  recursive=True)
             if os.path.isfile(p) and os.access(p, os.X_OK)
             and os.path.splitext(p)[1] in ('', '.exe')]
    if len(built) != 1:
        sys.exit(f'the consumer driver: {built}')

    input_file = os.path.join(os.path.abspath(source), 'tests',
                              'phreeqcrm_input.pqi')
    expected = run(os.path.abspath(driver),
                   os.path.join(os.path.abspath(source), 'database',
                                'hkf.dat'),
                   input_file, os.path.join(work, 'build_tree'))
    actual = run(built[0], database, input_file,
                 os.path.join(work, 'installed'))
    if actual != expected:
        sys.exit(f'the outputs differ:\n{expected}\n{actual}')
    print('same output: installed and build tree')
    print(actual, end='')


if __name__ == '__main__':
    main()
