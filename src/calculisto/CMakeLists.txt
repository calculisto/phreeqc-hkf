# The calculisto extension of PHREEQC (see doc/plan.md, "Architecture").
#
# It is a separate library, compiled in C++26, so that PHREEQC's own sources
# keep their C++ standard and flags (cxx_std_11, set by phreeqc3/CMakeLists.txt)
# and its outputs stay identical when no CALCULISTO_ keyword is used. Its
# sources include Phreeqc.h, so they use the same include directories and
# compile definitions as the phreeqc target (which determine the layout of the
# Phreeqc class).

add_library(calculisto_phreeqc STATIC
  extension.cpp
  hkf_data.cpp
  hkf_logk.cpp
  read_keywords.cpp
  water.cpp
)
target_compile_features(calculisto_phreeqc PRIVATE cxx_std_26)
set_target_properties(calculisto_phreeqc PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(calculisto_phreeqc PRIVATE
  $<TARGET_PROPERTY:phreeqc,INCLUDE_DIRECTORIES>
)
target_compile_definitions(calculisto_phreeqc PRIVATE
  $<TARGET_PROPERTY:phreeqc,COMPILE_DEFINITIONS>
)

# The calculisto libraries (header-only, git submodules in external/) and their
# dependency Eigen (3 or later). The sources that use them (water.cpp,
# hkf_data.cpp, hkf_logk.cpp) do not include Phreeqc.h, whose pi macro clashes
# with std::numbers::pi; extension.h includes only hkf's database.hpp (data
# types).
find_package(Eigen3 REQUIRED NO_MODULE)
foreach(library array auto_diff finite_difference root_finding iapws hkf)
  target_include_directories(calculisto_phreeqc SYSTEM PRIVATE
    "${PROJECT_SOURCE_DIR}/external/calculisto/${library}/include"
  )
endforeach()
target_link_libraries(calculisto_phreeqc PRIVATE Eigen3::Eigen)

# PHREEQC's sources include "calculisto/hooks.h" and call the hooks.
target_include_directories(phreeqc PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(phreeqc PRIVATE calculisto_phreeqc)
