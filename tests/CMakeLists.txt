# Tests of the calculisto extension (run with ctest, label "calculisto").
#
# PHREEQC's own test cases (phreeqc3/examples and phreeqc3/mytest) are run by
# its CMakeLists.txt; tools/regression/regression.sh compares their outputs
# with the original PHREEQC.

# The C++ tests drive Phreeqc instances directly: they are linked with
# PHREEQC's sources (without its main function), compiled once for all of them.
get_target_property (phreeqc_sources phreeqc SOURCES)
get_target_property (phreeqc_source_dir phreeqc SOURCE_DIR)
list (FILTER phreeqc_sources EXCLUDE REGEX "class_main\\.cpp$")
list (TRANSFORM phreeqc_sources PREPEND "${phreeqc_source_dir}/")
add_library (phreeqc_objects OBJECT ${phreeqc_sources})
target_include_directories (phreeqc_objects PRIVATE
    $<TARGET_PROPERTY:phreeqc,INCLUDE_DIRECTORIES>
)
target_compile_definitions (phreeqc_objects PRIVATE
    $<TARGET_PROPERTY:phreeqc,COMPILE_DEFINITIONS>
)
# In the same standard as the phreeqc target (see the top-level
# CMakeLists.txt).
set_target_properties (phreeqc_objects PROPERTIES ${phreeqc_hkf_standard})

foreach (test lifetime water hkf_input hkf_logk hkf_volumes activity)
    add_executable (test_${test} ${test}.cpp $<TARGET_OBJECTS:phreeqc_objects>)
    target_compile_features (test_${test} PRIVATE cxx_std_23)
    set_target_properties (test_${test} PROPERTIES CXX_EXTENSIONS OFF)
    phreeqc_hkf_strict (test_${test})
    target_include_directories (test_${test} PRIVATE
        $<TARGET_PROPERTY:phreeqc,INCLUDE_DIRECTORIES>
        "${PROJECT_SOURCE_DIR}/src/calculisto"
    )
    target_compile_definitions (test_${test} PRIVATE
        $<TARGET_PROPERTY:phreeqc,COMPILE_DEFINITIONS>
        # Phreeqc.h includes <windows.h> on Windows (WIN32, which CMake
        # defines for MSVC), whose min and max macros break std::min and
        # std::max.
        $<$<PLATFORM_ID:Windows>:NOMINMAX>
    )
    # extension.h (through access.h) includes hkf's data types; test_water
    # checks the saturation pressure of solutions with iapws.
    target_link_libraries (test_${test} PRIVATE
        calculisto_phreeqc calculisto::hkf calculisto::iapws
    )
endforeach ()

set (database "${PROJECT_SOURCE_DIR}/phreeqc3/database/phreeqc.dat")

add_test (NAME calculisto.lifetime
    COMMAND test_lifetime "${database}"
)
add_test (NAME calculisto.water
    COMMAND test_water "${PROJECT_SOURCE_DIR}/phreeqc3/database"
)
add_test (NAME calculisto.hkf_input
    COMMAND test_hkf_input "${database}"
)
add_test (NAME calculisto.hkf_logk
    COMMAND test_hkf_logk "${database}"
)
add_test (NAME calculisto.hkf_volumes
    COMMAND test_hkf_volumes "${PROJECT_SOURCE_DIR}/phreeqc3/database"
)
add_test (NAME calculisto.activity
    COMMAND test_activity "${PROJECT_SOURCE_DIR}/phreeqc3/database"
        "${PROJECT_SOURCE_DIR}/database/hkf.dat"
)
set_tests_properties (calculisto.lifetime calculisto.water
    calculisto.hkf_input calculisto.hkf_logk calculisto.hkf_volumes
    calculisto.activity
    PROPERTIES LABELS calculisto
)

# The tests that run the phreeqc executable, and those of the databases
# converted by the Python tools, are in Python.
find_package (Python3 COMPONENTS Interpreter)
if (Python3_FOUND)
    add_test (NAME calculisto.same_outputs
        COMMAND Python3::Interpreter -I -B
            "${CMAKE_CURRENT_SOURCE_DIR}/same_outputs.py"
            $<TARGET_FILE:phreeqc> "${PROJECT_SOURCE_DIR}"
            "${CMAKE_CURRENT_BINARY_DIR}/same_outputs"
    )
    add_test (NAME calculisto.bad_input
        COMMAND Python3::Interpreter -I -B
            "${CMAKE_CURRENT_SOURCE_DIR}/bad_input.py"
            $<TARGET_FILE:phreeqc> "${PROJECT_SOURCE_DIR}"
            "${CMAKE_CURRENT_BINARY_DIR}/bad_input"
    )
    # The installation (see the end of the top-level CMakeLists.txt).
    add_test (NAME calculisto.install
        COMMAND Python3::Interpreter -I -B
            "${CMAKE_CURRENT_SOURCE_DIR}/install.py"
            "${CMAKE_COMMAND}" "${PROJECT_BINARY_DIR}" $<CONFIG>
            "${CMAKE_INSTALL_BINDIR}"
            "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}/database"
            $<TARGET_FILE:phreeqc> "${PROJECT_SOURCE_DIR}"
            "${CMAKE_CURRENT_BINARY_DIR}/install"
    )
    # The log K of database/hkf.dat against SUPCRT92's.
    add_test (NAME calculisto.hkf_dat
        COMMAND Python3::Interpreter -I -B
            "${CMAKE_CURRENT_SOURCE_DIR}/hkf_dat.py"
            $<TARGET_FILE:phreeqc> "${PROJECT_SOURCE_DIR}"
            "${CMAKE_CURRENT_BINARY_DIR}/hkf_dat"
    )
    set_tests_properties (calculisto.same_outputs calculisto.bad_input
        calculisto.install calculisto.hkf_dat
        PROPERTIES LABELS calculisto)
