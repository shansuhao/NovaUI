#include "NovaUI3/Widgets/Views/TreeView.h"
#include "NovaUI3/Widgets/TreeView.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

TreeViewWidget::TreeViewWidget()
    : UIElement(std::string(generated::TreeViewGen::kTagName), ElementType::VStack) {
    interactive = true;
    focusable = true;
}

TreeNodeData* TreeViewWidget::FindNode(const std::vector<std::shared_ptr<TreeNodeData>>& nodes, std::string_view id) {
    for (const auto& n : nodes) {
        if (!n) continue;
        if (n->id == id) return n.get();
        if (auto* hit = FindNode(n->children, id)) return hit;
    }
    return nullptr;
}

void TreeViewWidget::Flatten(
    const std::vector<std::shared_ptr<TreeNodeData>>& nodes, int depth, std::vector<FlatTreeRow>& out) {
    for (const auto& n : nodes) {
        if (!n) continue;
        out.push_back(FlatTreeRow{n, depth});
        if (n->expanded) Flatten(n->children, depth + 1, out);
    }
}

void TreeViewWidget::SetExpanded(std::string_view nodeId, bool expanded) {
    if (auto* n = FindNode(m_roots, nodeId)) {
        n->expanded = expanded;
        MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
    }
}

void TreeViewWidget::ToggleExpanded(std::string_view nodeId) {
    if (auto* n = FindNode(m_roots, nodeId)) {
        n->expanded = !n->expanded;
        MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
    }
}

void TreeViewWidget::SelectNode(std::string_view nodeId) {
    if (m_selectedId == nodeId) return;
    m_selectedId = std::string(nodeId);
    MarkDirty(DirtyFlags::Paint);
    m_onNodeSelected.Broadcast(m_selectedId);
}

std::vector<FlatTreeRow> TreeViewWidget::FlattenedVisible() const {
    std::vector<FlatTreeRow> out;
    Flatten(m_roots, 0, out);
    return out;
}

bool TreeViewWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::TreeViewGen::Props;
    if (name == Props::kIndentPx) { m_indentPx = VariantToFloat(Variant{std::string(evalVal)}, 16.0f); return true; }
    if (name == Props::kRowHeight) { m_rowHeight = VariantToFloat(Variant{std::string(evalVal)}, 28.0f); return true; }
    return false;
}

void TreeViewWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const auto rows = FlattenedVisible();
    const Color accent = sheet.ParseColorValue("var(--accent)").value_or(Color(10, 132, 255, 255));
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const float ry = r.y + static_cast<float>(i) * m_rowHeight;
        if (ry + m_rowHeight > r.y + r.h + 1.0f) break;
        const auto& row = rows[i];
        if (row.node->id == m_selectedId) {
            out.Push(CmdRoundedRect{Rect{r.x + 4.0f, ry + 2.0f, std::max(1.0f, r.w - 8.0f), m_rowHeight - 4.0f}, 6.0f, accent.WithAlphaMul(0.22f), {}, 0.0f, {}, {}, {}});
        }
        const float x = r.x + 8.0f + static_cast<float>(row.depth) * m_indentPx;
        CmdText ct{};
        ct.rect = Rect{x, ry, std::max(1.0f, r.x + r.w - x - 8.0f), m_rowHeight};
        const std::string prefix = row.node->children.empty() ? "  " : (row.node->expanded ? "v " : "> ");
        ct.text = Utf8ToWide(prefix + row.node->label);
        ct.fontFamily = resolvedStyle.fontFamily;
        ct.fontSize = resolvedStyle.fontSize;
        ct.color = resolvedStyle.color;
        ct.singleLine = true;
        ct.ellipsis = true;
        out.Push(std::move(ct));
    }
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(TreeView, ::novaui3::TreeViewWidget, "TreeView")
