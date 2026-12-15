#include "NovaUI3/Widgets/Primitives/TextBlock.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/TextBlock.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

TextBlockWidget::TextBlockWidget()
    : UIElement(std::string(generated::TextBlockGen::kTagName), ElementType::Text) {}

bool TextBlockWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::TextBlockGen::Props;
    if (name == Props::kWrap) {
        const std::string low = ToLower(evalVal);
        m_wrap = (low == "true" || low == "1");
        return true;
    }
    if (name == Props::kMaxLines) {
        m_maxLines = static_cast<int>(VariantToFloat(Variant{std::string(evalVal)}, 0.0f));
        return true;
    }
    if (name == Props::kEllipsis) {
        const std::string low = ToLower(evalVal);
        m_ellipsis = !(low == "false" || low == "0");
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(TextBlock, ::novaui3::TextBlockWidget, "TextBlock", {"Text", "Label"})
