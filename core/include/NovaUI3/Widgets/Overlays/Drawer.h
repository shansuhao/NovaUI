#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"
#include "NovaUI3/Widgets/OverlayHost.h"

namespace novaui3 {

class DrawerWidget : public UIElement {
public:
    DrawerWidget();

    void Open(OverlayHost& host);
    void Close(OverlayHost& host);
    [[nodiscard]] bool IsOpen() const noexcept { return m_open; }
    [[nodiscard]] float SlideProgress() const noexcept { return m_slideProgress; }
    [[nodiscard]] const std::string& Edge() const noexcept { return m_edge; }

    Delegate<bool>& OnOpenChanged() noexcept { return m_onOpenChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnTickCustom(float dt) override;
    bool HasCustomAnimation() const noexcept override;

private:
    std::string m_edge{"right"};
    float m_size{320.0f};
    bool m_open{false};
    float m_slideProgress{0.0f};
    std::string m_overlayId{"drawer_overlay"};
    Delegate<bool> m_onOpenChanged;
};

} // namespace novaui3
