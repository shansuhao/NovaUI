#include "NovaUI3/Widgets/Primitives/Avatar.h"
#include <algorithm>
#include <cctype>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Avatar.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

AvatarWidget::AvatarWidget()
    : UIElement(std::string(generated::AvatarGen::kTagName), ElementType::Box) {}

void AvatarWidget::SetSize(float px) noexcept {
    m_size = std::clamp(px, 16.0f, 128.0f);
    inlineStyle.width = m_size;
    inlineStyle.height = m_size;
    inlineStyle.borderRadius = std::clamp(m_size * 0.25f, 6.0f, 12.0f);
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
}

std::string AvatarWidget::Initials() const {
    std::string out;
    bool takeNext = true;
    for (unsigned char ch : m_name) {
        if (std::isspace(ch)) {
            takeNext = true;
        } else if (takeNext) {
            out.push_back(static_cast<char>(std::toupper(ch)));
            takeNext = false;
            if (out.size() == 2) break;
        }
    }
    return out.empty() ? "?" : out;
}

bool AvatarWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::AvatarGen::Props;
    if (name == Props::kName) { SetName(std::string(evalVal)); return true; }
    if (name == Props::kSrc) { SetSource(std::string(evalVal)); return true; }
    if (name == Props::kSize) { SetSize(VariantToFloat(Variant{std::string(evalVal)}, 36.0f)); return true; }
    return false;
}

void AvatarWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const Color bg = sheet.ParseColorValue("var(--accent)").value_or(Color(10, 132, 255, 255));
    const Color fg = sheet.ParseColorValue("var(--text-on-accent)").value_or(Color(255, 255, 255, 255));
    const float rad = (resolvedStyle.borderRadius > 0.0f)
        ? resolvedStyle.borderRadius
        : std::clamp(std::min(r.w, r.h) * 0.25f, 6.0f, 12.0f);
    out.Push(CmdRoundedRect{r, rad, bg, {}, 0.0f, {}, {}, {}});

    CmdText ct{};
    ct.rect = r;
    ct.text = Utf8ToWide(Initials());
    ct.fontFamily = resolvedStyle.fontFamily;
    ct.fontSize = std::max(10.0f, std::min(r.w, r.h) * 0.40f);
    ct.weight = FontWeight::SemiBold;
    ct.align = TextAlign::Center;
    ct.color = fg;
    ct.singleLine = true;
    out.Push(std::move(ct));
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Avatar, ::novaui3::AvatarWidget, "Avatar")
