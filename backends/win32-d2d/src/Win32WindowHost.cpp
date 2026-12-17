#include "NovaUI3BackendWin32/Win32WindowHost.h"
#include <dwmapi.h>
#include <imm.h>
#include <shellapi.h>
#include <windowsx.h>
#include <algorithm>
#include <chrono>
#include "NovaUI3/StringUtils.h"

namespace novaui3::win32 {

namespace {
constexpr wchar_t kWindowClassName[] = L"NovaUI3_TopLevelWindowHost";
constexpr DWORD kDwmwaSystemBackdropType = 38;
constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
constexpr int kBackdropMica = 2;
} // namespace

Win32WindowHost::Win32WindowHost() = default;

Win32WindowHost::~Win32WindowHost() {
    if (m_hwnd) {
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
}

void Win32WindowHost::ApplyBackdrop() {
    if (!m_hwnd) return;
    const BOOL dark = TRUE;
    DwmSetWindowAttribute(m_hwnd, kDwmwaUseImmersiveDarkMode, &dark, sizeof(dark));
    if (m_opts.micaBackdrop) {
        const int backdrop = kBackdropMica;
        DwmSetWindowAttribute(m_hwnd, kDwmwaSystemBackdropType, &backdrop, sizeof(backdrop));
    }
}

bool Win32WindowHost::Create(const Win32WindowOptions& opts, UIDocument* doc) {
    m_opts = opts;
    m_doc = doc;
    if (!m_backend.InitializeCore()) return false;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = StaticWndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kWindowClassName;
    RegisterClassExW(&wc);

    const UINT dpi = GetDpiForSystem();
    m_dpiScale = std::max(1.0f, static_cast<float>(dpi) / 96.0f);
    m_widthPx = static_cast<int>(opts.widthDip * m_dpiScale);
    m_heightPx = static_cast<int>(opts.heightDip * m_dpiScale);

    DWORD style = opts.frameless
        ? (WS_POPUP | (opts.resizable ? (WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX) : 0))
        : (WS_OVERLAPPEDWINDOW);
    const DWORD exStyle = WS_EX_NOREDIRECTIONBITMAP | (opts.acceptFileDrop ? WS_EX_ACCEPTFILES : 0);

    m_hwnd = CreateWindowExW(
        exStyle, kWindowClassName, opts.title.c_str(), style,
        CW_USEDEFAULT, CW_USEDEFAULT, m_widthPx, m_heightPx,
        nullptr, nullptr, GetModuleHandleW(nullptr), this);
    if (!m_hwnd) return false;

    ApplyBackdrop();
    RegisterRoutes();
    if (!m_backend.AttachWindow(m_hwnd, static_cast<unsigned int>(m_widthPx), static_cast<unsigned int>(m_heightPx))) {
        return false;
    }
    m_needsRender = true;
    return true;
}

void Win32WindowHost::Show(int nCmdShow) {
    if (!m_hwnd) return;
    ShowWindow(m_hwnd, nCmdShow);
    UpdateWindow(m_hwnd);
    RenderNow();
}

void Win32WindowHost::Close() {
    if (m_hwnd) PostMessageW(m_hwnd, WM_CLOSE, 0, 0);
}

void Win32WindowHost::RequestRender() {
    m_needsRender = true;
}

void Win32WindowHost::SyncImePosition() {
    if (!m_hwnd || !m_doc) return;
    const auto caret = m_doc->GetFocusedCaretRect();
    if (!caret) return;
    if (HIMC imc = ImmGetContext(m_hwnd)) {
        COMPOSITIONFORM cf{};
        cf.dwStyle = CFS_POINT;
        cf.ptCurrentPos.x = static_cast<LONG>(caret->x * m_dpiScale);
        cf.ptCurrentPos.y = static_cast<LONG>((caret->y + caret->h) * m_dpiScale);
        ImmSetCompositionWindow(imc, &cf);
        ImmReleaseContext(m_hwnd, imc);
    }
}

void Win32WindowHost::RegisterRoutes() {
    m_router.On(WM_SIZE, [this](HWND, UINT, WPARAM, LPARAM lp) -> std::optional<LRESULT> {
        m_widthPx = std::max(1, static_cast<int>(LOWORD(lp)));
        m_heightPx = std::max(1, static_cast<int>(HIWORD(lp)));
        m_backend.Resize(static_cast<unsigned int>(m_widthPx), static_cast<unsigned int>(m_heightPx));
        m_needsRender = true;
        return 0;
    });

    m_router.On(WM_DPICHANGED, [this](HWND hwnd, UINT, WPARAM wp, LPARAM lp) -> std::optional<LRESULT> {
        m_dpiScale = std::max(1.0f, static_cast<float>(HIWORD(wp)) / 96.0f);
        if (const auto* rc = reinterpret_cast<const RECT*>(lp)) {
            SetWindowPos(hwnd, nullptr, rc->left, rc->top, rc->right - rc->left, rc->bottom - rc->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        m_needsRender = true;
        return 0;
    });

    m_router.On(WM_NCHITTEST, [this](HWND hwnd, UINT, WPARAM, LPARAM lp) -> std::optional<LRESULT> {
        if (!m_opts.frameless) return std::nullopt;
        POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        ScreenToClient(hwnd, &pt);
        RECT cr{};
        GetClientRect(hwnd, &cr);
        const int border = static_cast<int>(6.0f * m_dpiScale);
        if (m_opts.resizable) {
            const bool l = pt.x < border, r = pt.x >= cr.right - border;
            const bool t = pt.y < border, b = pt.y >= cr.bottom - border;
            if (t && l) return HTTOPLEFT;
            if (t && r) return HTTOPRIGHT;
            if (b && l) return HTBOTTOMLEFT;
            if (b && r) return HTBOTTOMRIGHT;
            if (l) return HTLEFT;
            if (r) return HTRIGHT;
            if (t) return HTTOP;
            if (b) return HTBOTTOM;
        }
        if (pt.y < static_cast<int>(m_opts.captionHeightDip * m_dpiScale)) return HTCAPTION;
        return HTCLIENT;
    });

    m_router.On(WM_MOUSEMOVE, [this](HWND, UINT, WPARAM, LPARAM lp) -> std::optional<LRESULT> {
        if (m_doc) {
            m_doc->OnMouseMove(GET_X_LPARAM(lp) / m_dpiScale, GET_Y_LPARAM(lp) / m_dpiScale);
            m_needsRender = true;
        }
        return 0;
    });

    m_router.On(WM_LBUTTONDOWN, [this](HWND hwnd, UINT, WPARAM, LPARAM lp) -> std::optional<LRESULT> {
        SetCapture(hwnd);
        if (m_doc) {
            m_doc->OnMouseDown(GET_X_LPARAM(lp) / m_dpiScale, GET_Y_LPARAM(lp) / m_dpiScale, false);
            m_needsRender = true;
        }
        return 0;
    });

    m_router.On(WM_LBUTTONUP, [this](HWND, UINT, WPARAM, LPARAM lp) -> std::optional<LRESULT> {
        ReleaseCapture();
        if (m_doc) {
            m_doc->OnMouseUp(GET_X_LPARAM(lp) / m_dpiScale, GET_Y_LPARAM(lp) / m_dpiScale, false);
            m_needsRender = true;
        }
        return 0;
    });

    m_router.On(WM_RBUTTONDOWN, [this](HWND, UINT, WPARAM, LPARAM lp) -> std::optional<LRESULT> {
        if (m_doc) {
            m_doc->OnMouseDown(GET_X_LPARAM(lp) / m_dpiScale, GET_Y_LPARAM(lp) / m_dpiScale, true);
            m_needsRender = true;
        }
        return 0;
    });

    m_router.On(WM_MOUSEWHEEL, [this](HWND hwnd, UINT, WPARAM wp, LPARAM lp) -> std::optional<LRESULT> {
        if (m_doc) {
            POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            ScreenToClient(hwnd, &pt);
            m_doc->OnMouseWheel(pt.x / m_dpiScale, pt.y / m_dpiScale, static_cast<float>(GET_WHEEL_DELTA_WPARAM(wp)) / 120.0f);
            m_needsRender = true;
        }
        return 0;
    });

    m_router.On(WM_KEYDOWN, [this](HWND, UINT, WPARAM wp, LPARAM) -> std::optional<LRESULT> {
        if (m_doc) {
            const bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            const bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            if (m_doc->OnKeyDown(static_cast<std::uint32_t>(wp), shift, ctrl)) {
                SyncImePosition();
                m_needsRender = true;
            }
        }
        return 0;
    });

    m_router.On(WM_CHAR, [this](HWND, UINT, WPARAM wp, LPARAM) -> std::optional<LRESULT> {
        if (m_doc && m_doc->OnTextInput(static_cast<wchar_t>(wp))) {
            SyncImePosition();
            m_needsRender = true;
        }
        return 0;
    });

    m_router.On(WM_IME_STARTCOMPOSITION, [this](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> {
        SyncImePosition();
        return std::nullopt;
    });

    m_router.On(WM_DROPFILES, [this](HWND, UINT, WPARAM wp, LPARAM) -> std::optional<LRESULT> {
        HDROP drop = reinterpret_cast<HDROP>(wp);
        const UINT count = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
        std::vector<std::string> paths;
        paths.reserve(count);
        for (UINT i = 0; i < count; ++i) {
            wchar_t buf[MAX_PATH]{};
            if (DragQueryFileW(drop, i, buf, MAX_PATH) > 0) {
                paths.push_back(WideToUtf8(buf));
            }
        }
        DragFinish(drop);
        m_onFilesDropped.Broadcast(paths);
        m_needsRender = true;
        return 0;
    });

    m_router.On(WM_HOTKEY, [this](HWND, UINT, WPARAM wp, LPARAM) -> std::optional<LRESULT> {
        m_onHotkeyPressed.Broadcast(static_cast<int>(wp));
        return 0;
    });

    m_router.On(WM_DESTROY, [](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> {
        PostQuitMessage(0);
        return 0;
    });
}

void Win32WindowHost::RenderNow() {
    if (!m_doc || m_widthPx <= 0 || m_heightPx <= 0) return;
    const float wDip = static_cast<float>(m_widthPx) / m_dpiScale;
    const float hDip = static_cast<float>(m_heightPx) / m_dpiScale;
    m_doc->Layout(wDip, hDip, &m_backend);
    m_cmdList.Clear();
    m_doc->Paint(m_cmdList);
    m_backend.RenderFrame(m_cmdList, wDip, hDip, m_dpiScale);
    m_needsRender = false;
}

int Win32WindowHost::RunMessageLoop(const std::function<bool(float dt)>& onTick) {
    auto last = std::chrono::steady_clock::now();
    MSG msg{};
    for (;;) {
        const bool active = m_needsRender || (m_doc && m_doc->NeedsRedraw());
        if (active) {
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) return static_cast<int>(msg.wParam);
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            const auto now = std::chrono::steady_clock::now();
            const float dt = std::clamp(std::chrono::duration<float>(now - last).count(), 0.001f, 0.05f);
            last = now;
            if (m_doc && m_doc->Update(dt)) m_needsRender = true;
            if (onTick && onTick(dt)) m_needsRender = true;
            if (m_needsRender) RenderNow();
            Sleep(1);
        } else {
            const BOOL ret = GetMessageW(&msg, nullptr, 0, 0);
            if (ret <= 0) return static_cast<int>(msg.wParam);
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            last = std::chrono::steady_clock::now();
        }
    }
}

LRESULT CALLBACK Win32WindowHost::StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Win32WindowHost* self = nullptr;
    if (msg == WM_NCCREATE) {
        const auto* cs = reinterpret_cast<const CREATESTRUCTW*>(lp);
        self = static_cast<Win32WindowHost*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hwnd = hwnd;
    } else {
        self = reinterpret_cast<Win32WindowHost*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    return self ? self->HandleMessage(msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT Win32WindowHost::HandleMessage(UINT msg, WPARAM wp, LPARAM lp) {
    return m_router.Dispatch(m_hwnd, msg, wp, lp);
}

} // namespace novaui3::win32
