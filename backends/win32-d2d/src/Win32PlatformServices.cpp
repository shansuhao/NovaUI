#include "NovaUI3BackendWin32/Win32PlatformServices.h"
#include <Windows.h>
#include <cstring>

namespace novaui3::win32 {

std::string Win32PlatformServices::GetClipboardUtf8(std::size_t maxBytes) {
    if (!::OpenClipboard(nullptr)) return {};
    std::string result;
    if (HANDLE hData = ::GetClipboardData(CF_UNICODETEXT)) {
        if (const auto* wptr = static_cast<const wchar_t*>(::GlobalLock(hData))) {
            result = WideToUtf8(std::wstring_view(wptr));
            ::GlobalUnlock(hData);
        }
    }
    ::CloseClipboard();
    return TruncateUtf8Safe(result, maxBytes);
}

bool Win32PlatformServices::SetClipboardUtf8(std::string_view utf8) {
    const std::wstring wide = Utf8ToWide(utf8);
    const std::size_t bytes = (wide.size() + 1u) * sizeof(wchar_t);
    HGLOBAL hMem = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!hMem) return false;
    void* dst = ::GlobalLock(hMem);
    if (!dst) {
        ::GlobalFree(hMem);
        return false;
    }
    std::memcpy(dst, wide.c_str(), bytes);
    ::GlobalUnlock(hMem);

    if (!::OpenClipboard(nullptr)) {
        ::GlobalFree(hMem);
        return false;
    }
    ::EmptyClipboard();
    const bool ok = (::SetClipboardData(CF_UNICODETEXT, hMem) != nullptr);
    ::CloseClipboard();
    if (!ok) ::GlobalFree(hMem);
    return ok;
}

void Win32PlatformServices::SetCursor(CursorShape shape) {
    LPCWSTR idc = IDC_ARROW;
    switch (shape) {
        case CursorShape::Hand:       idc = IDC_HAND; break;
        case CursorShape::IBeam:      idc = IDC_IBEAM; break;
        case CursorShape::ResizeNS:   idc = IDC_SIZENS; break;
        case CursorShape::ResizeEW:   idc = IDC_SIZEWE; break;
        case CursorShape::ResizeNWSE: idc = IDC_SIZENWSE; break;
        case CursorShape::ResizeNESW: idc = IDC_SIZENESW; break;
        case CursorShape::NotAllowed: idc = IDC_NO; break;
        case CursorShape::Arrow:
        default:                      idc = IDC_ARROW; break;
    }
    ::SetCursor(::LoadCursorW(nullptr, idc));
}

SystemPreferences Win32PlatformServices::QuerySystemPreferences() {
    SystemPreferences prefs{};

    // Query ReducedMotion via SPI_GETCLIENTAREAANIMATION (FALSE => user disabled animations)
    BOOL animationsEnabled = TRUE;
    if (::SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animationsEnabled, 0)) {
        prefs.reducedMotion = (animationsEnabled == FALSE);
    }

    // Query Windows AppsUseLightTheme registry key
    DWORD lightVal = 0;
    DWORD cb = sizeof(lightVal);
    if (::RegGetValueW(
            HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
            L"AppsUseLightTheme",
            RRF_RT_REG_DWORD, nullptr, &lightVal, &cb) == ERROR_SUCCESS) {
        prefs.darkTheme = (lightVal == 0);
    }

    const ViewportMetrics primary = QueryViewportMetricsForPoint(0, 0);
    prefs.primaryDpiScale = primary.dpiScale;
    return prefs;
}

ViewportMetrics Win32PlatformServices::QueryViewportMetricsForPoint(int screenX, int screenY) {
    ViewportMetrics vm{};
    HMONITOR mon = ::MonitorFromPoint(POINT{screenX, screenY}, MONITOR_DEFAULTTONEAREST);
    if (!mon) return vm;

    float dpiScale = 1.0f;
    using GetDpiForMonitorFn = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);
    HMODULE shcore = ::GetModuleHandleW(L"shcore.dll");
    if (!shcore) shcore = ::LoadLibraryW(L"shcore.dll");
    if (shcore) {
        if (auto fn = reinterpret_cast<GetDpiForMonitorFn>(::GetProcAddress(shcore, "GetDpiForMonitor"))) {
            UINT dx = 96, dy = 96;
            if (SUCCEEDED(fn(mon, 0 /*MDT_EFFECTIVE_DPI*/, &dx, &dy)) && dx >= 96) {
                dpiScale = static_cast<float>(dx) / 96.0f;
            }
        }
    }

    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (::GetMonitorInfoW(mon, &mi)) {
        const float physW = static_cast<float>(mi.rcWork.right - mi.rcWork.left);
        const float physH = static_cast<float>(mi.rcWork.bottom - mi.rcWork.top);
        vm.dpiScale      = dpiScale;
        vm.logicalWidth  = physW / dpiScale;
        vm.logicalHeight = physH / dpiScale;
    }
    return vm;
}

} // namespace novaui3::win32
