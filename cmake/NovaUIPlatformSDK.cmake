# ============================================================================
# NovaUIPlatformSDK.cmake — Layer 0 Binary DLL SDK Isolation (WPF/Win32 Model)
# ============================================================================
add_library(NovaUIPlatformSDK STATIC
    platform-sdk/src/PlatformLoader.cpp
)
add_library(NovaUI::PlatformSDK ALIAS NovaUIPlatformSDK)
target_include_directories(NovaUIPlatformSDK PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/platform-sdk/include>
    $<INSTALL_INTERFACE:include>
)
novaui_apply_warnings(NovaUIPlatformSDK)

if(WIN32)
    # Compiled as an independent DLL exporting ONLY pure C ABI (NovaPlatform_GetVTable).
    # Zero <Windows.h> or COM types ever leak to NovaUI::Core or application code.
    add_library(NovaPlatformWin32 SHARED
        backends/win32-d2d/src/Win32PlatformDllExport.cpp
    )
    add_library(NovaUI::PlatformWin32Dll ALIAS NovaPlatformWin32)
    target_include_directories(NovaPlatformWin32 PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/platform-sdk/include
    )
    target_compile_definitions(NovaPlatformWin32 PRIVATE
        NOVA_PLATFORM_DLL_BUILD=1 UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN
    )
    target_link_libraries(NovaPlatformWin32 PRIVATE user32 advapi32)
    novaui_apply_warnings(NovaPlatformWin32)
endif()
