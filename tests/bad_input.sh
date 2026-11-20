#!/usr/bin/env bash
# Invalid CALCULISTO_ input is reported as an error: an input error, or,
# for HKF data that cannot be used, an error when log K is computed.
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
    'CALCULISTO_WATER_MODEL: -dielectric: unknown value "xyz" (available: phreeqc, iapws, sverjensky_2014, johnson_norton_1991, uematsu_franck_1980).' \
    'CALCULISTO_WATER_MODEL
    -dielectric xyz
END'

# Density-based dielectric models require -eos iapws95, in the same block or
# from a previous one (the settings persist).
check dielectric_without_iapws95 \
    'CALCULISTO_WATER_MODEL: the dielectric models iapws, sverjensky_2014, johnson_norton_1991 and uematsu_franck_1980 require -eos iapws95 (they depend on the density of water).' \
    'CALCULISTO_WATER_MODEL
    -eos phreeqc
    -dielectric iapws
END'

check dielectric_without_iapws95_alone \
    'CALCULISTO_WATER_MODEL: the dielectric models iapws, sverjensky_2014, johnson_norton_1991 and uematsu_franck_1980 require -eos iapws95 (they depend on the density of water).' \
    'CALCULISTO_WATER_MODEL
    -dielectric sverjensky_2014
END'

check dielectric_without_iapws95_later \
    'CALCULISTO_WATER_MODEL: the dielectric models iapws, sverjensky_2014, johnson_norton_1991 and uematsu_franck_1980 require -eos iapws95 (they depend on the density of water).' \
    'CALCULISTO_WATER_MODEL
    -eos iapws95
END
CALCULISTO_WATER_MODEL
    -dielectric johnson_norton_1991
    -eos phreeqc
END'

check unknown_option \
    'Unknown input in CALCULISTO_WATER_MODEL keyword.' \
    'CALCULISTO_WATER_MODEL
    -density 1
END'

# HKF data (CALCULISTO_HKF_SPECIES, CALCULISTO_HKF_PHASES).
check hkf_supcrt_unknown \
    'CALCULISTO_HKF_SPECIES: Ca+2: -supcrt: "CA+2" is not in SUPCRT92'"'"'s database (names are case sensitive, as in sprons92.dat).' \
    'CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt CA+2
END'

check hkf_supcrt_mineral_as_species \
    'CALCULISTO_HKF_SPECIES: CaCO3: -supcrt: "CALCITE" is a mineral in SUPCRT92, not an aqueous species.' \
    'CALCULISTO_HKF_SPECIES
CaCO3
    -supcrt CALCITE
END'

check hkf_supcrt_species_as_phase \
    'CALCULISTO_HKF_PHASES: Calcite: -supcrt: "Ca+2" is an aqueous species in SUPCRT92, not a mineral or a gas.' \
    'CALCULISTO_HKF_PHASES
Calcite
    -supcrt Ca+2
END'

check hkf_supcrt_no_eos_parameters \
    'CALCULISTO_HKF_SPECIES: HNO3: -supcrt: SUPCRT92 gives no equation-of-state parameters (a1-a4) for "HNO3,aq".' \
    'CALCULISTO_HKF_SPECIES
HNO3
    -supcrt HNO3,aq
END'

check hkf_supcrt_no_gibbs_energy \
    'CALCULISTO_HKF_PHASES: Bromellite: -supcrt: SUPCRT92 gives no Gibbs energy for "BROMELLITE".' \
    'CALCULISTO_HKF_PHASES
Bromellite
    -supcrt BROMELLITE
END'

check hkf_supcrt_two_names \
    'CALCULISTO_HKF_SPECIES: Ca+2: -supcrt takes one SUPCRT92 name.' \
    'CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt Ca+2 Na+
END'

check hkf_parameters_count_species \
    'CALCULISTO_HKF_SPECIES: Ca+2: -parameters: 10 values expected (G H S a1 a2 a3 a4 c1 c2 omega), 9 given.' \
    'CALCULISTO_HKF_SPECIES
Ca+2
    -parameters 1 2 3 4 5 6 7 8 9
END'

check hkf_parameters_count_phase \
    'CALCULISTO_HKF_PHASES: Calcite: -parameters: 7 values expected (G H S V a b c, and optionally Tmax), 9 given.' \
    'CALCULISTO_HKF_PHASES
Calcite
    -parameters 1 2 3 4 5 6 7 8 9
