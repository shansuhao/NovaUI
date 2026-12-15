#pragma once

#include <string>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// RadioButtonWidget (L1 Primitive): Mutual-exclusion group radio selection
// Automatically unchecks sibling RadioButtons sharing the same GroupName.
// ============================================================================
class RadioButtonWidget : public UIElement {
public:
    RadioButtonWidget();

    void SetGroupName(std::string group) { m_groupName = std::move(group); }
    [[nodiscard]] const std::string& GroupName() const noexcept { return m_groupName; }

    void Select(bool notify = true);
    void Deselect(bool notify = true);
    [[nodiscard]] bool IsSelected() const noexcept { return selected; }

    Delegate<bool>& OnSelectedChanged() noexcept { return m_onSelectedChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;
    bool OnClickActivate() override;

private:
    std::string m_groupName{"default"};
    Delegate<bool> m_onSelectedChanged;
};

} // namespace novaui3
