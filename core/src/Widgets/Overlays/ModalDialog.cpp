#include "NovaUI3/Widgets/Overlays/ModalDialog.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/ModalDialog.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ModalDialogWidget::ModalDialogWidget()
    : UIElement(std::string(generated::ModalDialogGen::kTagName), ElementType::Border) {}

void ModalDialogWidget::Open(OverlayHost& host) {
    if (m_open) return;
    m_open = true;
    m_overlayId = id.empty() ? "modal_dialog" : ("modal_" + id);
    host.Push(m_overlayId, shared_from_this(), 500, true);
}

void ModalDialogWidget::Confirm(OverlayHost& host) {
    if (!m_open) return;
    m_open = false;
    host.Remove(m_overlayId);
    m_onConfirmed.Broadcast();
}

void ModalDialogWidget::Cancel(OverlayHost& host) {
    if (!m_open) return;
    m_open = false;
    host.Remove(m_overlayId);
    m_onCanceled.Broadcast();
}

int ModalDialogWidget::WrapFocusTrap(int currentIdx, int delta, int focusableCount) const noexcept {
    if (focusableCount <= 0) return -1;
    int next = (currentIdx + delta) % focusableCount;
    if (next < 0) next += focusableCount;
    return next;
}

bool ModalDialogWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::ModalDialogGen::Props;
    if (name == Props::kTitle) { m_title = Utf8ToWide(evalVal); return true; }
    if (name == Props::kConfirmText) { m_confirmText = Utf8ToWide(evalVal); return true; }
    if (name == Props::kCancelText) { m_cancelText = Utf8ToWide(evalVal); return true; }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(ModalDialog, ::novaui3::ModalDialogWidget, "ModalDialog")
