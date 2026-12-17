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

void TextBoxWidget::HitTestPointer(IRenderBackend* backend, float localX, float localY, bool extendSelection) {
    const auto& s = resolvedStyle;
    const float padL = std::max(8.0f, s.padding.left);
    const std::wstring display = m_password ? std::wstring(text.size(), L'\u2022') : text;
    std::size_t idx = 0;
    if (backend) {
        const auto hit = backend->HitTestTextPoint(
            display, s.fontFamily, s.fontSize, s.fontWeight,
            std::max(10.0f, LayoutRect().w - padL * 2.0f), std::max(0.0f, localX - padL), localY);
        idx = hit.index;
    } else {
        const float adv = std::max(1.0f, s.fontSize * 0.56f);
        idx = static_cast<std::size_t>(std::clamp(
            static_cast<int>(std::round(std::max(0.0f, localX - padL) / adv)), 0, static_cast<int>(display.size())));
    }
    caretPos = std::min(idx, text.size());
    if (!extendSelection) selectionAnchor = caretPos;
    MarkDirty(DirtyFlags::Paint);
}

void TextBoxWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const auto& s = resolvedStyle;
    const float padL = std::max(8.0f, s.padding.left);
    const float padR = std::max(8.0f, s.padding.right);
    const float padT = m_multiline ? std::max(8.0f, s.padding.top) : 0.0f;
    const float lineH = std::min(std::max(16.0f, r.h - padT * 2.0f), s.fontSize * 1.45f);
    const float lineY = m_multiline ? (r.y + padT) : (r.y + (r.h - lineH) * 0.5f);

    const std::wstring display = m_password ? std::wstring(text.size(), L'\u2022') : text;
    const Color accent = sheet.ParseColorValue("var(--accent)").value_or(Color(10, 132, 255, 255));
    const float adv = std::max(1.0f, s.fontSize * 0.56f);

    if (HasSelection()) {
        const std::size_t a = std::min(caretPos, selectionAnchor);
        const std::size_t b = std::min(display.size(), std::max(caretPos, selectionAnchor));
        const float x0 = r.x + padL + static_cast<float>(a) * adv;
        const float wSel = std::max(2.0f, static_cast<float>(b - a) * adv);
        out.Push(CmdRoundedRect{Rect{x0, lineY, wSel, lineH}, 3.0f, accent.WithAlphaMul(0.32f), {}, 0.0f, {}, {}, {}});
    }

    CmdText ct{};
    ct.rect = Rect{r.x + padL, lineY, std::max(1.0f, r.w - padL - padR), m_multiline ? std::max(lineH, r.h - padT * 2.0f) : lineH};
    ct.text = display.empty() ? placeholder : (display + m_imeComposition);
    ct.fontFamily = s.fontFamily;
    ct.fontSize = s.fontSize;
    ct.weight = s.fontWeight;
    ct.color = display.empty()
        ? sheet.ParseColorValue("var(--text-secondary)").value_or(s.color.WithAlphaMul(0.55f))
        : s.color;
    ct.singleLine = !m_multiline;
    ct.ellipsis = !m_multiline;
    out.Push(std::move(ct));

    if (focused) {
        const float cx = r.x + padL + static_cast<float>(caretPos) * adv;
        out.Push(CmdLine{Vec2{cx, lineY + 1.0f}, Vec2{cx, lineY + lineH - 1.0f}, 1.5f, accent});
    }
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
