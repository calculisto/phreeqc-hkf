# Tests of the calculisto extension (run with ctest, label "calculisto").
#
# PHREEQC's own test cases (phreeqc3/examples and phreeqc3/mytest) are run by
# its CMakeLists.txt; tools/regression/regression.sh compares their outputs
# with the original PHREEQC.

# The C++ tests drive Phreeqc instances directly: they are linked with
# PHREEQC's sources (without its main function), compiled once for all of them.
get_target_property(phreeqc_sources phreeqc SOURCES)
get_target_property(phreeqc_source_dir phreeqc SOURCE_DIR)
list(FILTER phreeqc_sources EXCLUDE REGEX "class_main\\.cpp$")
list(TRANSFORM phreeqc_sources PREPEND "${phreeqc_source_dir}/")
add_library(phreeqc_objects OBJECT ${phreeqc_sources})
target_include_directories(phreeqc_objects PRIVATE
  $<TARGET_PROPERTY:phreeqc,INCLUDE_DIRECTORIES>
)
target_compile_definitions(phreeqc_objects PRIVATE
  $<TARGET_PROPERTY:phreeqc,COMPILE_DEFINITIONS>
)
# In the same standard as the phreeqc target (see the top-level
# CMakeLists.txt).
set_target_properties(phreeqc_objects PROPERTIES ${phreeqc_hkf_standard})

foreach(test lifetime water hkf_input hkf_logk hkf_volumes activity)
  add_executable(test_${test} ${test}.cpp $<TARGET_OBJECTS:phreeqc_objects>)
  target_compile_features(test_${test} PRIVATE cxx_std_23)
  set_target_properties(test_${test} PROPERTIES CXX_EXTENSIONS OFF)
  phreeqc_hkf_strict(test_${test})
  target_include_directories(test_${test} PRIVATE
    $<TARGET_PROPERTY:phreeqc,INCLUDE_DIRECTORIES>
    "${PROJECT_SOURCE_DIR}/src/calculisto"
  )
  target_compile_definitions(test_${test} PRIVATE
    $<TARGET_PROPERTY:phreeqc,COMPILE_DEFINITIONS>
    # Phreeqc.h includes <windows.h> on Windows (WIN32, which CMake defines for
    # MSVC), whose min and max macros break std::min and std::max.
    $<$<PLATFORM_ID:Windows>:NOMINMAX>
  )
  # extension.h (through access.h) includes hkf's data types.
  target_link_libraries(test_${test} PRIVATE
    calculisto_phreeqc calculisto::hkf
  )
endforeach()

set(database "${PROJECT_SOURCE_DIR}/phreeqc3/database/phreeqc.dat")

add_test(NAME calculisto.lifetime
  COMMAND test_lifetime "${database}"
)
add_test(NAME calculisto.water
  COMMAND test_water "${PROJECT_SOURCE_DIR}/phreeqc3/database"
)
add_test(NAME calculisto.hkf_input
  COMMAND test_hkf_input "${database}"
)
add_test(NAME calculisto.hkf_logk
  COMMAND test_hkf_logk "${database}"
)
add_test(NAME calculisto.hkf_volumes
  COMMAND test_hkf_volumes "${PROJECT_SOURCE_DIR}/phreeqc3/database"
)
add_test(NAME calculisto.activity
  COMMAND test_activity "${PROJECT_SOURCE_DIR}/phreeqc3/database"
    "${PROJECT_SOURCE_DIR}/database/hkf.dat"
)
set_tests_properties(calculisto.lifetime calculisto.water
  calculisto.hkf_input calculisto.hkf_logk calculisto.hkf_volumes
  calculisto.activity
  PROPERTIES LABELS calculisto
)

# The tests that run the phreeqc executable, and those of the databases
# converted by the Python tools, are in Python.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_test(NAME calculisto.same_outputs
    COMMAND Python3::Interpreter -I -B
      "${CMAKE_CURRENT_SOURCE_DIR}/same_outputs.py"
      $<TARGET_FILE:phreeqc> "${PROJECT_SOURCE_DIR}"
      "${CMAKE_CURRENT_BINARY_DIR}/same_outputs"
  )
  add_test(NAME calculisto.bad_input
    COMMAND Python3::Interpreter -I -B
      "${CMAKE_CURRENT_SOURCE_DIR}/bad_input.py"
      $<TARGET_FILE:phreeqc> "${PROJECT_SOURCE_DIR}"
      "${CMAKE_CURRENT_BINARY_DIR}/bad_input"
  )
  # The installation (see the end of the top-level CMakeLists.txt).
  add_test(NAME calculisto.install
    COMMAND Python3::Interpreter -I -B
      "${CMAKE_CURRENT_SOURCE_DIR}/install.py"
      "${CMAKE_COMMAND}" "${PROJECT_BINARY_DIR}" $<CONFIG>
      "${CMAKE_INSTALL_BINDIR}"
      "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}/database"
      $<TARGET_FILE:phreeqc> "${PROJECT_SOURCE_DIR}"
      "${CMAKE_CURRENT_BINARY_DIR}/install"
  )
  # The log K of database/hkf.dat against SUPCRT92's.
  add_test(NAME calculisto.hkf_dat
    COMMAND Python3::Interpreter -I -B
      "${CMAKE_CURRENT_SOURCE_DIR}/hkf_dat.py"
      $<TARGET_FILE:phreeqc> "${PROJECT_SOURCE_DIR}"
      "${CMAKE_CURRENT_BINARY_DIR}/hkf_dat"
  )
  set_tests_properties(calculisto.same_outputs calculisto.bad_input
    calculisto.install calculisto.hkf_dat
    PROPERTIES LABELS calculisto)
  # Private tests, not in git (.gitignore), where they are present; skipped
  # (exit code 77) without the private source databases.
  foreach(name IN ITEMS hkf_dat_sources thermoddem)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${name}.py")
      add_test(NAME calculisto.${name}
        COMMAND Python3::Interpreter -I -B
          "${CMAKE_CURRENT_SOURCE_DIR}/${name}.py"
          $<TARGET_FILE:phreeqc> "${PROJECT_SOURCE_DIR}"
          "${CMAKE_CURRENT_BINARY_DIR}/${name}"
      )
      set_tests_properties(calculisto.${name}
        PROPERTIES LABELS calculisto SKIP_RETURN_CODE 77)
    endif()
  endforeach()
else()
  message(WARNING "Python 3 not found: the tests calculisto.same_outputs,
    calculisto.bad_input, calculisto.install and calculisto.hkf_dat are not
    run.")
endif()

# The test mode (cmake/strict.cmake): the environment of the sanitizers, for
# every test of this directory (and the phreeqc executable they run).
if(PHREEQC_HKF_STRICT)
  get_property(calculisto_tests DIRECTORY PROPERTY TESTS)
  # PHREEQC 3.9.0 leaks when a Phreeqc instance is copied (see
  # lsan_suppressions.txt): the leak sanitizer (Linux) ignores these leaks.
  set(suppressions "${CMAKE_CURRENT_SOURCE_DIR}/lsan_suppressions.txt")
  set_property(TEST ${calculisto_tests} APPEND PROPERTY ENVIRONMENT
    "LSAN_OPTIONS=suppressions=${suppressions}"
  )
  # On Windows, the address sanitizer's DLL.
  if(phreeqc_hkf_asan_directory)
    set_property(TEST ${calculisto_tests} PROPERTY ENVIRONMENT_MODIFICATION
      "PATH=path_list_prepend:${phreeqc_hkf_asan_directory}"
    )
  endif()
endif()
