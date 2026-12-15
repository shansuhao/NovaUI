#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include "NovaUI3/Controls.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class ToastWidget : public UIElement {
public:
    ToastWidget();

    std::uint64_t Push(std::string message, bool isError = false, std::string actionLabel = {}, std::function<void()> onAction = nullptr);
    void Dismiss(std::uint64_t toastId) { m_manager.Dismiss(toastId); MarkDirty(DirtyFlags::Paint); }
    [[nodiscard]] const ToastManager& Manager() const noexcept { return m_manager; }
    ToastManager& Manager() noexcept { return m_manager; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnTickCustom(float dt) override;
    bool HasCustomAnimation() const noexcept override { return !m_manager.ActiveToasts().empty(); }

private:
    ToastManager m_manager;
    float m_defaultDuration{3.0f};
};

} // namespace novaui3
