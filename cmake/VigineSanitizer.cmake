# VigineSanitizer.cmake
#
# The checks a build may carry on its own targets: a sanitizer or clang's source coverage.
# vigine_apply_sanitizer() puts one mode's flags PRIVATE on a target; vigine_apply_quality() puts
# the modes the build was configured with on every own target under a folder. VigineUnitTest uses
# it for itself and installs it beside its package config, which includes it: a project that finds
# VigineUnitTest calls vigine_apply_quality(${PROJECT_SOURCE_DIR}) last and carries no copy.
#
# Modes (case-insensitive), with Clang (macOS, Linux) or GCC; MSVC has asan only, clang-cl asan and ubsan (trap):
#   asan        - Address Sanitizer: OOB reads/writes, UAF, double-free, leaks.
#   ubsan       - Undefined Behavior Sanitizer: null-deref, signed overflow, shift UB.
#   asan+ubsan  - both, an undefined behaviour stopping the program (on macOS without the
#                 function check, which there breaks catching; ubsan keeps it).
#   tsan        - Thread Sanitizer: data races across threads.
#   coverage    - clang's source coverage (-fprofile-instr-generate -fcoverage-mapping).
#
# Configured with -DVIGINE_SANITIZER=asan|ubsan|asan+ubsan|tsan and -DVIGINE_COVERAGE=ON.

set(VIGINE_SANITIZER "" CACHE STRING "Sanitizer to enable: asan | ubsan | asan+ubsan | tsan (empty = off)")
set_property(CACHE VIGINE_SANITIZER PROPERTY STRINGS "" asan ubsan asan+ubsan tsan)
option(VIGINE_COVERAGE "Build the own targets with clang's source coverage" OFF)

if(MSVC AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND VIGINE_SANITIZER MATCHES "asan")
    # clang-cl links the address sanitizer's runtime only when told, and refuses the debug C runtime with it.
    execute_process(COMMAND ${CMAKE_CXX_COMPILER} /clang:-print-resource-dir
        OUTPUT_VARIABLE _vigine_resource_folder OUTPUT_STRIP_TRAILING_WHITESPACE)
    file(TO_CMAKE_PATH "${_vigine_resource_folder}/lib/windows" _vigine_asan_runtime_folder)
    set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
    add_link_options(/LIBPATH:${_vigine_asan_runtime_folder} clang_rt.asan_dynamic-x86_64.lib
        /WHOLEARCHIVE:clang_rt.asan_dynamic_runtime_thunk-x86_64.lib /OPT:NOICF)
endif()

