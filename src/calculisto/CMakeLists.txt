# The calculisto extension of PHREEQC (see doc/plan.md, "Architecture").
#
# It is a separate library, so that PHREEQC's own sources keep their flags
# (but not their standard: they are compiled in C++23 too, see the top-level
# CMakeLists.txt) and its outputs stay identical when no CALCULISTO_ keyword
# is used. Its sources include Phreeqc.h, so they use the same include
# directories and compile definitions as the target that contains PHREEQC,
# its host (they determine the layout of the Phreeqc class): the extension is
# compiled once per host, the phreeqc executable here, and PhreeqcRM
# (cmake/phreeqcrm.cmake).

# The library name, of the given type (STATIC, OBJECT), for the host target.
function (phreeqc_hkf_extension name type host)
    set (directory "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    add_library (${name} ${type}
        "${directory}/extension.cpp"
        "${directory}/hkf_data.cpp"
        "${directory}/hkf_logk.cpp"
        "${directory}/read_keywords.cpp"
        "${directory}/water.cpp"
    )
    target_compile_features (${name} PRIVATE cxx_std_23)
    set_target_properties (${name} PROPERTIES CXX_EXTENSIONS OFF)
    phreeqc_hkf_strict (${name})
    target_include_directories (${name} PRIVATE
        $<TARGET_PROPERTY:${host},INCLUDE_DIRECTORIES>
    )
    target_compile_definitions (${name} PRIVATE
        $<TARGET_PROPERTY:${host},COMPILE_DEFINITIONS>
        # Phreeqc.h includes <windows.h> on Windows (WIN32, which CMake
        # defines for MSVC), whose min and max macros break std::min and
        # std::max.
        $<$<PLATFORM_ID:Windows>:NOMINMAX>
    )

    # The calculisto libraries hkf, iapws, h2o and root_finding (header-only,
    # see the top-level CMakeLists.txt). The sources that use them (water.cpp,
    # hkf_data.cpp, hkf_logk.cpp) do not include Phreeqc.h, whose pi macro
    # clashes with std::numbers::pi; extension.h includes only hkf's
    # database.hpp (data types).
    target_link_libraries (${name} PRIVATE
        calculisto::hkf calculisto::iapws calculisto::h2o
        calculisto::root_finding
    )

    # PHREEQC's sources include "calculisto/hooks.h" and call the hooks.
    target_include_directories (${host} PRIVATE "${PROJECT_SOURCE_DIR}/src")
endfunction ()

phreeqc_hkf_extension (calculisto_phreeqc STATIC phreeqc)
target_link_libraries (phreeqc PRIVATE calculisto_phreeqc)
