#include "NovaUI3/Widgets/Inputs/TextBox.h"
#include <algorithm>
#include <cwctype>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/TextBox.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

TextBoxWidget::TextBoxWidget()
    : UIElement(std::string(generated::TextBoxGen::kTagName), ElementType::TextInput) {
    interactive = true;
    focusable = true;
}

void TextBoxWidget::SyncFromController(bool notify) {
    text = Utf8ToWide(m_controller.Text());
    if (m_maxLength > 0 && text.size() > m_maxLength) {
        text.resize(m_maxLength);
    }
    caretPos = std::min(caretPos, text.size());
    selectionAnchor = std::min(selectionAnchor, text.size());
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onTextChanged.Broadcast(m_controller.Text());
}

void TextBoxWidget::SetTextValue(std::string_view utf8, bool notify) {
    m_controller.SetText(std::string(utf8));
    caretPos = Utf8ToWide(m_controller.Text()).size();
    selectionAnchor = caretPos;
    SyncFromController(notify);
}

std::wstring TextBoxWidget::SelectedText() const {
    if (!HasSelection()) return {};
    const std::size_t a = std::min(caretPos, selectionAnchor);
    const std::size_t b = std::min(text.size(), std::max(caretPos, selectionAnchor));
    return text.substr(a, b - a);
}

bool TextBoxWidget::DeleteSelection() {
    if (m_readOnly || !HasSelection()) return false;
    const std::size_t a = std::min(caretPos, selectionAnchor);
    const std::size_t b = std::min(text.size(), std::max(caretPos, selectionAnchor));
    std::wstring next = text;
    next.erase(a, b - a);
    caretPos = selectionAnchor = a;
    m_controller.SetText(WideToUtf8(next));
    SyncFromController(true);
    return true;
}

void TextBoxWidget::InsertUtf8(std::string_view utf8) {
    if (m_readOnly || utf8.empty()) return;
    if (HasSelection()) DeleteSelection();
    m_controller.InsertUtf8(utf8);
    caretPos = Utf8ToWide(m_controller.Text()).size();
    selectionAnchor = caretPos;
    SyncFromController(true);
}

void TextBoxWidget::PasteUtf8(std::string_view utf8) {
    if (m_readOnly || utf8.empty()) return;
    if (HasSelection()) DeleteSelection();
    m_controller.PasteUtf8(utf8);
    caretPos = Utf8ToWide(m_controller.Text()).size();
    selectionAnchor = caretPos;
    SyncFromController(true);
}

bool TextBoxWidget::Backspace() {
    if (m_readOnly) return false;
    if (HasSelection()) return DeleteSelection();
    if (!m_controller.Backspace()) return false;
    caretPos = Utf8ToWide(m_controller.Text()).size();
    selectionAnchor = caretPos;
    SyncFromController(true);
    return true;
}

void TextBoxWidget::SelectAll() noexcept {
    selectionAnchor = 0;
    caretPos = text.size();
    MarkDirty(DirtyFlags::Paint);
}

void TextBoxWidget::SelectWordAt(std::size_t index) noexcept {
    if (text.empty()) return;
    const std::size_t idx = std::min(index, text.size() - 1);
    auto isWord = [](wchar_t ch) { return std::iswalnum(ch) != 0 || ch == L'_'; };
    std::size_t a = idx;
    std::size_t b = idx + 1;
    while (a > 0 && isWord(text[a - 1])) --a;
    while (b < text.size() && isWord(text[b])) ++b;
    selectionAnchor = a;
    caretPos = b;
    MarkDirty(DirtyFlags::Paint);
}

void TextBoxWidget::MoveCaret(int delta, bool extendSelection) noexcept {
    const int next = std::clamp(static_cast<int>(caretPos) + delta, 0, static_cast<int>(text.size()));
    caretPos = static_cast<std::size_t>(next);
    if (!extendSelection) selectionAnchor = caretPos;
    MarkDirty(DirtyFlags::Paint);
}

bool TextBoxWidget::Undo() {
    if (m_readOnly || !m_controller.Undo()) return false;
    caretPos = selectionAnchor = Utf8ToWide(m_controller.Text()).size();
    SyncFromController(true);
    return true;
}

bool TextBoxWidget::Redo() {
    if (m_readOnly || !m_controller.Redo()) return false;
    caretPos = selectionAnchor = Utf8ToWide(m_controller.Text()).size();
    SyncFromController(true);
    return true;
}

bool TextBoxWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::TextBoxGen::Props;
    const std::string low = ToLower(evalVal);
    if (name == Props::kMultiline) { m_multiline = (low == "true" || low == "1"); return true; }
    if (name == Props::kPassword) { SetPassword(low == "true" || low == "1"); return true; }
    if (name == Props::kReadOnly) { m_readOnly = (low == "true" || low == "1"); return true; }
    if (name == Props::kMaxLength) {
        m_maxLength = static_cast<std::size_t>(std::max(0.0f, VariantToFloat(Variant{std::string(evalVal)}, 0.0f)));
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(TextBox, ::novaui3::TextBoxWidget, "TextBox", {"TextInput", "SearchInput"})
