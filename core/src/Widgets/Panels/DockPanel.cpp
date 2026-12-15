#include "NovaUI3/Widgets/Panels/DockPanel.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/DockPanel.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

DockPanel::DockPanel() : UIElement(std::string(generated::DockPanelGen::kTagName), ElementType::Box) {}

std::string DockPanel::GetDockEdge(const UIElement& child) {
    if (auto it = child.attachedProps.find("DockPanel.Dock"); it != child.attachedProps.end()) {
        return ToLower(VariantToUtf8(it->second));
    }
    if (auto it = child.params.find("Dock"); it != child.params.end()) {
        return ToLower(VariantToUtf8(it->second));
    }
    return "left";
}

bool DockPanel::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::DockPanelGen::Props::kLastChildFill) {
        const std::string low = ToLower(evalVal);
        m_lastChildFill = !(low == "false" || low == "0");
        return true;
    }
    return false;
}

bool DockPanel::OnCustomArrange(const Rect& bounds, IRenderBackend* backend) {
    const auto& pad = resolvedStyle.padding;
    float left = bounds.x + pad.left;
    float top = bounds.y + pad.top;
    float right = bounds.x + bounds.w - pad.right;
    float bottom = bounds.y + bounds.h - pad.bottom;

    std::vector<UIElement*> vis;
    vis.reserve(Children().size());
    for (const auto& c : Children()) {
        if (c && c->visible) vis.push_back(c.get());
    }

    for (std::size_t i = 0; i < vis.size(); ++i) {
        UIElement* child = vis[i];
        const float remW = std::max(0.0f, right - left);
        const float remH = std::max(0.0f, bottom - top);

        if (m_lastChildFill && i + 1 == vis.size()) {
            child->ArrangeToRect(Rect{left, top, remW, remH}, backend);
            break;
        }

        const float cw = (child->resolvedStyle.width > 0.0f) ? child->resolvedStyle.width : YGNodeLayoutGetWidth(child->YogaNode());
        const float ch = (child->resolvedStyle.height > 0.0f) ? child->resolvedStyle.height : YGNodeLayoutGetHeight(child->YogaNode());
        const std::string edge = GetDockEdge(*child);

        if (edge == "top") {
            const float h = std::min(ch, remH);
            child->ArrangeToRect(Rect{left, top, remW, h}, backend);
            top += h;
        } else if (edge == "bottom") {
            const float h = std::min(ch, remH);
            child->ArrangeToRect(Rect{left, bottom - h, remW, h}, backend);
            bottom -= h;
        } else if (edge == "right") {
            const float w = std::min(cw, remW);
            child->ArrangeToRect(Rect{right - w, top, w, remH}, backend);
            right -= w;
        } else {
            const float w = std::min(cw, remW);
            child->ArrangeToRect(Rect{left, top, w, remH}, backend);
            left += w;
        }
    }
    return true;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(DockPanel, ::novaui3::DockPanel, "DockPanel")
