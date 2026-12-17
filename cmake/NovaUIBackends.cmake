# ============================================================================
# NovaUIBackends.cmake — Pluggable Rendering & OS Backends + DevTools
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
    target_include_directories(NovaUIWin32D2D PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/backends/win32-d2d/include>
        $<INSTALL_INTERFACE:include>
    )
    target_link_libraries(NovaUIWin32D2D PUBLIC
        NovaUI::Core NovaUI::IO lunasvg::lunasvg
        d2d1 d3d11 dcomp dwrite dxgi windowscodecs dxguid dwmapi imm32 shell32 user32 ole32
    )
    novaui_apply_warnings(NovaUIWin32D2D)
    target_compile_definitions(NovaUIWin32D2D PUBLIC UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)

    # Platform-Isolated Runtime target: hides <Windows.h>/D2D via PRIVATE link!
    add_library(NovaUIRuntime STATIC backends/win32-d2d/src/Win32PlatformWindowFactory.cpp)
    add_library(NovaUI::Runtime ALIAS NovaUIRuntime)
    target_link_libraries(NovaUIRuntime PUBLIC NovaUI::Core PRIVATE NovaUI::Win32D2D)
    novaui_apply_warnings(NovaUIRuntime)
endif()

add_library(NovaUIHeadless STATIC backends/headless/src/HeadlessBackend.cpp)
add_library(NovaUI::Headless ALIAS NovaUIHeadless)
target_include_directories(NovaUIHeadless PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/backends/headless/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(NovaUIHeadless PUBLIC NovaUI::Core)
novaui_apply_warnings(NovaUIHeadless)

add_library(NovaUID3D12 STATIC backends/d3d12/src/D3D12BatchBuilder.cpp)
add_library(NovaUI::D3D12 ALIAS NovaUID3D12)
target_include_directories(NovaUID3D12 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/backends/d3d12/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(NovaUID3D12 PUBLIC NovaUI::Core)
novaui_apply_warnings(NovaUID3D12)

add_library(NovaUIDevTools INTERFACE)
add_library(NovaUI::DevTools ALIAS NovaUIDevTools)
target_include_directories(NovaUIDevTools INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/devtools/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(NovaUIDevTools INTERFACE NovaUI::Core)
