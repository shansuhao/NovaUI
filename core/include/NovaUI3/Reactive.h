#pragma once

#include <algorithm>
#include <any>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>
#include "NovaUI3/Types.h"

namespace novaui3 {

// ============================================================================
// 1. RAII Subscription & SubscriptionScope
// ============================================================================
class Subscription {
public:
    Subscription() = default;
    explicit Subscription(std::function<void()> unsub) : m_unsub(std::move(unsub)) {}
    Subscription(const Subscription&) = delete;
    Subscription& operator=(const Subscription&) = delete;
    Subscription(Subscription&& o) noexcept : m_unsub(std::exchange(o.m_unsub, nullptr)) {}
    Subscription& operator=(Subscription&& o) noexcept {
        if (this != &o) {
            Reset();
            m_unsub = std::exchange(o.m_unsub, nullptr);
        }
        return *this;
    }
    ~Subscription() { Reset(); }

    void Reset() noexcept {
        if (auto fn = std::exchange(m_unsub, nullptr)) fn();
    }
    [[nodiscard]] bool Active() const noexcept { return static_cast<bool>(m_unsub); }

private:
    std::function<void()> m_unsub;
};

class SubscriptionScope {
public:
    ~SubscriptionScope() { Clear(); }
    void Add(Subscription s) {
        if (s.Active()) m_subs.push_back(std::move(s));
    }
    void Clear() noexcept {
        auto list = std::move(m_subs);
        m_subs.clear();
        for (auto& s : list) s.Reset();
    }

private:
    std::vector<Subscription> m_subs;
};

// ============================================================================
// 1.5 Thread-Local Dependency Tracker (Powers Computed<T> auto-tracking)
// ============================================================================
class DependencyTracker {
public:
    using RegistrarFn = std::function<void(std::function<Subscription(std::function<void()>)>)>;

    class Scope {
    public:
        explicit Scope(RegistrarFn fn) : m_prev(Current()) { Current() = std::move(fn); }
        ~Scope() { Current() = std::move(m_prev); }
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;
    private:
        RegistrarFn m_prev;
    };

    static void Record(std::function<Subscription(std::function<void()>)> subscribeVoid) {
        if (auto& fn = Current()) fn(std::move(subscribeVoid));
    }

private:
    static RegistrarFn& Current() noexcept {
        static thread_local RegistrarFn s_current;
        return s_current;
    }
};

// ============================================================================
// 2. Observable<T>, Computed<T>, ObservableList<T> & ObservableCollection
// ============================================================================
template <typename T>
class Observable {
public:
    using Callback = std::function<void(const T&)>;

    Observable() : m_state(std::make_shared<State>()) {}
    explicit Observable(T initial) : m_state(std::make_shared<State>(std::move(initial))) {}

    [[nodiscard]] const T& Get() const {
        std::weak_ptr<State> weak = m_state;
        DependencyTracker::Record([weak](std::function<void()> onDirty) -> Subscription {
            auto s = weak.lock();
            if (!s) return {};
            const std::uint64_t id = ++s->nextId;
            s->observers.emplace_back(id, [cb = std::move(onDirty)](const T&) {
                if (cb) cb();
            });
            return Subscription([weak, id]() noexcept {
                if (auto st = weak.lock()) {
                    auto& o = st->observers;
                    o.erase(std::remove_if(o.begin(), o.end(), [id](const auto& e) { return e.first == id; }), o.end());
                }
            });
        });
        return m_state->value;
    }

    bool Set(T next) {
        if (m_state->value == next) return false;
        m_state->value = std::move(next);
        Notify();
        return true;
    }

    void Notify() const {
        auto snap = m_state->observers;
        const T copy = m_state->value;
        std::weak_ptr<State> weak = m_state;
        for (auto& [id, cb] : snap) {
            if (weak.expired()) break;
            if (cb) cb(copy);
        }
    }

