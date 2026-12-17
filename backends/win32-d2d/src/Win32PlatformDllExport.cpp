#ifndef NOVA_PLATFORM_DLL_BUILD
    #define NOVA_PLATFORM_DLL_BUILD 1
#endif

#include "NovaPlatformSDK/PlatformABI.h"

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
    #define NOMINMAX
#endif
#include <Windows.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

int Win32GetInfo(NovaPlatformInfo* outInfo) {
    if (!outInfo) return -1;
    std::memset(outInfo, 0, sizeof(*outInfo));
    outInfo->abiVersion = NOVA_PLATFORM_ABI_VERSION;
    outInfo->capabilities =
        NOVA_CAP_D2D_GPU |
        NOVA_CAP_HIGH_DPI |
        NOVA_CAP_MICA_BACKDROP |
        NOVA_CAP_SYSTEM_TRAY |
        NOVA_CAP_GLOBAL_HOTKEY |
        NOVA_CAP_UIA_A11Y |
        NOVA_CAP_FILE_DROP |
        NOVA_CAP_CLIPBOARD;
    std::snprintf(outInfo->backendName, sizeof(outInfo->backendName), "%s", "NovaPlatformWin32-D2D");
    std::snprintf(outInfo->osName, sizeof(outInfo->osName), "%s", "Windows-x64");
    return 0;
}

double Win32GetMonotonicTimeMs(void) {
    static LARGE_INTEGER freq = [] {
        LARGE_INTEGER f{};
        ::QueryPerformanceFrequency(&f);
        return f;
    }();
    LARGE_INTEGER now{};
    ::QueryPerformanceCounter(&now);
    return freq.QuadPart > 0 ? (static_cast<double>(now.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart)) : 0.0;
}

float Win32GetPrimaryDpiScale(void) {
    const UINT dpi = ::GetDpiForSystem();
    return dpi > 0 ? static_cast<float>(dpi) / 96.0f : 1.0f;
}

int Win32IsSystemDarkTheme(void) {
    DWORD value = 1;
    DWORD size = sizeof(value);
    const LSTATUS st = ::RegGetValueW(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme",
        RRF_RT_REG_DWORD,
        nullptr,
        &value,
        &size);
    if (st != ERROR_SUCCESS) return 1;
    return value == 0 ? 1 : 0;
}

int Win32GetPrimaryWorkArea(NovaPlatformRect* outRect) {
    if (!outRect) return -1;
    RECT rc{};
    if (!::SystemParametersInfoW(SPI_GETWORKAREA, 0, &rc, 0)) {
        outRect->x = 0;
        outRect->y = 0;
        outRect->width = ::GetSystemMetrics(SM_CXSCREEN);
        outRect->height = ::GetSystemMetrics(SM_CYSCREEN);
        return 0;
    }
    outRect->x = rc.left;
    outRect->y = rc.top;
    outRect->width = rc.right - rc.left;
    outRect->height = rc.bottom - rc.top;
    return 0;
}

int32_t Win32GetClipboardUtf8(char* outBuf, uint32_t bufCapacity) {
    if (!::OpenClipboard(nullptr)) return -1;
    int32_t result = 0;
    HANDLE hData = ::GetClipboardData(CF_UNICODETEXT);
    if (hData) {
        const auto* wstr = static_cast<const wchar_t*>(::GlobalLock(hData));
        if (wstr) {
            const int needed = ::WideCharToMultiByte(CP_UTF8, 0, wstr, -1, nullptr, 0, nullptr, nullptr);
            if (needed > 1) {
                const int32_t payloadLen = needed - 1;
                if (!outBuf || bufCapacity == 0) {
                    result = payloadLen;
                } else {
                    const int written = ::WideCharToMultiByte(
                        CP_UTF8, 0, wstr, -1, outBuf, static_cast<int>(bufCapacity), nullptr, nullptr);
                    result = written > 0 ? (written - 1) : -1;
                }
            }
            ::GlobalUnlock(hData);
        }
    }
    ::CloseClipboard();
    return result;
}

int Win32SetClipboardUtf8(const char* utf8Text) {
    if (!utf8Text) return 0;
    const int wideLen = ::MultiByteToWideChar(CP_UTF8, 0, utf8Text, -1, nullptr, 0);
    if (wideLen <= 0) return 0;
    HGLOBAL hMem = ::GlobalAlloc(GMEM_MOVEABLE, static_cast<size_t>(wideLen) * sizeof(wchar_t));
    if (!hMem) return 0;
    auto* dest = static_cast<wchar_t*>(::GlobalLock(hMem));
    if (!dest) {
        ::GlobalFree(hMem);
        return 0;
    }
    ::MultiByteToWideChar(CP_UTF8, 0, utf8Text, -1, dest, wideLen);
    ::GlobalUnlock(hMem);

    if (!::OpenClipboard(nullptr)) {
        ::GlobalFree(hMem);
        return 0;
    }
    ::EmptyClipboard();
    if (!::SetClipboardData(CF_UNICODETEXT, hMem)) {
        ::CloseClipboard();
        ::GlobalFree(hMem);
        return 0;
    }
    ::CloseClipboard();
    return 1;
}

} // namespace

extern "C" NOVA_PLATFORM_API int NovaPlatform_GetVTable(uint32_t expectedAbiVersion, NovaPlatformVTable* outTable) {
    if (!outTable || expectedAbiVersion != NOVA_PLATFORM_ABI_VERSION) {
        return -1;
    }
    std::memset(outTable, 0, sizeof(*outTable));
    outTable->abiVersion = NOVA_PLATFORM_ABI_VERSION;
    outTable->structSize = static_cast<uint32_t>(sizeof(NovaPlatformVTable));
    outTable->getInfo = &Win32GetInfo;
    outTable->getMonotonicTimeMs = &Win32GetMonotonicTimeMs;
    outTable->getPrimaryDpiScale = &Win32GetPrimaryDpiScale;
    outTable->isSystemDarkTheme = &Win32IsSystemDarkTheme;
    outTable->getPrimaryWorkArea = &Win32GetPrimaryWorkArea;
    outTable->getClipboardUtf8 = &Win32GetClipboardUtf8;
    outTable->setClipboardUtf8 = &Win32SetClipboardUtf8;
    return 0;
}
