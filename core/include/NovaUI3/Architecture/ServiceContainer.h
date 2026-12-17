#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace novaui3::arch {

enum class ServiceLifetime : uint8_t {
    Singleton = 0,
    Scoped = 1,
    Transient = 2,
};

// Optional Spring-style bean lifecycle interface.
class IServiceLifecycle {
public:
    virtual ~IServiceLifecycle() = default;
    virtual void OnPostConstruct() {}
    virtual void OnPreDestroy() {}
};

class ServiceContainer;

// Scoped DI container (e.g., per-window / per-request / per-page).
class ServiceScope {
public:
    explicit ServiceScope(ServiceContainer& root) : m_root(root) {}
    ~ServiceScope();

    ServiceScope(const ServiceScope&) = delete;
    ServiceScope& operator=(const ServiceScope&) = delete;

    template <typename T>
    std::shared_ptr<T> Resolve();

    template <typename T>
    std::shared_ptr<T> TryResolve();

private:
    friend class ServiceContainer;
    std::shared_ptr<void> ResolveErased(std::type_index key);

    ServiceContainer& m_root;
    std::mutex m_mutex;
    std::unordered_map<std::type_index, std::shared_ptr<void>> m_scopedInstances;
    std::vector<std::shared_ptr<IServiceLifecycle>> m_lifecycleHooks;
};

// Spring Boot-style IoC / DI Container supporting Singleton, Scoped, and Transient lifetimes.
class ServiceContainer {
public:
    using ErasedFactory = std::function<std::shared_ptr<void>(ServiceContainer&, ServiceScope*)>;

    ServiceContainer() = default;
    ~ServiceContainer();

    ServiceContainer(const ServiceContainer&) = delete;
    ServiceContainer& operator=(const ServiceContainer&) = delete;

    template <typename TInterface>
    void AddSingleton(std::function<std::shared_ptr<TInterface>(ServiceContainer&)> factory) {
        RegisterErased(
            std::type_index(typeid(TInterface)),
            ServiceLifetime::Singleton,
            [f = std::move(factory)](ServiceContainer& c, ServiceScope*) -> std::shared_ptr<void> {
                return std::static_pointer_cast<void>(f(c));
            },
            [](const std::shared_ptr<void>& ptr) -> std::shared_ptr<IServiceLifecycle> {
                auto typed = std::static_pointer_cast<TInterface>(ptr);
                if constexpr (std::is_polymorphic_v<TInterface>) {
                    return std::dynamic_pointer_cast<IServiceLifecycle>(typed);
                } else {
                    return nullptr;
                }
            });
    }

    template <typename TInterface>
    void AddSingletonInstance(std::shared_ptr<TInterface> instance) {
        std::shared_ptr<IServiceLifecycle> hook;
        if constexpr (std::is_polymorphic_v<TInterface>) {
            hook = std::dynamic_pointer_cast<IServiceLifecycle>(instance);
        }
        RegisterInstanceErased(
            std::type_index(typeid(TInterface)),
            std::static_pointer_cast<void>(std::move(instance)),
            std::move(hook));
    }

    template <typename TInterface>
    void AddScoped(std::function<std::shared_ptr<TInterface>(ServiceContainer&, ServiceScope&)> factory) {
        RegisterErased(
            std::type_index(typeid(TInterface)),
            ServiceLifetime::Scoped,
            [f = std::move(factory)](ServiceContainer& c, ServiceScope* s) -> std::shared_ptr<void> {
                return std::static_pointer_cast<void>(f(c, *s));
            },
            [](const std::shared_ptr<void>& ptr) -> std::shared_ptr<IServiceLifecycle> {
                auto typed = std::static_pointer_cast<TInterface>(ptr);
                if constexpr (std::is_polymorphic_v<TInterface>) {
                    return std::dynamic_pointer_cast<IServiceLifecycle>(typed);
                } else {
                    return nullptr;
                }
            });
    }

    template <typename TInterface>
    void AddTransient(std::function<std::shared_ptr<TInterface>(ServiceContainer&)> factory) {
        RegisterErased(
            std::type_index(typeid(TInterface)),
            ServiceLifetime::Transient,
            [f = std::move(factory)](ServiceContainer& c, ServiceScope*) -> std::shared_ptr<void> {
                return std::static_pointer_cast<void>(f(c));
            },
            [](const std::shared_ptr<void>& ptr) -> std::shared_ptr<IServiceLifecycle> {
                auto typed = std::static_pointer_cast<TInterface>(ptr);
                if constexpr (std::is_polymorphic_v<TInterface>) {
                    return std::dynamic_pointer_cast<IServiceLifecycle>(typed);
                } else {
                    return nullptr;
                }
            });
    }

    template <typename TInterface>
    [[nodiscard]] bool Has() const {
        return HasErased(std::type_index(typeid(TInterface)));
    }

    template <typename TInterface>
    std::shared_ptr<TInterface> TryResolve() {
        auto ptr = ResolveErased(std::type_index(typeid(TInterface)), nullptr);
        return std::static_pointer_cast<TInterface>(ptr);
    }

    template <typename TInterface>
    std::shared_ptr<TInterface> Resolve() {
        return TryResolve<TInterface>();
    }

    std::unique_ptr<ServiceScope> CreateScope();
    void ShutdownSingletons();
    [[nodiscard]] size_t RegisteredCount() const;

private:
    friend class ServiceScope;

    struct Descriptor {
        ServiceLifetime lifetime{ServiceLifetime::Singleton};
        ErasedFactory factory;
        std::function<std::shared_ptr<IServiceLifecycle>(const std::shared_ptr<void>&)> lifecycleCast;
    };

    void RegisterErased(
        std::type_index key,
        ServiceLifetime lifetime,
        ErasedFactory factory,
        std::function<std::shared_ptr<IServiceLifecycle>(const std::shared_ptr<void>&)> lifecycleCast);
    void RegisterInstanceErased(
        std::type_index key,
        std::shared_ptr<void> instance,
        std::shared_ptr<IServiceLifecycle> hook);
    [[nodiscard]] bool HasErased(std::type_index key) const;
    std::shared_ptr<void> ResolveErased(std::type_index key, ServiceScope* scope);

    mutable std::mutex m_mutex;
    std::unordered_map<std::type_index, Descriptor> m_descriptors;
    std::unordered_map<std::type_index, std::shared_ptr<void>> m_singletons;
    std::vector<std::shared_ptr<IServiceLifecycle>> m_singletonLifecycles;
};

// Spring Boot-style Auto-Configuration SPI.
class INovaAutoConfiguration {
public:
    virtual ~INovaAutoConfiguration() = default;
    [[nodiscard]] virtual const char* Name() const noexcept = 0;
    [[nodiscard]] virtual int Order() const noexcept { return 100; }
    virtual void Configure(ServiceContainer& container) = 0;
};

template <typename T>
std::shared_ptr<T> ServiceScope::TryResolve() {
    return std::static_pointer_cast<T>(ResolveErased(std::type_index(typeid(T))));
}

template <typename T>
std::shared_ptr<T> ServiceScope::Resolve() {
    return TryResolve<T>();
}

} // namespace novaui3::arch
