#pragma once

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace novaui3::events {

// Qt-inspired RAII connection handle; disconnects automatically when destroyed.
class ScopedConnection {
public:
    ScopedConnection() = default;
    explicit ScopedConnection(std::function<void()> disconnectFn) : m_disconnect(std::move(disconnectFn)) {}
    ~ScopedConnection() { Disconnect(); }

    ScopedConnection(const ScopedConnection&) = delete;
    ScopedConnection& operator=(const ScopedConnection&) = delete;

    ScopedConnection(ScopedConnection&& other) noexcept : m_disconnect(std::move(other.m_disconnect)) {
        other.m_disconnect = nullptr;
    }

    ScopedConnection& operator=(ScopedConnection&& other) noexcept {
        if (this != &other) {
            Disconnect();
            m_disconnect = std::move(other.m_disconnect);
            other.m_disconnect = nullptr;
        }
        return *this;
    }

    void Disconnect() {
        if (m_disconnect) {
            auto fn = std::move(m_disconnect);
            m_disconnect = nullptr;
            fn();
        }
    }

    [[nodiscard]] bool Connected() const noexcept { return static_cast<bool>(m_disconnect); }

private:
    std::function<void()> m_disconnect;
};

// Qt-inspired strongly-typed Signal<Args...> with weak-lifetime safety.
template <typename... Args>
class Signal {
public:
    using SlotFn = std::function<void(Args...)>;
    using ConnectionId = uint64_t;

    Signal() : m_state(std::make_shared<State>()) {}

    [[nodiscard]] ScopedConnection Connect(SlotFn slot) {
        if (!slot) return {};
        const ConnectionId id = ++m_state->nextId;
        m_state->slots.push_back(Entry{id, std::move(slot)});
        std::weak_ptr<State> weakState = m_state;
        return ScopedConnection([weakState, id]() {
            if (auto st = weakState.lock()) {
                auto& v = st->slots;
                v.erase(
                    std::remove_if(v.begin(), v.end(), [id](const Entry& e) { return e.id == id; }),
                    v.end());
            }
        });
    }

    void Emit(Args... args) const {
        if (!m_state) return;
        // Snapshot to remain safe if a slot connects/disconnects during emission.
        auto snapshot = m_state->slots;
        for (const auto& entry : snapshot) {
            if (entry.slot) {
                entry.slot(args...);
            }
        }
    }

    void DisconnectAll() {
        if (m_state) m_state->slots.clear();
    }

    [[nodiscard]] size_t SlotCount() const noexcept {
        return m_state ? m_state->slots.size() : 0u;
    }

private:
    struct Entry {
        ConnectionId id{0};
        SlotFn slot;
    };
    struct State {
        ConnectionId nextId{0};
        std::vector<Entry> slots;
    };
    std::shared_ptr<State> m_state;
};

} // namespace novaui3::events
