#include "NovaUI3/Widgets/System/TrayIcon.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/TrayIcon.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

TrayIconWidget::TrayIconWidget()
    : UIElement(std::string(generated::TrayIconGen::kTagName), ElementType::Box) {}

bool TrayIconWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::TrayIconGen::Props;
    if (name == Props::kIcon) { iconName = std::string(evalVal); return true; }
    if (name == Props::kTooltip) { tooltip = Utf8ToWide(evalVal); return true; }
    if (name == Props::kMenuItems) { m_menuItems = SplitCsv(evalVal); return true; }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(TrayIcon, ::novaui3::TrayIconWidget, "TrayIcon")
