#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

enum class WindowState : std::uint8_t {
    Normal = 0,
    Minimized,
    Maximized
};

class WindowWidget : public UIElement {
public:
    WindowWidget();

    [[nodiscard]] const std::wstring& Title() const noexcept { return m_title; }
    [[nodiscard]] bool IsResizable() const noexcept { return m_resizable; }
    [[nodiscard]] WindowState State() const noexcept { return m_state; }
    [[nodiscard]] bool IsClosed() const noexcept { return m_closed; }

    void SetTitle(std::wstring title) { m_title = std::move(title); }
    void SetWindowState(WindowState st);
    void RequestClose();

    Delegate<WindowState>& OnStateChanged() noexcept { return m_onStateChanged; }
    Delegate<>& OnClosed() noexcept { return m_onClosed; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

protected:
    std::wstring m_title{L"NovaUI Window"};
    bool m_resizable{true};
    WindowState m_state{WindowState::Normal};
    bool m_closed{false};
    Delegate<WindowState> m_onStateChanged;
    Delegate<> m_onClosed;
};

} // namespace novaui3
