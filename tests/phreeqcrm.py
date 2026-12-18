"""PhreeqcRM with the extension (option PHREEQC_HKF_PHREEQCRM) against the
phreeqc executable, with database/hkf.dat.

Cells of tests/phreeqcrm_input.pqi alternate between two temperatures and
pressures. The driver tests/phreeqcrm_run.cpp runs them at 1, 2 and 4
threads:
- the outputs are identical, bit for bit, whatever the thread count, and the
  cells at the same temperature and pressure give the same values: a result
  does not depend on the calculations made before it by the same worker;
- they agree with the phreeqc executable, running the same input with a
  batch reaction at the temperature and pressure of each cell, within the
  tolerance of PHREEQC's convergence (TOLERANCE).

The pitfall of CALCULISTO_ blocks in an input file: they reach a worker
only if the file is run on the workers (RunFile's first argument). With
CALCULISTO_ACTIVITY_MODEL -model database in the input:
- run on every instance, the results are phreeqc's with the same input;
- run on the initial instance only (the workers getting only the selected
  output), the workers keep the database's model (helgeson_nacl): the
  results are those of the same run without the blocks, bit for bit. The
  blocks come after the initial conditions, so that the initial instance
  defines the same solution 1 in both runs.

Usage: python3 -I -B tests/phreeqcrm.py PHREEQC DRIVER SOURCE_DIR WORK_DIR
  PHREEQC  the phreeqc executable
  DRIVER   tests/phreeqcrm_run.cpp, built
"""
import os
import shutil
import subprocess
import sys

CELLS = [('300', '500'), ('400', '1000'), ('300', '500'), ('400', '1000')]
THREADS = ['1', '2', '4']

# PHREEQC stops iterating once its residuals are below 1e-8 (relative to the
# totals); the difference between two runs reaching the same equilibrium by
# different paths is measured at about 1e-10. Totals are compared relative
# to their value, the logarithms (pH, saturation indices) absolutely.
TOLERANCE = 1e-8
RELATIVE = ('Si', 'Ca', 'C')

BLOCKS = """\
CALCULISTO_ACTIVITY_MODEL
    -model database
"""


def run(command, directory):
    """Runs command in directory; its standard output."""
    result = subprocess.run(command, cwd=directory, stdin=subprocess.DEVNULL,
                            capture_output=True, text=True)
    if result.returncode != 0:
        sys.exit(f'{command[0]}: exit status {result.returncode}:\n'
                 + result.stdout + result.stderr)
    return result.stdout


def driver_values(driver, options, database, input_file, threads, directory):
    """The driver's headings, and its values (one list per cell) as
    printed."""
    os.makedirs(directory)
    lines = run([driver] + options + [database, input_file, threads]
                + [x for cell in CELLS for x in cell], directory).splitlines()
    return lines[0].split(), [line.split() for line in lines[1:]]


def phreeqc_values(phreeqc, database, input_text, directory):
    """phreeqc's headings and values for the cells: the input, then a batch
    reaction of solution 1 with the equilibrium phases 1 at each cell's
    temperature and pressure."""
    os.makedirs(directory)
    reactions = ''.join(
        'USE solution 1\nUSE equilibrium_phases 1\n'
        f'REACTION_TEMPERATURE\n    {t}\nREACTION_PRESSURE\n    {p}\nEND\n'
        for t, p in CELLS)
    with open(os.path.join(directory, 'input'), 'w') as f:
        f.write(input_text + reactions)
    run([phreeqc, 'input', 'output', database], directory)
    with open(os.path.join(directory, 'selected_output_1.sel')) as f:
        lines = [line.split() for line in f]
    return lines[0], lines[-len(CELLS):]