    [[nodiscard]] Subscription Subscribe(Callback cb) const {
        if (!cb) return {};
        const std::uint64_t id = ++m_state->nextId;
        m_state->observers.emplace_back(id, std::move(cb));
        std::weak_ptr<State> weak = m_state;
        return Subscription([weak, id]() noexcept {
            if (auto s = weak.lock()) {
                auto& o = s->observers;
                o.erase(std::remove_if(o.begin(), o.end(), [id](const auto& e) { return e.first == id; }), o.end());
            }
        });
    }

private:
    struct State {
        T value{};
        std::uint64_t nextId{0};
        std::vector<std::pair<std::uint64_t, Callback>> observers;
        State() = default;
        explicit State(T v) : value(std::move(v)) {}
    };
    std::shared_ptr<State> m_state;
};

// Auto-tracking Derived Reactive Property (v0.6.0)
template <typename T>
class Computed {
public:
    using Evaluator = std::function<T()>;
    using Callback = std::function<void(const T&)>;

    explicit Computed(Evaluator eval) : m_state(std::make_shared<State>(std::move(eval))) {
        Recompute(false);
    }

    [[nodiscard]] const T& Get() const {
        if (m_state->dirty) {
            Recompute(false);
        }
        std::weak_ptr<State> weak = m_state;
        DependencyTracker::Record([weak](std::function<void()> onDirty) -> Subscription {
            auto s = weak.lock();
            if (!s) return {};
            const std::uint64_t id = ++s->nextId;
            s->observers.emplace_back(id, [cb = std::move(onDirty)](const T&) {
                if (cb) cb();
            });
            return Subscription([weak, id]() noexcept {
                if (auto st = weak.lock()) {
                    auto& o = st->observers;
                    o.erase(std::remove_if(o.begin(), o.end(), [id](const auto& e) { return e.first == id; }), o.end());
                }
            });
        });
        return m_state->cached;
    }

    [[nodiscard]] Subscription Subscribe(Callback cb) const {
        if (!cb) return {};
        const std::uint64_t id = ++m_state->nextId;
        m_state->observers.emplace_back(id, std::move(cb));
        std::weak_ptr<State> weak = m_state;
        return Subscription([weak, id]() noexcept {
            if (auto s = weak.lock()) {
                auto& o = s->observers;
                o.erase(std::remove_if(o.begin(), o.end(), [id](const auto& e) { return e.first == id; }), o.end());
            }
        });
    }

    [[nodiscard]] std::size_t ObserverCount() const noexcept { return m_state->observers.size(); }

private:
    struct State {
        Evaluator eval;
        T cached{};
        bool dirty{true};
        std::uint64_t nextId{0};
        SubscriptionScope depSubs;
        std::vector<std::pair<std::uint64_t, Callback>> observers;
        explicit State(Evaluator fn) : eval(std::move(fn)) {}
    };

    void Recompute(bool notifyOnChange) const {
        auto s = m_state;
        s->depSubs.Clear();
        std::weak_ptr<State> weak = s;

        T nextVal{};
        {
            DependencyTracker::Scope scope([weak](std::function<Subscription(std::function<void()>)> subFn) {
                if (auto st = weak.lock()) {
                    st->depSubs.Add(subFn([weak]() {
                        if (auto inner = weak.lock()) {
                            inner->dirty = true;
                            if (!inner->observers.empty()) {
                                Computed tmp(inner);
                                tmp.Recompute(true);
                            }
                        }
                    }));
                }
            });
            nextVal = s->eval ? s->eval() : T{};
        }

        const bool changed = !(s->cached == nextVal);
        s->cached = std::move(nextVal);
        s->dirty = false;

        if (notifyOnChange && changed) {
            auto snap = s->observers;
            const T copy = s->cached;
            for (auto& [id, cb] : snap) {
                if (weak.expired()) break;
                if (cb) cb(copy);
            }
        }
    }

