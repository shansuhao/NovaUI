#include "NovaPlatformSDK/PlatformLoader.h"

#include <cassert>
#include <cstring>
#include <iostream>

// NOTE: Zero <Windows.h>, zero COM, zero NovaUI::Win32D2D headers!
// Dynamically loads NovaPlatformWin32.dll via pure C ABI (WPF/Win32 DLL SDK layering).

int main() {
    novaui3::platform::PlatformLibrary platform;
    const bool loaded = platform.Load("NovaPlatformWin32.dll");
    assert(loaded && platform.IsLoaded());

    const NovaPlatformInfo info = platform.GetInfo();
    assert(info.abiVersion == NOVA_PLATFORM_ABI_VERSION);
    assert(std::strcmp(info.backendName, "NovaPlatformWin32-D2D") == 0);
    assert(platform.HasCapability(NOVA_CAP_D2D_GPU));
    assert(platform.HasCapability(NOVA_CAP_HIGH_DPI));
    assert(platform.HasCapability(NOVA_CAP_CLIPBOARD));

    const float dpi = platform.PrimaryDpiScale();
    assert(dpi >= 0.5f && dpi <= 8.0f);

    const double t0 = platform.MonotonicTimeMs();
    const double t1 = platform.MonotonicTimeMs();
    assert(t1 >= t0);

    const NovaPlatformRect work = platform.PrimaryWorkArea();
    assert(work.width > 0 && work.height > 0);

    (void)platform.IsSystemDarkTheme();
    platform.Unload();
    assert(!platform.IsLoaded());

    std::cout << "[NovaUIPlatformDllTests] ALL PASSED (NovaPlatformWin32.dll dynamic ABI v3.2.0 verified, zero Win32 headers)\n";
    return 0;
}