function(vigine_apply_sanitizer target mode)
    string(TOLOWER "${mode}" _san_lower)

    # MSVC ships an Address Sanitizer of its own (/fsanitize=address) but has no
    # thread or undefined-behaviour sanitizer, so only asan is offered here and
    # the other two still say plainly that they need Clang.
    if(MSVC)
        # clang-cl also has the undefined-behaviour checks, in trap mode: the sanitizer's own runtime would put
        # its handlers into the kernel image, which exports plain C only, and the modules import from it.
        if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND _san_lower STREQUAL "ubsan")
            target_compile_options(${target} PRIVATE -fsanitize=undefined -fsanitize-trap=undefined)
            return()
        endif()
        if(NOT _san_lower STREQUAL "asan")
            message(FATAL_ERROR
                "vigine_apply_sanitizer: MSVC provides only the address sanitizer. "
                "'${mode}' requires Clang.")
        endif()

        # /RTC1 (the Debug run-time checks) and ASAN cannot both instrument a
        # translation unit, so drop it from this target's flags.
        get_target_property(_existing_flags ${target} COMPILE_OPTIONS)
        if(_existing_flags)
            list(REMOVE_ITEM _existing_flags "/RTC1")
            set_target_properties(${target} PROPERTIES COMPILE_OPTIONS "${_existing_flags}")
        endif()

        target_compile_options(${target} PRIVATE /fsanitize=address /Zi)
        return()
    endif()

    if(_san_lower STREQUAL "asan")
        set(_san_compile_flags
            -fsanitize=address
            -fno-omit-frame-pointer
            -g
        )
        set(_san_link_flags
            -fsanitize=address
        )

    elseif(_san_lower STREQUAL "asan+ubsan")
        set(_san_compile_flags
            -fsanitize=address,undefined
            -fno-sanitize-recover=undefined
            -fno-omit-frame-pointer
            -g
        )
        set(_san_link_flags
            -fsanitize=address,undefined
        )
        # On macOS the function check together with the address sanitizer breaks catching: a
        # thrown exception is never caught and the program terminates. The ubsan mode keeps the
        # function check, so nothing is left unchecked.
        if(APPLE)
            list(APPEND _san_compile_flags -fno-sanitize=function)
            list(APPEND _san_link_flags -fno-sanitize=function)
        endif()

    elseif(_san_lower STREQUAL "ubsan")
        set(_san_compile_flags
            -fsanitize=undefined
            -fno-omit-frame-pointer
            -g
        )
        set(_san_link_flags
            -fsanitize=undefined
        )

    elseif(_san_lower STREQUAL "tsan")
        set(_san_compile_flags
            -fsanitize=thread
            -fno-omit-frame-pointer
            -g
        )
        set(_san_link_flags
            -fsanitize=thread
        )

    elseif(_san_lower STREQUAL "coverage")
        if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            message(FATAL_ERROR "vigine_apply_sanitizer: the coverage mode requires Clang.")
        endif()
        set(_san_compile_flags
            -fprofile-instr-generate
            -fcoverage-mapping
        )
        set(_san_link_flags
            -fprofile-instr-generate
        )

    else()
        message(FATAL_ERROR
            "vigine_apply_sanitizer: unknown mode '${mode}'. "
            "Valid values: asan, ubsan, asan+ubsan, tsan, coverage.")
    endif()

    target_compile_options(${target} PRIVATE ${_san_compile_flags})
    target_link_options(${target}    PRIVATE ${_san_link_flags})
    # A static library is linked by its users alone, the ones outside this build included: they bring
    # the runtime its objects call.
    get_target_property(_san_type ${target} TYPE)
    if(_san_type STREQUAL "STATIC_LIBRARY")
        target_link_options(${target} INTERFACE ${_san_link_flags})
    endif()
endfunction()

# Every target of the project's own that compiles code -- the libraries, the programs and the tests,
# under `directory` and its subfolders -- built with the sanitizer `mode`. A target whose sources lie
# under external/ is a third party's and is left as it is: the sanitizer's runtime comes in through
# the project's own programs, which link with it.
function(vigine_apply_sanitizer_to_own_targets directory mode)
    get_property(_targets DIRECTORY ${directory} PROPERTY BUILDSYSTEM_TARGETS)
    foreach(_target IN LISTS _targets)
        get_target_property(_type ${_target} TYPE)
        if(NOT _type MATCHES "^(STATIC_LIBRARY|SHARED_LIBRARY|MODULE_LIBRARY|OBJECT_LIBRARY|EXECUTABLE)$")
            continue()
        endif()
        get_target_property(_sources ${_target} SOURCES)
        list(GET _sources 0 _first_source)
        if(_first_source MATCHES "/external/")
            continue()
        endif()
        vigine_apply_sanitizer(${_target} ${mode})
    endforeach()
    get_property(_folders DIRECTORY ${directory} PROPERTY SUBDIRECTORIES)
    foreach(_folder IN LISTS _folders)
        if(NOT _folder MATCHES "/external/")
            vigine_apply_sanitizer_to_own_targets(${_folder} ${mode})
        endif()
    endforeach()
endfunction()

# The modes this build was configured with (VIGINE_SANITIZER, VIGINE_COVERAGE) on every own target
# under `directory`; nothing when neither is set.
function(vigine_apply_quality directory)
    if(NOT VIGINE_SANITIZER STREQUAL "")
        vigine_apply_sanitizer_to_own_targets(${directory} ${VIGINE_SANITIZER})
    endif()
    if(VIGINE_COVERAGE)
        vigine_apply_sanitizer_to_own_targets(${directory} coverage)
    endif()
endfunction()
