#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class ColorPickerWidget : public UIElement {
public:
    ColorPickerWidget();

    void SetHsv(float hueDeg, float sat, float val, float alpha = 1.0f, bool notify = true);
    bool SetFromHex(std::string_view hex, bool notify = true);

    [[nodiscard]] Color ToColor() const noexcept;
    [[nodiscard]] std::string ToHex() const;
    [[nodiscard]] float Hue() const noexcept { return m_h; }
    [[nodiscard]] float Saturation() const noexcept { return m_s; }
    [[nodiscard]] float Value() const noexcept { return m_v; }
    [[nodiscard]] float Alpha() const noexcept { return m_a; }

    Delegate<Color>& OnColorChanged() noexcept { return m_onColorChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    float m_h{210.0f};
    float m_s{0.96f};
    float m_v{1.0f};
    float m_a{1.0f};
    Delegate<Color> m_onColorChanged;
};

} // namespace novaui3
