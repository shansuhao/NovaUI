#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

class CardWidget : public UIElement {
public:
    CardWidget();

    [[nodiscard]] const std::wstring& Title() const noexcept { return m_title; }
    [[nodiscard]] const std::wstring& Subtitle() const noexcept { return m_subtitle; }
    [[nodiscard]] bool IsElevated() const noexcept { return m_elevated; }

    void SetTitle(std::wstring title) { m_title = std::move(title); MarkDirty(DirtyFlags::Paint); }
    void SetSubtitle(std::wstring subtitle) { m_subtitle = std::move(subtitle); MarkDirty(DirtyFlags::Paint); }
    void SetElevated(bool elevated) noexcept { m_elevated = elevated; MarkDirty(DirtyFlags::Paint); }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::wstring m_title;
    std::wstring m_subtitle;
    bool m_elevated{true};
};

} // namespace novaui3
