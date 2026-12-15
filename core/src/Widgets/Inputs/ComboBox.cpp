#include "NovaUI3/Widgets/Inputs/ComboBox.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/ComboBox.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ComboBoxWidget::ComboBoxWidget()
    : UIElement(std::string(generated::ComboBoxGen::kTagName), ElementType::Box) {
    interactive = true;
    focusable = true;
}

void ComboBoxWidget::SetItems(std::vector<std::string> items) {
    m_items = std::move(items);
    if (m_selectedIndex >= static_cast<int>(m_items.size())) {
        m_selectedIndex = m_items.empty() ? -1 : 0;
    }
    text = Utf8ToWide(SelectedItem());
    MarkDirty(DirtyFlags::Paint);
}

std::vector<std::string> ComboBoxWidget::FilteredItems() const {
    if (!m_isEditable || m_filterText.empty()) return m_items;
    const std::string needle = ToLower(m_filterText);
    std::vector<std::string> out;
    for (const auto& item : m_items) {
        if (ToLower(item).find(needle) != std::string::npos) out.push_back(item);
    }
    return out;
}

std::string ComboBoxWidget::SelectedItem() const {
    if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int>(m_items.size())) return {};
    return m_items[static_cast<std::size_t>(m_selectedIndex)];
}

void ComboBoxWidget::SelectIndex(int index, bool notify) {
    if (index < -1 || index >= static_cast<int>(m_items.size())) return;
    if (m_selectedIndex == index) return;
    m_selectedIndex = index;
    text = Utf8ToWide(SelectedItem());
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onSelectionChanged.Broadcast(m_selectedIndex, SelectedItem());
}

void ComboBoxWidget::MoveSelection(int delta, bool notify) {
    if (m_items.empty()) return;
    const int n = static_cast<int>(m_items.size());
    const int next = std::clamp(m_selectedIndex + delta, 0, n - 1);
    SelectIndex(next, notify);
}

void ComboBoxWidget::OpenDropdown(OverlayHost& host) {
    if (m_isOpen) return;
    m_isOpen = true;
    m_overlayId = id.empty() ? "combobox_dropdown" : ("combobox_" + id);
    auto popup = std::make_shared<UIElement>("VStack", ElementType::VStack);
    popup->inlineStyle.width = std::max(120.0f, LayoutRect().w);
    for (const auto& item : FilteredItems()) {
        auto row = std::make_shared<UIElement>("Text", ElementType::Text);
        row->text = Utf8ToWide(item);
        popup->AddChild(std::move(row));
    }
    host.Push(m_overlayId, std::move(popup), 200, false);
}

void ComboBoxWidget::CloseDropdown(OverlayHost& host) {
    if (!m_isOpen) return;
    m_isOpen = false;
    host.Remove(m_overlayId);
}

bool ComboBoxWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::ComboBoxGen::Props;
    if (name == Props::kItems) { SetItems(SplitCsv(evalVal)); return true; }
    if (name == Props::kSelectedIndex) {
        SelectIndex(static_cast<int>(VariantToFloat(Variant{std::string(evalVal)}, -1.0f)), false);
        return true;
    }
    if (name == Props::kIsEditable) {
        const std::string low = ToLower(evalVal);
        m_isEditable = (low == "true" || low == "1");
        return true;
    }
    return false;
}

bool ComboBoxWidget::OnClickActivate() {
    if (!enabled) return false;
    m_isOpen = !m_isOpen;
    return true;
}

void ComboBoxWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const auto& s = resolvedStyle;
    const std::wstring display = text.empty() ? placeholder : text;

    CmdText ct{};
    ct.rect = Rect{r.x + s.padding.left, r.y, std::max(1.0f, r.w - s.padding.left - 24.0f), r.h};
    ct.text = display;
    ct.fontFamily = s.fontFamily;
    ct.fontSize = s.fontSize;
    ct.weight = s.fontWeight;
    ct.align = TextAlign::Left;
    ct.color = text.empty()
        ? sheet.ParseColorValue("var(--text-secondary)").value_or(s.color.WithAlphaMul(0.6f))
        : s.color;
    ct.ellipsis = true;
    ct.singleLine = true;
    out.Push(std::move(ct));

    // Chevron down indicator
    const float cx = r.x + r.w - 14.0f;
    const float cy = r.y + r.h * 0.5f;
    out.Push(CmdLine{Vec2{cx - 4.0f, cy - 2.0f}, Vec2{cx, cy + 2.0f}, 1.5f, s.color});
    out.Push(CmdLine{Vec2{cx, cy + 2.0f}, Vec2{cx + 4.0f, cy - 2.0f}, 1.5f, s.color});
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(ComboBox, ::novaui3::ComboBoxWidget, "ComboBox")
