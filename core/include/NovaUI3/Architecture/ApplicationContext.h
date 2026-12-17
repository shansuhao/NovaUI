#pragma once

#include "NovaUI3/Architecture/AspectPipeline.h"
#include "NovaUI3/Architecture/ServiceContainer.h"
#include "NovaUI3/ConfigHierarchy.h"

#include <memory>
#include <string>
#include <vector>

namespace novaui3::arch {

// Spring Boot-style ApplicationContext: coordinates Config, IoC/DI, AOP, AutoConfig, and Plugins.
class ApplicationContext {
public:
    ApplicationContext() = default;
    ~ApplicationContext();

    ApplicationContext(const ApplicationContext&) = delete;
    ApplicationContext& operator=(const ApplicationContext&) = delete;

    void RegisterAutoConfig(std::shared_ptr<INovaAutoConfiguration> config);
    void AddAspect(std::shared_ptr<IAspectInterceptor> aspect);

    // Bootstraps AutoConfigurations (ordered) + Plugins + IoC beans.
    bool Start();
    void Shutdown();

    [[nodiscard]] bool IsStarted() const noexcept { return m_started; }
    [[nodiscard]] ServiceContainer& Services() noexcept { return m_services; }
    [[nodiscard]] const ServiceContainer& Services() const noexcept { return m_services; }
    [[nodiscard]] AspectPipeline& Aspects() noexcept { return m_aspects; }
    [[nodiscard]] ConfigHierarchy& Config() noexcept { return m_config; }

    // Convenience helper to run any operation through the AOP pipeline.
    InvocationContext Invoke(
        std::string targetName,
        std::string methodName,
        const std::function<void(InvocationContext&)>& fn) const;

private:
    bool m_started{false};
    ConfigHierarchy m_config;
    ServiceContainer m_services;
    AspectPipeline m_aspects;
    std::vector<std::shared_ptr<INovaAutoConfiguration>> m_autoConfigs;
};

} // namespace novaui3::arch
