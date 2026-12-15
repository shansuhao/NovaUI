#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

enum class ImageStretch : std::uint8_t {
    Fill = 0,
    Contain,
    Cover,
    Uniform
};

// ============================================================================
// ImageWidget (L1 Primitive — Local/VFS Image with Stretch & Corner Radius)
// ============================================================================
class ImageWidget : public UIElement {
public:
    ImageWidget();

    [[nodiscard]] const std::string& Source() const noexcept { return m_src; }
    [[nodiscard]] ImageStretch Stretch() const noexcept { return m_stretch; }

    void SetSource(std::string src);
    void SetStretch(ImageStretch stretch) noexcept { m_stretch = stretch; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::string m_src;
    ImageStretch m_stretch{ImageStretch::Uniform};
};

} // namespace novaui3
