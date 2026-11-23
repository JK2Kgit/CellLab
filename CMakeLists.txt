cmake_minimum_required(VERSION 3.24)
project(CellLab VERSION 0.1.0 LANGUAGES CXX)

add_library(celllab_core src/simulation.cpp src/presets.cpp)
target_include_directories(celllab_core PUBLIC src)
target_compile_features(celllab_core PUBLIC cxx_std_23)

option(CELLLAB_BUILD_GUI "Build the desktop app" ON)
if(CELLLAB_BUILD_GUI)
    include(FetchContent)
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
    target_link_libraries(celllab PRIVATE celllab_core ImGui-SFML::ImGui-SFML)
    if(WIN32)
        set_target_properties(celllab PROPERTIES WIN32_EXECUTABLE ON)
        target_link_libraries(celllab PRIVATE SFML::Main user32)
    endif()
endif()
