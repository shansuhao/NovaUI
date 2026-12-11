#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>
#include "NovaUI3/PlatformServices.h"

namespace novaui3 {

// ============================================================================
// 1. TextInputController (UTF-8, 64KB Safe Paste Cap, Undo/Redo Stack)
// ============================================================================
class TextInputController {
public:
    static constexpr std::size_t kMaxPasteBytes = IPlatformServices::kDefaultMaxClipboardBytes;
    static constexpr std::size_t kMaxUndoDepth  = 64;

    void SetText(std::string utf8);
    [[nodiscard]] const std::string& Text() const noexcept { return m_text; }
    [[nodiscard]] std::size_t Caret() const noexcept { return m_caret; }

    void InsertUtf8(std::string_view utf8);
    void PasteUtf8(std::string_view utf8); // Enforces 64KB safe truncation
    bool Backspace();

    bool Undo();
    bool Redo();
    [[nodiscard]] bool CanUndo() const noexcept { return !m_undoStack.empty(); }
    [[nodiscard]] bool CanRedo() const noexcept { return !m_redoStack.empty(); }

private:
    void PushUndoSnapshot();

    std::string m_text;
    std::size_t m_caret{0};
    std::vector<std::string> m_undoStack;
    std::vector<std::string> m_redoStack;
};

// ============================================================================
// 2. Data-Driven Multi-Zone ContextMenuModel (Zero Hardcoded Items)
// ============================================================================
struct ContextMenuItem {
    std::string id;
    std::string label;
    std::string shortcut;
    bool disabled{false};
    bool danger{false};
    std::function<void()> onExecute;
};

struct ContextMenuZone {
    std::string title;
    std::vector<ContextMenuItem> items;
};

class ContextMenuModel {
public:
    void AddZone(ContextMenuZone zone);
    void Clear();

    [[nodiscard]] const std::vector<ContextMenuZone>& Zones() const noexcept { return m_zones; }

    // Keyboard navigation automatically skips disabled items
    bool MoveFocus(int delta);
    bool ExecuteFocused();
    [[nodiscard]] std::string FocusedItemId() const;

private:
    struct FlatRef { std::size_t zoneIdx; std::size_t itemIdx; };
    [[nodiscard]] std::vector<FlatRef> EnabledItems() const;

    std::vector<ContextMenuZone> m_zones;
    int m_focusedFlatIndex{-1};
};

// ============================================================================
// 3. ToastManager (PRD REQ-06: Max 3 Stacked, 3.0s Auto-Dismiss, Hover Pause, Undo)
// ============================================================================
struct ToastEntry {
    std::uint64_t id{0};
    std::string message;
    bool isError{false};
    float remainingSec{3.0f};
    bool hovered{false};
    std::string actionLabel;
    std::function<void()> onAction;
};

class ToastManager {
public:
    static constexpr std::size_t kMaxVisibleToasts = 3;

    std::uint64_t Push(std::string message,
                       float durationSec = 3.0f,
                       bool isError = false,
                       std::string actionLabel = {},
                       std::function<void()> onAction = nullptr);

    void SetHovered(std::uint64_t id, bool hovered);
    bool TriggerAction(std::uint64_t id);
    void Dismiss(std::uint64_t id);
    void Tick(float dt);

    [[nodiscard]] const std::vector<ToastEntry>& ActiveToasts() const noexcept { return m_toasts; }

private:
    std::uint64_t m_nextId{1};
    std::vector<ToastEntry> m_toasts;
};

} // namespace novaui3