    explicit Computed(std::shared_ptr<State> existing) : m_state(std::move(existing)) {}
    std::shared_ptr<State> m_state;
};

// Incremental Re-entrancy-Safe Typed List (v0.6.0)
enum class ListChangeKind : std::uint8_t { Insert = 0, Remove, Move, Reset };

struct ListChange {
    ListChangeKind kind{ListChangeKind::Reset};
    std::size_t index{0};
    std::size_t toIndex{0};
};

template <typename T>
class ObservableList {
public:
    using Callback = std::function<void(const ListChange&)>;

    ObservableList() : m_state(std::make_shared<State>()) {}

    void Insert(std::size_t index, T value) {
        const std::size_t clamped = std::min(index, m_state->items.size());
        m_state->items.insert(m_state->items.begin() + static_cast<std::ptrdiff_t>(clamped), std::move(value));
        Dispatch(ListChange{ListChangeKind::Insert, clamped, clamped});
    }

    void PushBack(T value) { Insert(m_state->items.size(), std::move(value)); }

    bool RemoveAt(std::size_t index) {
        if (index >= m_state->items.size()) return false;
        m_state->items.erase(m_state->items.begin() + static_cast<std::ptrdiff_t>(index));
        Dispatch(ListChange{ListChangeKind::Remove, index, index});
        return true;
    }

    bool Move(std::size_t from, std::size_t to) {
        if (from >= m_state->items.size() || to >= m_state->items.size() || from == to) return false;
        T item = std::move(m_state->items[from]);
        m_state->items.erase(m_state->items.begin() + static_cast<std::ptrdiff_t>(from));
        m_state->items.insert(m_state->items.begin() + static_cast<std::ptrdiff_t>(to), std::move(item));
        Dispatch(ListChange{ListChangeKind::Move, from, to});
        return true;
    }

    void Clear() {
        m_state->items.clear();
        Dispatch(ListChange{ListChangeKind::Reset, 0, 0});
    }

    [[nodiscard]] const std::vector<T>& Items() const noexcept { return m_state->items; }
    [[nodiscard]] std::size_t Size() const noexcept { return m_state->items.size(); }

    [[nodiscard]] Subscription Subscribe(Callback cb) const {
        if (!cb) return {};
        const std::uint64_t id = ++m_state->nextId;
        m_state->observers.emplace_back(id, std::move(cb));
        std::weak_ptr<State> weak = m_state;
        return Subscription([weak, id]() noexcept {
            if (auto s = weak.lock()) {
                auto& o = s->observers;
                o.erase(std::remove_if(o.begin(), o.end(), [id](const auto& e) { return e.first == id; }), o.end());
            }
        });
    }

private:
    void Dispatch(const ListChange& change) const {
        // Snapshot copy guarantees re-entrancy safety if a callback mutates or unsubscribes!
        auto snap = m_state->observers;
        std::weak_ptr<State> weak = m_state;
        for (auto& [id, cb] : snap) {
            if (weak.expired()) break;
            if (cb) cb(change);
        }
    }

    struct State {
        std::vector<T> items;
        std::uint64_t nextId{0};
        std::vector<std::pair<std::uint64_t, Callback>> observers;
    };
    std::shared_ptr<State> m_state;
};

// Collection of Data Records (each item exposes fields as ParamBag for XML ItemTemplate!)
using DataRecord = ParamBag;

class ObservableCollection {
public:
    using Callback = std::function<void()>;

    ObservableCollection() : m_state(std::make_shared<State>()) {}

    void SetItems(std::vector<DataRecord> items) {
        m_state->items = std::move(items);
        Notify();
    }

    void PushBack(DataRecord item) {
        m_state->items.push_back(std::move(item));
        Notify();
    }

    void Clear() {
        m_state->items.clear();
        Notify();
    }

    [[nodiscard]] const std::vector<DataRecord>& Items() const noexcept { return m_state->items; }
    [[nodiscard]] std::size_t Size() const noexcept { return m_state->items.size(); }

