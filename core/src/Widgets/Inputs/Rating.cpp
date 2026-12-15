#include "NovaUI3/Widgets/Inputs/Rating.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Rating.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

RatingWidget::RatingWidget()
    : UIElement(std::string(generated::RatingGen::kTagName), ElementType::HStack) {
    interactive = true;
    focusable = true;
}

void RatingWidget::SetRating(float value, bool notify) {
    float v = std::clamp(value, 0.0f, static_cast<float>(m_maxStars));
    v = m_allowHalf ? (std::round(v * 2.0f) * 0.5f) : std::round(v);
    if (std::fabs(v - m_value) < 1e-4f) return;
    m_value = v;
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onRatingChanged.Broadcast(m_value);
}

bool RatingWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::RatingGen::Props;
    if (name == Props::kMaxStars) { SetMaxStars(static_cast<int>(VariantToFloat(Variant{std::string(evalVal)}, 5.0f))); return true; }
    if (name == Props::kAllowHalf) {
        const std::string low = ToLower(evalVal);
        SetAllowHalf(!(low == "false" || low == "0"));
        return true;
    }
    if (name == Props::kValue) { SetRating(VariantToFloat(Variant{std::string(evalVal)}, 0.0f), false); return true; }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Rating, ::novaui3::RatingWidget, "Rating")
