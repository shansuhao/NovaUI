#pragma once

#include "NovaUI3/Architecture/ApplicationContext.h"
#include "NovaUI3/Plugin.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace novaui3::plugins::diagnostics {

// Pure framework-facing service interface exposed by the isolated Diagnostics Plugin.
// All internal storage / third-party telemetry SDKs stay strictly hidden inside the plugin.
class ITelemetryService {
public:
    virtual ~ITelemetryService() = default;
    virtual void RecordMetric(const std::string& name, double value) = 0;
    [[nodiscard]] virtual size_t MetricCount() const = 0;
    [[nodiscard]] virtual double LastValue(const std::string& name) const = 0;
};

// Spring Boot-style AutoConfiguration shipped by the plugin.
class DiagnosticsPluginAutoConfig final : public novaui3::arch::INovaAutoConfiguration {
public:
    [[nodiscard]] const char* Name() const noexcept override { return "novaui.plugin.diagnostics.autoconfig"; }
    [[nodiscard]] int Order() const noexcept override { return 50; }
    void Configure(novaui3::arch::ServiceContainer& container) override;
};

// Plugin entry point (implements INovaPlugin + wires IoC & AOP into ApplicationContext).
class DiagnosticsPlugin final : public novaui3::INovaPlugin {
public:
    [[nodiscard]] novaui3::PluginMetadata Metadata() const noexcept override;
    bool OnLoad(novaui3::PluginContext& ctx) override;
    void OnUnload() override;
    [[nodiscard]] void* QueryInterface(std::string_view ifaceName) noexcept override;

    // Convenience helper to attach both IoC beans and Telemetry AOP Aspect to an ApplicationContext.
    static void WireInto(novaui3::arch::ApplicationContext& appCtx);

private:
    bool m_initialized{false};
    std::shared_ptr<ITelemetryService> m_telemetry;
};

} // namespace novaui3::plugins::diagnostics
