#include "NovaUI3/Widgets/System/GlobalHotkey.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/GlobalHotkey.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

GlobalHotkeyWidget::GlobalHotkeyWidget()
    : UIElement(std::string(generated::GlobalHotkeyGen::kTagName), ElementType::Box) {}

void GlobalHotkeyWidget::SetShortcut(std::string_view shortcut) {
    m_spec = HotkeySpec{};
    std::size_t pos = 0;
    while (pos < shortcut.size()) {
        const std::size_t plus = shortcut.find('+', pos);
        const std::string part = ToLower(Trim(
            plus == std::string_view::npos ? shortcut.substr(pos) : shortcut.substr(pos, plus - pos)));
        if (part == "ctrl" || part == "control") m_spec.ctrl = true;
        else if (part == "alt") m_spec.alt = true;
        else if (part == "shift") m_spec.shift = true;
        else if (part == "win" || part == "meta" || part == "cmd") m_spec.win = true;
        else if (!part.empty()) m_spec.key = part;
        if (plus == std::string_view::npos) break;
        pos = plus + 1;
    }
}

bool GlobalHotkeyWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::GlobalHotkeyGen::Props::kShortcut) {
        SetShortcut(evalVal);
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(GlobalHotkey, ::novaui3::GlobalHotkeyWidget, "GlobalHotkey")
