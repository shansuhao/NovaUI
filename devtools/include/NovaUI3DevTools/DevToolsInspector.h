#pragma once

#include <cstddef>
#include <cstdio>
#include <memory>
#include <string>
#include "NovaUI3/Document.h"
#include "NovaUI3/StringUtils.h"

namespace novaui3::devtools {

// ============================================================================
// DevToolsInspector: Zero-Overhead Dormant F12 Live Inspector Overlay
// Mounts onto UIDocument::Overlays() only when toggled active.
// Displays live node count, hovered/focused element tag/id/bounds & frame ms.
// ============================================================================
class DevToolsInspector final {
public:
    void Toggle(UIDocument& doc) {
        m_visible = !m_visible;
        if (!m_visible) {
            doc.Overlays().Remove(kOverlayId);
            return;
        }
        Refresh(doc, 0.0f);
    }

    [[nodiscard]] bool IsVisible() const noexcept { return m_visible; }

    void Refresh(UIDocument& doc, float frameMs) {
        if (!m_visible) return;
        const std::size_t nodeCount = CountNodes(doc.Root());
        const auto hov = doc.HoveredElement();
        const auto foc = doc.FocusedElement();

        char buf[256]{};
        std::snprintf(
            buf, sizeof(buf),
            "NovaUI DevTools | Nodes: %zu | Frame: %.2f ms | Hover: %s#%s | Focus: %s#%s",
            nodeCount,
            frameMs,
            hov ? hov->tag.c_str() : "-",
            (hov && !hov->id.empty()) ? hov->id.c_str() : "-",
            foc ? foc->tag.c_str() : "-",
            (foc && !foc->id.empty()) ? foc->id.c_str() : "-");

        auto panel = std::make_shared<UIElement>("Border", ElementType::Border);
        panel->inlineStyle.height = 30.0f;
        panel->inlineStyle.borderRadius = 6.0f;
        panel->inlineStyle.background = Color(20, 22, 28, 235);
        panel->inlineStyle.borderWidth = 1.0f;
        panel->inlineStyle.borderColor = Color(10, 132, 255, 180);

        auto lbl = std::make_shared<UIElement>("Text", ElementType::Text);
        lbl->text = Utf8ToWide(buf);
        lbl->inlineStyle.fontSize = 11.5f;
        lbl->inlineStyle.color = Color(242, 244, 248, 255);
        panel->AddChild(std::move(lbl));

        doc.Overlays().Push(kOverlayId, std::move(panel), 999, false);
    }

private:
    static constexpr const char* kOverlayId = "__novaui_devtools_inspector";

    static std::size_t CountNodes(const std::shared_ptr<UIElement>& n) noexcept {
        if (!n) return 0;
        std::size_t total = 1;
        for (const auto& c : n->Children()) total += CountNodes(c);
        return total;
    }

    bool m_visible{false};
};

} // namespace novaui3::devtools
