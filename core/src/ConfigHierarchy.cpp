#include "NovaUI3/ConfigHierarchy.h"
#include <fstream>
#include "NovaUI3/StringUtils.h"

namespace novaui3 {

ConfigHierarchy::ConfigHierarchy() {
    LoadBuiltInDefaults();
}

void ConfigHierarchy::LoadBuiltInDefaults() {
    // Layer 0: System defaults
    auto& sys = m_layers[ToIndex(ConfigLayer::System)];
    sys.Set("system", "dpi_aware", "true");
    sys.Set("system", "render_backend", "win32-d2d");
    sys.Set("system", "worker_threads", "2");
    sys.Set("system", "log_level", "info");

    // Layer 1: Framework defaults (replaces scattered C++ magic constants)
    auto& fw = m_layers[ToIndex(ConfigLayer::Framework)];
    fw.Set("theme", "default", "dark");
    fw.Set("typography", "default_font", "Segoe UI Variable");
    fw.Set("typography", "default_size", "13.0");
    fw.Set("interaction", "hover_enter_delay_ms", "160");
    fw.Set("interaction", "hover_leave_debounce_ms", "380");
    fw.Set("interaction", "drag_threshold_px", "4.0");
    fw.Set("animation", "default_spring_stiffness", "380.0");
    fw.Set("animation", "default_spring_damping", "26.0");
    fw.Set("animation", "reduced_motion", "false");
    fw.Set("render_cache", "max_text_formats", "256");
    fw.Set("render_cache", "max_icon_bitmaps", "256");
    fw.Set("render_cache", "max_image_bitmaps", "64");
    fw.Set("template", "max_loop_iterations", "256");
}

bool ConfigHierarchy::LoadLayerFromFile(ConfigLayer layer, const std::filesystem::path& path) {
    std::string text;
    if (!ReadFileToString(path, text)) return false;
    LoadLayerFromString(layer, text);
    return true;
}

void ConfigHierarchy::LoadLayerFromString(ConfigLayer layer, std::string_view iniText) {
    const std::size_t idx = ToIndex(layer);
    if (idx >= m_layers.size()) return;
    m_layers[idx].Parse(iniText);
}

bool ConfigHierarchy::SaveLayerToFile(ConfigLayer layer, const std::filesystem::path& path) const {
    const std::size_t idx = ToIndex(layer);
    if (idx >= m_layers.size()) return false;
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) return false;
    const std::string data = m_layers[idx].Serialize();
    ofs.write(data.data(), static_cast<std::streamsize>(data.size()));
    return ofs.good();
}

void ConfigHierarchy::ClearLayer(ConfigLayer layer) {
    const std::size_t idx = ToIndex(layer);
    if (idx >= m_layers.size()) return;
    m_layers[idx].Clear();
}

std::string ConfigHierarchy::GetString(
    std::string_view section, std::string_view key, std::string_view fallback) const {
    std::string val;
    for (int i = static_cast<int>(ConfigLayer::Count) - 1; i >= 0; --i) {
        if (m_layers[static_cast<std::size_t>(i)].TryGet(section, key, val)) {
            return val;
        }
    }
    return std::string(fallback);
}

int ConfigHierarchy::GetInt(std::string_view section, std::string_view key, int fallback) const {
    const std::string raw = GetString(section, key);
    if (raw.empty()) return fallback;
    try {
        return std::stoi(raw);
    } catch (...) {
        return fallback;
    }
}

float ConfigHierarchy::GetFloat(std::string_view section, std::string_view key, float fallback) const {
    const std::string raw = GetString(section, key);
    if (raw.empty()) return fallback;
    try {
        return std::stof(raw);
    } catch (...) {
        return fallback;
    }
}

bool ConfigHierarchy::GetBool(std::string_view section, std::string_view key, bool fallback) const {
    const std::string raw = ToLower(Trim(GetString(section, key)));
    if (raw.empty()) return fallback;
    if (raw == "true" || raw == "1" || raw == "yes" || raw == "on") return true;
    if (raw == "false" || raw == "0" || raw == "no" || raw == "off") return false;
    return fallback;
}

void ConfigHierarchy::Set(
    ConfigLayer layer, std::string_view section, std::string_view key, std::string_view value) {
    const std::size_t idx = ToIndex(layer);
    if (idx >= m_layers.size()) return;
    m_layers[idx].Set(section, key, value);
    m_onChanged.Broadcast(ConfigChangeRecord{
        layer, std::string(section), std::string(key), std::string(value)
    });
}

} // namespace novaui3
