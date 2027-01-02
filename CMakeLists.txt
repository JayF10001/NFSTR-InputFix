cmake_minimum_required(VERSION 3.20)
project(NFSTR_InputFix VERSION 4.0.0 LANGUAGES C CXX RC)
configure_file(src/version.rc.in version.rc @ONLY)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "NFSTR Input Fix requires a Windows x86 toolchain.")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

add_library(minhook STATIC
    third_party/minhook/src/buffer.c
    third_party/minhook/src/hook.c
    third_party/minhook/src/trampoline.c
    third_party/minhook/src/hde/hde32.c
)
target_include_directories(minhook PUBLIC third_party/minhook/include)

add_library(NFSTR_input SHARED
    src/plugin.cpp
    src/keyboard/held.cpp
    src/menu/challenge.cpp
    src/exports.def
    "${CMAKE_CURRENT_BINARY_DIR}/version.rc"
    src/controller/router.cpp
    src/bindings/binding_guard.cpp
    src/menu/controls.cpp
    src/menu/assets.cpp
    src/common/memory.cpp
)
target_include_directories(NFSTR_input PRIVATE src)
target_link_libraries(NFSTR_input PRIVATE minhook xinput9_1_0)
set_target_properties(NFSTR_input PROPERTIES
    PREFIX "" SUFFIX ".asi" RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND NOT MSVC)
    target_compile_options(NFSTR_input PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Keep the complete upstream notice in the README. Verify it before packaging.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS README.md third_party/minhook/provenance.json)
file(READ README.md readme)
file(READ third_party/minhook/provenance.json provenance)
string(REGEX MATCH "MinHook - The Minimalistic API Hooking Library[^`]+" notice "${readme}")
# The original LICENSE.txt starts with a UTF-8 BOM.
string(ASCII 239 187 191 utf8_bom)
string(PREPEND notice "${utf8_bom}")
string(SHA256 digest "${notice}")
string(JSON expected GET "${provenance}" files 0 sha256)
if(NOT digest STREQUAL expected)
    message(FATAL_ERROR "README.md must contain the unmodified MinHook license.")
endif()
set(license "$<TARGET_FILE_DIR:NFSTR_input>/NFSTR_input.MinHook-LICENSE.txt")
file(GENERATE OUTPUT "${license}" CONTENT "${notice}" NEWLINE_STYLE LF)

include(CTest)
if(BUILD_TESTING)
    add_executable(asi_smoke_host tests/asi_smoke_host.cpp)
    add_test(NAME input_asi_smoke COMMAND asi_smoke_host "$<TARGET_FILE:NFSTR_input>")
    add_executable(compatibility_host tests/compatibility.cpp src/common/memory.cpp)
    target_include_directories(compatibility_host PRIVATE src)
    target_link_options(compatibility_host PRIVATE "LINKER:/BASE:0x10000000")
    foreach(scenario IN ITEMS relocated keyboard tick vtable lookup call key inaccessible menu menu_call node bundle output reload reload_call return_call slot photo neither)
        add_test(NAME input_compat_${scenario}
            COMMAND compatibility_host "$<TARGET_FILE:NFSTR_input>" ${scenario})
    endforeach()
    foreach(test IN ITEMS selection bindings controls keyboard challenge)
        add_executable(${test}_tests tests/${test}.cpp)
        target_include_directories(${test}_tests PRIVATE src)
        add_test(NAME input_${test} COMMAND ${test}_tests)
    endforeach()
    target_sources(challenge_tests PRIVATE src/menu/challenge.cpp src/menu/assets.cpp src/common/memory.cpp)
    target_sources(controls_tests PRIVATE src/menu/assets.cpp src/common/memory.cpp)
    find_program(PY_LAUNCHER NAMES py)
    if(PY_LAUNCHER)
        add_test(NAME input_profile COMMAND "${PY_LAUNCHER}" -3 "${CMAKE_CURRENT_SOURCE_DIR}/tests/profile.py")
    else()
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        add_test(NAME input_profile COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tests/profile.py")
    endif()
endif()

install(TARGETS NFSTR_input RUNTIME DESTINATION plugins)
install(FILES "${license}" DESTINATION plugins)
install(FILES README.md DESTINATION .)
install(FILES tools/inspect-input-bindings.py DESTINATION tools)
set(CPACK_GENERATOR ZIP)
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
set(CPACK_PACKAGE_FILE_NAME "NFSTR_input-${PROJECT_VERSION}")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_SOURCE_DIR}/dist")
include(CPack)
