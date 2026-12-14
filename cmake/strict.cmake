# The test mode, which the presets select (CMakePresets.json): the address
# and undefined behavior sanitizers for everything, PHREEQC's sources
# included, since the extension runs inside PHREEQC (only the address
# sanitizer on Windows, which has no undefined behavior sanitizer with MSVC,
# and a limited one with clang-cl); and warnings as errors for our code only
# (the extension, its tests and tools), with phreeqc_hkf_strict (target).
# PHREEQC's own sources keep their flags: they have thousands of warnings.
#
# Off by default: the executable for use is built without the sanitizers.
# On Windows, the test mode needs the debug flags of the msvc and clang-cl
# presets (without /RTC1, which is incompatible with the address sanitizer).

option (PHREEQC_HKF_STRICT
    "Test mode: sanitizers, and warnings as errors for the extension"
    OFF
)

set (phreeqc_hkf_gnu "$<CXX_COMPILER_FRONTEND_VARIANT:GNU>")
set (phreeqc_hkf_msvc "$<CXX_COMPILER_ID:MSVC>")
set (phreeqc_hkf_clang_cl
    "$<AND:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>>"
)

# The directory of the address sanitizer's runtime library (a DLL) on
# Windows, which the tests must find (see tests/CMakeLists.txt); empty
# elsewhere.
set (phreeqc_hkf_asan_directory "")

if (PHREEQC_HKF_STRICT)
    add_compile_options (
        "$<${phreeqc_hkf_gnu}:-fsanitize=address,undefined>"
        "$<${phreeqc_hkf_gnu}:-fno-sanitize-recover=all>"
        "$<${phreeqc_hkf_gnu}:-fno-omit-frame-pointer>"
        "$<${phreeqc_hkf_msvc}:/fsanitize=address>"
        "$<${phreeqc_hkf_clang_cl}:/fsanitize=address>"
        # With clang-cl, the address sanitizer's instrumentation of the use
        # after return crashes a function whose catch handler is left by an
        # exception, see https://github.com/llvm/llvm-project/issues/215376
        # (clang 22 and 23).
        "$<${phreeqc_hkf_clang_cl}:-fsanitize-address-use-after-return=never>"
    )
    add_link_options ("$<${phreeqc_hkf_gnu}:-fsanitize=address,undefined>")

    # With MSVC, the address sanitizer's DLL is next to the compiler.
    if (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        cmake_path (GET CMAKE_CXX_COMPILER PARENT_PATH
            phreeqc_hkf_asan_directory
        )
    # With clang-cl, it is in clang's runtime directory. Visual Studio links
    # with lld-link directly, not through clang-cl, which would add the address
    # sanitizer's libraries itself: they are given to the linker, as clang-cl
    # does with the release runtime library (clang-cl doesn't support the
    # address sanitizer with the debug one: the clang-cl preset uses the
    # release one).
    elseif (CMAKE_CXX_COMPILER_ID STREQUAL "Clang"
            AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        execute_process (
            COMMAND "${CMAKE_CXX_COMPILER}" /clang:-print-runtime-dir
            OUTPUT_VARIABLE phreeqc_hkf_asan_directory
            OUTPUT_STRIP_TRAILING_WHITESPACE
            COMMAND_ERROR_IS_FATAL ANY
        )
        set (asan_runtime clang_rt.asan_dynamic-x86_64.lib)
        set (asan_thunk clang_rt.asan_dynamic_runtime_thunk-x86_64.lib)
        set (asan_runtime "${phreeqc_hkf_asan_directory}/${asan_runtime}")
        set (asan_thunk "${phreeqc_hkf_asan_directory}/${asan_thunk}")
        foreach (library IN ITEMS "${asan_runtime}" "${asan_thunk}")
            if (NOT EXISTS "${library}")
                file (GLOB available
                    "${phreeqc_hkf_asan_directory}/clang_rt.asan*"
                )
                list (JOIN available "\n    " available)
                message (FATAL_ERROR
                    "Address sanitizer library not found: ${library}\n"
                    "Available in ${phreeqc_hkf_asan_directory}:\n"
                    "    ${available}"
                )
            endif ()
        endforeach ()
        add_link_options ("${asan_runtime}" "/wholearchive:${asan_thunk}")
    endif ()
endif ()

# Warnings as errors for a target of our code, in the test mode. Keep the
# flags of gcc and clang the same as those of the calculisto libraries.
function (phreeqc_hkf_strict target)
    if (PHREEQC_HKF_STRICT)
        target_compile_options (${target} PRIVATE
            "$<${phreeqc_hkf_gnu}:-Wall;-Wextra;-Wpedantic>"
            "$<${phreeqc_hkf_gnu}:-Wconversion;-Wshadow>"
            "$<${phreeqc_hkf_gnu}:-Werror>"
            "$<${phreeqc_hkf_msvc}:/W4;/WX;/permissive-;/Zc:preprocessor>"
            "$<${phreeqc_hkf_msvc}:/Zc:__cplusplus;/utf-8>"
            "$<${phreeqc_hkf_clang_cl}:/W4;/WX;-Wpedantic>"
            "$<${phreeqc_hkf_clang_cl}:-Wconversion;-Wshadow>"
            "$<${phreeqc_hkf_clang_cl}:/utf-8>"
        )
    endif ()
endfunction ()
