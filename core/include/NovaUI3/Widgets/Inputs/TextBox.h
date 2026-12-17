#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include "NovaUI3/Controls.h"
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// TextBoxWidget (Commercial-Grade Text Input)
// Caret, selection, double-click word select, multiline, password mask,
// 64KB paste protection, Undo/Redo stack, IME composition hook.
// Aliases: TextBox, TextInput, SearchInput
// ============================================================================
class TextBoxWidget : public UIElement {
public:
    TextBoxWidget();

    [[nodiscard]] bool IsMultiline() const noexcept { return m_multiline; }
    [[nodiscard]] bool IsPassword() const noexcept { return m_password; }
    [[nodiscard]] bool IsReadOnly() const noexcept { return m_readOnly; }
    [[nodiscard]] std::size_t MaxLength() const noexcept { return m_maxLength; }
    [[nodiscard]] std::wstring SelectedText() const;
    [[nodiscard]] bool HasSelection() const noexcept { return caretPos != selectionAnchor; }
    [[nodiscard]] const std::wstring& CompositionText() const noexcept { return m_imeComposition; }

    void SetMultiline(bool v) noexcept { m_multiline = v; }
    void SetPassword(bool v) noexcept { m_password = v; MarkDirty(DirtyFlags::Paint); }
    void SetReadOnly(bool v) noexcept { m_readOnly = v; }
    void SetMaxLength(std::size_t maxLen) noexcept { m_maxLength = maxLen; }
    void SetTextValue(std::string_view utf8, bool notify = true);

    void InsertUtf8(std::string_view utf8);
    void PasteUtf8(std::string_view utf8);
    bool Backspace();
    bool DeleteSelection();
    void SelectAll() noexcept;
    void SelectWordAt(std::size_t index) noexcept;
    void MoveCaret(int delta, bool extendSelection) noexcept;
    void HitTestPointer(IRenderBackend* backend, float localX, float localY, bool extendSelection);
    bool Undo();
    bool Redo();
    void SetComposition(std::wstring comp) { m_imeComposition = std::move(comp); MarkDirty(DirtyFlags::Paint); }
    void CommitSubmit() { m_onSubmitted.Broadcast(m_controller.Text()); }

    Delegate<const std::string&>& OnTextChanged() noexcept { return m_onTextChanged; }
    Delegate<const std::string&>& OnSubmitted() noexcept { return m_onSubmitted; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    void SyncFromController(bool notify);

    TextInputController m_controller;
    bool m_multiline{false};
    bool m_password{false};
    bool m_readOnly{false};
    std::size_t m_maxLength{0};
    std::wstring m_imeComposition;
    Delegate<const std::string&> m_onTextChanged;
    Delegate<const std::string&> m_onSubmitted;
};

} // namespace novaui3
