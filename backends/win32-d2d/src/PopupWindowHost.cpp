#include "NovaUI3BackendWin32/PopupWindowHost.h"
#include <dwmapi.h>
#include <imm.h>
#include <shellapi.h>
#include <windowsx.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <vector>

namespace novaui3::win32 {

namespace {

constexpr wchar_t kPopupClassName[] = L"NovaUI3_DCompPopupWindow";
constexpr UINT kMsgDispatchWake = WM_APP + 101;
constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
constexpr DWORD kDwmwaWindowCornerPreference = 33;
constexpr DWORD kDwmwaSystemBackdropType = 38;

void RegisterPopupWindowClass(WNDPROC proc) {
    static bool registered = false;
    if (registered) return;
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kPopupClassName;
    if (RegisterClassExW(&wc) != 0) {
        registered = true;
    }
}

float QueryDpiScaleForPoint(int x, int y) {
    HMONITOR mon = MonitorFromPoint(POINT{x, y}, MONITOR_DEFAULTTONEAREST);
    if (!mon) return 1.0f;
    using GetDpiForMonitorFn = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);
    static const GetDpiForMonitorFn s_getDpiForMonitor = []() -> GetDpiForMonitorFn {
        HMODULE shcore = GetModuleHandleW(L"shcore.dll");
        if (!shcore) shcore = LoadLibraryW(L"shcore.dll");
        return shcore
            ? reinterpret_cast<GetDpiForMonitorFn>(GetProcAddress(shcore, "GetDpiForMonitor"))
            : nullptr;
    }();
    if (s_getDpiForMonitor) {
        UINT dx = 96, dy = 96;
        if (SUCCEEDED(s_getDpiForMonitor(mon, 0 /*MDT_EFFECTIVE_DPI*/, &dx, &dy)) && dx >= 96) {
            return static_cast<float>(dx) / 96.0f;
        }
    }
    return 1.0f;
}

} // namespace

PopupWindowHost::PopupWindowHost() {
    RegisterPointerRoutes();
    RegisterKeyboardRoutes();
    RegisterSystemRoutes();
}

PopupWindowHost::~PopupWindowHost() {
    Close();
}

void PopupWindowHost::ClampPositionToWorkArea(int& xPx, int& yPx, int wPx, int hPx) const {
    HMONITOR mon = MonitorFromPoint(POINT{xPx, yPx}, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, &mi)) return;

    const RECT wa = mi.rcWork;
    if (xPx + wPx > wa.right) xPx = std::max(static_cast<int>(wa.left), static_cast<int>(wa.right) - wPx);
    if (yPx + hPx > wa.bottom) yPx = std::max(static_cast<int>(wa.top), static_cast<int>(wa.bottom) - hPx);
    if (xPx < wa.left) xPx = wa.left;
    if (yPx < wa.top) yPx = wa.top;
}

bool PopupWindowHost::Create(UIDocument& doc, D2DRenderBackend& backend, const PopupWindowOptions& opts) {
    m_doc = &doc;
    m_backend = &backend;
    m_opts = opts;
    m_closing = false;

    if (!m_backend->InitializeCore()) return false;
    RegisterPopupWindowClass(&PopupWindowHost::StaticWndProc);

    m_dpiScale = QueryDpiScaleForPoint(opts.screenX, opts.screenY);

    // Measure desired content size via Yoga first!
    m_doc->Layout(opts.maxWidthDip, 0.0f, m_backend);
    const Rect rootRect = m_doc->Root() ? m_doc->Root()->LayoutRect() : Rect{0, 0, 260.0f, 320.0f};
    m_clientWidthDip = std::clamp(std::ceil(rootRect.w), 180.0f, opts.maxWidthDip);
    m_clientHeightDip = std::clamp(std::ceil(rootRect.h), 80.0f, opts.maxHeightDip);

    const int wPx = static_cast<int>(std::ceil(m_clientWidthDip * m_dpiScale));
    const int hPx = static_cast<int>(std::ceil(m_clientHeightDip * m_dpiScale));
    const int gutterPx = static_cast<int>(std::round(opts.shadowMarginDip * m_dpiScale));

    int posX = opts.screenX - gutterPx;
    int posY = opts.screenY - gutterPx;
    ClampPositionToWorkArea(posX, posY, wPx, hPx);

    // WS_EX_NOREDIRECTIONBITMAP enables true GPU DirectComposition premultiplied alpha transparency!
    DWORD exStyle = WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST | WS_EX_TOOLWINDOW;
    if (opts.noActivate) {
        exStyle |= WS_EX_NOACTIVATE;
    }
    m_hwnd = CreateWindowExW(
        exStyle,
        kPopupClassName,
        opts.title.c_str(),
        WS_POPUP,
        posX, posY, wPx, hPx,
        nullptr, nullptr, GetModuleHandleW(nullptr), this);
    if (!m_hwnd) return false;

    if (!m_backend->AttachWindow(m_hwnd, static_cast<unsigned int>(wPx), static_cast<unsigned int>(hPx))) {
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
        return false;
    }

    if (opts.acceptFileDrop) {
        DragAcceptFiles(m_hwnd, TRUE);
    }
    if (opts.backdrop != BackdropMode::None) {
        ApplyBackdrop(opts.backdrop, opts.darkMode);
    }
    if (m_dispatcher) {
        HWND hwndCopy = m_hwnd;
        m_dispatcher->SetWakeCallback([hwndCopy]() {
            if (IsWindow(hwndCopy)) {
                PostMessageW(hwndCopy, kMsgDispatchWake, 0, 0);
            }
        });
    }

    m_doc->Layout(m_clientWidthDip, m_clientHeightDip, m_backend);
    RenderIfNeeded();
    return true;
}

