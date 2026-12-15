#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"
#include "NovaUI3/Widgets/OverlayHost.h"

namespace novaui3 {

class PopoverWidget : public UIElement {
public:
    PopoverWidget();

    void Open(OverlayHost& host);
    void Close(OverlayHost& host);
    [[nodiscard]] bool IsOpen() const noexcept { return m_open; }
    [[nodiscard]] bool DismissOnOutside() const noexcept { return m_dismissOnOutside; }

    Delegate<>& OnClosed() noexcept { return m_onClosed; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    bool m_open{false};
    bool m_dismissOnOutside{true};
    std::string m_placement{"bottom"};
    std::string m_overlayId{"popover_overlay"};
    Delegate<> m_onClosed;
};

} // namespace novaui3
