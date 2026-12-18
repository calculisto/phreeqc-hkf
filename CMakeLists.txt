cmake_minimum_required (VERSION 3.25)

project (phreeqc_hkf
    VERSION 0.3.0
    LANGUAGES C CXX
)

# A fixed default configuration: the regression check compares outputs byte for
# byte, which requires identical build settings for the reference and the
# current builds.
if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set (CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif ()

enable_testing ()

# The installation directories (CMAKE_INSTALL_BINDIR, ...), used by the
# installation (at the end of this file) and its test.
include (GNUInstallDirs)

# The test mode (option PHREEQC_HKF_STRICT): sanitizers, and warnings as
# errors for our code. Before PHREEQC, whose sources are also sanitized.
include (cmake/strict.cmake)

# The calculisto libraries used by the extension, its tests and tools: the
# installed ones if their versions are compatible, otherwise downloaded. hkf
# brings iapws and h2o, which bring root_finding: the extension also uses them
# directly (the properties of water, the dielectric constants, and the
# saturation pressure of a solution). They bring their own dependencies
# (array, automatic_differentiation). Their headers are system headers, so
# that the warning flags apply to our code only. To use a local copy,
# configure with -DFETCHCONTENT_SOURCE_DIR_CALCULISTO_HKF=<path> (or _IAPWS,
# _H2O, _ROOT_FINDING).
include (FetchContent)
FetchContent_Declare (calculisto_root_finding
    GIT_REPOSITORY https://github.com/calculisto/root_finding.git
    GIT_TAG        0.2.0
    GIT_SHALLOW    TRUE
    SYSTEM
    FIND_PACKAGE_ARGS 0.2
)
FetchContent_Declare (calculisto_iapws
    GIT_REPOSITORY https://github.com/calculisto/iapws.git
    GIT_TAG        0.2.0
    GIT_SHALLOW    TRUE
    SYSTEM
    FIND_PACKAGE_ARGS 0.2
)
FetchContent_Declare (calculisto_h2o
    GIT_REPOSITORY https://github.com/calculisto/h2o.git
    GIT_TAG        0.1.0
    GIT_SHALLOW    TRUE
    SYSTEM
    FIND_PACKAGE_ARGS 0.1
)
FetchContent_Declare (calculisto_hkf
    GIT_REPOSITORY https://github.com/calculisto/hkf.git
    GIT_TAG        0.2.0
    GIT_SHALLOW    TRUE
    SYSTEM
    FIND_PACKAGE_ARGS 0.2
)
FetchContent_MakeAvailable (calculisto_root_finding calculisto_iapws
    calculisto_h2o calculisto_hkf
)

# PHREEQC, built with its own (unmodified) CMakeLists.txt: the phreeqc
# executable, the databases, and the examples and mytest test cases. Its
# installation rules are left out (EXCLUDE_FROM_ALL), as they install files
# that the repository doesn't have (doc/NOTICE, README, RELEASE, phreeqc3.chm,
# made for PHREEQC's release archives): the installation is defined below.
# The executable is still built by default.
add_subdirectory (phreeqc3 EXCLUDE_FROM_ALL)
set_target_properties (phreeqc PROPERTIES EXCLUDE_FROM_ALL FALSE)

# PHREEQC's sources are compiled in the standard of the extension, C++23
# (their CMakeLists.txt asks for C++11 at least, so they got the compiler's
# default, C++17), and so is the tests' copy of them (tests/CMakeLists.txt):
# translation units compiled in different standards break the one
# definition rule with libc++ (23), whose class templates can differ between
# C++17 and C++20 under the same name, and the stack is then corrupted.
set (phreeqc_hkf_standard CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
set_target_properties (phreeqc PROPERTIES ${phreeqc_hkf_standard})

# The calculisto extension, linked into the phreeqc executable.
add_subdirectory (src/calculisto)

# PhreeqcRM with the extension (cmake/phreeqcrm.cmake). Off by default.
option (PHREEQC_HKF_PHREEQCRM "Build PhreeqcRM with the extension" OFF)
if (PHREEQC_HKF_PHREEQCRM)
    include (cmake/phreeqcrm.cmake)
endif ()

# Tests of the extension (ctest -L calculisto).
add_subdirectory (tests)

# Generator of doc/water_comparison.md (not built by default).
add_subdirectory (tools/water_comparison)

# The private part (private/, not in git), where it is present: the tools
# that read the source databases, and their tests.
if (EXISTS "${PROJECT_SOURCE_DIR}/private/CMakeLists.txt")
    add_subdirectory (private)
endif ()

# The examples (examples/README.md): runs them with each model and regenerates
# their figures and tables (requires Python 3 and matplotlib). Not built by
# default.
find_package (Python3 COMPONENTS Interpreter)
if (Python3_FOUND)
    add_custom_target (examples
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
    add_custom_target (tutorials
        COMMAND Python3::Interpreter -I -B
            "${PROJECT_SOURCE_DIR}/tutorials/run.py" $<TARGET_FILE:phreeqc>
            "${CMAKE_BINARY_DIR}/tutorials"
        DEPENDS phreeqc
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        USES_TERMINAL
    )
endif ()

# The installation: the phreeqc executable, PHREEQC's databases with
# database/hkf.dat and database/thermoddem.dat, and PHREEQC's notice. The
# calculisto libraries are not installed: they are compiled into the
# executable.
install (TARGETS phreeqc)
file (GLOB phreeqc_databases "${PROJECT_SOURCE_DIR}/phreeqc3/database/*.dat")
install (FILES ${phreeqc_databases} "${PROJECT_SOURCE_DIR}/database/hkf.dat"
    "${PROJECT_SOURCE_DIR}/database/thermoddem.dat"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}/database"
)
install (FILES "${PROJECT_SOURCE_DIR}/phreeqc3/doc/NOTICE.TXT"
    DESTINATION "${CMAKE_INSTALL_DOCDIR}"
)