void PopupWindowHost::SetDispatcher(UiDispatcher* dispatcher) {
    m_dispatcher = dispatcher;
    if (m_dispatcher && m_hwnd) {
        HWND hwndCopy = m_hwnd;
        m_dispatcher->SetWakeCallback([hwndCopy]() {
            if (IsWindow(hwndCopy)) {
                PostMessageW(hwndCopy, kMsgDispatchWake, 0, 0);
            }
        });
    }
}

void PopupWindowHost::ApplyBackdrop(BackdropMode mode, bool darkMode) {
    if (!m_hwnd) return;
    const BOOL dark = darkMode ? TRUE : FALSE;
    (void)DwmSetWindowAttribute(m_hwnd, kDwmwaUseImmersiveDarkMode, &dark, sizeof(dark));

    const DWORD corner = 2; // DWMWCP_ROUND
    (void)DwmSetWindowAttribute(m_hwnd, kDwmwaWindowCornerPreference, &corner, sizeof(corner));

    DWORD backdropType = 1; // DWMSBT_NONE
    switch (mode) {
    case BackdropMode::None:    backdropType = 1; break;
    case BackdropMode::Mica:    backdropType = 2; break; // DWMSBT_MAINWINDOW
    case BackdropMode::Acrylic: backdropType = 3; break; // DWMSBT_TRANSIENTWINDOW
    case BackdropMode::MicaAlt: backdropType = 4; break; // DWMSBT_TABBEDWINDOW
    }
    (void)DwmSetWindowAttribute(m_hwnd, kDwmwaSystemBackdropType, &backdropType, sizeof(backdropType));
}

void PopupWindowHost::RecalculateWindowSizeToContent() {
    if (!m_hwnd || !m_doc || !m_backend) return;
    m_doc->Layout(m_opts.maxWidthDip, 0.0f, m_backend);
    const Rect rootRect = m_doc->Root() ? m_doc->Root()->LayoutRect() : Rect{0, 0, 260.0f, 200.0f};
    const float nextW = std::clamp(std::ceil(rootRect.w), 180.0f, m_opts.maxWidthDip);
    const float nextH = std::clamp(std::ceil(rootRect.h), 80.0f, m_opts.maxHeightDip);

    if (std::fabs(nextW - m_clientWidthDip) > 1.0f || std::fabs(nextH - m_clientHeightDip) > 1.0f) {
        m_clientWidthDip = nextW;
        m_clientHeightDip = nextH;
        const int wPx = static_cast<int>(std::ceil(m_clientWidthDip * m_dpiScale));
        const int hPx = static_cast<int>(std::ceil(m_clientHeightDip * m_dpiScale));
        SetWindowPos(m_hwnd, HWND_TOPMOST, 0, 0, wPx, hPx, SWP_NOMOVE | SWP_NOACTIVATE);
        (void)m_backend->Resize(static_cast<unsigned int>(wPx), static_cast<unsigned int>(hPx));
        m_doc->Layout(m_clientWidthDip, m_clientHeightDip, m_backend);
        m_doc->MarkDirty();
    }
}

void PopupWindowHost::ShowAndRunModal() {
    if (!m_hwnd) return;
    ShowWindow(m_hwnd, SW_SHOW);
    SetForegroundWindow(m_hwnd);
    RenderIfNeeded();

    auto lastTick = std::chrono::steady_clock::now();

    // Strictly event-driven 0fps idle loop:
    // Blocks in MsgWaitForMultipleObjects(INFINITE) when no animations are running!
    while (m_hwnd && !m_closing) {
        const bool animating = m_doc && m_doc->HasActiveAnimations();
        const DWORD timeoutMs = animating ? 8u : INFINITE;

        (void)MsgWaitForMultipleObjects(0, nullptr, FALSE, timeoutMs, QS_ALLINPUT);

        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                m_closing = true;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        if (m_closing || !m_hwnd) break;

        const auto now = std::chrono::steady_clock::now();
        const float dt = std::chrono::duration<float>(now - lastTick).count();
        lastTick = now;

        if (m_doc) {
            (void)m_doc->Update(std::clamp(dt, 0.0f, 0.05f));
            RenderIfNeeded();
        }
    }
}

