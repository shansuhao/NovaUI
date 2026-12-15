#include "NovaUI3/Widgets/Inputs/Slider.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Slider.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

SliderWidget::SliderWidget()
    : UIElement(std::string(generated::SliderGen::kTagName), ElementType::Slider) {
    interactive = true;
    focusable = true;
}

void SliderWidget::SetRange(float minVal, float maxVal) noexcept {
    sliderMin = minVal;
    sliderMax = (maxVal > minVal) ? maxVal : (minVal + 1.0f);
    sliderValue = SnapValue(sliderValue);
}

float SliderWidget::SnapValue(float raw) const noexcept {
    float v = std::clamp(raw, sliderMin, sliderMax);
    if (m_step > 0.0f) {
        v = sliderMin + std::round((v - sliderMin) / m_step) * m_step;
        v = std::clamp(v, sliderMin, sliderMax);
    }
    return v;
}

void SliderWidget::SetValue(float value, bool notify) {
    const float next = SnapValue(value);
    if (std::fabs(next - sliderValue) < 1e-5f) return;
    sliderValue = next;
    params["value"] = sliderValue;
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onValueChanged.Broadcast(sliderValue);
}

void SliderWidget::StepBy(int steps, bool notify) {
    const float delta = (m_step > 0.0f) ? m_step : (sliderMax - sliderMin) * 0.05f;
    SetValue(sliderValue + static_cast<float>(steps) * delta, notify);
}

bool SliderWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::SliderGen::Props;
    if (name == Props::kStep) {
        SetStep(VariantToFloat(Variant{std::string(evalVal)}, 0.0f));
        return true;
    }
    if (name == Props::kOrientation) {
        m_horizontal = (ToLower(evalVal) != "vertical");
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Slider, ::novaui3::SliderWidget, "Slider")