    [[nodiscard]] Subscription Subscribe(Callback cb) const {
        if (!cb) return {};
        const std::uint64_t id = ++m_state->nextId;
        m_state->observers.emplace_back(id, std::move(cb));
        std::weak_ptr<State> weak = m_state;
        return Subscription([weak, id]() noexcept {
            if (auto s = weak.lock()) {
                auto& o = s->observers;
                o.erase(std::remove_if(o.begin(), o.end(), [id](const auto& e) { return e.first == id; }), o.end());
            }
        });
    }

private:
    void Notify() const {
        auto snap = m_state->observers;
        std::weak_ptr<State> weak = m_state;
        for (auto& [id, cb] : snap) {
            if (weak.expired()) break;
            if (cb) cb();
        }
    }

    struct State {
        std::vector<DataRecord> items;
        std::uint64_t nextId{0};
        std::vector<std::pair<std::uint64_t, Callback>> observers;
    };
    std::shared_ptr<State> m_state;
};

// ============================================================================
// 3. Global Orchestration: CommandRegistry (ParamBag-aware), SlotRegistry, ServiceContainer
// ============================================================================
struct CommandAction {
    std::function<void(const ParamBag&)> execute;
    std::function<bool(const ParamBag&)> canExecute;
};

class CommandRegistry {
public:
    void Register(std::string id, std::function<void(const ParamBag&)> fn,
                  std::function<bool(const ParamBag&)> canExec = nullptr) {
        m_commands[std::move(id)] = CommandAction{std::move(fn), std::move(canExec)};
    }

    [[nodiscard]] bool Has(const std::string& id) const { return m_commands.count(id) > 0; }

    [[nodiscard]] bool CanExecute(const std::string& id, const ParamBag& params = {}) const {
        auto it = m_commands.find(id);
        if (it == m_commands.end()) return false;
        return it->second.canExecute ? it->second.canExecute(params) : true;
    }

    bool Execute(const std::string& id, const ParamBag& params = {}) const {
        auto it = m_commands.find(id);
        if (it == m_commands.end() || !it->second.execute) return false;
        if (it->second.canExecute && !it->second.canExecute(params)) return false;
        it->second.execute(params);
        return true;
    }

private:
    std::unordered_map<std::string, CommandAction> m_commands;
};

struct SlotContribution {
    std::string id;
    std::string componentName;
    int priority{100};
    ParamBag props;
};

class SlotRegistry {
public:
    void Contribute(const std::string& slotName, SlotContribution contrib) {
        auto& list = m_slots[slotName];
        list.push_back(std::move(contrib));
        std::stable_sort(list.begin(), list.end(), [](const auto& a, const auto& b) {
            return a.priority < b.priority;
        });
    }

    [[nodiscard]] const std::vector<SlotContribution>& Contributions(const std::string& slotName) const {
        static const std::vector<SlotContribution> kEmpty;
        auto it = m_slots.find(slotName);
        return (it != m_slots.end()) ? it->second : kEmpty;
    }

private:
    std::unordered_map<std::string, std::vector<SlotContribution>> m_slots;
};

class ServiceContainer {
public:
    template <typename T>
    void Register(std::shared_ptr<T> service) {
        m_services[std::type_index(typeid(T))] = std::move(service);
    }

