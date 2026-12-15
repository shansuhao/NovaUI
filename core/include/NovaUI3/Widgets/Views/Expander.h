#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class ExpanderWidget : public UIElement {
public:
    ExpanderWidget();

    [[nodiscard]] bool IsExpanded() const noexcept { return m_expanded; }
    [[nodiscard]] float ExpandProgress() const noexcept { return m_animProgress; }
    [[nodiscard]] const std::wstring& Header() const noexcept { return m_header; }

    void SetExpanded(bool expanded, bool notify = true);
    void SetHeader(std::wstring header) { m_header = std::move(header); MarkDirty(DirtyFlags::Paint); }

    Delegate<bool>& OnExpandedChanged() noexcept { return m_onExpandedChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnClickActivate() override;
    bool OnTickCustom(float dt) override;
    bool HasCustomAnimation() const noexcept override;

private:
    std::wstring m_header;
    bool m_expanded{false};
    float m_animProgress{0.0f};
    Delegate<bool> m_onExpandedChanged;
};

} // namespace novaui3
