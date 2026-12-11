#pragma once

#include <cstdint>
#include <vector>
#include "NovaUI3/Primitives.h"

namespace novaui3 {

enum class NavDirection : std::uint8_t {
    Up = 0,
    Down,
    Left,
    Right
};

struct FocusableNode {
    ElementHandle handle{};
    Rect bounds{};
    bool enabled{true};
};

// ============================================================================
// FocusScopeManager (PRD REQ-06: Tab/Shift+Tab, Modal Trap, Restore, 4-Way Gamepad)
// ============================================================================
class FocusScopeManager {
public:
    void SetBaseScope(std::vector<FocusableNode> nodes);
    void SetFocus(ElementHandle handle) noexcept;
    [[nodiscard]] ElementHandle Focused() const noexcept { return m_focused; }

    // Modal Trap: saves current focus, traps navigation strictly inside modalNodes
    void PushModalTrap(std::vector<FocusableNode> modalNodes);
    // Restores focus cleanly to the element focused before PushModalTrap
    void PopModalAndRestore();

    [[nodiscard]] bool IsModalTrapped() const noexcept { return !m_modalStack.empty(); }

    // Tab (+1) / Shift+Tab (-1) cyclic navigation within active scope (skips disabled)
    ElementHandle MoveTab(int delta);

    // Geometric 4-way navigation for Gamepad D-Pad / Left Stick / Arrow keys
    ElementHandle NavigateDirectional(NavDirection dir);

private:
    struct ModalFrame {
        ElementHandle savedFocus{};
        std::vector<FocusableNode> nodes;
    };

    [[nodiscard]] const std::vector<FocusableNode>& ActiveNodes() const noexcept;

    std::vector<FocusableNode> m_baseNodes;
    std::vector<ModalFrame> m_modalStack;
    ElementHandle m_focused{};
};

} // namespace novaui3
