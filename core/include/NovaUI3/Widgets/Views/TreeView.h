#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

struct TreeNodeData {
    std::string id;
    std::string label;
    bool expanded{false};
    std::vector<std::shared_ptr<TreeNodeData>> children;
};

struct FlatTreeRow {
    std::shared_ptr<TreeNodeData> node;
    int depth{0};
};

class TreeViewWidget : public UIElement {
public:
    TreeViewWidget();

    void AddRootNode(std::shared_ptr<TreeNodeData> node) { m_roots.push_back(std::move(node)); }
    void SetExpanded(std::string_view nodeId, bool expanded);
    void ToggleExpanded(std::string_view nodeId);
    void SelectNode(std::string_view nodeId);

    [[nodiscard]] std::vector<FlatTreeRow> FlattenedVisible() const;
    [[nodiscard]] const std::string& SelectedNodeId() const noexcept { return m_selectedId; }

    Delegate<const std::string&>& OnNodeSelected() noexcept { return m_onNodeSelected; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    static TreeNodeData* FindNode(const std::vector<std::shared_ptr<TreeNodeData>>& nodes, std::string_view id);
    static void Flatten(const std::vector<std::shared_ptr<TreeNodeData>>& nodes, int depth, std::vector<FlatTreeRow>& out);

    std::vector<std::shared_ptr<TreeNodeData>> m_roots;
    std::string m_selectedId;
    float m_indentPx{16.0f};
    float m_rowHeight{28.0f};
    Delegate<const std::string&> m_onNodeSelected;
};

} // namespace novaui3
