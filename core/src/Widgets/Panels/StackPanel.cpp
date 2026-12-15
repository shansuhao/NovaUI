#include "NovaUI3/Widgets/Panels/StackPanel.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/StackPanel.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

StackPanelWidget::StackPanelWidget(StackOrientation orientation)
    : UIElement(
          orientation == StackOrientation::Horizontal ? "HStack" : std::string(generated::StackPanelGen::kTagName),
          orientation == StackOrientation::Horizontal ? ElementType::HStack : ElementType::VStack),
      m_orientation(orientation) {}

void StackPanelWidget::SetOrientation(StackOrientation orientation) noexcept {
    m_orientation = orientation;
    type = (orientation == StackOrientation::Horizontal) ? ElementType::HStack : ElementType::VStack;
    inlineStyle.flexDirection = (orientation == StackOrientation::Horizontal) ? FlexDirection::Row : FlexDirection::Column;
    MarkDirty(DirtyFlags::Layout);
}

bool StackPanelWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::StackPanelGen::Props;
    if (name == Props::kOrientation) {
        SetOrientation(ToLower(evalVal) == "horizontal" ? StackOrientation::Horizontal : StackOrientation::Vertical);
        return true;
    }
    if (name == Props::kGap) {
        inlineStyle.gap = VariantToFloat(Variant{std::string(evalVal)}, 0.0f);
        MarkDirty(DirtyFlags::Layout);
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET_CUSTOM(StackPanel, {
    reg.RegisterFactory("StackPanel", []() { return std::make_shared<::novaui3::StackPanelWidget>(::novaui3::StackOrientation::Vertical); }, {"VStack"});
    reg.RegisterFactory("HStack", []() { return std::make_shared<::novaui3::StackPanelWidget>(::novaui3::StackOrientation::Horizontal); });
})
