# PhreeqcRM with the calculisto extension (option PHREEQC_HKF_PHREEQCRM): the
# library calculisto_phreeqcrm, from the sources of PhreeqcRM and IPhreeqc
# (phreeqcrm/, unchanged) and of the patched PHREEQC (phreeqc3/src), with the
# extension compiled for it (see PATCHES.md, "PhreeqcRM").
#
# PhreeqcRM's own CMakeLists.txt is not used: it lists the sources of its copy
# of PHREEQC, which is deleted. The definitions, include directories and
# sources below are those of its PhreeqcRM target (v3.9.0), without MPI,
# yaml-cpp, zlib, Fortran and Python, left out for now.

set (phreeqcrm_source_dir "${PROJECT_SOURCE_DIR}/phreeqcrm/src")

# PHREEQC's sources: those of the phreeqc executable, without its main
# function and the charts (compiled only with MULTICHART, on Windows), as in
# PhreeqcRM.
get_target_property (phreeqcrm_phreeqc_sources phreeqc SOURCES)
get_target_property (phreeqcrm_phreeqc_source_dir phreeqc SOURCE_DIR)
list (FILTER phreeqcrm_phreeqc_sources EXCLUDE REGEX
    "(class_main|ChartHandler|ChartObject|CurveObject)\\.cpp$"
)
list (TRANSFORM phreeqcrm_phreeqc_sources PREPEND
    "${phreeqcrm_phreeqc_source_dir}/"
)

# A static library, which can be linked into shared ones.
add_library (calculisto_phreeqcrm STATIC
    "${phreeqcrm_source_dir}/BMI_interface_C.cpp"
    "${phreeqcrm_source_dir}/BMI_interface_F.cpp"
    "${phreeqcrm_source_dir}/BMIPhreeqcRM.cpp"
    "${phreeqcrm_source_dir}/BMIVariant.cpp"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqc/CSelectedOutput.cpp"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqc/IPhreeqc_interface_F.cpp"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqc/IPhreeqc.cpp"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqc/IPhreeqcLib.cpp"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqc/Var.c"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqcPhast.cxx"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqcPhastLib.cpp"
    "${phreeqcrm_source_dir}/PhreeqcRM.cpp"
    "${phreeqcrm_source_dir}/RM_interface_C.cpp"
    "${phreeqcrm_source_dir}/RM_interface_F.cpp"
    "${phreeqcrm_source_dir}/VarManager.cpp"
    "${phreeqcrm_source_dir}/YAML_interface_C.cpp"
    "${phreeqcrm_source_dir}/YAML_interface_F.cpp"
    "${phreeqcrm_source_dir}/YAMLPhreeqcRM.cpp"
    ${phreeqcrm_phreeqc_sources}
)
# In the standard of the extension, as PHREEQC's sources (see the top-level
# CMakeLists.txt).
set_target_properties (calculisto_phreeqcrm PROPERTIES
    ${phreeqc_hkf_standard}
    POSITION_INDEPENDENT_CODE ON
)

# irm_dll_export.h, which PhreeqcRM's headers include. Its macro
# IRM_DLL_EXPORT is empty for a static library only where IRM_DLL_STATIC_DEFINE
# is defined, also in the users' code (otherwise, on Windows, they would
# import the functions from a DLL).
include (GenerateExportHeader)
generate_export_header (calculisto_phreeqcrm BASE_NAME IRM_DLL)
target_compile_definitions (calculisto_phreeqcrm PUBLIC IRM_DLL_STATIC_DEFINE)

target_include_directories (calculisto_phreeqcrm PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
    "$<BUILD_INTERFACE:${phreeqcrm_source_dir}>"
    "$<BUILD_INTERFACE:${phreeqcrm_source_dir}/IPhreeqcPhast>"
    "$<BUILD_INTERFACE:${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqc>"
    "$<BUILD_INTERFACE:${phreeqcrm_phreeqc_source_dir}/src>"
    "$<BUILD_INTERFACE:${phreeqcrm_phreeqc_source_dir}/src/common>"
    "$<BUILD_INTERFACE:${phreeqcrm_phreeqc_source_dir}/src/PhreeqcKeywords>"
)
target_compile_definitions (calculisto_phreeqcrm PRIVATE
    SWIG_SHARED_OBJ
    USE_PHRQ_ALLOC
    IPhreeqc_EXPORTS
    $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_DEPRECATE>
    $<$<CXX_COMPILER_ID:MSVC>:_SCL_SECURE_NO_WARNINGS>
)

# OpenMP, where the compiler supports it (not Apple clang): the cells are then
# computed by several threads (PhreeqcRM's argument nthreads), otherwise by
# one. PhreeqcRM looks for it only when it is the top-level project.
find_package (OpenMP COMPONENTS CXX)
if (OpenMP_CXX_FOUND)
    target_compile_definitions (calculisto_phreeqcrm PRIVATE USE_OPENMP)
    target_link_libraries (calculisto_phreeqcrm PUBLIC OpenMP::OpenMP_CXX)
endif ()

