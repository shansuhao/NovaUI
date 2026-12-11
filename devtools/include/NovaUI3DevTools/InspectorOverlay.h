#pragma once

#include "NovaUI3/FrameArena.h"
#include "NovaUI3/Primitives.h"

namespace novaui3 {

// v0.6.0 Interface Scaffold for v0.8.0 F12 Live Inspector Overlay
// Strictly ZERO CPU/GPU overhead when dormant (IsOpen() == false).
class InspectorOverlay {
public:
    void Toggle() noexcept { m_open = !m_open; }
    void SetOpen(bool open) noexcept { m_open = open; }
    [[nodiscard]] bool IsOpen() const noexcept { return m_open; }

    void SelectElement(ElementHandle handle) noexcept { m_selected = handle; }
    [[nodiscard]] ElementHandle SelectedElement() const noexcept { return m_selected; }

    // Emits overlay commands into RenderSnapshot ONLY when open (0 commands when dormant)
    void EmitOverlayCommands(RenderSnapshot& snapshot, Rect selectedBounds) const {
        if (!m_open || !m_selected.Valid()) return;
        SnapshotCmd highlight{};
        highlight.kind = SnapshotCmdKind::RoundedRect;
        highlight.rect = selectedBounds;
        highlight.borderWidth = 1.0f;
        highlight.borderColor = Color(59, 130, 246, 255);
        highlight.fill = Color(59, 130, 246, 36);
        snapshot.Push(highlight);
    }

private:
    bool m_open{false};
    ElementHandle m_selected{};
};

} // namespace novaui3
