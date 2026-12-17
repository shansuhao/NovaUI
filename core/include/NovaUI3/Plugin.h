#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "NovaUI3/ConfigHierarchy.h"
#include "NovaUI3/EventBus.h"

namespace novaui3 {

struct PluginMetadata {
    std::string id;
    std::string version;
    std::string description;
    std::string category; // e.g. "media", "storage", "network", "rendering"
};

struct PluginContext {
    ConfigHierarchy* config{nullptr};
    EventBus* eventBus{nullptr};
};

// ============================================================================
// INovaPlugin: Mandatory Isolation Boundary for All Third-Party Libraries
// Application code MUST NEVER include raw third-party headers directly.
// ============================================================================
class INovaPlugin {
public:
    virtual ~INovaPlugin() = default;

    [[nodiscard]] virtual PluginMetadata Metadata() const noexcept = 0;
    virtual bool OnLoad(PluginContext& ctx) = 0;
    virtual void OnUnload() = 0;

    // Type-safe service interface query without exposing third-party structs
    [[nodiscard]] virtual void* QueryInterface(std::string_view /*ifaceName*/) noexcept { return nullptr; }
};

class PluginRegistry final {
public:
    static PluginRegistry& Instance();

    bool Register(std::shared_ptr<INovaPlugin> plugin);
    bool LoadAll(PluginContext& ctx);
    void UnloadAll();

    [[nodiscard]] std::shared_ptr<INovaPlugin> Find(std::string_view pluginId) const;
    [[nodiscard]] std::vector<PluginMetadata> ListLoaded() const;
    [[nodiscard]] std::size_t Count() const noexcept { return m_plugins.size(); }

    template <typename InterfaceT>
    [[nodiscard]] InterfaceT* QueryService(std::string_view pluginId, std::string_view ifaceName) const noexcept {
        if (auto p = Find(pluginId)) {
            return static_cast<InterfaceT*>(p->QueryInterface(ifaceName));
        }
        return nullptr;
    }

private:
    PluginRegistry() = default;
    std::unordered_map<std::string, std::shared_ptr<INovaPlugin>> m_plugins;
    std::unordered_map<std::string, bool> m_loaded;
};

namespace detail {
struct AutoPluginRegistrar {
    explicit AutoPluginRegistrar(std::shared_ptr<INovaPlugin> plugin) {
        PluginRegistry::Instance().Register(std::move(plugin));
    }
};
} // namespace detail

} // namespace novaui3

#define NOVAUI_PLUGIN_CONCAT_IMPL(a, b) a##b
#define NOVAUI_PLUGIN_CONCAT(a, b) NOVAUI_PLUGIN_CONCAT_IMPL(a, b)

#define NOVAUI_REGISTER_PLUGIN(PluginClass)                                     \
    namespace {                                                                 \
    const ::novaui3::detail::AutoPluginRegistrar                                \
        NOVAUI_PLUGIN_CONCAT(g_novauiAutoPlugin_, __LINE__)(                    \
            std::make_shared<PluginClass>());                                   \
    }
