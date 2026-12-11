#include "NovaUI3/FocusScope.h"
#include <cmath>
#include <limits>

namespace novaui3 {

const std::vector<FocusableNode>& FocusScopeManager::ActiveNodes() const noexcept {
    return m_modalStack.empty() ? m_baseNodes : m_modalStack.back().nodes;
}

void FocusScopeManager::SetBaseScope(std::vector<FocusableNode> nodes) {
    m_baseNodes = std::move(nodes);
}

void FocusScopeManager::SetFocus(ElementHandle handle) noexcept {
    m_focused = handle;
}

void FocusScopeManager::PushModalTrap(std::vector<FocusableNode> modalNodes) {
    ModalFrame frame{};
    frame.savedFocus = m_focused;
    frame.nodes      = std::move(modalNodes);
    m_modalStack.push_back(std::move(frame));

    m_focused = ElementHandle{};
    for (const auto& n : m_modalStack.back().nodes) {
        if (n.enabled && n.handle.Valid()) {
            m_focused = n.handle;
            break;
        }
    }
}

void FocusScopeManager::PopModalAndRestore() {
    if (m_modalStack.empty()) return;
    const ElementHandle prev = m_modalStack.back().savedFocus;
    m_modalStack.pop_back();
    m_focused = prev;
}

ElementHandle FocusScopeManager::MoveTab(int delta) {
    const auto& nodes = ActiveNodes();
    std::vector<std::size_t> enabledIdx;
    enabledIdx.reserve(nodes.size());
    std::size_t curPos = 0;
    bool found = false;

    for (std::size_t i = 0; i < nodes.size(); ++i) {
        if (!nodes[i].enabled || !nodes[i].handle.Valid()) continue;
        if (nodes[i].handle == m_focused) {
            curPos = enabledIdx.size();
            found  = true;
        }
        enabledIdx.push_back(i);
    }
    if (enabledIdx.empty()) {
        m_focused = ElementHandle{};
        return m_focused;
    }

    if (!found) {
        m_focused = nodes[delta >= 0 ? enabledIdx.front() : enabledIdx.back()].handle;
        return m_focused;
    }

    const std::ptrdiff_t count = static_cast<std::ptrdiff_t>(enabledIdx.size());
    std::ptrdiff_t next = (static_cast<std::ptrdiff_t>(curPos) + delta) % count;
    if (next < 0) next += count;
    m_focused = nodes[enabledIdx[static_cast<std::size_t>(next)]].handle;
    return m_focused;
}

ElementHandle FocusScopeManager::NavigateDirectional(NavDirection dir) {
    const auto& nodes = ActiveNodes();
    const FocusableNode* cur = nullptr;
    for (const auto& n : nodes) {
        if (n.handle == m_focused && n.enabled) {
            cur = &n;
            break;
        }
    }
    if (!cur) return MoveTab(+1);

    const float cx = cur->bounds.x + cur->bounds.w * 0.5f;
    const float cy = cur->bounds.y + cur->bounds.h * 0.5f;

    float bestScore = std::numeric_limits<float>::max();
    ElementHandle best = m_focused;

    for (const auto& n : nodes) {
        if (!n.enabled || !n.handle.Valid() || n.handle == m_focused) continue;
        const float nx = n.bounds.x + n.bounds.w * 0.5f;
        const float ny = n.bounds.y + n.bounds.h * 0.5f;
        const float dx = nx - cx;
        const float dy = ny - cy;

        float primary = 0.0f;
        float secondary = 0.0f;
        if (dir == NavDirection::Right)      { primary = dx;  secondary = std::fabs(dy); }
        else if (dir == NavDirection::Left)  { primary = -dx; secondary = std::fabs(dy); }
        else if (dir == NavDirection::Down)  { primary = dy;  secondary = std::fabs(dx); }
        else if (dir == NavDirection::Up)    { primary = -dy; secondary = std::fabs(dx); }

        if (primary <= 1.0f) continue; // Must be strictly in requested direction
        const float score = primary + secondary * 2.5f;
        if (score < bestScore) {
            bestScore = score;
            best      = n.handle;
        }
    }

    m_focused = best;
    return m_focused;
}

} // namespace novaui3
