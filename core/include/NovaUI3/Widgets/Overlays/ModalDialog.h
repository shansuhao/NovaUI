#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"
#include "NovaUI3/Widgets/OverlayHost.h"

namespace novaui3 {

class ModalDialogWidget : public UIElement {
public:
    ModalDialogWidget();

    void Open(OverlayHost& host);
    void Confirm(OverlayHost& host);
    void Cancel(OverlayHost& host);

    [[nodiscard]] bool IsOpen() const noexcept { return m_open; }
    [[nodiscard]] const std::wstring& Title() const noexcept { return m_title; }
    [[nodiscard]] int WrapFocusTrap(int currentIdx, int delta, int focusableCount) const noexcept;

    Delegate<>& OnConfirmed() noexcept { return m_onConfirmed; }
    Delegate<>& OnCanceled() noexcept { return m_onCanceled; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    std::wstring m_title;
    std::wstring m_confirmText{L"OK"};
    std::wstring m_cancelText{L"Cancel"};
    bool m_open{false};
    std::string m_overlayId{"modal_dialog"};
    Delegate<> m_onConfirmed;
    Delegate<> m_onCanceled;
};

} // namespace novaui3
