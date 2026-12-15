#include "NovaUI3/Widgets/OverlayHost.h"

namespace novaui3 {

void OverlayHost::Push(std::string id, std::shared_ptr<UIElement> element, int zOrder, bool modal) {
    if (!element) return;
    Remove(id);
    m_entries.push_back(OverlayEntry{std::move(id), std::move(element), zOrder, modal});
    std::stable_sort(m_entries.begin(), m_entries.end(), [](const OverlayEntry& a, const OverlayEntry& b) {
        return a.zOrder < b.zOrder;
    });
}

bool OverlayHost::Remove(std::string_view id) {
    const auto oldSize = m_entries.size();
    m_entries.erase(
        std::remove_if(m_entries.begin(), m_entries.end(), [id](const OverlayEntry& e) {
            return e.id == id;
        }),
        m_entries.end());
    return m_entries.size() != oldSize;
}

void OverlayHost::Clear() {
    m_entries.clear();
}

bool OverlayHost::HasModal() const noexcept {
    for (const auto& e : m_entries) {
        if (e.modal) return true;
    }
    return false;
}

void OverlayHost::LayoutAll(float viewportW, float viewportH, IRenderBackend* backend) {
    for (auto& e : m_entries) {
        if (e.element && e.element->visible) {
            e.element->ComputeLayout(viewportW, viewportH, backend);
        }
    }
}

void OverlayHost::PaintAll(
    RenderCommandList& out,
    const StyleSheet& sheet,
    float viewportW,
    float viewportH) const {
    for (const auto& e : m_entries) {
        if (!e.element || !e.element->visible) continue;
        if (e.modal) {
            CmdRoundedRect scrim;
            scrim.rect = Rect{0.0f, 0.0f, viewportW, viewportH};
            scrim.fill = sheet.ParseColorValue("var(--scrim)").value_or(
                (sheet.Theme() == "light") ? Color(15, 23, 42, 76) : Color(0, 0, 0, 140));
            out.Push(scrim);
        }
        e.element->Paint(out, sheet);
    }
}

std::shared_ptr<UIElement> OverlayHost::HitTestTopMost(float x, float y) const {
    for (auto it = m_entries.rbegin(); it != m_entries.rend(); ++it) {
        if (!it->element || !it->element->visible) continue;
        if (auto hit = it->element->HitTest(x, y)) {
            return hit;
        }
        if (it->modal) {
            return it->element; // Modal blocks hit-testing beneath it
        }
    }
    return nullptr;
}

} // namespace novaui3
