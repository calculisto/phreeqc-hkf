#!/usr/bin/env bash
# Phase 1 test: invalid CALCULISTO_ input is reported as an input error.
#
# Each case is an input that PHREEQC must reject (non-zero exit status), with
# the expected message in its output.
#
# Usage: tests/bad_input.sh PHREEQC SOURCE_DIR WORK_DIR

set -euo pipefail

phreeqc=$1 source=$2 work=$3
# The runs change directory: absolute paths are required.
phreeqc=$(realpath "$phreeqc") source=$(realpath "$source") work=$(realpath -m "$work")
database="$source/phreeqc3/database/phreeqc.dat"

rm -rf "$work"
mkdir -p "$work"
status=0

# check NAME EXPECTED_MESSAGE INPUT
check () {
    local name=$1 expected=$2 input=$3
    printf '%s\n' "$input" > "$work/$name"
    if (cd "$work" && "$phreeqc" "$name" "$name.out" "$database" "$name.log" > /dev/null 2>&1); then
        echo "ACCEPTED: $name"
        status=1
    elif ! grep -qF -- "$expected" "$work/$name.out"; then
        echo "WRONG MESSAGE: $name (expected \"$expected\", see $work/$name.out)"
        status=1
    else
        echo "rejected: $name"
    fi
}

check eos_unknown \
    'CALCULISTO_WATER_MODEL: -eos: unknown value "iapws97" (available: phreeqc, iapws95).' \
    'CALCULISTO_WATER_MODEL
    -eos iapws97
END'

check dielectric_unknown \
    'CALCULISTO_WATER_MODEL: -dielectric: unknown value "xyz" (available: phreeqc, iapws, sverjensky_2014, uematsu_1980).' \
    'CALCULISTO_WATER_MODEL
    -dielectric xyz
END'

# Density-based dielectric models require -eos iapws95, in the same block or
# from a previous one (the settings persist).
check dielectric_without_iapws95 \
    'CALCULISTO_WATER_MODEL: the dielectric models iapws, sverjensky_2014 and uematsu_1980 require -eos iapws95 (they depend on the density of water).' \
    'CALCULISTO_WATER_MODEL
    -eos phreeqc
    -dielectric iapws
END'

check dielectric_without_iapws95_alone \
    'CALCULISTO_WATER_MODEL: the dielectric models iapws, sverjensky_2014 and uematsu_1980 require -eos iapws95 (they depend on the density of water).' \
    'CALCULISTO_WATER_MODEL
    -dielectric sverjensky_2014
END'

check dielectric_without_iapws95_later \
    'CALCULISTO_WATER_MODEL: the dielectric models iapws, sverjensky_2014 and uematsu_1980 require -eos iapws95 (they depend on the density of water).' \
    'CALCULISTO_WATER_MODEL
    -eos iapws95
END
CALCULISTO_WATER_MODEL
    -dielectric uematsu_1980
    -eos phreeqc
END'

check unknown_option \
    'Unknown input in CALCULISTO_WATER_MODEL keyword.' \
    'CALCULISTO_WATER_MODEL
    -density 1
END'

check hkf_species \
    'CALCULISTO_HKF_SPECIES: HKF data are not supported yet.' \
    'CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt Ca+2
END'

check hkf_phases \
    'CALCULISTO_HKF_PHASES: HKF data are not supported yet.' \
    'CALCULISTO_HKF_PHASES
Calcite
    -supcrt CALCITE
END'

exit $status
