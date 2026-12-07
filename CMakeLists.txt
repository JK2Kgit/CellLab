cmake_minimum_required(VERSION 3.28)
project(CellLab VERSION 0.1.0 LANGUAGES CXX)

get_filename_component(compilerDirectory "${CMAKE_CXX_COMPILER}" DIRECTORY)
get_filename_component(stdModuleDirectory "${compilerDirectory}/../../../modules" ABSOLUTE)
if(NOT MSVC OR NOT EXISTS "${stdModuleDirectory}/std.ixx")
    message(FATAL_ERROR "CellLab requires the MSVC toolset with the C++23 standard library module.")
endif()

include(FetchContent)
find_package(Boost 1.88 CONFIG QUIET COMPONENTS json)
if(NOT TARGET Boost::json)
    set(BOOST_INCLUDE_LIBRARIES json)
    FetchContent_Declare(Boost
        URL https://github.com/boostorg/boost/releases/download/boost-1.88.0/boost-1.88.0-cmake.tar.xz
        URL_HASH SHA256=f48b48390380cfb94a629872346e3a81370dc498896f16019ade727ab72eb1ec
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(Boost)
endif()

add_library(celllab_core src/simulation.cpp src/presets.cpp src/configuration.cpp)
target_sources(celllab_core PUBLIC FILE_SET CXX_MODULES FILES src/simulation.ixx)
if(NOT CMAKE_GENERATOR MATCHES "^Visual Studio")
    target_sources(celllab_core PUBLIC FILE_SET standard_library TYPE CXX_MODULES
        BASE_DIRS "${stdModuleDirectory}" FILES "${stdModuleDirectory}/std.ixx")
endif()
target_compile_features(celllab_core PUBLIC cxx_std_23)
target_link_libraries(celllab_core PRIVATE Boost::json)

option(CELLLAB_BUILD_GUI "Build the desktop app" ON)
if(CELLLAB_BUILD_GUI)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    set(IMGUI_SFML_FIND_SFML OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SFML
        URL https://codeload.github.com/SFML/SFML/tar.gz/refs/tags/3.0.2)
    FetchContent_Declare(imgui
        URL https://codeload.github.com/ocornut/imgui/tar.gz/refs/tags/v1.91.5)
    FetchContent_Declare(imgui_sfml
        URL https://codeload.github.com/SFML/imgui-sfml/tar.gz/refs/tags/v3.0)
    FetchContent_MakeAvailable(SFML imgui)
    set(IMGUI_DIR "${imgui_SOURCE_DIR}")
    FetchContent_MakeAvailable(imgui_sfml)

    add_executable(celllab src/main.cpp src/editor.cpp)
    target_sources(celllab PRIVATE FILE_SET CXX_MODULES FILES src/editor.ixx)
    target_link_libraries(celllab PRIVATE celllab_core ImGui-SFML::ImGui-SFML)
    if(WIN32)
        set_target_properties(celllab PROPERTIES WIN32_EXECUTABLE ON)
        target_link_libraries(celllab PRIVATE SFML::Main user32)
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(googletest
        URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.17.0
        URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(googletest)

    add_executable(celllab_tests tests/simulation_tests.cpp tests/configuration_tests.cpp)
    target_link_libraries(celllab_tests PRIVATE celllab_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(celllab_tests)
endif()
