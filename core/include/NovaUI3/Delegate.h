#pragma once

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace novaui3 {

// ============================================================================
// ScopedConnection: RAII handle that automatically unsubscribes on destruction
// ============================================================================
class ScopedConnection final {
public:
    ScopedConnection() = default;
    explicit ScopedConnection(std::function<void()> disconnectFn)
        : m_disconnect(std::move(disconnectFn)) {}

    ScopedConnection(ScopedConnection&& other) noexcept
        : m_disconnect(std::move(other.m_disconnect)) {
        other.m_disconnect = nullptr;
    }

    ScopedConnection& operator=(ScopedConnection&& other) noexcept {
        if (this != &other) {
            Reset();
            m_disconnect = std::move(other.m_disconnect);
            other.m_disconnect = nullptr;
        }
        return *this;
    }

    ScopedConnection(const ScopedConnection&) = delete;
    ScopedConnection& operator=(const ScopedConnection&) = delete;

    ~ScopedConnection() { Reset(); }

    void Reset() noexcept {
        if (m_disconnect) {
            auto fn = std::move(m_disconnect);
            m_disconnect = nullptr;
            try {
                fn();
            } catch (...) {
            }
        }
    }

    [[nodiscard]] bool Connected() const noexcept { return static_cast<bool>(m_disconnect); }

private:
    std::function<void()> m_disconnect;
};

// ============================================================================
// Delegate<Args...>: Strongly-typed multicast delegate with priority,
// RAII ScopedConnection, and weak_ptr anti-UAF auto-pruning.
// ============================================================================
template <typename... Args>
class Delegate {
public:
    using Handler = std::function<void(Args...)>;
    using Token = std::uint64_t;

    Delegate() : m_state(std::make_shared<State>()) {}

    [[nodiscard]] ScopedConnection Connect(Handler fn, int priority = 0) {
        if (!fn) return {};
        const Token id = ++m_state->nextId;
        m_state->slots.push_back(Slot{id, priority, std::move(fn), nullptr});
        SortSlots();
        return MakeConnection(id);
    }

    // Automatically skips invocation and prunes slot when weakOwner expires
    template <typename T>
    [[nodiscard]] ScopedConnection ConnectWeak(std::weak_ptr<T> weakOwner, Handler fn, int priority = 0) {
        if (!fn) return {};
        const Token id = ++m_state->nextId;
        auto aliveCheck = [w = std::move(weakOwner)]() noexcept -> bool { return !w.expired(); };
        m_state->slots.push_back(Slot{id, priority, std::move(fn), std::move(aliveCheck)});
        SortSlots();
        return MakeConnection(id);
    }

    void Broadcast(Args... args) const {
        if (!m_state || m_state->slots.empty()) return;

        // Snapshot slots so listeners may safely connect/disconnect during broadcast
        const auto snapshot = m_state->slots;
        bool needsPrune = false;
        for (const auto& slot : snapshot) {
            if (slot.aliveCheck && !slot.aliveCheck()) {
                needsPrune = true;
                continue;
            }
            if (slot.handler) {
                slot.handler(args...);
            }
        }
        if (needsPrune) {
            auto& slots = m_state->slots;
            slots.erase(
                std::remove_if(slots.begin(), slots.end(), [](const Slot& s) {
                    return s.aliveCheck && !s.aliveCheck();
                }),
                slots.end());
        }
    }

    void Clear() noexcept {
        if (m_state) m_state->slots.clear();
    }

    [[nodiscard]] std::size_t ListenerCount() const noexcept {
        return m_state ? m_state->slots.size() : 0;
    }

    [[nodiscard]] bool Empty() const noexcept { return ListenerCount() == 0; }

private:
    struct Slot {
        Token id{0};
        int priority{0};
        Handler handler;
        std::function<bool()> aliveCheck;
    };

    struct State {
        Token nextId{0};
        std::vector<Slot> slots;
    };

    void SortSlots() {
        std::stable_sort(m_state->slots.begin(), m_state->slots.end(), [](const Slot& a, const Slot& b) {
            return a.priority > b.priority; // Higher priority executes first
        });
    }

    ScopedConnection MakeConnection(Token id) {
        std::weak_ptr<State> weakState = m_state;
        return ScopedConnection([weakState = std::move(weakState), id]() {
            if (auto st = weakState.lock()) {
                auto& slots = st->slots;
                slots.erase(
                    std::remove_if(slots.begin(), slots.end(), [id](const Slot& s) { return s.id == id; }),
                    slots.end());
            }
        });
    }

    std::shared_ptr<State> m_state;
};

} // namespace novaui3
