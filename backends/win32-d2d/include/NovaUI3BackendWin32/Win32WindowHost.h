#pragma once

#include <Windows.h>
#include <functional>
#include <string>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Document.h"
#include "NovaUI3BackendWin32/D2DRenderBackend.h"
#include "NovaUI3BackendWin32/Win32MessageRouter.h"

namespace novaui3::win32 {

struct Win32WindowOptions {
    std::wstring title{L"NovaUI Application"};
    int widthDip{1080};
    int heightDip{720};
    bool frameless{false};
    bool micaBackdrop{true};
    bool resizable{true};
    bool acceptFileDrop{true};
    float captionHeightDip{36.0f};
};

// ============================================================================
// Win32WindowHost: Commercial Top-Level Desktop Window Host
//   - Standard & Frameless (Mica + Aero Snap WM_NCHITTEST)
//   - Live WM_DPICHANGED multi-monitor scaling
//   - WM_DROPFILES file drag-and-drop & ImmSetCompositionWindow IME positioning
//   - 0fps idle sleep when no animations are active
// ============================================================================
class Win32WindowHost {
public:
    Win32WindowHost();
    ~Win32WindowHost();

    Win32WindowHost(const Win32WindowHost&) = delete;
    Win32WindowHost& operator=(const Win32WindowHost&) = delete;

    bool Create(const Win32WindowOptions& opts, UIDocument* doc);
    void Show(int nCmdShow = SW_SHOW);
    void Close();
    void RequestRender();
    int RunMessageLoop(const std::function<bool(float dt)>& onTick = nullptr);

    [[nodiscard]] HWND Hwnd() const noexcept { return m_hwnd; }
    [[nodiscard]] float DpiScale() const noexcept { return m_dpiScale; }
    [[nodiscard]] D2DRenderBackend& Backend() noexcept { return m_backend; }

    Delegate<const std::vector<std::string>&>& OnFilesDropped() noexcept { return m_onFilesDropped; }
    Delegate<int>& OnHotkeyPressed() noexcept { return m_onHotkeyPressed; }

private:
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT HandleMessage(UINT msg, WPARAM wp, LPARAM lp);
    void RegisterRoutes();
    void ApplyBackdrop();
    void RenderNow();
    void SyncImePosition();

    Win32WindowOptions m_opts{};
    UIDocument* m_doc{nullptr};
    HWND m_hwnd{nullptr};
    D2DRenderBackend m_backend;
    Win32MessageRouter m_router;
    RenderCommandList m_cmdList;
    float m_dpiScale{1.0f};
    int m_widthPx{0};
    int m_heightPx{0};
    bool m_needsRender{true};
    Delegate<const std::vector<std::string>&> m_onFilesDropped;
    Delegate<int> m_onHotkeyPressed;
};

} // namespace novaui3::win32
