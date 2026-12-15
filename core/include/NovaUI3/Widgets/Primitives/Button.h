#pragma once

#include <string>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// ButtonWidget (L1 Primitive): Semantic variants (primary/secondary/ghost/danger)
// 7-state styled via theme/default.nss, fires strongly-typed Delegate OnClicked
// ============================================================================
class ButtonWidget : public UIElement {
public:
    ButtonWidget();

    void SetVariant(std::string_view variant);
    [[nodiscard]] const std::string& VariantName() const noexcept { return m_variant; }

    Delegate<>& OnClicked() noexcept { return m_onClicked; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;
    bool OnClickActivate() override;

private:
    std::string m_variant{"secondary"};
    Delegate<> m_onClicked;
};

} // namespace novaui3