# The extension, compiled with PhreeqcRM's definitions (after them all, which
# set the layout of the Phreeqc class), and its objects added to the library:
# the calculisto libraries it uses are header-only, so the library depends on
# nothing else.
phreeqc_hkf_extension (calculisto_phreeqcrm_extension OBJECT
    calculisto_phreeqcrm
)
set_target_properties (calculisto_phreeqcrm_extension PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)
target_sources (calculisto_phreeqcrm PRIVATE
    $<TARGET_OBJECTS:calculisto_phreeqcrm_extension>
)

# PhreeqcRM's headers are compiled against the standard library of C++23, as
# the library (std::string and std::vector cross its interface): its users
# compile in C++23 too (with libc++, the class templates can differ between
# standards, see the top-level CMakeLists.txt).
target_compile_features (calculisto_phreeqcrm PUBLIC cxx_std_23)

# The name of the library for its users, in the build tree and installed:
# phreeqc_hkf::phreeqcrm (package phreeqc_hkf).
set_target_properties (calculisto_phreeqcrm PROPERTIES EXPORT_NAME phreeqcrm)
add_library (phreeqc_hkf::phreeqcrm ALIAS calculisto_phreeqcrm)

# The installation: the library, PhreeqcRM's public headers (as PhreeqcRM
# installs them, from phreeqc3/src for PHREEQC's) in their own directory, so
# that they don't clash with an installed PhreeqcRM, the package
# phreeqc_hkf, and PhreeqcRM's license, whose BSD terms require its notice
# with the binaries.
set (phreeqcrm_include_dir "${CMAKE_INSTALL_INCLUDEDIR}/phreeqc_hkf/phreeqcrm")
install (TARGETS calculisto_phreeqcrm
    EXPORT phreeqc_hkf_targets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    INCLUDES DESTINATION "${phreeqcrm_include_dir}"
)
install (FILES
    "${CMAKE_CURRENT_BINARY_DIR}/irm_dll_export.h"
    "${phreeqcrm_source_dir}/BMI_interface_C.h"
    "${phreeqcrm_source_dir}/BMI_interface_F.h"
    "${phreeqcrm_source_dir}/BMIVariant.h"
    "${phreeqcrm_source_dir}/bmi.hxx"
    "${phreeqcrm_source_dir}/BMIPhreeqcRM.h"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqc/IPhreeqc.h"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqc/IPhreeqc.hpp"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqc/IPhreeqcCallbacks.h"
    "${phreeqcrm_phreeqc_source_dir}/src/common/Parser.h"
    "${phreeqcrm_phreeqc_source_dir}/src/common/PHRQ_base.h"
    "${phreeqcrm_phreeqc_source_dir}/src/common/PHRQ_exports.h"
    "${phreeqcrm_phreeqc_source_dir}/src/common/PHRQ_io.h"
    "${phreeqcrm_phreeqc_source_dir}/src/common/phrqtype.h"
    "${phreeqcrm_phreeqc_source_dir}/src/NameDouble.h"
    "${phreeqcrm_phreeqc_source_dir}/src/PhreeqcKeywords/Keywords.h"
    "${phreeqcrm_phreeqc_source_dir}/src/StorageBin.h"
    "${phreeqcrm_phreeqc_source_dir}/src/System.h"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqc/Var.h"
    "${phreeqcrm_source_dir}/IPhreeqcPhast/IPhreeqcPhast.h"
    "${phreeqcrm_source_dir}/IrmResult.h"
    "${phreeqcrm_source_dir}/PhreeqcRM.h"
    "${phreeqcrm_source_dir}/RM_interface_C.h"
    "${phreeqcrm_source_dir}/RMVARS.h"
    "${phreeqcrm_source_dir}/VarManager.h"
    "${phreeqcrm_source_dir}/YAML_interface_C.h"
    "${phreeqcrm_source_dir}/YAML_interface_F.h"
    "${phreeqcrm_source_dir}/YAMLPhreeqcRM.h"
    DESTINATION "${phreeqcrm_include_dir}"
)
install (FILES "${PROJECT_SOURCE_DIR}/phreeqcrm/LICENSE"
    DESTINATION "${CMAKE_INSTALL_DOCDIR}"
    RENAME PhreeqcRM_LICENSE
)

# The package, with OpenMP as a dependency where the library uses it.
set (phreeqc_hkf_package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/phreeqc_hkf")
install (EXPORT phreeqc_hkf_targets
    FILE phreeqc_hkf_targets.cmake
    NAMESPACE phreeqc_hkf::
    DESTINATION "${phreeqc_hkf_package_dir}"
)
set (phreeqc_hkf_uses_openmp ${OpenMP_CXX_FOUND})
include (CMakePackageConfigHelpers)
configure_package_config_file (
    "${PROJECT_SOURCE_DIR}/cmake/phreeqc_hkfConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/phreeqc_hkfConfig.cmake"
    INSTALL_DESTINATION "${phreeqc_hkf_package_dir}"
)
# While the version is 0.x, a new minor version is incompatible.
write_basic_package_version_file (
    "${CMAKE_CURRENT_BINARY_DIR}/phreeqc_hkfConfigVersion.cmake"
    COMPATIBILITY SameMinorVersion
)
install (FILES
    "${CMAKE_CURRENT_BINARY_DIR}/phreeqc_hkfConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/phreeqc_hkfConfigVersion.cmake"
    DESTINATION "${phreeqc_hkf_package_dir}"
)
