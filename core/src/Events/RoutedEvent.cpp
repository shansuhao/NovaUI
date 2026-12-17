#include "NovaUI3/Events/RoutedEvent.h"

#include <algorithm>

namespace novaui3::events {

void EventNode::InstallEventFilter(IEventFilter* filter) {
    if (!filter) return;
    if (std::find(m_filters.begin(), m_filters.end(), filter) == m_filters.end()) {
        m_filters.push_back(filter);
    }
}

void EventNode::RemoveEventFilter(IEventFilter* filter) {
    m_filters.erase(std::remove(m_filters.begin(), m_filters.end(), filter), m_filters.end());
}

void EventNode::AddPreviewHandler(const std::string& eventName, HandlerFn handler) {
    if (handler) m_previewHandlers[eventName].push_back(std::move(handler));
}

void EventNode::AddHandler(const std::string& eventName, HandlerFn handler) {
    if (handler) m_handlers[eventName].push_back(std::move(handler));
}

bool EventNode::RunNodeFilters(EventNode& target, RoutedEventArgs& args) {
    for (IEventFilter* f : m_filters) {
        if (f && f->FilterEvent(target, args)) {
            args.MarkHandled();
            return true;
        }
    }
    return false;
}

void EventNode::InvokePreview(RoutedEventArgs& args) {
    On_PreviewEvent(args);
    if (args.IsHandled()) return;
    auto it = m_previewHandlers.find(args.eventName);
    if (it != m_previewHandlers.end()) {
        for (const auto& fn : it->second) {
            fn(args);
            if (args.IsHandled()) return;
        }
    }
}

void EventNode::InvokeBubbleOrDirect(RoutedEventArgs& args) {
    On_RoutedEvent(args);
    if (args.IsHandled()) return;
    auto it = m_handlers.find(args.eventName);
    if (it != m_handlers.end()) {
        for (const auto& fn : it->second) {
            fn(args);
            if (args.IsHandled()) return;
        }
    }
}

void EventRouter::InstallGlobalFilter(IEventFilter* filter) {
    if (!filter) return;
    if (std::find(m_globalFilters.begin(), m_globalFilters.end(), filter) == m_globalFilters.end()) {
        m_globalFilters.push_back(filter);
    }
}

void EventRouter::RemoveGlobalFilter(IEventFilter* filter) {
    m_globalFilters.erase(std::remove(m_globalFilters.begin(), m_globalFilters.end(), filter), m_globalFilters.end());
}

bool EventRouter::RaiseEvent(EventNode& target, RoutedEventArgs& args) const {
    args.source = &target;
    args.current = &target;

    // 1. Global Qt-style EventFilters
    for (IEventFilter* f : m_globalFilters) {
        if (f && f->FilterEvent(target, args)) {
            args.MarkHandled();
            return true;
        }
    }

    // 2. Target node EventFilters
    if (target.RunNodeFilters(target, args)) {
        return true;
    }

    // Build path from root -> ... -> target
    std::vector<EventNode*> path;
    for (EventNode* cur = &target; cur != nullptr; cur = cur->Parent()) {
        path.push_back(cur);
    }
    std::reverse(path.begin(), path.end());

    // 3. Phase 1: WPF Preview Tunneling (Root -> Target)
    if (args.strategy == RoutingStrategy::Tunneling || args.strategy == RoutingStrategy::TunnelAndBubble) {
        args.phase = RoutingPhase::PreviewTunneling;
        for (EventNode* node : path) {
            args.current = node;
            node->InvokePreview(args);
            if (args.IsHandled()) return true;
        }
    }

    // 4. Phase 2: Direct (Target only)
    if (args.strategy == RoutingStrategy::Direct) {
        args.phase = RoutingPhase::TargetDirect;
        args.current = &target;
        target.InvokeBubbleOrDirect(args);
        return args.IsHandled();
    }

    // 5. Phase 3: WPF Bubbling (Target -> Root)
    if (args.strategy == RoutingStrategy::Bubbling || args.strategy == RoutingStrategy::TunnelAndBubble) {
        args.phase = RoutingPhase::Bubbling;
        for (auto it = path.rbegin(); it != path.rend(); ++it) {
            args.current = *it;
            (*it)->InvokeBubbleOrDirect(args);
            if (args.IsHandled()) return true;
        }
    }

    return args.IsHandled();
}

} // namespace novaui3::events
