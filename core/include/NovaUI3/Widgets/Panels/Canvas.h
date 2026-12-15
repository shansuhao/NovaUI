#pragma once

#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// CanvasPanel (L2 Layout Panel): Absolute coordinate positioning panel
// Supports attached properties Canvas.Left, Canvas.Top, Canvas.Right, Canvas.Bottom
// ============================================================================
class CanvasPanel : public UIElement {
public:
    CanvasPanel();

    bool OnCustomArrange(const Rect& bounds, IRenderBackend* backend) override;

private:
    static std::optional<float> GetAttachedFloat(const UIElement& el, const char* key);
};

} // namespace novaui3
