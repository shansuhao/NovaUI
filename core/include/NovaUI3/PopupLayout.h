#pragma once

#include <algorithm>
#include "NovaUI3/Types.h"

namespace novaui3 {

enum class PopupPlacement : std::uint8_t {
    BottomLeft = 0, // ContextMenu / ComboBox default
    TopCenter,      // Tooltip preferred above anchor
    RightTop        // Submenu preferred to the right
};

// ============================================================================
// 4-Edge Viewport Auto-Flip & Clamp Solver (Desktop WorkArea & Game Viewport)
// ============================================================================
[[nodiscard]] inline Rect ComputeFlippedPopupRect(
    Rect anchor,
    Vec2 popupSize,
    Rect workArea,
    PopupPlacement preferred = PopupPlacement::BottomLeft,
    float gap = 6.0f,
    float edgeMargin = 8.0f) noexcept {
    float x = anchor.x;
    float y = anchor.y + anchor.h + gap;

    if (preferred == PopupPlacement::BottomLeft) {
        x = anchor.x;
        y = anchor.y + anchor.h + gap;
        // Flip upward if overflowing bottom edge
        if (y + popupSize.y > workArea.y + workArea.h - edgeMargin) {
            const float flippedY = anchor.y - popupSize.y - gap;
            if (flippedY >= workArea.y + edgeMargin) y = flippedY;
        }
        // Flip left if overflowing right edge
        if (x + popupSize.x > workArea.x + workArea.w - edgeMargin) {
            const float flippedX = anchor.x + anchor.w - popupSize.x;
            if (flippedX >= workArea.x + edgeMargin) x = flippedX;
        }
    } else if (preferred == PopupPlacement::TopCenter) {
        x = anchor.x + (anchor.w - popupSize.x) * 0.5f;
        y = anchor.y - popupSize.y - gap;
        // Flip downward if overflowing top edge
        if (y < workArea.y + edgeMargin) {
            y = anchor.y + anchor.h + gap;
        }
    } else if (preferred == PopupPlacement::RightTop) {
        x = anchor.x + anchor.w + gap;
        y = anchor.y;
        // Flip left if overflowing right edge
        if (x + popupSize.x > workArea.x + workArea.w - edgeMargin) {
            x = anchor.x - popupSize.x - gap;
        }
        if (y + popupSize.y > workArea.y + workArea.h - edgeMargin) {
            y = workArea.y + workArea.h - edgeMargin - popupSize.y;
        }
    }

    // Final hard clamp strictly within workArea margins
    const float minX = workArea.x + edgeMargin;
    const float maxX = std::max(minX, workArea.x + workArea.w - edgeMargin - popupSize.x);
    const float minY = workArea.y + edgeMargin;
    const float maxY = std::max(minY, workArea.y + workArea.h - edgeMargin - popupSize.y);

    return Rect{
        std::clamp(x, minX, maxX),
        std::clamp(y, minY, maxY),
        popupSize.x,
        popupSize.y
    };
}

} // namespace novaui3
