cmake_minimum_required(VERSION 3.21)
project(JC2CutContentDialogue LANGUAGES CXX)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Build with MSVC for Win32.")
endif()

set(JC2_DIALOGUE_VERSION "" CACHE STRING "Release version from Build-Dialogue.py")
set(JC2_BASE_EVENT "" CACHE STRING "Vocal event for military bases from Build-Dialogue.py")
if(NOT JC2_DIALOGUE_VERSION OR NOT JC2_BASE_EVENT)
    message(FATAL_ERROR "Build with Build-Dialogue.py.")
endif()

add_compile_options(/W4 /WX /permissive- /utf-8)
add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX)
include_directories(src "../Cut Content World/src")

add_library(JC2CutContentDialogue MODULE src/Plugin.cpp)
target_include_directories(JC2CutContentDialogue PRIVATE "../Asset Composition/sdk")
target_compile_features(JC2CutContentDialogue PRIVATE cxx_std_20)
target_compile_definitions(JC2CutContentDialogue PRIVATE JC2_DIALOGUE_VERSION="${JC2_DIALOGUE_VERSION}"
    JC2_BASE_EVENT="${JC2_BASE_EVENT}")
target_link_options(JC2CutContentDialogue PRIVATE "/PDBALTPATH:JC2CutContentDialogue.pdb")
set_target_properties(JC2CutContentDialogue PROPERTIES SUFFIX ".asi")
install(TARGETS JC2CutContentDialogue LIBRARY DESTINATION .)

include(CTest)
if(BUILD_TESTING)
    add_executable(DispatchTests tests/DispatchTests.cpp)
    target_compile_features(DispatchTests PRIVATE cxx_std_20)
    add_test(NAME DispatchTests COMMAND DispatchTests)
endif()
