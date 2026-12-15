#include "NovaUI3/Widgets/Panels/Canvas.h"
#include <algorithm>
#include "NovaUI3/Widgets/Canvas.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

CanvasPanel::CanvasPanel() : UIElement(std::string(generated::CanvasGen::kTagName), ElementType::Box) {}

std::optional<float> CanvasPanel::GetAttachedFloat(const UIElement& el, const char* key) {
    if (auto it = el.attachedProps.find(key); it != el.attachedProps.end()) {
        return VariantToFloat(it->second, 0.0f);
    }
    return std::nullopt;
}

bool CanvasPanel::OnCustomArrange(const Rect& bounds, IRenderBackend* backend) {
    for (const auto& child : Children()) {
        if (!child || !child->visible) continue;
        const float cw = (child->resolvedStyle.width > 0.0f) ? child->resolvedStyle.width : YGNodeLayoutGetWidth(child->YogaNode());
        const float ch = (child->resolvedStyle.height > 0.0f) ? child->resolvedStyle.height : YGNodeLayoutGetHeight(child->YogaNode());

        const auto left = GetAttachedFloat(*child, "Canvas.Left");
        const auto right = GetAttachedFloat(*child, "Canvas.Right");
        const auto top = GetAttachedFloat(*child, "Canvas.Top");
        const auto bottom = GetAttachedFloat(*child, "Canvas.Bottom");

        float x = bounds.x;
        float y = bounds.y;
        float w = cw;
        float h = ch;

        if (left && right) {
            x = bounds.x + *left;
            w = std::max(0.0f, bounds.w - *left - *right);
        } else if (left) {
            x = bounds.x + *left;
        } else if (right) {
            x = bounds.x + bounds.w - *right - w;
        }

        if (top && bottom) {
            y = bounds.y + *top;
            h = std::max(0.0f, bounds.h - *top - *bottom);
        } else if (top) {
            y = bounds.y + *top;
        } else if (bottom) {
            y = bounds.y + bounds.h - *bottom - h;
        }

        child->ArrangeToRect(Rect{x, y, w, h}, backend);
    }
    return true;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Canvas, ::novaui3::CanvasPanel, "Canvas")
