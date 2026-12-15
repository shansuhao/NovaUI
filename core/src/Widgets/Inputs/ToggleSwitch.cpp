#include "NovaUI3/Widgets/Inputs/ToggleSwitch.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/ToggleSwitch.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ToggleSwitchWidget::ToggleSwitchWidget()
    : UIElement(std::string(generated::ToggleSwitchGen::kTagName), ElementType::ToggleSwitch) {
    interactive = true;
    focusable = true;
}

void ToggleSwitchWidget::SetOn(bool on, bool notify) {
    if (checked == on) return;
    checked = on;
    params["checked"] = on;
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onToggled.Broadcast(checked);
}

bool ToggleSwitchWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::ToggleSwitchGen::Props;
    if (name == Props::kIsOn) {
        const std::string low = ToLower(evalVal);
        SetOn(low == "true" || low == "1", false);
        toggleAnim = checked ? 1.0f : 0.0f;
        return true;
    }
    if (name == Props::kOnText) { m_onText = Utf8ToWide(evalVal); return true; }
    if (name == Props::kOffText) { m_offText = Utf8ToWide(evalVal); return true; }
    return false;
}

bool ToggleSwitchWidget::OnClickActivate() {
    if (!enabled) return false;
    SetOn(!checked, true);
    return true;
}

bool ToggleSwitchWidget::OnTickCustom(float dt) {
    const float target = checked ? 1.0f : 0.0f;
    if (std::fabs(toggleAnim - target) < 0.005f) {
        toggleAnim = target;
        return false;
    }
    toggleAnim += (target - toggleAnim) * std::min(1.0f, std::clamp(dt, 0.0f, 0.05f) * 18.0f);
    return true;
}

bool ToggleSwitchWidget::HasCustomAnimation() const noexcept {
    const float target = checked ? 1.0f : 0.0f;
    return std::fabs(toggleAnim - target) >= 0.005f;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(ToggleSwitch, ::novaui3::ToggleSwitchWidget, "ToggleSwitch", {"Toggle"})
