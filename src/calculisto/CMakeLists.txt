# The calculisto extension of PHREEQC (see doc/plan.md, "Architecture").
#
# It is a separate library, so that PHREEQC's own sources keep their flags
# (but not their standard: they are compiled in C++23 too, see the top-level
# CMakeLists.txt) and its outputs stay identical when no CALCULISTO_ keyword
# is used. Its sources include Phreeqc.h, so they use the same include
# directories and compile definitions as the phreeqc target (which determine
# the layout of the Phreeqc class).

add_library (calculisto_phreeqc STATIC
    extension.cpp
    hkf_data.cpp
    hkf_logk.cpp
    read_keywords.cpp
    water.cpp
)
target_compile_features (calculisto_phreeqc PRIVATE cxx_std_23)
set_target_properties (calculisto_phreeqc PROPERTIES CXX_EXTENSIONS OFF)
phreeqc_hkf_strict (calculisto_phreeqc)
target_include_directories (calculisto_phreeqc PRIVATE
    $<TARGET_PROPERTY:phreeqc,INCLUDE_DIRECTORIES>
)
target_compile_definitions (calculisto_phreeqc PRIVATE
    $<TARGET_PROPERTY:phreeqc,COMPILE_DEFINITIONS>
    # Phreeqc.h includes <windows.h> on Windows (WIN32, which CMake defines for
    # MSVC), whose min and max macros break std::min and std::max.
    $<$<PLATFORM_ID:Windows>:NOMINMAX>
)

# The calculisto libraries hkf, iapws, h2o and root_finding (header-only, see
# the top-level CMakeLists.txt). The sources that use them (water.cpp,
# hkf_data.cpp, hkf_logk.cpp) do not include Phreeqc.h, whose pi macro clashes
# with std::numbers::pi; extension.h includes only hkf's database.hpp (data
# types).
target_link_libraries (calculisto_phreeqc PRIVATE
    calculisto::hkf calculisto::iapws calculisto::h2o calculisto::root_finding
)

# PHREEQC's sources include "calculisto/hooks.h" and call the hooks.
target_include_directories (phreeqc PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries (phreeqc PRIVATE calculisto_phreeqc)
