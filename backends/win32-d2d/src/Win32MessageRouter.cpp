#include "NovaUI3BackendWin32/Win32MessageRouter.h"

namespace novaui3::win32 {

void Win32MessageRouter::On(UINT msg, Handler handler) {
    if (!handler) return;
    m_routes[msg].push_back(std::move(handler));
}

void Win32MessageRouter::Clear() {
    m_routes.clear();
}

bool Win32MessageRouter::HasHandlers(UINT msg) const noexcept {
    auto it = m_routes.find(msg);
    return it != m_routes.end() && !it->second.empty();
}

LRESULT Win32MessageRouter::Dispatch(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) const {
    if (auto it = m_routes.find(msg); it != m_routes.end()) {
        for (const auto& fn : it->second) {
            if (auto res = fn(hwnd, msg, wParam, lParam)) {
                return *res;
            }
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace novaui3::win32
