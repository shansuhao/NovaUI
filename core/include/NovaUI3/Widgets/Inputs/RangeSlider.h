#pragma once

#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class RangeSliderWidget : public UIElement {
public:
    RangeSliderWidget();

    [[nodiscard]] float Low() const noexcept { return m_low; }
    [[nodiscard]] float High() const noexcept { return m_high; }
    [[nodiscard]] float Min() const noexcept { return m_min; }
    [[nodiscard]] float Max() const noexcept { return m_max; }

    void SetBounds(float minVal, float maxVal) noexcept;
    void SetStep(float step) noexcept { m_step = step > 0.0f ? step : 0.0f; }
    void SetLow(float value, bool notify = true);
    void SetHigh(float value, bool notify = true);

    Delegate<float, float>& OnRangeChanged() noexcept { return m_onRangeChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    float Snap(float v) const noexcept;

    float m_min{0.0f};
    float m_max{100.0f};
    float m_low{20.0f};
    float m_high{80.0f};
    float m_step{0.0f};
    Delegate<float, float> m_onRangeChanged;
};

} // namespace novaui3
