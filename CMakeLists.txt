cmake_minimum_required(VERSION 3.24)
project(NovaUI VERSION 0.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ============================================================================
# Build Options
# ============================================================================
option(NOVAUI_BUILD_WIN32_D2D "Build the Win32 Direct2D 1.3 + DirectComposition GPU backend" ${WIN32})
option(NOVAUI_BUILD_TESTS     "Build NovaUI unit tests (CTest)" ON)
option(NOVAUI_BUILD_EXAMPLES  "Build standalone example applications" ON)

# Optional local pre-built C++ SDK Monorepo (falls back to FetchContent automatically if absent)
set(CPP_SDK_REPO "" CACHE PATH "Optional path to local pre-built cpp-sdk-repo (e.g. D:/Tools/cpp-sdk-repo)")

if(CPP_SDK_REPO AND EXISTS "${CPP_SDK_REPO}/cmake/CppSdkRepo.cmake")
    message(STATUS "[NovaUI] Using local CppSdkRepo: ${CPP_SDK_REPO}")
    include("${CPP_SDK_REPO}/cmake/CppSdkRepo.cmake")
    find_package(pugixml CONFIG REQUIRED)
    find_package(yoga CONFIG REQUIRED)
    if(NOVAUI_BUILD_WIN32_D2D)
        find_package(Threads REQUIRED)
        find_package(lunasvg CONFIG REQUIRED)
    endif()
else()
    message(STATUS "[NovaUI] Resolving MIT dependencies via CMake FetchContent")
    include(FetchContent)
    if(MSVC)
        add_compile_options(/utf-8)
    endif()

    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(YOGA_BUILD_TESTS OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        pugixml
        GIT_REPOSITORY https://github.com/zeux/pugixml.git
        GIT_TAG        v1.16
        GIT_SHALLOW    TRUE
    )
    FetchContent_Declare(
        yoga
        GIT_REPOSITORY https://github.com/facebook/yoga.git
        GIT_TAG        v3.2.2
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(pugixml yoga)

    if(NOT TARGET pugixml::pugixml AND TARGET pugixml-static)
        add_library(pugixml::pugixml ALIAS pugixml-static)
    endif()
    if(NOT TARGET yoga::yogacore AND TARGET yogacore)
        add_library(yoga::yogacore ALIAS yogacore)
    endif()

    if(NOVAUI_BUILD_WIN32_D2D)
        find_package(Threads REQUIRED)
        FetchContent_Declare(
            lunasvg
            GIT_REPOSITORY https://github.com/sammycage/lunasvg.git
            GIT_TAG        v3.5.0
            GIT_SHALLOW    TRUE
        )
        FetchContent_MakeAvailable(lunasvg)
        if(NOT TARGET lunasvg::lunasvg AND TARGET lunasvg)
            add_library(lunasvg::lunasvg ALIAS lunasvg)
        endif()
    endif()
endif()

# ============================================================================
# Target 1: NovaUI::Core (Platform- & Graphics-API-Agnostic UI Kernel)
# Strictly ZERO <Windows.h>, ZERO D2D, ZERO D3D12 — Desktop & Game UI Ready
# ============================================================================
add_library(NovaUICore STATIC
    core/src/StyleSheet.cpp
    core/src/Animator.cpp
    core/src/Element.cpp
    core/src/Document.cpp
)
add_library(NovaUI::Core ALIAS NovaUICore)
add_library(NovaUI3 ALIAS NovaUICore)

target_include_directories(NovaUICore PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/core/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(NovaUICore PUBLIC
    pugixml::pugixml
    yoga::yogacore
)
if(MSVC)
    target_compile_options(NovaUICore PRIVATE /utf-8 /W4)
else()
    target_compile_options(NovaUICore PRIVATE -Wall -Wextra)
endif()

# ============================================================================
# Target 2: NovaUI::Win32D2D (Direct2D 1.3 + DirectWrite + DirectComposition)
# ============================================================================
if(NOVAUI_BUILD_WIN32_D2D AND WIN32)
    add_library(NovaUIWin32D2D STATIC
        backends/win32-d2d/src/VectorIconLibrary.cpp
        backends/win32-d2d/src/D2DRenderBackend.cpp
        backends/win32-d2d/src/PopupWindowHost.cpp
        backends/win32-d2d/src/HotReloadWatcher.cpp
    )
    add_library(NovaUI::Win32D2D ALIAS NovaUIWin32D2D)
    add_library(NovaUI3BackendWin32 ALIAS NovaUIWin32D2D)

    target_include_directories(NovaUIWin32D2D PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/backends/win32-d2d/include>
        $<INSTALL_INTERFACE:include>
    )
    target_link_libraries(NovaUIWin32D2D PUBLIC
        NovaUI::Core
        lunasvg::lunasvg
        d2d1
        d3d11
        dcomp
        dwrite
        dxgi
        windowscodecs
        dxguid
        dwmapi
        imm32
        shell32
        user32
        ole32
    )
    if(MSVC)
        target_compile_options(NovaUIWin32D2D PRIVATE /utf-8 /W4)
    endif()
    target_compile_definitions(NovaUIWin32D2D PUBLIC
        UNICODE
        _UNICODE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
endif()

# ============================================================================
# Unit Tests (CTest — Headless, Platform-Agnostic)
# ============================================================================
if(NOVAUI_BUILD_TESTS)
    enable_testing()
    add_executable(NovaUITests tests/NovaUITests.cpp)
    target_link_libraries(NovaUITests PRIVATE NovaUI::Core)
    if(MSVC)
        target_compile_options(NovaUITests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUITests COMMAND NovaUITests)
endif()

# ============================================================================
# Standalone Examples
# ============================================================================
if(NOVAUI_BUILD_EXAMPLES AND NOVAUI_BUILD_WIN32_D2D AND WIN32)
    add_executable(macos_menu_demo examples/macos_menu_demo/main.cpp)
    target_link_libraries(macos_menu_demo PRIVATE NovaUI::Win32D2D NovaUI::Core)
    if(MSVC)
        target_compile_options(macos_menu_demo PRIVATE /utf-8 /W4)
    endif()
    add_custom_command(TARGET macos_menu_demo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/macos_menu_demo/assets"
            "$<TARGET_FILE_DIR:macos_menu_demo>/assets"
        COMMENT "Copying macos_menu_demo declarative assets (.nxml / .nss)"
    )

    add_executable(studio_showcase_demo examples/studio_showcase_demo/main.cpp)
    target_link_libraries(studio_showcase_demo PRIVATE NovaUI::Win32D2D NovaUI::Core)
    if(MSVC)
        target_compile_options(studio_showcase_demo PRIVATE /utf-8 /W4)
    endif()
    add_custom_command(TARGET studio_showcase_demo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/studio_showcase_demo/assets"
            "$<TARGET_FILE_DIR:studio_showcase_demo>/studio_assets"
        COMMENT "Copying studio_showcase_demo declarative assets (.nxml / .nss)"
    )
endif()
