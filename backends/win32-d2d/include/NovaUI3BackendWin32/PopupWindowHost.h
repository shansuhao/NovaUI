#pragma once

#include <Windows.h>
#include <functional>
#include <string>
#include "NovaUI3/Document.h"
#include "NovaUI3BackendWin32/D2DRenderBackend.h"
#include "NovaUI3BackendWin32/Win32MessageRouter.h"

namespace novaui3::win32 {

enum class BackdropMode : std::uint8_t {
    None = 0,     // Pure DirectComposition transparent alpha
    Acrylic,      // Win11 DWMSBT_TRANSIENTWINDOW (real-time desktop blur)
    Mica,         // Win11 DWMSBT_MAINWINDOW
    MicaAlt       // Win11 DWMSBT_TABBEDWINDOW
};

struct PopupWindowOptions {
    std::wstring title{L"NovaMenu"};
    int screenX{240};
    int screenY{180};
    float maxWidthDip{320.0f};
    float maxHeightDip{640.0f};
    float shadowMarginDip{24.0f}; // Extra transparent gutter for GPU Gaussian drop shadow
    bool dismissOnDeactivate{true};
    bool dismissOnEscape{true};
    bool acceptFileDrop{true};
    bool noActivate{false}; // true => WS_EX_NOACTIVATE + MA_NOACTIVATE (Dynamic Island / Tooltip / Non-Activating Overlay)
    BackdropMode backdrop{BackdropMode::None};
    bool darkMode{true};
};

// ============================================================================
// PopupWindowHost: Frameless Top-Level DirectComposition Popup Window
//   - Per-Monitor DPI V2 aware
//   - Strictly event-driven 0fps idle loop (zero CPU burn when still!)
//   - Smooth 60-144Hz animation pump ONLY while springs/keyframes are active
// ============================================================================
class PopupWindowHost {
public:
    PopupWindowHost();
    ~PopupWindowHost();

    PopupWindowHost(const PopupWindowHost&) = delete;
    PopupWindowHost& operator=(const PopupWindowHost&) = delete;

    bool Create(UIDocument& doc, D2DRenderBackend& backend, const PopupWindowOptions& opts);
    void ShowAndRunModal();
    void Close();
    void RecalculateWindowSizeToContent();

    void SetOnKeyDown(std::function<bool(std::uint32_t)> fn) { m_onKeyDown = std::move(fn); }
    void SetOnTextChar(std::function<bool(wchar_t)> fn) { m_onTextChar = std::move(fn); }
    void SetOnDismiss(std::function<void()> fn) { m_onDismiss = std::move(fn); }
    void SetDispatcher(UiDispatcher* dispatcher);
    void ApplyBackdrop(BackdropMode mode, bool darkMode);

    [[nodiscard]] HWND Handle() const noexcept { return m_hwnd; }
    [[nodiscard]] float DpiScale() const noexcept { return m_dpiScale; }
    [[nodiscard]] Win32MessageRouter& MessageRouter() noexcept { return m_router; }

private:
    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);
    void RegisterPointerRoutes();
    void RegisterKeyboardRoutes();
    void RegisterSystemRoutes();
    void RenderIfNeeded();
    void ClampPositionToWorkArea(int& xPx, int& yPx, int wPx, int hPx) const;

    Win32MessageRouter m_router;

    HWND m_hwnd{nullptr};
    UIDocument* m_doc{nullptr};
    D2DRenderBackend* m_backend{nullptr};
    PopupWindowOptions m_opts{};
    RenderCommandList m_cmdList;

    float m_dpiScale{1.0f};
    float m_clientWidthDip{300.0f};
    float m_clientHeightDip{400.0f};
    bool m_trackingMouse{false};
    bool m_closing{false};

    std::function<bool(std::uint32_t)> m_onKeyDown;
    std::function<bool(wchar_t)> m_onTextChar;
    std::function<void()> m_onDismiss;
    UiDispatcher* m_dispatcher{nullptr};
};

} // namespace novaui3::win32
