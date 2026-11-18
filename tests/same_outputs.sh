#!/usr/bin/env bash
# Phase 1 test: CALCULISTO_ keywords that select PHREEQC's own models must not
# change anything.
#
# Each test case is run twice, with the same input and database, except that
# the second database contains CALCULISTO_ blocks selecting PHREEQC's own
# models. The extension then exists (it is created when the database is read,
# copied with the Phreeqc instance, and kept across simulations), and every
# hook is called. The outputs must be identical, apart from the name of the
# database, the list of the keywords read from the database (which now
# includes the CALCULISTO_ ones), and the run time.
#
# Usage: tests/same_outputs.sh PHREEQC SOURCE_DIR WORK_DIR

set -euo pipefail

phreeqc=$1 source=$2 work=$3
# The runs change directory: absolute paths are required.
phreeqc=$(realpath "$phreeqc") source=$(realpath "$source") work=$(realpath -m "$work")

# Test case (relative to phreeqc3/) and its database. Together they cover
# equilibrium, gases, surfaces, kinetics, solid solutions, transport, inverse
# modeling, pressure, and the Pitzer, SIT and LLNL (B-dot) activity models,
# with and without -use_phreeqc_dha_dhb.
cases=(
    "examples/ex1 phreeqc.dat"
    "examples/ex2 phreeqc.dat"
    "examples/ex3 phreeqc.dat"
    "examples/ex4 phreeqc.dat"
    "examples/ex5 phreeqc.dat"
    "examples/ex6 phreeqc.dat"
    "examples/ex7 phreeqc.dat"
    "examples/ex8 phreeqc.dat"
    "examples/ex9 phreeqc.dat"
    "examples/ex10 phreeqc.dat"
    "examples/ex11 phreeqc.dat"
    "examples/ex12 phreeqc.dat"
    "examples/ex13a phreeqc.dat"
    "examples/ex16 phreeqc.dat"
    "examples/ex18 phreeqc.dat"
    "mytest/Anhy_NaCl_T&P phreeqc.dat"
    "mytest/Barite_NaCl pitzer.dat"
    "mytest/MassWater sit.dat"
    "mytest/Ratework llnl.dat"
    "mytest/llnl_phreeqc_dha_dhb PHREEQC_ThermoddemV1.10_15Dec2020.dat"
)

blocks='CALCULISTO_WATER_MODEL
    -eos         phreeqc
    -dielectric  phreeqc
CALCULISTO_HKF_SPECIES
CALCULISTO_HKF_PHASES
'

rm -rf "$work"
mkdir -p "$work/databases"
status=0
for c in "${cases[@]}"; do
    input=${c% *} database=${c##* }
    name=$(basename "$input")
    dir="$work/cases/$name"
    mkdir -p "$dir/original" "$dir/calculisto"
    # The database is given on the command line: the input's own DATABASE
    # line is removed.
    grep -aviE '^\s*database\s' "$source/phreeqc3/$input" > "$dir/input"
    original="$source/phreeqc3/database/$database"
    with_blocks="$work/databases/$database"
    # The blocks are inserted before the first keyword of the database (not
    # at its very top: what precedes the first keyword, such as the stray
    # line at the top of pitzer.dat, would become part of the last block).
    [[ -f $with_blocks ]] || awk -v blocks="$blocks" '
        !done && /^[A-Z][A-Z_]+([ \t]|$)/ { printf "%s", blocks; done = 1 }
        { print }' "$original" > "$with_blocks"
    complete=true
    for run in original calculisto; do
        db=$original
        [[ $run == calculisto ]] && db=$with_blocks
        (cd "$dir/$run" && "$phreeqc" ../input "$name.out" "$db" "$name.log" > /dev/null 2>&1) || true
        # Guards against comparing two failed runs.
        grep -q '^End of Run after' "$dir/$run/$name.out" 2>/dev/null || complete=false
    done
    if ! $complete; then
        echo "INCOMPLETE RUN: $name (see $dir)"
        status=1
    elif diff -r \
        -I '^End of Run after [0-9.e+-]* Seconds\.$' \
        -I '^-*$' \
        -I '^Database file: ' \
        -I $'^\tCALCULISTO_[A-Z_]*$' \
        -x '*.log' \
        "$dir/original" "$dir/calculisto" > "$dir/diff.txt"; then
        echo "same: $name"
    else
        echo "DIFFERENT: $name (see $dir/diff.txt)"
        status=1
    fi
done
exit $status
