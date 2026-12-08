# hkf25: the volumes and heat capacities of Thermoddem's aqueous species at
# 25 C, 1 bar, computed with hkf, for the report doc/thermoddem_fixme.md
# (tools/thermoddem/Makefile builds it). Not built by default.

add_executable(hkf25 EXCLUDE_FROM_ALL hkf25.cpp)
target_compile_features(hkf25 PRIVATE cxx_std_23)
set_target_properties(hkf25 PROPERTIES CXX_EXTENSIONS OFF)
phreeqc_hkf_strict(hkf25)
target_link_libraries(hkf25 PRIVATE calculisto::hkf)
