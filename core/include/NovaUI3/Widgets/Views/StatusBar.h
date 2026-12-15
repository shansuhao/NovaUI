#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

class StatusBarWidget : public UIElement {
public:
    StatusBarWidget();

    void SetLeftText(std::wstring t) { m_left = std::move(t); MarkDirty(DirtyFlags::Paint); }
    void SetCenterText(std::wstring t) { m_center = std::move(t); MarkDirty(DirtyFlags::Paint); }
    void SetRightText(std::wstring t) { m_right = std::move(t); MarkDirty(DirtyFlags::Paint); }

    [[nodiscard]] const std::wstring& LeftText() const noexcept { return m_left; }
    [[nodiscard]] const std::wstring& CenterText() const noexcept { return m_center; }
    [[nodiscard]] const std::wstring& RightText() const noexcept { return m_right; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::wstring m_left;
    std::wstring m_center;
    std::wstring m_right;
};

} // namespace novaui3
