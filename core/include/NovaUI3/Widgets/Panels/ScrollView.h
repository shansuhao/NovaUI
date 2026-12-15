#pragma once

#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class ScrollViewWidget : public UIElement {
public:
    ScrollViewWidget();

    [[nodiscard]] float ScrollOffsetY() const noexcept { return scrollOffsetY; }
    [[nodiscard]] float ScrollOffsetX() const noexcept { return m_scrollX; }
    [[nodiscard]] bool VerticalEnabled() const noexcept { return m_verticalEnabled; }
    [[nodiscard]] bool HorizontalEnabled() const noexcept { return m_horizontalEnabled; }

    void ScrollBy(float dx, float dy, bool notify = true);
    void ScrollTo(float x, float y, bool notify = true);
    void SetContentExtent(float contentW, float contentH) noexcept;

    Delegate<float, float>& OnScrolled() noexcept { return m_onScrolled; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnTickCustom(float dt) override;
    bool HasCustomAnimation() const noexcept override;

private:
    float m_scrollX{0.0f};
    float m_maxScrollX{0.0f};
    float m_velY{0.0f};
    bool m_verticalEnabled{true};
    bool m_horizontalEnabled{false};
    Delegate<float, float> m_onScrolled;
};

} // namespace novaui3
