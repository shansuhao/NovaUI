cmake_minimum_required(VERSION 3.24)
project(NovaUI VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ============================================================================
# Build Options
# ============================================================================
option(NOVAUI_BUILD_WIN32_D2D "Build the Win32 Direct2D 1.3 + DirectComposition GPU backend" ${WIN32})
option(NOVAUI_BUILD_TESTS     "Build NovaUI unit tests (CTest)" ON)
option(NOVAUI_BUILD_EXAMPLES  "Build standalone example applications" ON)
set(NOVAUI_BUILD_PROFILE "Auto" CACHE STRING "Diagnostic build profile: Auto|Debug|Beta|Release|Production")
set_property(CACHE NOVAUI_BUILD_PROFILE PROPERTY STRINGS Auto Debug Beta Release Production)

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
# Tool 0: NovaUIC (Compile-Time Widget Code Generator: .ui/.nxml/.nss -> .gen.hpp)
# ============================================================================
add_executable(NovaUIC tools/NovaUIC/main.cpp)
target_link_libraries(NovaUIC PRIVATE pugixml::pugixml)
if(MSVC)
    target_compile_options(NovaUIC PRIVATE /utf-8 /W4)
else()
    target_compile_options(NovaUIC PRIVATE -Wall -Wextra)
endif()

set(NOVAUI_GEN_DIR "${CMAKE_BINARY_DIR}/generated")
set(NOVAUI_WIDGET_MANIFESTS
    # L1 Primitives (10)
    core/widgets/primitives/TextBlock.ui
    core/widgets/primitives/Icon.ui
    core/widgets/primitives/Image.ui
    core/widgets/primitives/Divider.ui
    core/widgets/primitives/Badge.ui
    core/widgets/primitives/ProgressBar.ui
    core/widgets/primitives/Spinner.ui
    core/widgets/primitives/Button.ui
    core/widgets/primitives/CheckBox.ui
    core/widgets/primitives/RadioButton.ui
    # L2 Layout Panels (6)
    core/widgets/panels/Border.ui
    core/widgets/panels/StackPanel.ui
    core/widgets/panels/Grid.ui
    core/widgets/panels/WrapPanel.ui
    core/widgets/panels/DockPanel.ui
    core/widgets/panels/Canvas.ui
    # Wave 2: Inputs & Interactive Containers (10)
    core/widgets/inputs/ToggleButton.ui
    core/widgets/inputs/RepeatButton.ui
    core/widgets/inputs/ToggleSwitch.ui
    core/widgets/inputs/Slider.ui
    core/widgets/inputs/RangeSlider.ui
    core/widgets/inputs/NumberBox.ui
    core/widgets/inputs/TextBox.ui
    core/widgets/inputs/ComboBox.ui
    core/widgets/panels/ScrollView.ui
    core/widgets/panels/SplitView.ui
    # Wave 3: Navigation, Menus, Composite Views & Light Overlays (13)
    core/widgets/views/Card.ui
    core/widgets/views/Expander.ui
    core/widgets/views/TabView.ui
    core/widgets/views/NavigationView.ui
    core/widgets/views/Breadcrumb.ui
    core/widgets/views/MenuBar.ui
    core/widgets/views/ContextMenu.ui
    core/widgets/views/ToolBar.ui
    core/widgets/views/StatusBar.ui
    core/widgets/primitives/RichText.ui
    core/widgets/primitives/Avatar.ui
    core/widgets/overlays/Tooltip.ui
    core/widgets/overlays/Popover.ui
    # Wave 4: Big-Data Virtualized Views & Modal Overlays (7)
    core/widgets/views/ListView.ui
    core/widgets/views/TreeView.ui
    core/widgets/views/DataGrid.ui
    core/widgets/overlays/ModalDialog.ui
    core/widgets/overlays/Drawer.ui
    core/widgets/overlays/Toast.ui
    core/widgets/primitives/Skeleton.ui
    # Wave 5: Windows, System Integration & Advanced Pickers (9)
    core/widgets/inputs/DatePicker.ui
    core/widgets/inputs/ColorPicker.ui
    core/widgets/inputs/Rating.ui
    core/widgets/windows/Window.ui
    core/widgets/windows/FramelessWindow.ui
    core/widgets/system/TrayIcon.ui
    core/widgets/system/GlobalHotkey.ui
    core/widgets/system/AppBar.ui
    core/widgets/system/FileDropTarget.ui
    core/widgets/views/VideoSurface.ui
)

set(NOVAUI_GENERATED_WIDGET_HEADERS "")
set(NOVAUI_GENERATED_WIDGET_SOURCES "")
set(NOVAUI_BATCH_UI_ARGS "")
set(NOVAUI_BATCH_DEPENDS NovaUIC)

foreach(UI_REL_PATH IN LISTS NOVAUI_WIDGET_MANIFESTS)
    get_filename_component(WIDGET_NAME "${UI_REL_PATH}" NAME_WE)
    get_filename_component(WIDGET_DIR "${UI_REL_PATH}" DIRECTORY)
    set(UI_ABS "${CMAKE_CURRENT_SOURCE_DIR}/${UI_REL_PATH}")
    set(NXML_ABS "${CMAKE_CURRENT_SOURCE_DIR}/${WIDGET_DIR}/${WIDGET_NAME}.nxml")
    set(NSS_ABS "${CMAKE_CURRENT_SOURCE_DIR}/${WIDGET_DIR}/${WIDGET_NAME}.nss")
    list(APPEND NOVAUI_GENERATED_WIDGET_HEADERS "${NOVAUI_GEN_DIR}/NovaUI3/Widgets/${WIDGET_NAME}.gen.hpp")
    list(APPEND NOVAUI_GENERATED_WIDGET_SOURCES "${NOVAUI_GEN_DIR}/src/${WIDGET_NAME}.gen.cpp")
    list(APPEND NOVAUI_BATCH_UI_ARGS "${UI_ABS}")
    list(APPEND NOVAUI_BATCH_DEPENDS "${UI_ABS}" "${NXML_ABS}" "${NSS_ABS}")
endforeach()

set(NOVAUI_GENERATED_ANCHORS "${NOVAUI_GEN_DIR}/src/WidgetAutoAnchors.gen.cpp")
list(APPEND NOVAUI_GENERATED_WIDGET_SOURCES "${NOVAUI_GENERATED_ANCHORS}")

# Single-process batch codegen (eliminates repeated process-spawn overhead + preserves mtimes)
add_custom_command(
    OUTPUT ${NOVAUI_GENERATED_WIDGET_HEADERS} ${NOVAUI_GENERATED_WIDGET_SOURCES}
    COMMAND $<TARGET_FILE:NovaUIC>
        --batch
        --out-hpp-dir "${NOVAUI_GEN_DIR}/NovaUI3/Widgets"
        --out-cpp-dir "${NOVAUI_GEN_DIR}/src"
        ${NOVAUI_BATCH_UI_ARGS}
    DEPENDS ${NOVAUI_BATCH_DEPENDS}
    COMMENT "[NovaUIC] Batch generating all widget .gen.hpp + .gen.cpp manifests"
    VERBATIM
)

# Fast standalone codegen target for instant IDE IntelliSense before writing C++
add_custom_target(NovaUIC_Gen DEPENDS ${NOVAUI_GENERATED_WIDGET_HEADERS} ${NOVAUI_GENERATED_WIDGET_SOURCES})

# ============================================================================
# Target 1: NovaUI::Core (Platform- & Graphics-API-Agnostic UI Kernel)
# Strictly ZERO <Windows.h>, ZERO D2D, ZERO D3D12 — Desktop & Game UI Ready
# ============================================================================
add_library(NovaUICore STATIC
    ${NOVAUI_GENERATED_WIDGET_HEADERS}
    ${NOVAUI_GENERATED_WIDGET_SOURCES}
    core/src/ConfigHierarchy.cpp
    core/src/Application.cpp
    core/src/Template/ExprEngine.cpp
    core/src/Template/TemplateControlFlow.cpp
    core/src/Widgets/WidgetRegistry.cpp
    core/src/Widgets/OverlayHost.cpp
    core/src/Widgets/Primitives/TextBlock.cpp
    core/src/Widgets/Primitives/Icon.cpp
    core/src/Widgets/Primitives/Image.cpp
    core/src/Widgets/Primitives/Divider.cpp
    core/src/Widgets/Primitives/Badge.cpp
    core/src/Widgets/Primitives/ProgressBar.cpp
    core/src/Widgets/Primitives/Spinner.cpp
    core/src/Widgets/Primitives/Button.cpp
    core/src/Widgets/Primitives/CheckBox.cpp
    core/src/Widgets/Primitives/RadioButton.cpp
    core/src/Widgets/Panels/Border.cpp
    core/src/Widgets/Panels/StackPanel.cpp
    core/src/Widgets/Panels/Grid.cpp
    core/src/Widgets/Panels/WrapPanel.cpp
    core/src/Widgets/Panels/DockPanel.cpp
    core/src/Widgets/Panels/Canvas.cpp
    core/src/Widgets/Inputs/ToggleButton.cpp
    core/src/Widgets/Inputs/RepeatButton.cpp
    core/src/Widgets/Inputs/ToggleSwitch.cpp
    core/src/Widgets/Inputs/Slider.cpp
    core/src/Widgets/Inputs/RangeSlider.cpp
    core/src/Widgets/Inputs/NumberBox.cpp
    core/src/Widgets/Inputs/TextBox.cpp
    core/src/Widgets/Inputs/ComboBox.cpp
    core/src/Widgets/Panels/ScrollView.cpp
    core/src/Widgets/Panels/SplitView.cpp
    core/src/Widgets/Views/Card.cpp
    core/src/Widgets/Views/Expander.cpp
    core/src/Widgets/Views/TabView.cpp
    core/src/Widgets/Views/NavigationView.cpp
    core/src/Widgets/Views/Breadcrumb.cpp
    core/src/Widgets/Views/MenuBar.cpp
    core/src/Widgets/Views/ContextMenu.cpp
    core/src/Widgets/Views/ToolBar.cpp
    core/src/Widgets/Views/StatusBar.cpp
    core/src/Widgets/Primitives/RichText.cpp
    core/src/Widgets/Primitives/Avatar.cpp
    core/src/Widgets/Overlays/Tooltip.cpp
    core/src/Widgets/Overlays/Popover.cpp
    core/src/Widgets/Views/ListView.cpp
    core/src/Widgets/Views/TreeView.cpp
    core/src/Widgets/Views/DataGrid.cpp
    core/src/Widgets/Overlays/ModalDialog.cpp
    core/src/Widgets/Overlays/Drawer.cpp
    core/src/Widgets/Overlays/Toast.cpp
    core/src/Widgets/Primitives/Skeleton.cpp
    core/src/Widgets/Inputs/DatePicker.cpp
    core/src/Widgets/Inputs/ColorPicker.cpp
    core/src/Widgets/Inputs/Rating.cpp
    core/src/Widgets/Windows/Window.cpp
    core/src/Widgets/Windows/FramelessWindow.cpp
    core/src/Widgets/System/TrayIcon.cpp
    core/src/Widgets/System/GlobalHotkey.cpp
    core/src/Widgets/System/AppBar.cpp
    core/src/Widgets/System/FileDropTarget.cpp
    core/src/Widgets/Views/VideoSurface.cpp
    core/src/Diagnostics.cpp
    core/src/StyleSheet.cpp
    core/src/Animator.cpp
    core/src/AnimationEngine.cpp
    core/src/Animation/AnimEasing.cpp
    core/src/Animation/Timeline.cpp
    core/src/Animation/AnimationStateMachine.cpp
    core/src/Animation/AnimationDirector.cpp
    core/src/FrameArena.cpp
    core/src/InputPipeline.cpp
    core/src/HitTestGrid.cpp
    core/src/FocusScope.cpp
    core/src/Controls.cpp
    core/src/ShelfRowAtlas.cpp
    core/src/VfsAssetManager.cpp
    core/src/Element.cpp
    core/src/Document.cpp
)
add_library(NovaUI::Core ALIAS NovaUICore)
add_library(NovaUI3 ALIAS NovaUICore)

target_include_directories(NovaUICore PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/core/include>
    $<BUILD_INTERFACE:${NOVAUI_GEN_DIR}>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(NovaUICore PUBLIC
    pugixml::pugixml
    yoga::yogacore
)
if(NOVAUI_BUILD_PROFILE STREQUAL "Debug")
    target_compile_definitions(NovaUICore PUBLIC NOVAUI_ACTIVE_PROFILE=0)
elseif(NOVAUI_BUILD_PROFILE STREQUAL "Beta")
    target_compile_definitions(NovaUICore PUBLIC NOVAUI_ACTIVE_PROFILE=1)
elseif(NOVAUI_BUILD_PROFILE STREQUAL "Release")
    target_compile_definitions(NovaUICore PUBLIC NOVAUI_ACTIVE_PROFILE=2)
elseif(NOVAUI_BUILD_PROFILE STREQUAL "Production")
    target_compile_definitions(NovaUICore PUBLIC NOVAUI_ACTIVE_PROFILE=3)
else()
    target_compile_definitions(NovaUICore PUBLIC
        $<$<CONFIG:Debug>:NOVAUI_ACTIVE_PROFILE=0>
        $<$<CONFIG:RelWithDebInfo>:NOVAUI_ACTIVE_PROFILE=1>
        $<$<CONFIG:Release>:NOVAUI_ACTIVE_PROFILE=2>
        $<$<CONFIG:MinSizeRel>:NOVAUI_ACTIVE_PROFILE=3>
    )
endif()
if(MSVC)
    target_compile_options(NovaUICore PRIVATE /utf-8 /W4)
else()
    target_compile_options(NovaUICore PRIVATE -Wall -Wextra)
endif()

# ============================================================================
# Target 1.5: NovaUI::IO (Independent External Input/Output Device Engine)
# Strictly ZERO <Windows.h> — Gamepads, HID, Serial, MIDI, Haptics, Replay
# ============================================================================
add_library(NovaUIIO STATIC
    io/src/IOEngine.cpp
)
add_library(NovaUI::IO ALIAS NovaUIIO)
target_include_directories(NovaUIIO PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/io/include>
    $<INSTALL_INTERFACE:include>
)
if(MSVC)
    target_compile_options(NovaUIIO PRIVATE /utf-8 /W4)
else()
    target_compile_options(NovaUIIO PRIVATE -Wall -Wextra)
endif()

# ============================================================================
# Target 2: NovaUI::Win32D2D (Direct2D 1.3 + DirectWrite + DirectComposition)
# ============================================================================
if(NOVAUI_BUILD_WIN32_D2D AND WIN32)
    add_library(NovaUIWin32D2D STATIC
        backends/win32-d2d/src/Win32Diagnostics.cpp
        backends/win32-d2d/src/Win32PlatformServices.cpp
        backends/win32-d2d/src/Win32XInputDevice.cpp
        backends/win32-d2d/src/VectorIconLibrary.cpp
        backends/win32-d2d/src/D2DRenderBackend.cpp
        backends/win32-d2d/src/Win32MessageRouter.cpp
        backends/win32-d2d/src/PopupWindowHost.cpp
        backends/win32-d2d/src/Win32WindowHost.cpp
        backends/win32-d2d/src/Win32SystemHosts.cpp
        backends/win32-d2d/src/Win32AccessibilityBridge.cpp
        backends/win32-d2d/src/HotReloadWatcher.cpp
    )
    add_library(NovaUI::Win32D2D ALIAS NovaUIWin32D2D)
    add_library(NovaUI3BackendWin32 ALIAS NovaUIWin32D2D)

    # Platform-Isolated Runtime target for external apps:
    # Links Win32D2D PRIVATELY so external apps NEVER see <Windows.h>, HWND, or D2D headers!
    add_library(NovaUIRuntime STATIC
        backends/win32-d2d/src/Win32PlatformWindowFactory.cpp
    )
    add_library(NovaUI::Runtime ALIAS NovaUIRuntime)
    target_link_libraries(NovaUIRuntime
        PUBLIC NovaUI::Core
        PRIVATE NovaUI::Win32D2D
    )
    if(MSVC)
        target_compile_options(NovaUIRuntime PRIVATE /utf-8 /W4)
    endif()

    target_include_directories(NovaUIWin32D2D PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/backends/win32-d2d/include>
        $<INSTALL_INTERFACE:include>
    )
    target_link_libraries(NovaUIWin32D2D PUBLIC
        NovaUI::Core
        NovaUI::IO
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
# Target 3: NovaUI::Headless (CI Snapshot Consumer & Deterministic TextEngine)
# ============================================================================
add_library(NovaUIHeadless STATIC
    backends/headless/src/HeadlessBackend.cpp
)
add_library(NovaUI::Headless ALIAS NovaUIHeadless)
target_include_directories(NovaUIHeadless PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/backends/headless/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(NovaUIHeadless PUBLIC NovaUI::Core)
if(MSVC)
    target_compile_options(NovaUIHeadless PRIVATE /utf-8 /W4)
else()
    target_compile_options(NovaUIHeadless PRIVATE -Wall -Wextra)
endif()

# ============================================================================
# Target 4: NovaUI::D3D12 (Game GPU Batch Builder & Interface Contracts)
# ============================================================================
add_library(NovaUID3D12 STATIC
    backends/d3d12/src/D3D12BatchBuilder.cpp
)
add_library(NovaUI::D3D12 ALIAS NovaUID3D12)
target_include_directories(NovaUID3D12 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/backends/d3d12/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(NovaUID3D12 PUBLIC NovaUI::Core)
if(MSVC)
    target_compile_options(NovaUID3D12 PRIVATE /utf-8 /W4)
else()
    target_compile_options(NovaUID3D12 PRIVATE -Wall -Wextra)
endif()

# ============================================================================
# Target 5: NovaUI::DevTools (Zero-Overhead Dormant F12 Inspector)
# ============================================================================
add_library(NovaUIDevTools INTERFACE)
add_library(NovaUI::DevTools ALIAS NovaUIDevTools)
target_include_directories(NovaUIDevTools INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/devtools/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(NovaUIDevTools INTERFACE NovaUI::Core)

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

    add_executable(NovaUIV06Tests tests/NovaUIV06Tests.cpp)
    target_link_libraries(NovaUIV06Tests PRIVATE NovaUI::Core NovaUI::Headless NovaUI::D3D12 NovaUI::DevTools)
    if(MSVC)
        target_compile_options(NovaUIV06Tests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIV06Tests COMMAND NovaUIV06Tests)

    add_executable(NovaUIDiagnosticsTests tests/NovaUIDiagnosticsTests.cpp)
    target_link_libraries(NovaUIDiagnosticsTests PRIVATE NovaUI::Core)
    if(MSVC)
        target_compile_options(NovaUIDiagnosticsTests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIDiagnosticsTests COMMAND NovaUIDiagnosticsTests)

    add_executable(NovaUIV07Tests tests/NovaUIV07Tests.cpp)
    target_link_libraries(NovaUIV07Tests PRIVATE NovaUI::Core NovaUI::Headless)
    if(MSVC)
        target_compile_options(NovaUIV07Tests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIV07Tests COMMAND NovaUIV07Tests)

    add_executable(NovaUIIOTests tests/NovaUIIOTests.cpp)
    target_link_libraries(NovaUIIOTests PRIVATE NovaUI::IO)
    if(MSVC)
        target_compile_options(NovaUIIOTests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIIOTests COMMAND NovaUIIOTests)

    add_executable(NovaUIV10Tests tests/NovaUIV10Tests.cpp)
    target_link_libraries(NovaUIV10Tests PRIVATE NovaUI::Core NovaUI::D3D12 NovaUI::DevTools NovaUI::Headless)
    if(MSVC)
        target_compile_options(NovaUIV10Tests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIV10Tests COMMAND NovaUIV10Tests)

    add_executable(NovaUIPhase1Tests tests/NovaUIPhase1Tests.cpp)
    target_link_libraries(NovaUIPhase1Tests PRIVATE NovaUI::Core)
    if(NOVAUI_BUILD_WIN32_D2D AND WIN32)
        target_link_libraries(NovaUIPhase1Tests PRIVATE NovaUI::Win32D2D)
        target_compile_definitions(NovaUIPhase1Tests PRIVATE NOVAUI_HAS_WIN32_D2D=1)
    endif()
    if(MSVC)
        target_compile_options(NovaUIPhase1Tests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIPhase1Tests COMMAND NovaUIPhase1Tests)

    add_executable(NovaUIPhase2Tests tests/NovaUIPhase2Tests.cpp)
    target_link_libraries(NovaUIPhase2Tests PRIVATE NovaUI::Core)
    if(MSVC)
        target_compile_options(NovaUIPhase2Tests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIPhase2Tests COMMAND NovaUIPhase2Tests)

    add_executable(NovaUIWave1Tests tests/NovaUIWave1Tests.cpp)
    target_link_libraries(NovaUIWave1Tests PRIVATE NovaUI::Core)
    if(MSVC)
        target_compile_options(NovaUIWave1Tests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIWave1Tests COMMAND NovaUIWave1Tests)

    add_executable(NovaUIWave2Tests tests/NovaUIWave2Tests.cpp)
    target_link_libraries(NovaUIWave2Tests PRIVATE NovaUI::Core)
    if(MSVC)
        target_compile_options(NovaUIWave2Tests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIWave2Tests COMMAND NovaUIWave2Tests)

    add_executable(NovaUIWave3Tests tests/NovaUIWave3Tests.cpp)
    target_link_libraries(NovaUIWave3Tests PRIVATE NovaUI::Core)
    if(MSVC)
        target_compile_options(NovaUIWave3Tests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIWave3Tests COMMAND NovaUIWave3Tests)

    add_executable(NovaUIWave4Tests tests/NovaUIWave4Tests.cpp)
    target_link_libraries(NovaUIWave4Tests PRIVATE NovaUI::Core)
    if(MSVC)
        target_compile_options(NovaUIWave4Tests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIWave4Tests COMMAND NovaUIWave4Tests)

    add_executable(NovaUIWave5Tests tests/NovaUIWave5Tests.cpp)
    target_link_libraries(NovaUIWave5Tests PRIVATE NovaUI::Core)
    if(MSVC)
        target_compile_options(NovaUIWave5Tests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIWave5Tests COMMAND NovaUIWave5Tests)

    add_executable(NovaUIAnimationTests tests/NovaUIAnimationTests.cpp)
    target_link_libraries(NovaUIAnimationTests PRIVATE NovaUI::Core)
    if(MSVC)
        target_compile_options(NovaUIAnimationTests PRIVATE /utf-8 /W4)
    endif()
    add_test(NAME NovaUIAnimationTests COMMAND NovaUIAnimationTests)

    if(NOVAUI_BUILD_WIN32_D2D AND WIN32)
        add_executable(NovaUIM3CommercialTests tests/NovaUIM3CommercialTests.cpp)
        target_link_libraries(NovaUIM3CommercialTests PRIVATE NovaUI::Win32D2D NovaUI::Core NovaUI::DevTools)
        if(MSVC)
            target_compile_options(NovaUIM3CommercialTests PRIVATE /utf-8 /W4)
        endif()
        add_test(NAME NovaUIM3CommercialTests COMMAND NovaUIM3CommercialTests)
    endif()
endif()

# ============================================================================
# Standalone Examples
# ============================================================================
if(NOVAUI_BUILD_EXAMPLES)
    add_executable(game_hud_io_demo examples/game_hud_io_demo/main.cpp)
    target_link_libraries(game_hud_io_demo PRIVATE
        NovaUI::Core NovaUI::IO NovaUI::D3D12 NovaUI::Headless NovaUI::DevTools)
    if(MSVC)
        target_compile_options(game_hud_io_demo PRIVATE /utf-8 /W4)
    endif()
endif()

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

    # 10 Commercial Real-World Scenario Verification Apps (Milestone 2)
    set(NOVAUI_SCENARIO_APPS
        01_markdown_reader
        02_code_editor
        03_music_player
        04_video_player
        05_motion_studio
        06_file_manager
        07_settings_center
        08_kanban_board
        09_bi_dashboard
        10_desktop_shell
    )
    foreach(SCENARIO_NAME IN LISTS NOVAUI_SCENARIO_APPS)
        set(TGT "scenario_${SCENARIO_NAME}")
        add_executable(${TGT} "examples/scenarios/${SCENARIO_NAME}/main.cpp")
        target_include_directories(${TGT} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/examples/scenarios")
        target_link_libraries(${TGT} PRIVATE NovaUI::Runtime)
        if(MSVC)
            target_compile_options(${TGT} PRIVATE /utf-8 /W4)
        endif()
        if(NOVAUI_BUILD_TESTS)
            add_test(
                NAME "Scenario_${SCENARIO_NAME}"
                COMMAND ${TGT} --capture "${CMAKE_BINARY_DIR}/scenario_captures/${SCENARIO_NAME}.png"
            )
        endif()
    endforeach()
endif()

# ============================================================================
# SDK Installation & CMake find_package(NovaUI CONFIG) Export
# ============================================================================
include(CMakePackageConfigHelpers)
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/NovaUIConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/NovaUIConfig.cmake"
    INSTALL_DESTINATION lib/cmake/NovaUI
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/NovaUIConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(DIRECTORY core/include/ DESTINATION include)
install(DIRECTORY devtools/include/ DESTINATION include)
install(DIRECTORY theme/ DESTINATION share/NovaUI/theme)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/NovaUIConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/NovaUIConfigVersion.cmake"
    DESTINATION lib/cmake/NovaUI
)

# ============================================================================
# SDK Install Rules (Platform-Isolated Headers & Libraries)
# ============================================================================
include(GNUInstallDirs)
install(DIRECTORY core/include/NovaUI3 DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY devtools/include/NovaUI3DevTools DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY theme/ DESTINATION ${CMAKE_INSTALL_DATADIR}/NovaUI/theme)
install(TARGETS NovaUICore NovaUIIO NovaUIHeadless NovaUID3D12 NovaUIDevTools NovaUIC
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
if(NOVAUI_BUILD_WIN32_D2D AND WIN32)
    install(TARGETS NovaUIRuntime NovaUIWin32D2D
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )
endif()
