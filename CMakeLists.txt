cmake_minimum_required(VERSION 3.22)
project(NovaUI VERSION 3.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(NOVAUI_BUILD_WIN32_D2D "Build Win32 + Direct2D + DirectWrite backend" ON)
option(NOVAUI_BUILD_DEMOS     "Build NovaUI demonstration applications"      ON)
option(NOVAUI_BUILD_TESTS     "Build NovaUI unit & scenario tests"           ON)

# ============================================================================
# Modular CMake Orchestrator (Single-Responsibility Modules under cmake/)
# ============================================================================
include(cmake/NovaUIDeps.cmake)
include(cmake/NovaUIPlatformSDK.cmake)
include(cmake/NovaUIWidgets.cmake)
include(cmake/NovaUICore.cmake)
include(cmake/NovaUIBackends.cmake)
include(cmake/NovaUIPlugins.cmake)
include(cmake/NovaUITests.cmake)
include(cmake/NovaUIExamples.cmake)
include(cmake/NovaUIInstall.cmake)
