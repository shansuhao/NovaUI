#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

class SkeletonWidget : public UIElement {
public:
    SkeletonWidget();

    [[nodiscard]] bool IsCircle() const noexcept { return m_circle; }
    [[nodiscard]] float ShimmerPhase() const noexcept { return m_phase; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnTickCustom(float dt) override;
    bool HasCustomAnimation() const noexcept override { return m_animated; }
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    bool m_circle{false};
    bool m_animated{true};
    float m_phase{0.0f};
};

} // namespace novaui3
