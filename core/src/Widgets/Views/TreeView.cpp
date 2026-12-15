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

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(TreeView, ::novaui3::TreeViewWidget, "TreeView")
