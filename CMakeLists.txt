cmake_minimum_required(VERSION 3.25)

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

# The calculisto libraries used by the extension, its tests and tools: the
# installed ones if their versions are compatible, otherwise downloaded. hkf
# brings iapws, which the extension also uses directly; both bring their own
# dependencies (array, root_finding, automatic_differentiation). Their headers
# are system headers, so that the warning flags apply to our code only. To use
# a local copy, configure with -DFETCHCONTENT_SOURCE_DIR_CALCULISTO_HKF=<path>
# (or _IAPWS).
include(FetchContent)
FetchContent_Declare(calculisto_iapws
  GIT_REPOSITORY https://github.com/calculisto/iapws.git
  GIT_TAG        0.1.0
  GIT_SHALLOW    TRUE
  SYSTEM
  FIND_PACKAGE_ARGS 0.1
)
FetchContent_Declare(calculisto_hkf
  GIT_REPOSITORY https://github.com/calculisto/hkf.git
  GIT_TAG        0.1.0
  GIT_SHALLOW    TRUE
  SYSTEM
  FIND_PACKAGE_ARGS 0.1
)
FetchContent_MakeAvailable(calculisto_iapws calculisto_hkf)

# PHREEQC, built with its own (unmodified) CMakeLists.txt: the phreeqc executable,
# the databases, and the examples and mytest test cases.
add_subdirectory(phreeqc3)

# The calculisto extension, linked into the phreeqc executable.
add_subdirectory(src/calculisto)

# Tests of the extension (ctest -L calculisto).
add_subdirectory(tests)

# Generator of doc/water_comparison.md (not built by default).
add_subdirectory(tools/water_comparison)

# hkf25, used by the report of the Thermoddem database (not built by default).
add_subdirectory(tools/thermoddem)

# The examples (examples/README.md): runs them with each model and regenerates
# their figures and tables (requires Python 3 and matplotlib). Not built by
# default.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_custom_target(examples
    COMMAND Python3::Interpreter -I -B
      "${PROJECT_SOURCE_DIR}/examples/run.py" $<TARGET_FILE:phreeqc>
      "${CMAKE_BINARY_DIR}/examples"
    DEPENDS phreeqc
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    USES_TERMINAL
  )

  # The tutorials (tutorials/README.md): runs them and regenerates their
  # tables and figures (requires Python 3 and matplotlib). Not built by
  # default.
  add_custom_target(tutorials
    COMMAND Python3::Interpreter -I -B
      "${PROJECT_SOURCE_DIR}/tutorials/run.py" $<TARGET_FILE:phreeqc>
      "${CMAKE_BINARY_DIR}/tutorials"
    DEPENDS phreeqc
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    USES_TERMINAL
  )
endif()
