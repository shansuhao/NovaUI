#pragma once

#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// ProgressBarWidget (L1 Primitive): Determinate [0..1] & Indeterminate progress
// ============================================================================
class ProgressBarWidget : public UIElement {
public:
    ProgressBarWidget();

    void SetProgress(float value) noexcept;
    [[nodiscard]] float Progress() const noexcept { return m_progress; }

    void SetIndeterminate(bool indeterminate) noexcept { m_indeterminate = indeterminate; }
    [[nodiscard]] bool IsIndeterminate() const noexcept { return m_indeterminate; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;
    bool OnTickCustom(float dt) override;
    [[nodiscard]] bool HasCustomAnimation() const noexcept override { return m_indeterminate; }

private:
    float m_progress{0.0f};
    bool m_indeterminate{false};
    float m_phase{0.0f};
};

} // namespace novaui3
