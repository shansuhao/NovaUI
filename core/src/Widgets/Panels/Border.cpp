#include "NovaUI3/Widgets/Panels/Border.h"
#include "NovaUI3/Widgets/Border.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

BorderPanel::BorderPanel(std::string tagName, ElementType elType)
    : UIElement(tagName.empty() ? std::string(generated::BorderGen::kTagName) : std::move(tagName), elType) {}

bool BorderPanel::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::BorderGen::Props;
    if (name == Props::kCornerRadius) {
        inlineStyle.borderRadius = VariantToFloat(Variant{std::string(evalVal)}, 8.0f);
        MarkDirty(DirtyFlags::Paint);
        return true;
    }
    if (name == Props::kBorderWidth) {
        inlineStyle.borderWidth = VariantToFloat(Variant{std::string(evalVal)}, 1.0f);
        MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET_CUSTOM(Border, {
    reg.RegisterFactory("Border", []() { return std::make_shared<::novaui3::BorderPanel>("Border", ::novaui3::ElementType::Border); });
    reg.RegisterFactory("Box", []() { return std::make_shared<::novaui3::BorderPanel>("Box", ::novaui3::ElementType::Box); });
})
