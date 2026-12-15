#include "NovaUI3/Widgets/Overlays/Toast.h"
#include <algorithm>
#include "NovaUI3/Widgets/Toast.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ToastWidget::ToastWidget()
    : UIElement(std::string(generated::ToastGen::kTagName), ElementType::VStack) {}

std::uint64_t ToastWidget::Push(
    std::string message, bool isError, std::string actionLabel, std::function<void()> onAction) {
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
    return m_manager.Push(std::move(message), m_defaultDuration, isError, std::move(actionLabel), std::move(onAction));
}

bool ToastWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::ToastGen::Props::kDurationSec) {
        m_defaultDuration = std::clamp(VariantToFloat(Variant{std::string(evalVal)}, 3.0f), 0.5f, 30.0f);
        return true;
    }
    return false;
}

bool ToastWidget::OnTickCustom(float dt) {
    if (m_manager.ActiveToasts().empty()) return false;
    m_manager.Tick(dt);
    return true;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Toast, ::novaui3::ToastWidget, "Toast")
