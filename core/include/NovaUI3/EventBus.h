#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <typeindex>
#include <unordered_map>
#include "NovaUI3/ConfigHierarchy.h"
#include "NovaUI3/Delegate.h"

namespace novaui3 {

// ============================================================================
// Standard Platform-Agnostic Framework Events
// ============================================================================
struct AppStartupEvent {
    int argc{0};
};

struct AppShutdownEvent {
    int exitCode{0};
};

struct ThemeChangedEvent {
    std::string themeName; // "dark" / "light"
};

struct DpiChangedEvent {
    float dpiScale{1.0f};
};

struct WindowResizeEvent {
    float widthDip{0.0f};
    float heightDip{0.0f};
};

struct WindowCloseEvent {
    bool cancelled{false};
};

struct ConfigChangedEvent {
    ConfigChangeRecord record;
};

// ============================================================================
// EventBus: Strongly-typed publish/subscribe event bus backed by Delegate<T>
// ============================================================================
class EventBus final {
public:
    template <typename EventT>
    [[nodiscard]] ScopedConnection Subscribe(
        std::function<void(const EventT&)> handler, int priority = 0) {
        return GetOrCreateChannel<EventT>().delegate.Connect(std::move(handler), priority);
    }

    template <typename EventT, typename OwnerT>
    [[nodiscard]] ScopedConnection SubscribeWeak(
        std::weak_ptr<OwnerT> weakOwner,
        std::function<void(const EventT&)> handler,
        int priority = 0) {
        return GetOrCreateChannel<EventT>().delegate.ConnectWeak(
            std::move(weakOwner), std::move(handler), priority);
    }

    template <typename EventT>
    void Publish(const EventT& event) const {
        const auto it = m_channels.find(std::type_index(typeid(EventT)));
        if (it == m_channels.end()) return;
        const auto* ch = static_cast<const TypedChannel<EventT>*>(it->second.get());
        ch->delegate.Broadcast(event);
    }

    void Clear() noexcept { m_channels.clear(); }

private:
    struct IChannel {
        virtual ~IChannel() = default;
    };

    template <typename EventT>
    struct TypedChannel final : IChannel {
        Delegate<const EventT&> delegate;
    };

    template <typename EventT>
    TypedChannel<EventT>& GetOrCreateChannel() {
        const std::type_index key(typeid(EventT));
        auto it = m_channels.find(key);
        if (it == m_channels.end()) {
            auto ch = std::make_unique<TypedChannel<EventT>>();
            auto* raw = ch.get();
            m_channels.emplace(key, std::move(ch));
            return *raw;
        }
        return *static_cast<TypedChannel<EventT>*>(it->second.get());
    }

    std::unordered_map<std::type_index, std::unique_ptr<IChannel>> m_channels;
};

} // namespace novaui3
