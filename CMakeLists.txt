cmake_minimum_required(VERSION 3.16)

project(phreeqc_hkf LANGUAGES C CXX)

# A fixed default configuration: the regression check compares outputs byte for
# byte, which requires identical build settings for the reference and the
# current builds.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

enable_testing()

# PHREEQC, built with its own (unmodified) CMakeLists.txt: the phreeqc executable,
# the databases, and the examples and mytest test cases.
add_subdirectory(phreeqc3)