def differences(actual, expected):
    """The columns of actual (driver) and expected (phreeqc) that differ by
    more than TOLERANCE, and the largest difference, relative or absolute
    as the column requires."""
    headings, rows = actual
    # PhreeqcRM's headings have the units: temp(C), Si(mol/kgw).
    headings = [h.split('(')[0] for h in headings]
    if headings != expected[0]:
        sys.exit(f'the headings differ: {headings} and {expected[0]}')
    failed = []
    largest = 0.0
    for cell, (a_row, e_row) in enumerate(zip(rows, expected[1])):
        for heading, a, e in zip(headings, a_row, e_row):
            a, e = float(a), float(e)
            d = abs(a - e)
            if heading in RELATIVE:
                d /= max(abs(a), abs(e))
            largest = max(largest, d)
            if d > TOLERANCE:
                failed.append(f'cell {cell}, {heading}: {a!r} and {e!r}')
    return failed, largest


def main():
    phreeqc, driver, source, work = (os.path.abspath(a)
                                     for a in sys.argv[1:5])
    shutil.rmtree(work, ignore_errors=True)
    database = os.path.join(source, 'database', 'hkf.dat')
    input_file = os.path.join(source, 'tests', 'phreeqcrm_input.pqi')
    with open(input_file) as f:
        input_text = f.read()
    failures = 0

    def check(condition, what):
        nonlocal failures
        print(('ok:     ' if condition else 'FAILED: ') + what)
        if not condition:
            failures += 1

    # The thread counts, and the cells at the same conditions.
    outputs = {t: driver_values(driver, [], database, input_file, t,
                                os.path.join(work, 'threads_' + t))
               for t in THREADS}
    for t in THREADS[1:]:
        check(outputs[t] == outputs[THREADS[0]],
              f'{t} threads: the output of 1 thread')
    rows = outputs[THREADS[0]][1]
    for i in range(2, len(CELLS)):
        check(rows[i] == rows[i - 2],
              f'cell {i}: the values of cell {i - 2}')

    # Against phreeqc.
    expected = phreeqc_values(phreeqc, database, input_text,
                              os.path.join(work, 'phreeqc'))
    failed, largest = differences(outputs[THREADS[0]], expected)
    check(not failed, f'phreeqc\'s values, within {TOLERANCE} '
          f'(largest difference: {largest:.3g})')
    for line in failed:
        print('    ' + line)

    # CALCULISTO_ blocks in the input, after the initial conditions (the
    # solution 1 is then the same as without them), and before the selected
    # output.
    split = input_text.index('SELECTED_OUTPUT')
    conditions = input_text[:split] + 'END\n'
    selected_output = input_text[split:]
    blocks_file = os.path.join(work, 'blocks.pqi')
    with open(blocks_file, 'w') as f:
        f.write(conditions + BLOCKS + selected_output)
    expected = phreeqc_values(phreeqc, database,
                              conditions + BLOCKS + selected_output,
                              os.path.join(work, 'phreeqc_blocks'))
    every = driver_values(driver, [], database, blocks_file, '2',
                          os.path.join(work, 'blocks_every'))
    check(every[1] != rows, 'blocks in the input, run on every instance: '
          'not the values without them')
    failed, largest = differences(every, expected)
    check(not failed, 'blocks in the input, run on every instance: '
          f'phreeqc\'s values, within {TOLERANCE} '
          f'(largest difference: {largest:.3g})')
    for line in failed:
        print('    ' + line)
    # The initial instance only; the workers get the selected output.
    # Compared with the same run without the blocks: the simulations a
    # worker ran before (here, none) change its results within the tolerance
    # of convergence, also without the extension.
    workers_file = os.path.join(work, 'workers.pqi')
    with open(workers_file, 'w') as f:
        f.write(selected_output)
    initial = {}
    for name, text in (('plain', conditions),
                       ('blocks', conditions + BLOCKS + 'END\n')):
        initial_file = os.path.join(work, f'initial_{name}.pqi')
        with open(initial_file, 'w') as f:
            f.write(text)
        initial[name] = driver_values(driver, ['--workers', workers_file],
                                      database, initial_file, '2',
                                      os.path.join(work, 'initial_' + name))
    check(initial['blocks'] == initial['plain'],
          'blocks in the input, run on the initial instance only: the '
          'values without them')

    print('FAILED' if failures else 'PASSED')
    sys.exit(1 if failures else 0)


if __name__ == '__main__':
    main()
