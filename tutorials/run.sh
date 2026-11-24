#!/usr/bin/env bash
# Runs the tutorials and regenerates their results (tutorials/*/results.md,
# with tables.py).
#
# Usage: tutorials/run.sh PHREEQC [WORK_DIR]
#
#   PHREEQC    the phreeqc executable built from this repository
#   WORK_DIR   where the runs are made (default: build/tutorials)
#
# Each step directory holds input.pqi (the complete input) and database (its
# database, relative to the repository's root). A step whose database is
# missing (database/thermoddem.dat is not in git, see doc/documentation.md)
# is skipped, and its results.md is left as it is, and so are the summary
# (tutorials/results.md) and the figures (tutorials/figures/*.svg, with
# gnuplot), which need every step.

set -euo pipefail

ROOT=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
PHREEQC=$(realpath "${1:?Usage: tutorials/run.sh PHREEQC [WORK_DIR]}")
WORK=$(realpath -m "${2:-$ROOT/build/tutorials}")

status=0
skipped=0
for step in "$ROOT"/tutorials/[0-9][0-9]_*/; do
    step=${step%/}
    name=$(basename "$step")
    database="$ROOT/$(cat "$step/database")"
    dir="$WORK/$name"
    rm -rf "$dir"
    if [ ! -f "$database" ]; then
        echo "$name: skipped ($(cat "$step/database") is missing)"
        skipped=1
        continue
    fi
    mkdir -p "$dir"
    cp "$step/input.pqi" "$dir/"
    if (cd "$dir" && "$PHREEQC" input.pqi output.txt "$database" log.txt > /dev/null 2>&1); then
        echo "$name: done"
    else
        echo "$name: FAILED (see $dir/output.txt)"
        status=1
    fi
done
python3 -I "$ROOT/tutorials/tables.py" "$WORK" "$ROOT/tutorials"
if [ $skipped = 0 ] && [ $status = 0 ]; then
    mkdir -p "$ROOT/tutorials/figures"
    (cd "$ROOT/tutorials" && gnuplot -e "work='$WORK'" plot.gp)
else
    echo "summary and figures not regenerated: some steps were not run"
fi
exit $status