void PopupWindowHost::Close() {
    m_closing = true;
    if (m_hwnd) {
        HWND h = m_hwnd;
        m_hwnd = nullptr;
        DestroyWindow(h);
    }
}

void PopupWindowHost::RenderIfNeeded() {
    if (!m_hwnd || !m_doc || !m_backend) return;
    if (!m_doc->NeedsRedraw()) return;

    m_doc->Layout(m_clientWidthDip, m_clientHeightDip, m_backend);
    m_doc->Paint(m_cmdList);
    (void)m_backend->RenderFrame(m_cmdList, m_clientWidthDip, m_clientHeightDip, m_dpiScale);
    m_doc->ClearDirty();
}

LRESULT CALLBACK PopupWindowHost::StaticWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    PopupWindowHost* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<PopupWindowHost*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hwnd = hwnd;
    } else {
        self = reinterpret_cast<PopupWindowHost*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self) {
        return self->HandleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void PopupWindowHost::RegisterPointerRoutes() {
    auto toDip = [this](int px) noexcept {
        return static_cast<float>(px) / std::max(1.0f, m_dpiScale);
    };

    m_router.On(WM_MOUSEACTIVATE, [this](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> {
        return m_opts.noActivate ? MA_NOACTIVATE : MA_ACTIVATE;
    });

    m_router.On(WM_MOUSEMOVE, [this, toDip](HWND, UINT, WPARAM, LPARAM lParam) -> std::optional<LRESULT> {
        if (!m_trackingMouse) {
            TRACKMOUSEEVENT tme{sizeof(TRACKMOUSEEVENT), TME_LEAVE, m_hwnd, 0};
            TrackMouseEvent(&tme);
            m_trackingMouse = true;
        }
        if (m_doc && m_doc->OnMouseMove(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)))) {
            RenderIfNeeded();
        }
        return 0;
    });

    m_router.On(WM_MOUSELEAVE, [this](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> {
        m_trackingMouse = false;
        if (m_doc && m_doc->OnMouseLeaveWindow()) {
            RenderIfNeeded();
        }
        return 0;
    });

    m_router.On(WM_LBUTTONDOWN, [this, toDip](HWND, UINT, WPARAM, LPARAM lParam) -> std::optional<LRESULT> {
        SetCapture(m_hwnd);
        if (m_doc && m_doc->OnMouseDown(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)), false)) {
            RenderIfNeeded();
        }
        return 0;
    });

    m_router.On(WM_LBUTTONUP, [this, toDip](HWND, UINT, WPARAM, LPARAM lParam) -> std::optional<LRESULT> {
        if (GetCapture() == m_hwnd) ReleaseCapture();
        if (m_doc && m_doc->OnMouseUp(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)), false)) {
            RenderIfNeeded();
        }
        return 0;
    });

    m_router.On(WM_RBUTTONDOWN, [this, toDip](HWND, UINT, WPARAM, LPARAM lParam) -> std::optional<LRESULT> {
        if (m_doc && m_doc->OnMouseDown(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)), true)) {
            RenderIfNeeded();
        }
        return 0;
    });

    m_router.On(WM_MOUSEWHEEL, [this, toDip](HWND, UINT, WPARAM wParam, LPARAM lParam) -> std::optional<LRESULT> {
        POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ScreenToClient(m_hwnd, &pt);
        const short wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam);
        const float scrollDeltaY = -static_cast<float>(wheelDelta) / 120.0f * 48.0f;
        if (m_doc && m_doc->OnMouseWheel(toDip(pt.x), toDip(pt.y), scrollDeltaY)) {
            RenderIfNeeded();
        }
        return 0;
    });
}

