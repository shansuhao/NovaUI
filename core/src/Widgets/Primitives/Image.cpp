#include "NovaUI3/Widgets/Primitives/Image.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Image.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ImageWidget::ImageWidget()
    : UIElement(std::string(generated::ImageGen::kTagName), ElementType::Box) {}

void ImageWidget::SetSource(std::string src) {
    m_src = std::move(src);
    nativeIconPath = Utf8ToWide(m_src);
    MarkDirty(DirtyFlags::Paint);
}

bool ImageWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::ImageGen::Props;
    if (name == Props::kSrc) {
        SetSource(std::string(evalVal));
        return true;
    }
    if (name == Props::kStretch) {
        const std::string low = ToLower(evalVal);
        if (low == "fill") m_stretch = ImageStretch::Fill;
        else if (low == "contain") m_stretch = ImageStretch::Contain;
        else if (low == "cover") m_stretch = ImageStretch::Cover;
        else m_stretch = ImageStretch::Uniform;
        return true;
    }
    if (name == Props::kCornerRadius) {
        inlineStyle.borderRadius = VariantToFloat(Variant{std::string(evalVal)}, 0.0f);
        MarkDirty(DirtyFlags::Paint);
        return true;
    }
    return false;
}

void ImageWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect bounds = LayoutRect();
    if (m_src.empty()) {
        CmdRoundedRect box{};
        box.rect = bounds;
        box.radius = resolvedStyle.borderRadius;
        box.fill = resolvedStyle.background.a > 0
            ? resolvedStyle.background
            : sheet.ParseColorValue("var(--surface-placeholder)").value_or(Color(128, 128, 128, 24));
        out.Push(box);
        return;
    }
    CmdIcon cmd{};
    cmd.rect = bounds;
    cmd.nativeIconPath = nativeIconPath;
    cmd.nativeIconIndex = nativeIconIndex;
    cmd.tint = Color(255, 255, 255, static_cast<std::uint8_t>(resolvedStyle.opacity * 255.0f));
    out.Push(std::move(cmd));
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Image, ::novaui3::ImageWidget, "Image")
