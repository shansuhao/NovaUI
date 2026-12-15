#pragma once

#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class RepeatButtonWidget : public UIElement {
public:
    RepeatButtonWidget();

    void SetDelayMs(int ms) noexcept { m_delaySec = (ms > 0 ? static_cast<float>(ms) / 1000.0f : 0.05f); }
    void SetIntervalMs(int ms) noexcept { m_intervalSec = (ms > 0 ? static_cast<float>(ms) / 1000.0f : 0.02f); }
    [[nodiscard]] int RepeatCount() const noexcept { return m_repeatCount; }

    Delegate<>& OnRepeatClick() noexcept { return m_onRepeatClick; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnClickActivate() override;
    bool OnTickCustom(float dt) override;
    bool HasCustomAnimation() const noexcept override { return pressed && enabled; }

private:
    float m_delaySec{0.40f};
    float m_intervalSec{0.06f};
    float m_holdTimer{0.0f};
    bool m_repeating{false};
    int m_repeatCount{0};
    Delegate<> m_onRepeatClick;
};

} // namespace novaui3