void PopupWindowHost::RegisterKeyboardRoutes() {
    m_router.On(WM_KEYDOWN, [this](HWND, UINT, WPARAM wParam, LPARAM) -> std::optional<LRESULT> {
        const auto vk = static_cast<std::uint32_t>(wParam);
        const bool shiftDown = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        const bool ctrlDown = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        if (vk == VK_ESCAPE && m_opts.dismissOnEscape) {
            if (m_onDismiss) m_onDismiss();
            Close();
            return 0;
        }
        if (m_onKeyDown && m_onKeyDown(vk)) {
            RecalculateWindowSizeToContent();
            RenderIfNeeded();
            return 0;
        }
        if (m_doc && m_doc->OnKeyDown(vk, shiftDown, ctrlDown)) {
            RenderIfNeeded();
        }
        return 0;
    });

    m_router.On(WM_CHAR, [this](HWND, UINT, WPARAM wParam, LPARAM) -> std::optional<LRESULT> {
        const auto ch = static_cast<wchar_t>(wParam);
        if (ch == 27) return 0; // Escape handled in WM_KEYDOWN
        if (m_onTextChar && m_onTextChar(ch)) {
            RecalculateWindowSizeToContent();
            RenderIfNeeded();
            return 0;
        }
        if (m_doc && m_doc->OnTextInput(ch)) {
            RenderIfNeeded();
        }
        return 0;
    });

    m_router.On(WM_IME_STARTCOMPOSITION, [this](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> {
        if (m_doc) {
            if (auto caret = m_doc->GetFocusedCaretRect()) {
                if (HIMC himc = ImmGetContext(m_hwnd)) {
                    COMPOSITIONFORM cf{};
                    cf.dwStyle = CFS_POINT;
                    cf.ptCurrentPos.x = static_cast<LONG>(caret->x * m_dpiScale);
                    cf.ptCurrentPos.y = static_cast<LONG>((caret->y + caret->h) * m_dpiScale);
                    ImmSetCompositionWindow(himc, &cf);
                    ImmReleaseContext(m_hwnd, himc);
                }
            }
        }
        return std::nullopt; // Fall through to DefWindowProcW
    });
}

void PopupWindowHost::RegisterSystemRoutes() {
    m_router.On(WM_DROPFILES, [this](HWND, UINT, WPARAM wParam, LPARAM) -> std::optional<LRESULT> {
        auto hDrop = reinterpret_cast<HDROP>(wParam);
        POINT pt{};
        DragQueryPoint(hDrop, &pt);
        const UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
        std::vector<std::wstring> paths;
        paths.reserve(count);
        for (UINT i = 0; i < count; ++i) {
            const UINT len = DragQueryFileW(hDrop, i, nullptr, 0);
            if (len > 0) {
                std::wstring p(len, L'\0');
                DragQueryFileW(hDrop, i, p.data(), len + 1);
                paths.push_back(std::move(p));
            }
        }
        DragFinish(hDrop);
        if (m_doc && !paths.empty()) {
            const float invScale = 1.0f / std::max(1.0f, m_dpiScale);
            if (m_doc->OnDropFiles(static_cast<float>(pt.x) * invScale, static_cast<float>(pt.y) * invScale, paths)) {
                RenderIfNeeded();
            }
        }
        return 0;
    });

    m_router.On(kMsgDispatchWake, [this](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> {
        if (m_dispatcher && m_dispatcher->Drain() > 0) {
            RecalculateWindowSizeToContent();
            RenderIfNeeded();
        }
        return 0;
    });

    m_router.On(WM_ACTIVATE, [this](HWND, UINT, WPARAM wParam, LPARAM) -> std::optional<LRESULT> {
        if (LOWORD(wParam) == WA_INACTIVE && m_opts.dismissOnDeactivate && !m_closing) {
            if (m_onDismiss) m_onDismiss();
            Close();
        }
        return 0;
    });

    m_router.On(WM_DPICHANGED, [this](HWND, UINT, WPARAM wParam, LPARAM lParam) -> std::optional<LRESULT> {
        const UINT newDpi = HIWORD(wParam);
        if (newDpi >= 96) {
            m_dpiScale = static_cast<float>(newDpi) / 96.0f;
            const auto* suggested = reinterpret_cast<const RECT*>(lParam);
            const int wPx = static_cast<int>(std::ceil(m_clientWidthDip * m_dpiScale));
            const int hPx = static_cast<int>(std::ceil(m_clientHeightDip * m_dpiScale));
            SetWindowPos(m_hwnd, HWND_TOPMOST, suggested->left, suggested->top, wPx, hPx, SWP_NOACTIVATE);
            (void)m_backend->Resize(static_cast<unsigned int>(wPx), static_cast<unsigned int>(hPx));
            if (m_doc) {
                m_doc->MarkDirty();
                RenderIfNeeded();
            }
        }
        return 0;
    });

    m_router.On(WM_PAINT, [this](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> {
        ValidateRect(m_hwnd, nullptr);
        if (m_doc) {
            m_doc->MarkDirty();
            RenderIfNeeded();
        }
        return 0;
    });

    m_router.On(WM_DESTROY, [this](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> {
        m_closing = true;
        return 0;
    });
}

LRESULT PopupWindowHost::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    return m_router.Dispatch(m_hwnd, msg, wParam, lParam);
}

} // namespace novaui3::win32
