#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class NumberBoxWidget : public UIElement {
public:
    NumberBoxWidget();

    [[nodiscard]] double Value() const noexcept { return m_value; }
    [[nodiscard]] double Min() const noexcept { return m_min; }
    [[nodiscard]] double Max() const noexcept { return m_max; }
    [[nodiscard]] double Step() const noexcept { return m_step; }
    [[nodiscard]] int Precision() const noexcept { return m_precision; }

    void SetRange(double minVal, double maxVal) noexcept;
    void SetStep(double step) noexcept { m_step = step > 0.0 ? step : 1.0; }
    void SetPrecision(int p) noexcept { m_precision = (p < 0 ? 0 : (p > 6 ? 6 : p)); FormatText(); }
    void SetValue(double v, bool notify = true);
    void Increment(bool notify = true) { SetValue(m_value + m_step, notify); }
    void Decrement(bool notify = true) { SetValue(m_value - m_step, notify); }
    bool TryParseAndSet(std::string_view utf8, bool notify = true);

    Delegate<double>& OnValueChanged() noexcept { return m_onValueChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    void FormatText();

    double m_value{0.0};
    double m_min{-1000000.0};
    double m_max{1000000.0};
    double m_step{1.0};
    int m_precision{0};
    Delegate<double> m_onValueChanged;
};

} // namespace novaui3
