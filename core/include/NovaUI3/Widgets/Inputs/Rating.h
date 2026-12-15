#pragma once

#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class RatingWidget : public UIElement {
public:
    RatingWidget();

    void SetRating(float value, bool notify = true);
    void SetMaxStars(int maxStars) noexcept { m_maxStars = (maxStars < 1 ? 1 : (maxStars > 10 ? 10 : maxStars)); }
    void SetAllowHalf(bool allow) noexcept { m_allowHalf = allow; }

    [[nodiscard]] float Rating() const noexcept { return m_value; }
    [[nodiscard]] int MaxStars() const noexcept { return m_maxStars; }

    Delegate<float>& OnRatingChanged() noexcept { return m_onRatingChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    float m_value{0.0f};
    int m_maxStars{5};
    bool m_allowHalf{true};
    Delegate<float> m_onRatingChanged;
};

} // namespace novaui3
