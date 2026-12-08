cmake_minimum_required(VERSION 3.21)
project(color_profiles VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets Concurrent)
qt_standard_project_setup()

# Compiler warnings shared by all targets
# MSVC: source files are UTF-8, clang/GCC assume it by default
function(color_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /utf-8 /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endfunction()

# ---------- color_core: src/color/, pure C++ without Qt ----------
add_library(color_core STATIC
        src/color/Vec3.h
        src/color/Mat3.h
        src/color/Chromaticity.h
        src/color/Gamma.h
        src/color/ColorProfile.h
        src/color/ColorProfile.cpp
        src/color/ChromaticAdaptation.h
        src/color/GamutCheck.h
        src/color/ImageBuffer.h
        src/color/Converter.h
        src/color/Converter.cpp
        src/color/Presets.h
        src/color/Presets.cpp
        src/color/SpectralLocus.h
        src/color/SpectralLocus.cpp
)
target_include_directories(color_core PUBLIC src)
set_target_properties(color_core PROPERTIES AUTOMOC OFF AUTOUIC OFF)
color_set_warnings(color_core)

# ---------- color_profiles: Qt application ----------
# UI classes live in a static library so the app and ui_tests share them
add_library(color_ui STATIC
        src/ui/MainWindow.h
        src/ui/MainWindow.cpp
        src/ui/ProfileEditor.h
        src/ui/ProfileEditor.cpp
        src/ui/ImageView.h
        src/ui/ImageView.cpp
        src/ui/ConversionController.h
        src/ui/ConversionController.cpp
        src/ui/ChromaticityDiagram.h
        src/ui/ChromaticityDiagram.cpp
        src/ui/ColorSpaceMapping.h
        src/ui/ColorSpaceMapping.cpp
        src/ui/HelpWindow.h
        src/ui/HelpWindow.cpp
)
qt_add_resources(color_ui help_resources
        PREFIX /help
        BASE resources/help
        FILES resources/help/help_en.md resources/help/help_pl.md
)
target_include_directories(color_ui PUBLIC src)
target_link_libraries(color_ui PUBLIC color_core Qt6::Widgets Qt6::Concurrent)
color_set_warnings(color_ui)

qt_add_executable(color_profiles
        src/main.cpp
)
target_link_libraries(color_profiles PRIVATE color_ui)
color_set_warnings(color_profiles)

set_target_properties(color_profiles PROPERTIES
        WIN32_EXECUTABLE ON
        MACOSX_BUNDLE ON
)

# ---------- Unit tests (GoogleTest, fetched at configure time) ----------
option(COLOR_BUILD_TESTS "Build unit tests" ON)
if(COLOR_BUILD_TESTS AND EXISTS ${PROJECT_SOURCE_DIR}/tests/CMakeLists.txt)
    enable_testing()
    add_subdirectory(tests)
endif()
