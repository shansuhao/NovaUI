#include "NovaUI3/Widgets/Primitives/Icon.h"
#include <algorithm>
#include "NovaUI3/Widgets/Icon.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

IconWidget::IconWidget()
    : UIElement(std::string(generated::IconGen::kTagName), ElementType::Icon) {}

void IconWidget::SetIconSize(float px) noexcept {
    m_size = std::max(8.0f, px);
    inlineStyle.width = m_size;
    inlineStyle.height = m_size;
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
}

bool IconWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::IconGen::Props;
    if (name == Props::kName) {
        iconName = std::string(evalVal);
        MarkDirty(DirtyFlags::Paint);
        return true;
    }
    if (name == Props::kSize) {
        SetIconSize(VariantToFloat(Variant{std::string(evalVal)}, 16.0f));
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Icon, ::novaui3::IconWidget, "Icon")
