"""CALCULISTO_ keywords that select PHREEQC's own models must not change
anything.

Each test case is run twice, with the same input and database, except that
the second database contains CALCULISTO_ blocks selecting PHREEQC's own
models. The extension then exists (it is created when the database is read,
copied with the Phreeqc instance, and kept across simulations), and every
hook is called. The outputs must be identical, apart from the name of the
database, the list of the keywords read from the database (which now
includes the CALCULISTO_ ones), and the run time.

Usage: python3 -I -B tests/same_outputs.py PHREEQC SOURCE_DIR WORK_DIR
"""
import difflib
import os
import re
import shutil
import subprocess
import sys

# Test case (relative to phreeqc3/) and its database. Together they cover
# equilibrium, gases, surfaces, kinetics, solid solutions, transport, inverse
# modeling, pressure, and the Pitzer, SIT and LLNL (B-dot) activity models,
# with and without -use_phreeqc_dha_dhb.
CASES = [
    ('examples/ex1', 'phreeqc.dat'),
    ('examples/ex2', 'phreeqc.dat'),
    ('examples/ex3', 'phreeqc.dat'),
    ('examples/ex4', 'phreeqc.dat'),
    ('examples/ex5', 'phreeqc.dat'),
    ('examples/ex6', 'phreeqc.dat'),
    ('examples/ex7', 'phreeqc.dat'),
    ('examples/ex8', 'phreeqc.dat'),
    ('examples/ex9', 'phreeqc.dat'),
    ('examples/ex10', 'phreeqc.dat'),
    ('examples/ex11', 'phreeqc.dat'),
    ('examples/ex12', 'phreeqc.dat'),
    ('examples/ex13a', 'phreeqc.dat'),
    ('examples/ex16', 'phreeqc.dat'),
    ('examples/ex18', 'phreeqc.dat'),
    ('mytest/Anhy_NaCl_T&P', 'phreeqc.dat'),
    ('mytest/Barite_NaCl', 'pitzer.dat'),
    ('mytest/MassWater', 'sit.dat'),
    ('mytest/Ratework', 'llnl.dat'),
    ('mytest/llnl_phreeqc_dha_dhb', 'PHREEQC_ThermoddemV1.10_15Dec2020.dat'),
]

BLOCKS = b"""\
CALCULISTO_WATER_MODEL
    -eos         phreeqc
    -dielectric  phreeqc
CALCULISTO_HKF_SPECIES
CALCULISTO_HKF_PHASES
"""

# The lines that may differ between the two runs.
IGNORED = [re.compile(p) for p in (
    rb'^End of Run after [0-9.e+-]* Seconds\.$',
    rb'^-*$',
    rb'^Database file: ',
    rb'^\tCALCULISTO_[A-Z_]*$',
)]
DATABASE_LINE = re.compile(rb'^\s*database\s', re.IGNORECASE)
KEYWORD = re.compile(rb'^[A-Z][A-Z_]+([ \t]|$)')


def lines(data):
    """The lines of a file, without their LF, the last one too."""
    result = data.split(b'\n')
    if result and result[-1] == b'':
        result.pop()
    return result


def bare(line):
    """A line without the CR of a CRLF ending (a Windows checkout), for the
    regular expressions."""
    return line[:-1] if line.endswith(b'\r') else line


def kept(path):
    """The lines of an output file that must be identical."""
    with open(path, 'rb') as f:
        return [l for l in lines(f.read())
                if not any(p.search(bare(l)) for p in IGNORED)]


def files(directory):
    """The output files of a run, relative to its directory, without the
    .log files (PHREEQC's screen output, timing-dependent)."""
    result = set()
    for root, _, names in os.walk(directory):
        for name in names:
            if not name.endswith('.log'):
                result.add(os.path.relpath(os.path.join(root, name),
                                           directory))
    return result


def differences(a, b):
    """The differences between two runs, as diff -r would report them with
    the ignored lines; empty if they are the same."""
    report = []
    names_a, names_b = files(a), files(b)
    for name in sorted(names_a ^ names_b):
        side = a if name in names_a else b
        report.append(f'Only in {side}: {name}\n')
    for name in sorted(names_a & names_b):
        la = kept(os.path.join(a, name))
        lb = kept(os.path.join(b, name))
        if la != lb:
            report.extend(difflib.unified_diff(
                [l.decode('latin-1') + '\n' for l in la],
                [l.decode('latin-1') + '\n' for l in lb],
                os.path.join(a, name), os.path.join(b, name)))
    return report


def main():
    # The runs change directory: absolute paths are required.
    phreeqc, source, work = (os.path.abspath(a) for a in sys.argv[1:4])
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(os.path.join(work, 'databases'))
    status = 0
    for case, database in CASES:
        name = os.path.basename(case)
        directory = os.path.join(work, 'cases', name)
        for run in ('original', 'calculisto'):
            os.makedirs(os.path.join(directory, run))
        # The database is given on the command line: the input's own
        # DATABASE line is removed.
        with open(os.path.join(source, 'phreeqc3', case), 'rb') as f:
            text = [l for l in lines(f.read())
                    if not DATABASE_LINE.search(bare(l))]
        with open(os.path.join(directory, 'input'), 'wb') as f:
            f.write(b''.join(l + b'\n' for l in text))
        original = os.path.join(source, 'phreeqc3', 'database', database)
        with_blocks = os.path.join(work, 'databases', database)
        # The blocks are inserted before the first keyword of the database
        # (not at its very top: what precedes the first keyword, such as the
        # stray line at the top of pitzer.dat, would become part of the last
        # block).
        if not os.path.exists(with_blocks):
            with open(original, 'rb') as f:
                text = lines(f.read())
            first = next(i for i, l in enumerate(text)
                         if KEYWORD.search(bare(l)))
            with open(with_blocks, 'wb') as f:
                f.write(b''.join(l + b'\n' for l in text[:first]) + BLOCKS
                        + b''.join(l + b'\n' for l in text[first:]))
        complete = True
        for run, db in (('original', original), ('calculisto', with_blocks)):
            subprocess.run(
                [phreeqc, os.path.join('..', 'input'), name + '.out', db,
                 name + '.log'],
                cwd=os.path.join(directory, run), stdin=subprocess.DEVNULL,
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            # Guards against comparing two failed runs.
            out = os.path.join(directory, run, name + '.out')
            if not os.path.exists(out):
                complete = False
                continue
            with open(out, 'rb') as f:
                if not any(l.startswith(b'End of Run after')
                           for l in lines(f.read())):
                    complete = False
        if not complete:
            print(f'INCOMPLETE RUN: {name} (see {directory})')
            status = 1
            continue
        report = differences(os.path.join(directory, 'original'),
                             os.path.join(directory, 'calculisto'))
        diff = os.path.join(directory, 'diff.txt')
        with open(diff, 'w') as f:
            f.writelines(report)
        if report:
            print(f'DIFFERENT: {name} (see {diff})')
            status = 1
        else:
            print(f'same: {name}')
    return status


if __name__ == '__main__':
    sys.exit(main())
