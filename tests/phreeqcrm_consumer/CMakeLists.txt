# A user of the installed library phreeqc_hkf::phreeqcrm, built by the test
# calculisto.install_phreeqcrm (tests/install_phreeqcrm.py): the driver
# tests/phreeqcrm_run.cpp, built against the installed package.
#
# The test configures it with the settings of the project's build (compilers,
# flags, runtime library; tests/CMakeLists.txt), and with the project's test
# mode where the library was built in it (the sanitizers' flags must be the
# same: cmake/strict.cmake, given as phreeqc_hkf_strict_module).

cmake_minimum_required (VERSION 3.25)

project (phreeqcrm_consumer LANGUAGES CXX)

if (DEFINED phreeqc_hkf_strict_module)
    include ("${phreeqc_hkf_strict_module}")
endif ()

find_package (phreeqc_hkf 0.3 REQUIRED)

add_executable (phreeqcrm_run
    "${CMAKE_CURRENT_SOURCE_DIR}/../phreeqcrm_run.cpp"
)
target_link_libraries (phreeqcrm_run PRIVATE phreeqc_hkf::phreeqcrm)
