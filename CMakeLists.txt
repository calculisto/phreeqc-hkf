cmake_minimum_required(VERSION 3.16)

project(phreeqc_hkf LANGUAGES C CXX)

# A fixed default configuration: the regression check compares outputs byte for
# byte, which requires identical build settings for the reference and the
# current builds.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

enable_testing()

# Compilation database (compile_commands.json in the build directory), for
# editors and language servers; see doc/documentation.md.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# PHREEQC, built with its own (unmodified) CMakeLists.txt: the phreeqc executable,
# the databases, and the examples and mytest test cases.
add_subdirectory(phreeqc3)

# The calculisto extension, linked into the phreeqc executable.
add_subdirectory(src/calculisto)

# Tests of the extension (ctest -L calculisto).
add_subdirectory(tests)

# Generator of doc/water_comparison.md (not built by default).
add_subdirectory(tools/water_comparison)

# The examples (examples/README.md): runs them with each model and regenerates
# their figures and tables (requires gnuplot and Python 3). Not built by
# default.
add_custom_target(examples
  COMMAND "${PROJECT_SOURCE_DIR}/examples/run.sh" $<TARGET_FILE:phreeqc>
    "${CMAKE_BINARY_DIR}/examples"
  DEPENDS phreeqc
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
  USES_TERMINAL
)

# The tutorials (tutorials/README.md): runs them and regenerates their tables
# (requires Python 3). Not built by default.
add_custom_target(tutorials
  COMMAND "${PROJECT_SOURCE_DIR}/tutorials/run.sh" $<TARGET_FILE:phreeqc>
    "${CMAKE_BINARY_DIR}/tutorials"
  DEPENDS phreeqc
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
  USES_TERMINAL
)
