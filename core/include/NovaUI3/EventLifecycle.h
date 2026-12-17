#pragma once

#include <functional>
#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/EventBus.h"
#include "NovaUI3/Types.h"

namespace novaui3 {

struct EventArgs {
    std::string senderId;
    float x{0.0f};
    float y{0.0f};
    std::uint32_t keyCode{0};
    bool handled{false};
};

// ============================================================================
// EventLifecycleHost: Spring-Boot Style Non-Invasive Dual-Track Event Base
// Developers can EITHER:
//   1) Override virtual `On_${EventName}(...)` hooks in subclasses, OR
//   2) Bind function pointers / lambdas via `Bind_${EventName}(fn)` delegates.
// ============================================================================
class EventLifecycleHost {
public:
    virtual ~EventLifecycleHost() = default;

    void AttachEventBus(EventBus* bus) noexcept { m_eventBus = bus; }

    // --- Event Engine Dispatchers (Invoke virtual On_${Event} then Delegates) ---
    void Emit_Init() {
        On_Init();
        m_onInit.Broadcast();
    }
    void Emit_Mount() {
        On_Mount();
        m_onMount.Broadcast();
    }
    void Emit_Unmount() {
        On_Unmount();
        m_onUnmount.Broadcast();
    }
    void Emit_Click(EventArgs& args) {
        On_Click(args);
        m_onClick.Broadcast(args);
    }
    void Emit_Hover(bool hovered) {
        On_Hover(hovered);
        m_onHover.Broadcast(hovered);
    }
    void Emit_Focus(bool focused) {
        On_Focus(focused);
        m_onFocus.Broadcast(focused);
    }
    void Emit_KeyDown(EventArgs& args) {
        On_KeyDown(args);
        m_onKeyDown.Broadcast(args);
    }
    void Emit_ValueChanged(const Variant& value) {
        On_ValueChanged(value);
        m_onValueChanged.Broadcast(value);
    }
    void Emit_CustomEvent(std::string_view eventName, const Variant& payload = {}) {
        On_CustomEvent(eventName, payload);
        m_onCustomEvent.Broadcast(eventName, payload);
    }

    // --- Function-Pointer / Lambda Delegate Binders (Zero Inheritance Required) ---
    ScopedConnection Bind_Init(std::function<void()> fn) { return m_onInit.Connect(std::move(fn)); }
    ScopedConnection Bind_Mount(std::function<void()> fn) { return m_onMount.Connect(std::move(fn)); }
    ScopedConnection Bind_Unmount(std::function<void()> fn) { return m_onUnmount.Connect(std::move(fn)); }
    ScopedConnection Bind_Click(std::function<void(EventArgs&)> fn) { return m_onClick.Connect(std::move(fn)); }
    ScopedConnection Bind_Hover(std::function<void(bool)> fn) { return m_onHover.Connect(std::move(fn)); }
    ScopedConnection Bind_Focus(std::function<void(bool)> fn) { return m_onFocus.Connect(std::move(fn)); }
    ScopedConnection Bind_KeyDown(std::function<void(EventArgs&)> fn) { return m_onKeyDown.Connect(std::move(fn)); }
    ScopedConnection Bind_ValueChanged(std::function<void(const Variant&)> fn) { return m_onValueChanged.Connect(std::move(fn)); }
    ScopedConnection Bind_CustomEvent(std::function<void(std::string_view, const Variant&)> fn) {
        return m_onCustomEvent.Connect(std::move(fn));
    }

protected:
    // --- Default Virtual Lifecycle & Interaction Hooks (Override in Subclass) ---
    virtual void On_Init() {}
    virtual void On_Mount() {}
    virtual void On_Unmount() {}
    virtual void On_Click(EventArgs& /*args*/) {}
    virtual void On_Hover(bool /*hovered*/) {}
    virtual void On_Focus(bool /*focused*/) {}
    virtual void On_KeyDown(EventArgs& /*args*/) {}
    virtual void On_ValueChanged(const Variant& /*value*/) {}
    virtual void On_CustomEvent(std::string_view /*eventName*/, const Variant& /*payload*/) {}

    EventBus* m_eventBus{nullptr};

private:
    Delegate<> m_onInit;
    Delegate<> m_onMount;
    Delegate<> m_onUnmount;
    Delegate<EventArgs&> m_onClick;
    Delegate<bool> m_onHover;
    Delegate<bool> m_onFocus;
    Delegate<EventArgs&> m_onKeyDown;
    Delegate<const Variant&> m_onValueChanged;
    Delegate<std::string_view, const Variant&> m_onCustomEvent;
};

} // namespace novaui3
