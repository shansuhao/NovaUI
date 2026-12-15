#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/IniParser.h"

namespace novaui3 {

// ============================================================================
// 6-Layer Cascading INI Configuration Hierarchy
// Resolution order (highest priority wins):
//   Local > Global > Module > Product > Framework > System
// ============================================================================
enum class ConfigLayer : std::uint8_t {
    System = 0,    // OS / hardware / backend selection / diagnostics policy
    Framework = 1, // NovaUI defaults (theme, animation springs, cache caps, hover delays)
    Product = 2,   // Application / product-level defaults
    Module = 3,    // Feature module / plugin overrides
    Global = 4,    // User-wide preferences
    Local = 5,     // Per-session / local workspace overrides
    Count = 6
};

struct ConfigChangeRecord {
    ConfigLayer layer{ConfigLayer::Local};
    std::string section;
    std::string key;
    std::string newValue;
};

class ConfigHierarchy final {
public:
    ConfigHierarchy();

    // Seeds built-in System & Framework defaults so the engine runs safely without external files
    void LoadBuiltInDefaults();

    bool LoadLayerFromFile(ConfigLayer layer, const std::filesystem::path& path);
    void LoadLayerFromString(ConfigLayer layer, std::string_view iniText);
    bool SaveLayerToFile(ConfigLayer layer, const std::filesystem::path& path) const;
    void ClearLayer(ConfigLayer layer);

    // Typed cascading lookups (searches Local -> ... -> System)
    [[nodiscard]] std::string GetString(
        std::string_view section, std::string_view key, std::string_view fallback = {}) const;
    [[nodiscard]] int GetInt(std::string_view section, std::string_view key, int fallback = 0) const;
    [[nodiscard]] float GetFloat(std::string_view section, std::string_view key, float fallback = 0.0f) const;
    [[nodiscard]] bool GetBool(std::string_view section, std::string_view key, bool fallback = false) const;

    // Layer-specific write (emits OnChanged)
    void Set(ConfigLayer layer, std::string_view section, std::string_view key, std::string_view value);

    Delegate<const ConfigChangeRecord&>& OnChanged() noexcept { return m_onChanged; }

private:
    [[nodiscard]] static constexpr std::size_t ToIndex(ConfigLayer layer) noexcept {
        return static_cast<std::size_t>(layer);
    }

    std::array<IniDocument, static_cast<std::size_t>(ConfigLayer::Count)> m_layers;
    Delegate<const ConfigChangeRecord&> m_onChanged;
};

} // namespace novaui3
