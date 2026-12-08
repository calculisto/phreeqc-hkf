"""Invalid CALCULISTO_ input is reported as an error: an input error, or, for
HKF data that cannot be used, an error when log K is computed.

Each case is an input that PHREEQC must reject (non-zero exit status), with
the expected message in its output.

Usage: python3 -I -B tests/bad_input.py PHREEQC SOURCE_DIR WORK_DIR
"""
import os
import shutil
import subprocess
import sys

# (name, expected message, input)
CASES = [
    ('eos_unknown',
     'CALCULISTO_WATER_MODEL: -eos: unknown value "iapws97" (available: '
     'phreeqc, iapws95).',
     """\
CALCULISTO_WATER_MODEL
    -eos iapws97
END"""),
    ('dielectric_unknown',
     'CALCULISTO_WATER_MODEL: -dielectric: unknown value "xyz" '
     '(available: phreeqc, iapws, sverjensky_2014, johnson_norton_1991, '
     'uematsu_franck_1980).',
     """\
CALCULISTO_WATER_MODEL
    -dielectric xyz
END"""),

    # Density-based dielectric models require -eos iapws95, in the same block or
    # from a previous one (the settings persist).
    ('dielectric_without_iapws95',
     'CALCULISTO_WATER_MODEL: the dielectric models iapws, '
     'sverjensky_2014, johnson_norton_1991 and uematsu_franck_1980 '
     'require -eos iapws95 (they depend on the density of water).',
     """\
CALCULISTO_WATER_MODEL
    -eos phreeqc
    -dielectric iapws
END"""),
    ('dielectric_without_iapws95_alone',
     'CALCULISTO_WATER_MODEL: the dielectric models iapws, '
     'sverjensky_2014, johnson_norton_1991 and uematsu_franck_1980 '
     'require -eos iapws95 (they depend on the density of water).',
     """\
CALCULISTO_WATER_MODEL
    -dielectric sverjensky_2014
END"""),
    ('dielectric_without_iapws95_later',
     'CALCULISTO_WATER_MODEL: the dielectric models iapws, '
     'sverjensky_2014, johnson_norton_1991 and uematsu_franck_1980 '
     'require -eos iapws95 (they depend on the density of water).',
     """\
CALCULISTO_WATER_MODEL
    -eos iapws95
END
CALCULISTO_WATER_MODEL
    -dielectric johnson_norton_1991
    -eos phreeqc
END"""),
    ('unknown_option',
     'Unknown input in CALCULISTO_WATER_MODEL keyword.',
     """\
CALCULISTO_WATER_MODEL
    -density 1
END"""),

    # HKF data (CALCULISTO_HKF_SPECIES, CALCULISTO_HKF_PHASES).
    ('hkf_supcrt_unknown',
     'CALCULISTO_HKF_SPECIES: Ca+2: -supcrt: "CA+2" is not in SUPCRT92\'s '
     'database (names are case sensitive, as in sprons92.dat).',
     """\
CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt CA+2
END"""),
    ('hkf_supcrt_mineral_as_species',
     'CALCULISTO_HKF_SPECIES: CaCO3: -supcrt: "CALCITE" is a mineral in '
     'SUPCRT92, not an aqueous species.',
     """\
CALCULISTO_HKF_SPECIES
CaCO3
    -supcrt CALCITE
END"""),
    ('hkf_supcrt_species_as_phase',
     'CALCULISTO_HKF_PHASES: Calcite: -supcrt: "Ca+2" is an aqueous '
     'species in SUPCRT92, not a mineral or a gas.',
     """\
CALCULISTO_HKF_PHASES
Calcite
    -supcrt Ca+2
END"""),
    ('hkf_supcrt_no_eos_parameters',
     'CALCULISTO_HKF_SPECIES: HNO3: -supcrt: SUPCRT92 gives no '
     'equation-of-state parameters (a1-a4) for "HNO3,aq".',
     """\
CALCULISTO_HKF_SPECIES
HNO3
    -supcrt HNO3,aq
END"""),
    ('hkf_supcrt_no_gibbs_energy',
     'CALCULISTO_HKF_PHASES: Bromellite: -supcrt: SUPCRT92 gives no '
     'Gibbs energy for "BROMELLITE".',
     """\
CALCULISTO_HKF_PHASES
Bromellite
    -supcrt BROMELLITE
END"""),
    ('hkf_supcrt_two_names',
     'CALCULISTO_HKF_SPECIES: Ca+2: -supcrt takes one SUPCRT92 name.',
     """\
CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt Ca+2 Na+
END"""),
    ('hkf_parameters_count_species',
     'CALCULISTO_HKF_SPECIES: Ca+2: -parameters: 10 values expected (G H '
     'S a1 a2 a3 a4 c1 c2 omega), 9 given.',
     """\
CALCULISTO_HKF_SPECIES
Ca+2
    -parameters 1 2 3 4 5 6 7 8 9
END"""),
    ('hkf_parameters_count_phase',
     'CALCULISTO_HKF_PHASES: Calcite: -parameters: 7 values expected (G '
     'H S V a b c, and optionally Tmax), 9 given.',
     """\
CALCULISTO_HKF_PHASES
Calcite
    -parameters 1 2 3 4 5 6 7 8 9
END"""),
    ('hkf_parameters_tmax',
     'CALCULISTO_HKF_PHASES: Calcite: -parameters: Tmax must be above '
     '298.15 K.',
     """\
CALCULISTO_HKF_PHASES
Calcite
    -parameters 1 2 3 4 5 6 7 200
END"""),
    ('hkf_parameters_not_a_number',
     'CALCULISTO_HKF_SPECIES: Ca+2: -parameters: "x" is not a number.',
     """\
CALCULISTO_HKF_SPECIES
Ca+2
    -parameters 1 2 3 4 5 x 7 8 9 10
END"""),
    ('hkf_units_unknown',
     'CALCULISTO_HKF_SPECIES: -units: unknown value "cgs" (available: '
     'si, supcrt92).',
     """\
CALCULISTO_HKF_SPECIES
    -units cgs
END"""),
    ('hkf_no_data',
     'CALCULISTO_HKF_SPECIES: Ca+2: no data (-supcrt or -parameters).',
     """\
CALCULISTO_HKF_SPECIES
Ca+2
Na+
    -supcrt Na+
END"""),
    ('hkf_data_twice',
     'CALCULISTO_HKF_SPECIES: Ca+2: data given twice (use either -supcrt '
     'or -parameters).',
     """\
CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt Ca+2
    -parameters 1 2 3 4 5 6 7 8 9 10
END"""),
    ('hkf_data_before_name',
     'CALCULISTO_HKF_PHASES: -supcrt before the name of a phase.',
     """\
CALCULISTO_HKF_PHASES
    -supcrt CALCITE
END"""),
    ('hkf_extra_after_name',
     'CALCULISTO_HKF_SPECIES: Ca+2: unexpected "2" after the name.',
     """\
CALCULISTO_HKF_SPECIES
Ca+2 2
    -supcrt Ca+2
END"""),
    ('hkf_water_supcrt_name',
     'CALCULISTO_HKF_SPECIES: H2O: -supcrt: the entry H2O takes the '
     'SUPCRT92 name H2O, not "Na+".',
     """\
CALCULISTO_HKF_SPECIES
H2O
    -supcrt Na+
END"""),
    ('hkf_water_parameter_count',
     'CALCULISTO_HKF_SPECIES: H2O: -parameters: 3 values expected (G H S '
     'of water at 25 C, 1 bar), 2 given.',
     """\
CALCULISTO_HKF_SPECIES
H2O
    -parameters -237140 -285830
END"""),

    # Errors raised when a log K is computed with HKF data (not when the data
    # are read, since the settings may change between simulations).
    ('hkf_logk_eos_phreeqc',
     'HKF data (CO3-2) require -eos iapws95 and a dielectric model based '
     'on the density of water (-dielectric iapws, sverjensky_2014, '
     'johnson_norton_1991 or uematsu_franck_1980) in '
     'CALCULISTO_WATER_MODEL.',
     """\
CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt Ca+2
CO3-2
    -supcrt CO3-2
SOLUTION 1
    Ca 1
    C 1
END"""),
    ('hkf_logk_dielectric_phreeqc',
     'HKF data (CO3-2) require -eos iapws95 and a dielectric model based '
     'on the density of water (-dielectric iapws, sverjensky_2014, '
     'johnson_norton_1991 or uematsu_franck_1980) in '
     'CALCULISTO_WATER_MODEL.',
     """\
CALCULISTO_WATER_MODEL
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
END"""),
    ('hkf_logk_charge',
     'HKF data of Fe+3 (SUPCRT92 Fe+2): charge 2, while the species has '
     'charge 3.',
     """\
CALCULISTO_WATER_MODEL
    -eos iapws95
CALCULISTO_HKF_SPECIES
Fe+2
    -supcrt Fe+2
Fe+3
    -supcrt Fe+2
SOLUTION 1
    Fe(3) 1
    pe 15
END"""),
    ('hkf_logk_composition',
     'HKF data of H4SiO4 (SUPCRT92 SiO2,aq): its composition, O2 Si1, '
     'differs from that of H4SiO4, H4 O4 Si1. The difference is 2 H2O: '
     'if the species is the same, written with other waters of '
     'hydration, add -hydration 2.',
     """\
CALCULISTO_WATER_MODEL
    -eos iapws95
CALCULISTO_HKF_SPECIES
H4SiO4
    -supcrt SiO2,aq
SOLUTION 1
    Si 1
END"""),
    ('hkf_hydration_wrong',
     'HKF data of H4SiO4 (SUPCRT92 SiO2,aq with -hydration 1): its '
     'composition, H2 O3 Si1, differs from that of H4SiO4, H4 O4 Si1. '
     'The difference is 1 H2O: if the species is the same, written with '
     'other waters of hydration, add -hydration 2.',
     """\
CALCULISTO_WATER_MODEL
    -eos iapws95
CALCULISTO_HKF_SPECIES
H4SiO4
    -supcrt SiO2,aq
    -hydration 1
SOLUTION 1
    Si 1
END"""),
    ('hkf_composition_mineral_no_hint',
     'HKF data of Gypsum (SUPCRT92 ANHYDRITE): its composition, Ca1 O4 '
     'S1, differs from that of Gypsum, Ca1 H4 O6 S1.',
     """\
CALCULISTO_WATER_MODEL
    -eos iapws95
CALCULISTO_HKF_SPECIES
Ca+2
    -supcrt Ca+2
SO4-2
    -supcrt SO4-2
CALCULISTO_HKF_PHASES
Gypsum
    -supcrt ANHYDRITE
SOLUTION 1
    Ca 1
    S(6) 1
END"""),
    ('hkf_hydration_phase',
     'CALCULISTO_HKF_PHASES: -hydration is for aqueous species (a '
     'hydrated mineral is a different phase).',
     """\
CALCULISTO_HKF_PHASES
Gypsum
    -supcrt ANHYDRITE
    -hydration 2
END"""),
    ('hkf_hydration_twice',
     'CALCULISTO_HKF_SPECIES: H4SiO4: -hydration given twice.',
     """\
CALCULISTO_HKF_SPECIES
H4SiO4
    -hydration 2
    -supcrt SiO2,aq
    -hydration 2
END"""),
    ('hkf_hydration_count',
     'CALCULISTO_HKF_SPECIES: H4SiO4: -hydration takes one number (the '
     'waters of hydration).',
     """\
CALCULISTO_HKF_SPECIES
H4SiO4
    -supcrt SiO2,aq
    -hydration 2 3
END"""),
    ('hkf_hydration_before_name',
     'CALCULISTO_HKF_SPECIES: -hydration before the name of a species.',
     """\
CALCULISTO_HKF_SPECIES
    -hydration 2
END"""),
    ('hkf_hydration_no_data',
     'CALCULISTO_HKF_SPECIES: H4SiO4: no data (-supcrt or -parameters).',
     """\
CALCULISTO_HKF_SPECIES
H4SiO4
    -hydration 2
END"""),
    ('hkf_gas_parameters_in_species',
     'CALCULISTO_HKF_SPECIES: -gas_parameters is for phases '
     '(CALCULISTO_HKF_PHASES).',
     """\
CALCULISTO_HKF_SPECIES
CO2
    -gas_parameters 1 2 3 4 5 6
END"""),
    ('hkf_gas_parameters_count',
     'CALCULISTO_HKF_PHASES: CO2(g): -gas_parameters: 6 values expected '
     '(G H S a b c, and optionally Tmax), 5 given.',
     """\
CALCULISTO_HKF_PHASES
CO2(g)
    -gas_parameters 1 2 3 4 5
END"""),
    ('activity_model_unknown',
     'CALCULISTO_ACTIVITY_MODEL: -model: unknown value "davies" '
     '(available: database, helgeson_nacl).',
     """\
CALCULISTO_ACTIVITY_MODEL
    -model davies
END"""),
    ('activity_model_without_iapws95',
     'CALCULISTO_ACTIVITY_MODEL: -model helgeson_nacl requires -eos '
     'iapws95 and a dielectric model based on the density of water '
     '(-dielectric iapws, sverjensky_2014, johnson_norton_1991 or '
     'uematsu_franck_1980) in CALCULISTO_WATER_MODEL.',
     """\
CALCULISTO_ACTIVITY_MODEL
    -model helgeson_nacl
SOLUTION 1
    Na 1
    Cl 1
END"""),
]


def main():
    # The runs change directory: absolute paths are required.
    phreeqc, source, work = (os.path.abspath(a) for a in sys.argv[1:4])
    database = os.path.join(source, 'phreeqc3', 'database', 'phreeqc.dat')
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    status = 0
    for name, expected, text in CASES:
        # Binary, so that the lines end with LF on every platform.
        with open(os.path.join(work, name), 'wb') as f:
            f.write((text + '\n').encode())
        run = subprocess.run(
            [phreeqc, name, name + '.out', database, name + '.log'],
            cwd=work, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL)
        out = os.path.join(work, name + '.out')
        if run.returncode == 0:
            print(f'ACCEPTED: {name}')
            status = 1
        elif not (os.path.exists(out)
                  and expected.encode() in open(out, 'rb').read()):
            print(f'WRONG MESSAGE: {name} (expected "{expected}", see {out})')
            status = 1
        else:
            print(f'rejected: {name}')
    return status


if __name__ == '__main__':
    sys.exit(main())