    template <typename T>
    [[nodiscard]] std::shared_ptr<T> Get() const {
        auto it = m_services.find(std::type_index(typeid(T)));
        if (it == m_services.end()) return nullptr;
        return std::any_cast<std::shared_ptr<T>>(it->second);
    }

private:
    std::unordered_map<std::type_index, std::any> m_services;
};

// ============================================================================
// 4. ViewModel: Bridges XML {Binding}, {Command}, and Direct Event Methods
// ============================================================================
class IPropertyAccessor {
public:
    virtual ~IPropertyAccessor() = default;
    [[nodiscard]] virtual Variant Get() const = 0;
    virtual void Set(const Variant& v) = 0;
    [[nodiscard]] virtual Subscription Subscribe(std::function<void(const Variant&)> cb) const = 0;
};

template <typename T>
class ObservableAccessor final : public IPropertyAccessor {
public:
    explicit ObservableAccessor(Observable<T>& obs) : m_obs(obs) {}
    [[nodiscard]] Variant Get() const override { return Variant{m_obs.Get()}; }
    void Set(const Variant& v) override {
        if constexpr (std::is_same_v<T, bool>) (void)m_obs.Set(VariantToBool(v));
        else if constexpr (std::is_same_v<T, int>) (void)m_obs.Set(static_cast<int>(VariantToFloat(v)));
        else if constexpr (std::is_same_v<T, float>) (void)m_obs.Set(VariantToFloat(v));
        else if constexpr (std::is_same_v<T, std::string>) (void)m_obs.Set(VariantToUtf8(v));
        else if constexpr (std::is_same_v<T, std::wstring>) (void)m_obs.Set(VariantToWide(v));
    }
    [[nodiscard]] Subscription Subscribe(std::function<void(const Variant&)> cb) const override {
        return m_obs.Subscribe([cb = std::move(cb)](const T& val) {
            if (cb) cb(Variant{val});
        });
    }

private:
    Observable<T>& m_obs;
};

class ViewModel {
public:
    virtual ~ViewModel() = default;

    template <typename T>
    void BindProp(std::string name, Observable<T>& obs) {
        m_props[std::move(name)] = std::make_shared<ObservableAccessor<T>>(obs);
    }

    void BindCollection(std::string name, ObservableCollection& col) {
        m_collections[std::move(name)] = &col;
    }

    void BindCommand(std::string name, std::function<void(const ParamBag&)> fn,
                     std::function<bool(const ParamBag&)> canExec = nullptr) {
        m_localCommands.Register(std::move(name), std::move(fn), std::move(canExec));
    }

    // Direct XML Event-to-C++ method handler (e.g. OnClick="HandleSomething")
    void BindMethod(std::string name, std::function<void(const ParamBag&)> fn) {
        m_methods[std::move(name)] = std::move(fn);
    }

    [[nodiscard]] std::shared_ptr<IPropertyAccessor> FindProp(const std::string& name) const {
        auto it = m_props.find(name);
        return (it != m_props.end()) ? it->second : nullptr;
    }

    [[nodiscard]] ObservableCollection* FindCollection(const std::string& name) const {
        auto it = m_collections.find(name);
        return (it != m_collections.end()) ? it->second : nullptr;
    }

    [[nodiscard]] const CommandRegistry& Commands() const noexcept { return m_localCommands; }

    bool InvokeMethod(const std::string& name, const ParamBag& params = {}) const {
        auto it = m_methods.find(name);
        if (it == m_methods.end() || !it->second) return false;
        it->second(params);
        return true;
    }

private:
    std::unordered_map<std::string, std::shared_ptr<IPropertyAccessor>> m_props;
    std::unordered_map<std::string, ObservableCollection*> m_collections;
    CommandRegistry m_localCommands;
    std::unordered_map<std::string, std::function<void(const ParamBag&)>> m_methods;
};

// ============================================================================
// 6. Thread-Safe UiDispatcher (Worker Thread -> UI Thread Safe Marshaller)
// ============================================================================
class UiDispatcher {
public:
    void SetWakeCallback(std::function<void()> wakeFn) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_wakeFn = std::move(wakeFn);
    }

    void Post(std::function<void()> task) {
        if (!task) return;
        std::function<void()> wakeCopy;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_queue.push(std::move(task));
            wakeCopy = m_wakeFn;
        }
        if (wakeCopy) wakeCopy();
    }

    // Drains all pending tasks on the UI thread; returns number of tasks executed
    std::size_t Drain() {
        std::queue<std::function<void()>> local;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            std::swap(local, m_queue);
        }
        std::size_t count = 0;
        while (!local.empty()) {
            auto fn = std::move(local.front());
            local.pop();
            if (fn) fn();
            ++count;
        }
        return count;
    }

    [[nodiscard]] bool HasPending() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return !m_queue.empty();
    }

private:
    mutable std::mutex m_mutex;
    std::queue<std::function<void()>> m_queue;
    std::function<void()> m_wakeFn;
};

} // namespace novaui3