END'

check hkf_parameters_tmax \
    'CALCULISTO_HKF_PHASES: Calcite: -parameters: Tmax must be above 298.15 K.' \
    'CALCULISTO_HKF_PHASES
Calcite
    -parameters 1 2 3 4 5 6 7 200
END'

check hkf_parameters_not_a_number \
    'CALCULISTO_HKF_SPECIES: Ca+2: -parameters: "x" is not a number.' \
    'CALCULISTO_HKF_SPECIES
Ca+2
    -parameters 1 2 3 4 5 x 7 8 9 10
END'

check hkf_units_unknown \
    'CALCULISTO_HKF_SPECIES: -units: unknown value "cgs" (available: si, supcrt92).' \
    'CALCULISTO_HKF_SPECIES
    -units cgs
END'

check hkf_no_data \
    'CALCULISTO_HKF_SPECIES: Ca+2: no data (-supcrt or -parameters).' \
    'CALCULISTO_HKF_SPECIES
Ca+2
Na+
    -supcrt Na+
END'

check hkf_data_twice \
    'CALCULISTO_HKF_SPECIES: Ca+2: data given twice (use either -supcrt or -parameters).' \
    'CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt Ca+2
    -parameters 1 2 3 4 5 6 7 8 9 10
END'

check hkf_data_before_name \
    'CALCULISTO_HKF_PHASES: -supcrt before the name of a phase.' \
    'CALCULISTO_HKF_PHASES
    -supcrt CALCITE
END'

check hkf_extra_after_name \
    'CALCULISTO_HKF_SPECIES: Ca+2: unexpected "2" after the name.' \
    'CALCULISTO_HKF_SPECIES
Ca+2 2
    -supcrt Ca+2
END'

check hkf_water_supcrt_name \
    'CALCULISTO_HKF_SPECIES: H2O: -supcrt: the entry H2O takes the SUPCRT92 name H2O, not "Na+".' \
    'CALCULISTO_HKF_SPECIES
H2O
    -supcrt Na+
END'

check hkf_water_parameter_count \
    'CALCULISTO_HKF_SPECIES: H2O: -parameters: 3 values expected (G H S of water at 25 C, 1 bar), 2 given.' \
    'CALCULISTO_HKF_SPECIES
H2O
    -parameters -237140 -285830
END'

# Errors raised when a log K is computed with HKF data (not when the data
# are read, since the settings may change between simulations).
check hkf_logk_eos_phreeqc \
    'HKF data (CO3-2) require -eos iapws95 and a dielectric model based on the density of water (-dielectric iapws, sverjensky_2014, johnson_norton_1991 or uematsu_franck_1980) in CALCULISTO_WATER_MODEL.' \
    'CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt Ca+2
CO3-2
    -supcrt CO3-2
SOLUTION 1
    Ca 1
    C 1
END'

check hkf_logk_dielectric_phreeqc \
    'HKF data (CO3-2) require -eos iapws95 and a dielectric model based on the density of water (-dielectric iapws, sverjensky_2014, johnson_norton_1991 or uematsu_franck_1980) in CALCULISTO_WATER_MODEL.' \
    'CALCULISTO_WATER_MODEL
    -eos iapws95
    -dielectric phreeqc
CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt Ca+2
CO3-2
    -supcrt CO3-2
SOLUTION 1
    Ca 1
    C 1
END'

check hkf_logk_charge \
    'HKF data of Ca+2 (SUPCRT92 Na+): charge 1, while the species has charge 2.' \
    'CALCULISTO_WATER_MODEL
    -eos iapws95
CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt Na+
SOLUTION 1
    Ca 1
END'

check activity_model_unknown \
    'CALCULISTO_ACTIVITY_MODEL: -model: unknown value "davies" (available: database, helgeson_nacl).' \
    'CALCULISTO_ACTIVITY_MODEL
    -model davies
END'

check activity_model_without_iapws95 \
    'CALCULISTO_ACTIVITY_MODEL: -model helgeson_nacl requires -eos iapws95 and a dielectric model based on the density of water (-dielectric iapws, sverjensky_2014, johnson_norton_1991 or uematsu_franck_1980) in CALCULISTO_WATER_MODEL.' \
    'CALCULISTO_ACTIVITY_MODEL
    -model helgeson_nacl
SOLUTION 1
    Na 1
    Cl 1
END'

exit $status
