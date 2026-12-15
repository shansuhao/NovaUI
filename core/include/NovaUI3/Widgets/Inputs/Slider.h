#pragma once

#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class SliderWidget : public UIElement {
public:
    SliderWidget();

    [[nodiscard]] float Value() const noexcept { return sliderValue; }
    [[nodiscard]] float Min() const noexcept { return sliderMin; }
    [[nodiscard]] float Max() const noexcept { return sliderMax; }
    [[nodiscard]] float Step() const noexcept { return m_step; }
    [[nodiscard]] bool IsHorizontal() const noexcept { return m_horizontal; }

    void SetRange(float minVal, float maxVal) noexcept;
    void SetStep(float step) noexcept { m_step = step > 0.0f ? step : 0.0f; }
    void SetValue(float value, bool notify = true);
    void StepBy(int steps, bool notify = true);

    Delegate<float>& OnValueChanged() noexcept { return m_onValueChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    float SnapValue(float raw) const noexcept;

    float m_step{0.0f};
    bool m_horizontal{true};
    Delegate<float> m_onValueChanged;
};

} // namespace novaui3
