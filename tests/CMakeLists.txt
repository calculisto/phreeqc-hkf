# Tests of the calculisto extension (run with ctest, label "calculisto").
#
# PHREEQC's own test cases (phreeqc3/examples and phreeqc3/mytest) are run by
# its CMakeLists.txt; tools/regression/regression.sh compares their outputs
# with the original PHREEQC.

# Unit test of the extension's lifetime. It drives Phreeqc instances directly,
# so it is linked with PHREEQC's sources (without its main function).
get_target_property(phreeqc_sources phreeqc SOURCES)
get_target_property(phreeqc_source_dir phreeqc SOURCE_DIR)
list(FILTER phreeqc_sources EXCLUDE REGEX "class_main\\.cpp$")
list(TRANSFORM phreeqc_sources PREPEND "${phreeqc_source_dir}/")

add_executable(test_lifetime lifetime.cpp ${phreeqc_sources})
target_compile_features(test_lifetime PRIVATE cxx_std_26)
set_target_properties(test_lifetime PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(test_lifetime PRIVATE
  $<TARGET_PROPERTY:phreeqc,INCLUDE_DIRECTORIES>
  "${PROJECT_SOURCE_DIR}/src/calculisto"
)
target_compile_definitions(test_lifetime PRIVATE
  $<TARGET_PROPERTY:phreeqc,COMPILE_DEFINITIONS>
)
target_link_libraries(test_lifetime PRIVATE calculisto_phreeqc)

set(database "${PROJECT_SOURCE_DIR}/phreeqc3/database/phreeqc.dat")

add_test(NAME calculisto.lifetime
  COMMAND test_lifetime "${database}"
)
add_test(NAME calculisto.same_outputs
  COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/same_outputs.sh"
    $<TARGET_FILE:phreeqc> "${PROJECT_SOURCE_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/same_outputs"
)
add_test(NAME calculisto.bad_input
  COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/bad_input.sh"
    $<TARGET_FILE:phreeqc> "${PROJECT_SOURCE_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/bad_input"
)
set_tests_properties(calculisto.lifetime calculisto.same_outputs
  calculisto.bad_input PROPERTIES LABELS calculisto
)
