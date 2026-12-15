#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Widgets/Windows/Window.h"

namespace novaui3 {

class FramelessWindowWidget : public WindowWidget {
public:
    FramelessWindowWidget();

    [[nodiscard]] const std::string& Backdrop() const noexcept { return m_backdrop; }
    [[nodiscard]] float TitleBarHeight() const noexcept { return m_titleBarHeight; }
    [[nodiscard]] bool AeroSnapEnabled() const noexcept { return m_aeroSnap; }
    [[nodiscard]] bool HitTestCaption(float localX, float localY) const noexcept;

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    std::string m_backdrop{"mica"};
    float m_titleBarHeight{36.0f};
    bool m_aeroSnap{true};
};

} // namespace novaui3
