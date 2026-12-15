#pragma once

#include <Windows.h>
#include <functional>
#include <optional>
#include <unordered_map>
#include <vector>

namespace novaui3::win32 {

// ============================================================================
// Win32MessageRouter: Table-driven WM_* dispatcher replacing giant switch-case
// Handlers return std::optional<LRESULT>:
//   - has_value() => message handled, stops propagation and returns value
//   - std::nullopt => fall through to next handler or DefWindowProcW
// ============================================================================
class Win32MessageRouter final {
public:
    using Handler = std::function<std::optional<LRESULT>(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)>;

    void On(UINT msg, Handler handler);
    void Clear();

    [[nodiscard]] LRESULT Dispatch(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) const;
    [[nodiscard]] bool HasHandlers(UINT msg) const noexcept;

private:
    std::unordered_map<UINT, std::vector<Handler>> m_routes;
};

} // namespace novaui3::win32
