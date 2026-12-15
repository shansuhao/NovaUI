#pragma once

#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class SplitViewWidget : public UIElement {
public:
    SplitViewWidget();

    [[nodiscard]] float SplitRatio() const noexcept { return m_splitRatio; }
    [[nodiscard]] bool IsHorizontal() const noexcept { return m_horizontal; }

    void SetSplitRatio(float ratio, bool notify = true);
    void SetMinMaxPaneSize(float minPx, float maxPx) noexcept { m_minPane = minPx; m_maxPane = maxPx; }
    void DragSplitterTo(float localCoord, bool notify = true);
    void ResetSplit(bool notify = true) { SetSplitRatio(m_defaultRatio, notify); }

    Delegate<float>& OnSplitChanged() noexcept { return m_onSplitChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnCustomArrange(const Rect& bounds, IRenderBackend* backend) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    bool m_horizontal{true};
    float m_splitRatio{0.30f};
    float m_defaultRatio{0.30f};
    float m_minPane{80.0f};
    float m_maxPane{600.0f};
    float m_handleThickness{4.0f};
    Delegate<float> m_onSplitChanged;
};

} // namespace novaui3