else ()
    message (WARNING "Python 3 not found: the tests calculisto.same_outputs,
        calculisto.bad_input, calculisto.install, calculisto.hkf_dat,
        calculisto.phreeqcrm and calculisto.install_phreeqcrm (with
        PHREEQC_HKF_PHREEQCRM) are not run.")
endif ()

# PhreeqcRM (option PHREEQC_HKF_PHREEQCRM, cmake/phreeqcrm.cmake): a database
# loaded again (phreeqcrm_lifetime.cpp); the driver phreeqcrm_run.cpp, against
# the phreeqc executable (phreeqcrm.py); the installation of the library.
if (PHREEQC_HKF_PHREEQCRM)
    foreach (test phreeqcrm_run phreeqcrm_lifetime)
        add_executable (test_${test} ${test}.cpp)
        phreeqc_hkf_strict (test_${test})
        target_link_libraries (test_${test} PRIVATE phreeqc_hkf::phreeqcrm)
    endforeach ()
    add_test (NAME calculisto.phreeqcrm_lifetime
        COMMAND test_phreeqcrm_lifetime
            "${PROJECT_SOURCE_DIR}/database/hkf.dat" "${database}"
            "${CMAKE_CURRENT_SOURCE_DIR}/phreeqcrm_input.pqi"
    )
    set_tests_properties (calculisto.phreeqcrm_lifetime
        PROPERTIES LABELS calculisto
    )

    # The settings of this build, as an initial cache for the project that
    # uses the installed library (tests/phreeqcrm_consumer): the same
    # compiler (chosen by the generator with Visual Studio), flags, runtime
    # library and configuration, and the test mode.
    set (cache "")
    set (variables CMAKE_CXX_FLAGS CMAKE_EXE_LINKER_FLAGS
        CMAKE_MSVC_RUNTIME_LIBRARY CMAKE_BUILD_TYPE
    )
    foreach (config IN ITEMS DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
        list (APPEND variables CMAKE_CXX_FLAGS_${config}
            CMAKE_EXE_LINKER_FLAGS_${config}
        )
    endforeach ()
    if (NOT CMAKE_GENERATOR MATCHES "^Visual Studio")
        list (APPEND variables CMAKE_CXX_COMPILER)
    endif ()
    foreach (variable IN LISTS variables)
        if (DEFINED ${variable})
            string (APPEND cache
                "set (${variable} [==[${${variable}}]==] CACHE STRING \"\")\n"
            )
        endif ()
    endforeach ()
    if (PHREEQC_HKF_STRICT)
        string (APPEND cache
            "set (PHREEQC_HKF_STRICT ON CACHE BOOL \"\")\n"
            "set (phreeqc_hkf_strict_module "
            "[==[${PROJECT_SOURCE_DIR}/cmake/strict.cmake]==] "
            "CACHE FILEPATH \"\")\n"
        )
    endif ()
    set (consumer_cache "${CMAKE_CURRENT_BINARY_DIR}/phreeqcrm_consumer.cmake")
    file (WRITE "${consumer_cache}" "${cache}")

    if (Python3_FOUND)
        add_test (NAME calculisto.phreeqcrm
            COMMAND Python3::Interpreter -I -B
                "${CMAKE_CURRENT_SOURCE_DIR}/phreeqcrm.py"
                $<TARGET_FILE:phreeqc> $<TARGET_FILE:test_phreeqcrm_run>
                "${PROJECT_SOURCE_DIR}"
                "${CMAKE_CURRENT_BINARY_DIR}/phreeqcrm"
        )
        add_test (NAME calculisto.install_phreeqcrm
            COMMAND Python3::Interpreter -I -B
                "${CMAKE_CURRENT_SOURCE_DIR}/install_phreeqcrm.py"
                "${CMAKE_COMMAND}" "${PROJECT_BINARY_DIR}" $<CONFIG>
                "${CMAKE_GENERATOR}" "${CMAKE_GENERATOR_TOOLSET}"
                "${CMAKE_GENERATOR_PLATFORM}" "${consumer_cache}"
                "${CMAKE_INSTALL_LIBDIR}" "${CMAKE_INSTALL_INCLUDEDIR}"
                "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}/database"
                "${CMAKE_INSTALL_DOCDIR}"
                $<TARGET_FILE:test_phreeqcrm_run> "${PROJECT_SOURCE_DIR}"
                "${CMAKE_CURRENT_BINARY_DIR}/install_phreeqcrm"
        )
        set_tests_properties (calculisto.phreeqcrm
            calculisto.install_phreeqcrm
            PROPERTIES LABELS calculisto
        )
    endif ()
endif ()

# The test mode (cmake/strict.cmake): the environment of the sanitizers, for
# every test of this directory (and the phreeqc executable they run).
if (PHREEQC_HKF_STRICT)
    get_property (calculisto_tests DIRECTORY PROPERTY TESTS)
    # PHREEQC 3.9.0 leaks when a Phreeqc instance is copied (see
    # lsan_suppressions.txt): the leak sanitizer (Linux) ignores these leaks.
    set (suppressions "${CMAKE_CURRENT_SOURCE_DIR}/lsan_suppressions.txt")
    set_property (TEST ${calculisto_tests} APPEND PROPERTY ENVIRONMENT
        "LSAN_OPTIONS=suppressions=${suppressions}"
    )
    # On Windows, the address sanitizer's DLL.
    if (phreeqc_hkf_asan_directory)
        set_property (TEST ${calculisto_tests} PROPERTY ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:${phreeqc_hkf_asan_directory}"
        )
    endif ()
endif ()
