cmake_minimum_required(VERSION 3.24)
project(LarrysModLoader LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Static CRT: the loader needs no Visual C++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_definitions(UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
add_compile_options(/W4 /utf-8 /permissive-)
# Embed only the PDB file name, never the local build path, in shipped binaries.
add_link_options(/PDBALTPATH:%_PDB%)

add_library(loader_core STATIC src/core/mod_list.cpp)
target_include_directories(loader_core PUBLIC src)

# The loader: winmm.dll proxy loaded by the game.
add_library(winmm_proxy SHARED src/dllmain.cpp)
set_target_properties(winmm_proxy PROPERTIES OUTPUT_NAME winmm)
target_link_libraries(winmm_proxy PRIVATE loader_core)

add_executable(mod_list_tests tests/mod_list_tests.cpp)
target_link_libraries(mod_list_tests PRIVATE loader_core)

# End-to-end: a host named like the game, in its own folder, with test mods.
add_library(test_mod SHARED tests/test_mod.cpp)
add_executable(fake_game tests/fake_game.cpp)
set_target_properties(fake_game PROPERTIES OUTPUT_NAME HorizonForbiddenWest
    RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/e2e
    RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/e2e)
add_dependencies(fake_game winmm_proxy test_mod)
# A 32-bit cmake.exe sees SysWOW64 through "System32"; Sysnative is the real 64-bit folder.
if(EXISTS "$ENV{SystemRoot}/Sysnative/winmm.dll")
    set(SYSTEM_WINMM "$ENV{SystemRoot}/Sysnative/winmm.dll")
else()
    set(SYSTEM_WINMM "$ENV{SystemRoot}/System32/winmm.dll")
endif()
add_custom_command(TARGET fake_game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${CMAKE_BINARY_DIR}/e2e/mods
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:winmm_proxy> ${CMAKE_BINARY_DIR}/e2e/winmm.dll
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:test_mod> ${CMAKE_BINARY_DIR}/e2e/test_mod.dll
    COMMAND ${CMAKE_COMMAND} -E copy ${SYSTEM_WINMM} ${CMAKE_BINARY_DIR}/e2e/winmm_orig.dll)

enable_testing()
add_test(NAME mod_list_tests COMMAND mod_list_tests)
add_test(NAME e2e_fake_game COMMAND fake_game WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/e2e)
