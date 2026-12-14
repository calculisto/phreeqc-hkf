# Generator of doc/water_comparison.md: PHREEQC's water properties compared
# with IAPWS (see compare_water.cpp). Not built by default.
#
# Like the C++ tests, it drives Phreeqc instances directly, and uses the
# PHREEQC objects compiled for them (tests/CMakeLists.txt).

add_executable (compare_water EXCLUDE_FROM_ALL
    compare_water.cpp $<TARGET_OBJECTS:phreeqc_objects>
)
target_compile_features (compare_water PRIVATE cxx_std_23)
set_target_properties (compare_water PROPERTIES CXX_EXTENSIONS OFF)
phreeqc_hkf_strict (compare_water)
target_include_directories (compare_water PRIVATE
    $<TARGET_PROPERTY:phreeqc,INCLUDE_DIRECTORIES>
    "${PROJECT_SOURCE_DIR}/src/calculisto"
)
target_compile_definitions (compare_water PRIVATE
    $<TARGET_PROPERTY:phreeqc,COMPILE_DEFINITIONS>
    # Phreeqc.h includes <windows.h> on Windows (WIN32, which CMake defines for
    # MSVC), whose min and max macros break std::min and std::max.
    $<$<PLATFORM_ID:Windows>:NOMINMAX>
)
# extension.h (through access.h) includes hkf's data types.
target_link_libraries (compare_water PRIVATE calculisto_phreeqc calculisto::hkf)
