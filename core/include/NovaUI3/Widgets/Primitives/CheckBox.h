#pragma once

#include <cstdint>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

enum class CheckState : std::uint8_t {
    Unchecked = 0,
    Checked = 1,
    Indeterminate = 2
};

// ============================================================================
// CheckBoxWidget (L1 Primitive): Tri-state CheckBox (Unchecked/Checked/Indeterminate)
// Zero hardcoded colors (driven by theme/default.nss semantic variables)
// ============================================================================
class CheckBoxWidget : public UIElement {
public:
    CheckBoxWidget();

    void SetCheckState(CheckState state, bool notify = true);
    [[nodiscard]] CheckState State() const noexcept { return m_state; }
    void SetThreeState(bool enabledThreeState) noexcept { m_isThreeState = enabledThreeState; }

    Delegate<CheckState>& OnStateChanged() noexcept { return m_onStateChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;
    bool OnClickActivate() override;

private:
    CheckState m_state{CheckState::Unchecked};
    bool m_isThreeState{false};
    Delegate<CheckState> m_onStateChanged;
};

} // namespace novaui3
