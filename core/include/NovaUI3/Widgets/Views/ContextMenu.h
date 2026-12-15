#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Controls.h"
#include "NovaUI3/Element.h"
#include "NovaUI3/Widgets/OverlayHost.h"

namespace novaui3 {

class ContextMenuWidget : public UIElement {
public:
    ContextMenuWidget();

    ContextMenuModel& Model() noexcept { return m_model; }
    const ContextMenuModel& Model() const noexcept { return m_model; }

    void ShowAt(OverlayHost& host, float x, float y);
    void Close(OverlayHost& host);
    [[nodiscard]] bool IsOpen() const noexcept { return m_open; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    ContextMenuModel m_model;
    bool m_open{false};
    std::string m_overlayId{"context_menu"};
};

} // namespace novaui3
