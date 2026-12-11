#include "NovaUI3/Controls.h"
#include <algorithm>

namespace novaui3 {

// ============================================================================
// TextInputController
// ============================================================================
void TextInputController::PushUndoSnapshot() {
    if (m_undoStack.size() >= kMaxUndoDepth) {
        m_undoStack.erase(m_undoStack.begin());
    }
    m_undoStack.push_back(m_text);
    m_redoStack.clear();
}

void TextInputController::SetText(std::string utf8) {
    PushUndoSnapshot();
    m_text  = std::move(utf8);
    m_caret = m_text.size();
}

void TextInputController::InsertUtf8(std::string_view utf8) {
    if (utf8.empty()) return;
    PushUndoSnapshot();
    m_text.insert(m_caret, utf8);
    m_caret += utf8.size();
}

void TextInputController::PasteUtf8(std::string_view utf8) {
    const std::string safe = TruncateUtf8Safe(utf8, kMaxPasteBytes);
    InsertUtf8(safe);
}

bool TextInputController::Backspace() {
    if (m_caret == 0 || m_text.empty()) return false;
    PushUndoSnapshot();
    // Step back over UTF-8 continuation bytes so CJK characters delete atomically
    std::size_t prev = m_caret - 1;
    while (prev > 0 && (static_cast<std::uint8_t>(m_text[prev]) & 0xC0u) == 0x80u) {
        --prev;
    }
    m_text.erase(prev, m_caret - prev);
    m_caret = prev;
    return true;
}

bool TextInputController::Undo() {
    if (m_undoStack.empty()) return false;
    m_redoStack.push_back(m_text);
    m_text = std::move(m_undoStack.back());
    m_undoStack.pop_back();
    m_caret = std::min(m_caret, m_text.size());
    return true;
}

bool TextInputController::Redo() {
    if (m_redoStack.empty()) return false;
    m_undoStack.push_back(m_text);
    m_text = std::move(m_redoStack.back());
    m_redoStack.pop_back();
    m_caret = std::min(m_caret, m_text.size());
    return true;
}

// ============================================================================
// ContextMenuModel
// ============================================================================
void ContextMenuModel::AddZone(ContextMenuZone zone) {
    m_zones.push_back(std::move(zone));
}

void ContextMenuModel::Clear() {
    m_zones.clear();
    m_focusedFlatIndex = -1;
}

std::vector<ContextMenuModel::FlatRef> ContextMenuModel::EnabledItems() const {
    std::vector<FlatRef> out;
    for (std::size_t zi = 0; zi < m_zones.size(); ++zi) {
        for (std::size_t ii = 0; ii < m_zones[zi].items.size(); ++ii) {
            if (!m_zones[zi].items[ii].disabled) {
                out.push_back(FlatRef{zi, ii});
            }
        }
    }
    return out;
}

bool ContextMenuModel::MoveFocus(int delta) {
    const auto enabled = EnabledItems();
    if (enabled.empty()) {
        m_focusedFlatIndex = -1;
        return false;
    }
    const int n = static_cast<int>(enabled.size());
    if (m_focusedFlatIndex < 0) {
        m_focusedFlatIndex = (delta >= 0) ? 0 : (n - 1);
    } else {
        m_focusedFlatIndex = (m_focusedFlatIndex + delta) % n;
        if (m_focusedFlatIndex < 0) m_focusedFlatIndex += n;
    }
    return true;
}

std::string ContextMenuModel::FocusedItemId() const {
    const auto enabled = EnabledItems();
    if (m_focusedFlatIndex < 0 || static_cast<std::size_t>(m_focusedFlatIndex) >= enabled.size()) {
        return {};
    }
    const auto ref = enabled[static_cast<std::size_t>(m_focusedFlatIndex)];
    return m_zones[ref.zoneIdx].items[ref.itemIdx].id;
}

bool ContextMenuModel::ExecuteFocused() {
    const auto enabled = EnabledItems();
    if (m_focusedFlatIndex < 0 || static_cast<std::size_t>(m_focusedFlatIndex) >= enabled.size()) {
        return false;
    }
    const auto ref = enabled[static_cast<std::size_t>(m_focusedFlatIndex)];
    auto& item = m_zones[ref.zoneIdx].items[ref.itemIdx];
    if (item.disabled) return false;
    if (item.onExecute) item.onExecute();
    return true;
}

// ============================================================================
// ToastManager
// ============================================================================
std::uint64_t ToastManager::Push(std::string message,
                                 float durationSec,
                                 bool isError,
                                 std::string actionLabel,
                                 std::function<void()> onAction) {
    while (m_toasts.size() >= kMaxVisibleToasts) {
        m_toasts.erase(m_toasts.begin()); // Evict oldest
    }
    ToastEntry e{};
    e.id           = m_nextId++;
    e.message      = std::move(message);
    e.isError      = isError;
    e.remainingSec = std::max(durationSec, 0.1f);
    e.actionLabel  = std::move(actionLabel);
    e.onAction     = std::move(onAction);
    m_toasts.push_back(std::move(e));
    return m_toasts.back().id;
}

void ToastManager::SetHovered(std::uint64_t id, bool hovered) {
    for (auto& t : m_toasts) {
        if (t.id == id) {
            t.hovered = hovered;
            break;
        }
    }
}

bool ToastManager::TriggerAction(std::uint64_t id) {
    for (auto it = m_toasts.begin(); it != m_toasts.end(); ++it) {
        if (it->id == id) {
            auto fn = std::move(it->onAction);
            m_toasts.erase(it);
            if (fn) fn();
            return true;
        }
    }
    return false;
}

void ToastManager::Dismiss(std::uint64_t id) {
    m_toasts.erase(
        std::remove_if(m_toasts.begin(), m_toasts.end(), [id](const ToastEntry& t) { return t.id == id; }),
        m_toasts.end());
}

void ToastManager::Tick(float dt) {
    if (dt <= 0.0f) return;
    for (auto it = m_toasts.begin(); it != m_toasts.end();) {
        if (!it->hovered) {
            it->remainingSec -= dt;
        }
        if (it->remainingSec <= 0.0f) {
            it = m_toasts.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace novaui3
