#include "NovaUI3/Architecture/ApplicationContext.h"

#include "NovaUI3/Plugin.h"

#include <algorithm>

namespace novaui3::arch {

ApplicationContext::~ApplicationContext() {
    Shutdown();
}

void ApplicationContext::RegisterAutoConfig(std::shared_ptr<INovaAutoConfiguration> config) {
    if (!config) return;
    m_autoConfigs.push_back(std::move(config));
}

void ApplicationContext::AddAspect(std::shared_ptr<IAspectInterceptor> aspect) {
    m_aspects.AddAspect(std::move(aspect));
}

bool ApplicationContext::Start() {
    if (m_started) return true;

    std::stable_sort(m_autoConfigs.begin(), m_autoConfigs.end(), [](const auto& a, const auto& b) {
        return a->Order() < b->Order();
    });

    for (const auto& cfg : m_autoConfigs) {
        if (cfg) {
            cfg->Configure(m_services);
        }
    }

    m_started = true;
    return true;
}

void ApplicationContext::Shutdown() {
    if (!m_started) return;
    m_started = false;
    m_services.ShutdownSingletons();
}

InvocationContext ApplicationContext::Invoke(
    std::string targetName,
    std::string methodName,
    const std::function<void(InvocationContext&)>& fn) const {
    InvocationContext ctx;
    ctx.targetName = std::move(targetName);
    ctx.methodName = std::move(methodName);
    m_aspects.Execute(ctx, fn);
    return ctx;
}

} // namespace novaui3::arch
