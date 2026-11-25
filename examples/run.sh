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
# phreeqc3/database), plot.gp, and optionally variants (the model variants
# to run, one per line, when not the default ones). Each model variant runs
# the same input,
# preceded by the keywords that select the model, with the example's database
# or the variant's own; the selected-output files of variant V are in
# WORK_DIR/EXAMPLE/V/.

set -euo pipefail

ROOT=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
PHREEQC=$(realpath "${1:?Usage: examples/run.sh PHREEQC [WORK_DIR]}")
WORK=$(realpath -m "${2:-$ROOT/build/examples}")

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
default_variants=(phreeqc iapws95 hkf hkf_dat)
iapws=$'CALCULISTO_WATER_MODEL\n    -eos iapws95\n'
hkf_data=$(cat "$ROOT/examples/hkf_supcrt92.pqi")
declare -A header=(
    [phreeqc]=""
    [iapws95]="${iapws}END"$'\n'
    [hkf]="${iapws}${hkf_data}"$'\nEND\n'
    [hkf_sverjensky]="${iapws}    -dielectric sverjensky_2014"$'\n'"${hkf_data}"$'\nEND\n'
    [hkf_dat]=""
)
declare -A own_database=(
    [hkf_dat]="$ROOT/database/hkf.dat"
)

status=0
for example in "$ROOT"/examples/[0-9][0-9]_*/; do
    example=${example%/}
    name=$(basename "$example")
    variants=("${default_variants[@]}")
    if [ -f "$example/variants" ]; then
        mapfile -t variants < "$example/variants"
    fi
    for variant in "${variants[@]}"; do
        database=${own_database[$variant]:-$ROOT/phreeqc3/database/$(cat "$example/database")}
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
