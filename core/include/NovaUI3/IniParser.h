#pragma once

#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include "NovaUI3/StringUtils.h"

namespace novaui3 {

// ============================================================================
// IniDocument: Zero-dependency INI parser & serializer
// ============================================================================
class IniDocument final {
public:
    using EntryList = std::vector<std::pair<std::string, std::string>>;

    void Clear() {
        m_sections.clear();
        m_orderedSections.clear();
        m_orderedEntries.clear();
    }

    void Parse(std::string_view text) {
        Clear();
        std::string currentSection;
        std::size_t pos = 0;
        while (pos < text.size()) {
            std::size_t end = text.find('\n', pos);
            if (end == std::string_view::npos) end = text.size();
            const std::string_view line = TrimView(text.substr(pos, end - pos));
            pos = end + 1;

            if (line.empty() || line.front() == ';' || line.front() == '#') continue;

            if (line.front() == '[' && line.back() == ']' && line.size() >= 2) {
                currentSection = Trim(line.substr(1, line.size() - 2));
                EnsureSection(currentSection);
                continue;
            }

            const std::size_t eq = line.find('=');
            if (eq == std::string_view::npos) continue;

            const std::string key = Trim(line.substr(0, eq));
            const std::string val = Trim(line.substr(eq + 1));
            if (!key.empty()) {
                Set(currentSection, key, val);
            }
        }
    }

    void Set(std::string_view section, std::string_view key, std::string_view value) {
        const std::string sec(section);
        const std::string k(key);
        const std::string v(value);
        EnsureSection(sec);
        auto& secMap = m_sections[sec];
        const bool existed = (secMap.find(k) != secMap.end());
        secMap[k] = v;
        if (!existed) {
            m_orderedEntries[sec].emplace_back(k, v);
        } else {
            for (auto& [ek, ev] : m_orderedEntries[sec]) {
                if (ek == k) {
                    ev = v;
                    break;
                }
            }
        }
    }

    [[nodiscard]] bool TryGet(std::string_view section, std::string_view key, std::string& outVal) const {
        auto secIt = m_sections.find(std::string(section));
        if (secIt == m_sections.end()) return false;
        auto keyIt = secIt->second.find(std::string(key));
        if (keyIt == secIt->second.end()) return false;
        outVal = keyIt->second;
        return true;
    }

    [[nodiscard]] std::string Serialize() const {
        std::ostringstream oss;
        for (const auto& sec : m_orderedSections) {
            auto it = m_orderedEntries.find(sec);
            if (it == m_orderedEntries.end() || it->second.empty()) continue;
            if (!sec.empty()) {
                oss << "[" << sec << "]\n";
            }
            for (const auto& [k, v] : it->second) {
                oss << k << " = " << v << "\n";
            }
            oss << "\n";
        }
        return oss.str();
    }

private:
    void EnsureSection(const std::string& sec) {
        if (m_sections.find(sec) == m_sections.end()) {
            m_sections.emplace(sec, std::unordered_map<std::string, std::string>{});
            m_orderedSections.push_back(sec);
        }
    }

    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> m_sections;
    std::vector<std::string> m_orderedSections;
    std::unordered_map<std::string, EntryList> m_orderedEntries;
};

} // namespace novaui3
