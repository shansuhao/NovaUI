#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "NovaUI3/AnimationEngine.h"
#include "NovaUI3/Element.h"
#include "NovaUI3/FrameArena.h"
#include "NovaUI3/Primitives.h"

namespace novaui3 {

struct InspectedNodeInfo {
    ElementHandle handle{};
    std::string id;
    std::string tag;
    Rect layoutRect{};
    std::uint32_t depth{0};
};

// ============================================================================
// F12 Live Inspector Overlay (v0.8.0 — Strictly 0ms/0-Cmd when dormant!)
// ============================================================================
class InspectorOverlay {
public:
    void Toggle() noexcept { m_open = !m_open; }
    void SetOpen(bool open) noexcept { m_open = open; }
    [[nodiscard]] bool IsOpen() const noexcept { return m_open; }

    void SelectElement(ElementHandle handle) noexcept { m_selected = handle; }
    [[nodiscard]] ElementHandle SelectedElement() const noexcept { return m_selected; }

    // Captures live visual tree ONLY when open (returns empty & does 0 work when dormant)
    [[nodiscard]] std::vector<InspectedNodeInfo> InspectTree(const UIElement* root) const {
        std::vector<InspectedNodeInfo> out;
        if (!m_open || !root) return out;
        CollectRecursive(root, 0u, out);
        return out;
    }

    // Live Preview box-model padding tweak on selected element
    bool ApplyLivePaddingOverride(UIElement* target, Edges newPadding) const {
        if (!m_open || !target) return false;
        target->inlineStyle.padding = newPadding;
        target->MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
        return true;
    }

    // Queries active AnimationEngine track count ONLY when open
    [[nodiscard]] std::size_t ActiveAnimationTracks(const AnimationEngine& anim) const noexcept {
        return m_open ? anim.ActiveTrackCount() : 0u;
    }

    // Emits overlay highlight commands into RenderSnapshot ONLY when open (0 commands when dormant)
    void EmitOverlayCommands(RenderSnapshot& snapshot, Rect selectedBounds) const {
        if (!m_open || !m_selected.Valid()) return;
        SnapshotCmd highlight{};
        highlight.kind        = SnapshotCmdKind::RoundedRect;
        highlight.rect        = selectedBounds;
        highlight.borderWidth = 1.0f;
        highlight.borderColor = Color(59, 130, 246, 255);
        highlight.fill        = Color(59, 130, 246, 36);
        snapshot.Push(highlight);
    }

private:
    static void CollectRecursive(const UIElement* node, std::uint32_t depth, std::vector<InspectedNodeInfo>& out) {
        if (!node) return;
        out.push_back(InspectedNodeInfo{node->handle, node->id, node->tag, node->LayoutRect(), depth});
        for (const auto& c : node->Children()) {
            CollectRecursive(c.get(), depth + 1u, out);
        }
    }

    bool m_open{false};
    ElementHandle m_selected{};
};

} // namespace novaui3
