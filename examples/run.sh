#!/usr/bin/env bash
# Runs the examples with each water model, and regenerates their results:
# the figures (examples/*/figures/*.svg, with gnuplot) and the tables
# (examples/*/results.md, with tables.py).
#
# Usage: examples/run.sh PHREEQC [WORK_DIR]
#
#   PHREEQC    the phreeqc executable built from this repository
#   WORK_DIR   where the runs are made (default: build/examples)
#
# Each example directory holds input.pqi (the input, without any
# CALCULISTO_ keyword), database (the name of its database, in
# phreeqc3/database) and plot.gp. Each model variant runs the same input,
# preceded by the keywords that select the model; the selected-output files
# of variant V are in WORK_DIR/EXAMPLE/V/.

set -euo pipefail

ROOT=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
PHREEQC=$(realpath "${1:?Usage: examples/run.sh PHREEQC [WORK_DIR]}")
WORK=$(realpath -m "${2:-$ROOT/build/examples}")

# The model variants: name, and the keywords that select the model.
variants=(phreeqc iapws95)
declare -A header=(
    [phreeqc]=""
    [iapws95]=$'CALCULISTO_WATER_MODEL\n    -eos iapws95\nEND\n'
)

status=0
for example in "$ROOT"/examples/[0-9][0-9]_*/; do
    example=${example%/}
    name=$(basename "$example")
    database="$ROOT/phreeqc3/database/$(cat "$example/database")"
    for variant in "${variants[@]}"; do
        dir="$WORK/$name/$variant"
        rm -rf "$dir"
        mkdir -p "$dir"
        { printf '%s' "${header[$variant]}"; cat "$example/input.pqi"; } > "$dir/input.pqi"
        if (cd "$dir" && "$PHREEQC" input.pqi output.txt "$database" log.txt > /dev/null 2>&1); then
            echo "$name, $variant: done"
        else
            echo "$name, $variant: FAILED (see $dir/output.txt)"
            status=1
        fi
    done
    mkdir -p "$example/figures"
    (cd "$example" && gnuplot -e "work='$WORK/$name'" plot.gp)
done
python3 -I "$ROOT/examples/tables.py" "$WORK" "$ROOT/examples"
exit $status
