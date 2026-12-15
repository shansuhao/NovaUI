#include "NovaUI3/Widgets/Windows/Window.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/WidgetRegistry.h"
#include "NovaUI3/Widgets/Window.gen.hpp"

namespace novaui3 {

WindowWidget::WindowWidget()
    : UIElement(std::string(generated::WindowGen::kTagName), ElementType::VStack) {}

void WindowWidget::SetWindowState(WindowState st) {
    if (m_state == st) return;
    m_state = st;
    m_onStateChanged.Broadcast(m_state);
}

void WindowWidget::RequestClose() {
    if (m_closed) return;
    m_closed = true;
    m_onClosed.Broadcast();
}

bool WindowWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::WindowGen::Props;
    if (name == Props::kTitle) { SetTitle(Utf8ToWide(evalVal)); return true; }
    if (name == Props::kResizable) {
        const std::string low = ToLower(evalVal);
        m_resizable = !(low == "false" || low == "0");
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Window, ::novaui3::WindowWidget, "Window")
