cmake_minimum_required(VERSION 3.24)
project(NovaUI VERSION 3.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ============================================================================
# Build Options
# ============================================================================
option(NOVAUI_BUILD_WIN32_D2D "Build the Win32 Direct2D 1.3 + DirectComposition GPU backend" ${WIN32})
option(NOVAUI_BUILD_TESTS     "Build NovaUI unit tests (CTest)" ON)
option(NOVAUI_BUILD_EXAMPLES  "Build standalone example & scenario applications" ON)
set(NOVAUI_BUILD_PROFILE "Auto" CACHE STRING "Diagnostic build profile: Auto|Debug|Beta|Release|Production")
set_property(CACHE NOVAUI_BUILD_PROFILE PROPERTY STRINGS Auto Debug Beta Release Production)
set(CPP_SDK_REPO "" CACHE PATH "Optional path to local pre-built cpp-sdk-repo (e.g. D:/Tools/cpp-sdk-repo)")

# ============================================================================
# Modular Build Pipeline (Strict Single-Responsibility Separation)
# ============================================================================
include(cmake/NovaUIDeps.cmake)
include(cmake/NovaUIWidgets.cmake)
include(cmake/NovaUICore.cmake)
include(cmake/NovaUIBackends.cmake)
include(cmake/NovaUITests.cmake)
include(cmake/NovaUIExamples.cmake)
include(cmake/NovaUIInstall.cmake)
