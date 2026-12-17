#include "NovaUI3/Plugin.h"

namespace novaui3 {

PluginRegistry& PluginRegistry::Instance() {
    static PluginRegistry s_instance;
    return s_instance;
}

bool PluginRegistry::Register(std::shared_ptr<INovaPlugin> plugin) {
    if (!plugin) return false;
    const auto meta = plugin->Metadata();
    if (meta.id.empty()) return false;
    m_plugins[meta.id] = std::move(plugin);
    return true;
}

bool PluginRegistry::LoadAll(PluginContext& ctx) {
    bool allOk = true;
    for (auto& [id, plugin] : m_plugins) {
        if (m_loaded[id]) continue;
        if (plugin && plugin->OnLoad(ctx)) {
            m_loaded[id] = true;
        } else {
            allOk = false;
        }
    }
    return allOk;
}

void PluginRegistry::UnloadAll() {
    for (auto& [id, plugin] : m_plugins) {
        if (m_loaded[id] && plugin) {
            plugin->OnUnload();
            m_loaded[id] = false;
        }
    }
}

std::shared_ptr<INovaPlugin> PluginRegistry::Find(std::string_view pluginId) const {
    if (auto it = m_plugins.find(std::string(pluginId)); it != m_plugins.end()) {
        return it->second;
    }
    return nullptr;
}

std::vector<PluginMetadata> PluginRegistry::ListLoaded() const {
    std::vector<PluginMetadata> out;
    for (const auto& [id, plugin] : m_plugins) {
        if (auto it = m_loaded.find(id); it != m_loaded.end() && it->second && plugin) {
            out.push_back(plugin->Metadata());
        }
    }
    return out;
}

} // namespace novaui3
