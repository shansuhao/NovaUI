#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

class AvatarWidget : public UIElement {
public:
    AvatarWidget();

    void SetName(std::string name) { m_name = std::move(name); MarkDirty(DirtyFlags::Paint); }
    void SetSource(std::string src) { m_src = std::move(src); MarkDirty(DirtyFlags::Paint); }
    void SetSize(float px) noexcept;

    [[nodiscard]] std::string Initials() const;
    [[nodiscard]] float Size() const noexcept { return m_size; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::string m_name;
    std::string m_src;
    float m_size{36.0f};
};

} // namespace novaui3
