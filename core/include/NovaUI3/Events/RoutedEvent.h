#pragma once

#include "NovaUI3/Primitives.h"
#include "NovaUI3/Types.h"

#include <any>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace novaui3::events {

enum class RoutingStrategy : uint8_t {
    Tunneling = 0,       // WPF Preview* (Root -> Target)
    Direct = 1,          // Target only
    Bubbling = 2,        // Target -> Root
    TunnelAndBubble = 3, // WPF Full: Preview(Root->Target) -> Direct -> Bubble(Target->Root)
};

enum class RoutingPhase : uint8_t {
    PreviewTunneling = 0,
    TargetDirect = 1,
    Bubbling = 2,
};

class EventNode;

struct RoutedEventArgs {
    std::string eventName;
    RoutingStrategy strategy{RoutingStrategy::TunnelAndBubble};
    RoutingPhase phase{RoutingPhase::TargetDirect};
    EventNode* source{nullptr};
    EventNode* current{nullptr};
    bool handled{false};
    EventReply reply{EventReply::Unhandled()};
    std::any payload;

    void MarkHandled() noexcept {
        handled = true;
        reply = EventReply::Handled();
    }
    [[nodiscard]] bool IsHandled() const noexcept { return handled || reply.consumed; }
};

// Qt-style EventFilter: intercepts events before target or ancestor handlers run.
class IEventFilter {
public:
    virtual ~IEventFilter() = default;
    // Return true to consume/block the event.
    virtual bool FilterEvent(EventNode& target, RoutedEventArgs& args) = 0;
};

// WPF-style ICommand abstraction.
class ICommand {
public:
    virtual ~ICommand() = default;
    [[nodiscard]] virtual const char* Name() const noexcept = 0;
    [[nodiscard]] virtual bool CanExecute(const std::any& parameter) const {
        (void)parameter;
        return true;
    }
    virtual void Execute(const std::any& parameter) = 0;
};

class DelegateCommand final : public ICommand {
public:
    DelegateCommand(
        std::string name,
        std::function<void(const std::any&)> executeFn,
        std::function<bool(const std::any&)> canExecuteFn = {})
        : m_name(std::move(name)), m_execute(std::move(executeFn)), m_canExecute(std::move(canExecuteFn)) {}

    [[nodiscard]] const char* Name() const noexcept override { return m_name.c_str(); }
    [[nodiscard]] bool CanExecute(const std::any& parameter) const override {
        return m_canExecute ? m_canExecute(parameter) : true;
    }
    void Execute(const std::any& parameter) override {
        if (m_execute && CanExecute(parameter)) m_execute(parameter);
    }

private:
    std::string m_name;
    std::function<void(const std::any&)> m_execute;
    std::function<bool(const std::any&)> m_canExecute;
};

// Tree-participating node supporting WPF Tunnel/Bubble, Qt EventFilter, and Slate/virtual On_* hooks.
class EventNode {
public:
    using HandlerFn = std::function<void(RoutedEventArgs&)>;

    explicit EventNode(std::string id) : m_id(std::move(id)) {}
    virtual ~EventNode() = default;

    [[nodiscard]] const std::string& Id() const noexcept { return m_id; }
    void SetParent(EventNode* parent) noexcept { m_parent = parent; }
    [[nodiscard]] EventNode* Parent() const noexcept { return m_parent; }

    void InstallEventFilter(IEventFilter* filter);
    void RemoveEventFilter(IEventFilter* filter);

    void AddPreviewHandler(const std::string& eventName, HandlerFn handler);
    void AddHandler(const std::string& eventName, HandlerFn handler);

    // Virtual hooks for inheritance-based customization (Spring/Slate/WPF style).
    virtual void On_PreviewEvent(RoutedEventArgs& args) { (void)args; }
    virtual void On_RoutedEvent(RoutedEventArgs& args) { (void)args; }

private:
    friend class EventRouter;

    void InvokePreview(RoutedEventArgs& args);
    void InvokeBubbleOrDirect(RoutedEventArgs& args);
    bool RunNodeFilters(EventNode& target, RoutedEventArgs& args);

    std::string m_id;
    EventNode* m_parent{nullptr};
    std::vector<IEventFilter*> m_filters;
    std::unordered_map<std::string, std::vector<HandlerFn>> m_previewHandlers;
    std::unordered_map<std::string, std::vector<HandlerFn>> m_handlers;
};

// Central WPF/Qt/Slate Event Router.
class EventRouter {
public:
    void InstallGlobalFilter(IEventFilter* filter);
    void RemoveGlobalFilter(IEventFilter* filter);

    // Dispatches args along [Root -> ... -> Target] (Preview) -> Target -> [Target -> ... -> Root] (Bubble).
    bool RaiseEvent(EventNode& target, RoutedEventArgs& args) const;

private:
    std::vector<IEventFilter*> m_globalFilters;
};

} // namespace novaui3::events
