#include "NovaUI3/Architecture/ServiceContainer.h"

namespace novaui3::arch {

ServiceScope::~ServiceScope() {
    for (auto it = m_lifecycleHooks.rbegin(); it != m_lifecycleHooks.rend(); ++it) {
        if (*it) (*it)->OnPreDestroy();
    }
    m_lifecycleHooks.clear();
    m_scopedInstances.clear();
}

std::shared_ptr<void> ServiceScope::ResolveErased(std::type_index key) {
    return m_root.ResolveErased(key, this);
}

ServiceContainer::~ServiceContainer() {
    ShutdownSingletons();
}

void ServiceContainer::RegisterErased(
    std::type_index key,
    ServiceLifetime lifetime,
    ErasedFactory factory,
    std::function<std::shared_ptr<IServiceLifecycle>(const std::shared_ptr<void>&)> lifecycleCast) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_descriptors[key] = Descriptor{lifetime, std::move(factory), std::move(lifecycleCast)};
    m_singletons.erase(key);
}

void ServiceContainer::RegisterInstanceErased(
    std::type_index key,
    std::shared_ptr<void> instance,
    std::shared_ptr<IServiceLifecycle> hook) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_descriptors[key] = Descriptor{ServiceLifetime::Singleton, {}, {}};
        m_singletons[key] = std::move(instance);
        if (hook) {
            m_singletonLifecycles.push_back(hook);
        }
    }
    if (hook) {
        hook->OnPostConstruct();
    }
}

bool ServiceContainer::HasErased(std::type_index key) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_descriptors.find(key) != m_descriptors.end();
}

std::shared_ptr<void> ServiceContainer::ResolveErased(std::type_index key, ServiceScope* scope) {
    Descriptor desc;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_descriptors.find(key);
        if (it == m_descriptors.end()) return nullptr;
        desc = it->second;
        if (desc.lifetime == ServiceLifetime::Singleton) {
            auto sit = m_singletons.find(key);
            if (sit != m_singletons.end()) {
                return sit->second;
            }
        }
    }

    if (desc.lifetime == ServiceLifetime::Scoped) {
        if (!scope) return nullptr;
        {
            std::lock_guard<std::mutex> slock(scope->m_mutex);
            auto it = scope->m_scopedInstances.find(key);
            if (it != scope->m_scopedInstances.end()) return it->second;
        }
        auto created = desc.factory ? desc.factory(*this, scope) : nullptr;
        if (!created) return nullptr;
        auto hook = desc.lifecycleCast ? desc.lifecycleCast(created) : nullptr;
        {
            std::lock_guard<std::mutex> slock(scope->m_mutex);
            scope->m_scopedInstances[key] = created;
            if (hook) scope->m_lifecycleHooks.push_back(hook);
        }
        if (hook) hook->OnPostConstruct();
        return created;
    }

    auto created = desc.factory ? desc.factory(*this, scope) : nullptr;
    if (!created) return nullptr;
    auto hook = desc.lifecycleCast ? desc.lifecycleCast(created) : nullptr;

    if (desc.lifetime == ServiceLifetime::Singleton) {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            auto [it, inserted] = m_singletons.emplace(key, created);
            if (!inserted) {
                return it->second;
            }
            if (hook) m_singletonLifecycles.push_back(hook);
        }
        if (hook) hook->OnPostConstruct();
        return created;
    }

    if (hook) hook->OnPostConstruct();
    return created;
}

std::unique_ptr<ServiceScope> ServiceContainer::CreateScope() {
    return std::make_unique<ServiceScope>(*this);
}

void ServiceContainer::ShutdownSingletons() {
    std::vector<std::shared_ptr<IServiceLifecycle>> hooks;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        hooks.swap(m_singletonLifecycles);
        m_singletons.clear();
    }
    for (auto it = hooks.rbegin(); it != hooks.rend(); ++it) {
        if (*it) (*it)->OnPreDestroy();
    }
}

size_t ServiceContainer::RegisteredCount() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_descriptors.size();
}

} // namespace novaui3::arch
