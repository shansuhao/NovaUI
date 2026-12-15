#include "NovaUI3/Widgets/Views/ContextMenu.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/ContextMenu.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ContextMenuWidget::ContextMenuWidget()
    : UIElement(std::string(generated::ContextMenuGen::kTagName), ElementType::VStack) {}

void ContextMenuWidget::ShowAt(OverlayHost& host, float x, float y) {
    m_open = true;
    m_overlayId = id.empty() ? "context_menu" : ("ctx_" + id);
    auto popup = std::make_shared<UIElement>("VStack", ElementType::VStack);
    popup->inlineStyle.width = 180.0f;
    popup->params["anchorX"] = x;
    popup->params["anchorY"] = y;
    host.Push(m_overlayId, std::move(popup), 300, false);
}

void ContextMenuWidget::Close(OverlayHost& host) {
    if (!m_open) return;
    m_open = false;
    host.Remove(m_overlayId);
}

bool ContextMenuWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::ContextMenuGen::Props::kItems) {
        ContextMenuZone zone;
        for (const auto& label : SplitCsv(evalVal)) {
            zone.items.push_back(ContextMenuItem{label, label, {}, false, false, {}});
        }
        m_model.Clear();
        m_model.AddZone(std::move(zone));
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(ContextMenu, ::novaui3::ContextMenuWidget, "ContextMenu")
