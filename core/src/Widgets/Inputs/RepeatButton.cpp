#include "NovaUI3/Widgets/Inputs/RepeatButton.h"
#include <algorithm>
#include "NovaUI3/Widgets/RepeatButton.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

RepeatButtonWidget::RepeatButtonWidget()
    : UIElement(std::string(generated::RepeatButtonGen::kTagName), ElementType::Button) {
    interactive = true;
    focusable = true;
}

bool RepeatButtonWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::RepeatButtonGen::Props;
    if (name == Props::kDelayMs) {
        SetDelayMs(static_cast<int>(VariantToFloat(Variant{std::string(evalVal)}, 400.0f)));
        return true;
    }
    if (name == Props::kIntervalMs) {
        SetIntervalMs(static_cast<int>(VariantToFloat(Variant{std::string(evalVal)}, 60.0f)));
        return true;
    }
    return false;
}

bool RepeatButtonWidget::OnClickActivate() {
    if (!enabled) return false;
    ++m_repeatCount;
    m_onRepeatClick.Broadcast();
    return true;
}

bool RepeatButtonWidget::OnTickCustom(float dt) {
    if (!pressed || !enabled) {
        m_holdTimer = 0.0f;
        m_repeating = false;
        return false;
    }
    m_holdTimer += std::clamp(dt, 0.0f, 0.1f);
    if (!m_repeating) {
        if (m_holdTimer >= m_delaySec) {
            m_repeating = true;
            m_holdTimer -= m_delaySec;
            ++m_repeatCount;
            m_onRepeatClick.Broadcast();
        }
    } else {
        while (m_holdTimer >= m_intervalSec) {
            m_holdTimer -= m_intervalSec;
            ++m_repeatCount;
            m_onRepeatClick.Broadcast();
        }
    }
    return true;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(RepeatButton, ::novaui3::RepeatButtonWidget, "RepeatButton")
