#include <pugixml.hpp>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::string Trim(std::string_view s) {
    std::size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    std::size_t b = s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return std::string(s.substr(a, b - a));
}

bool ReadFile(const fs::path& p, std::string& out) {
    std::ifstream ifs(p, std::ios::binary);
    if (!ifs.is_open()) return false;
    std::ostringstream oss;
    oss << ifs.rdbuf();
    out = oss.str();
    return true;
}

bool WriteIfChanged(const fs::path& target, const std::string& next, bool& changed) {
    std::string prev;
    if (ReadFile(target, prev) && prev == next) {
        changed = false;
        return true;
    }
    std::ofstream ofs(target, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) return false;
    ofs.write(next.data(), static_cast<std::streamsize>(next.size()));
    changed = true;
    return ofs.good();
}

std::string SanitizeIdent(std::string_view raw) {
    std::string out;
    out.reserve(raw.size());
    for (char ch : raw) {
        if (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_') {
            out.push_back(ch);
        } else {
            out.push_back('_');
        }
    }
    if (out.empty() || std::isdigit(static_cast<unsigned char>(out[0]))) {
        out.insert(out.begin(), '_');
    }
    return out;
}

std::unordered_map<std::string, std::string> ParseSimpleIni(std::string_view text) {
    std::unordered_map<std::string, std::string> kv;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string_view::npos) end = text.size();
        const std::string line = Trim(text.substr(pos, end - pos));
        pos = end + 1;
        if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == '[') continue;
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        kv[Trim(line.substr(0, eq))] = Trim(line.substr(eq + 1));
    }
    return kv;
}

void CollectIdsAndProps(
    const pugi::xml_node& node,
    std::vector<std::string>& ids,
    std::set<std::string>& seenIds,
    std::vector<std::pair<std::string, std::string>>& props) {
    if (node.type() == pugi::node_element) {
        if (std::string_view(node.name()) == "Prop") {
            const std::string pname = node.attribute("Name").as_string();
            const std::string pdef = node.attribute("Default").as_string();
            if (!pname.empty()) props.emplace_back(pname, pdef);
        }
        const std::string id = node.attribute("Id").as_string(node.attribute("id").as_string());
        if (!id.empty() && id.find('{') == std::string::npos && seenIds.insert(id).second) {
            ids.push_back(id);
        }
    }
    for (const auto& c : node.children()) {
        CollectIdsAndProps(c, ids, seenIds, props);
    }
}

struct CompileStats {
    int updatedFiles{0};
    int unchangedFiles{0};
};

int CompileManifest(
    const fs::path& uiPath,
    const fs::path& outHppPath,
    const fs::path& outCppPath,
    CompileStats& stats) {
    std::string uiText;
    if (!ReadFile(uiPath, uiText)) {
        std::cerr << "[NovaUIC] Failed to read manifest: " << uiPath.string() << "\n";
        return 2;
    }

    const auto kv = ParseSimpleIni(uiText);
    const std::string name = kv.count("name") ? kv.at("name") : uiPath.stem().string();
    const std::string tagName = kv.count("tag") ? kv.at("tag") : name;
    const std::string className = kv.count("class") ? kv.at("class") : (name + "Widget");
    const std::string viewRel = kv.count("view") ? kv.at("view") : (name + ".nxml");
    const std::string styleRel = kv.count("style") ? kv.at("style") : (name + ".nss");

    const fs::path baseDir = uiPath.parent_path();
    std::string nxmlText;
    std::string nssText;
    if (!ReadFile(baseDir / viewRel, nxmlText)) {
        std::cerr << "[NovaUIC] Failed to read view template: " << (baseDir / viewRel).string() << "\n";
        return 3;
    }
    if (!ReadFile(baseDir / styleRel, nssText)) {
        std::cerr << "[NovaUIC] Failed to read stylesheet: " << (baseDir / styleRel).string() << "\n";
        return 4;
    }

    std::vector<std::string> ids;
    std::set<std::string> seenIds;
    std::vector<std::pair<std::string, std::string>> props;
    pugi::xml_document doc;
    if (doc.load_string(nxmlText.c_str())) {
        for (const auto& root : doc.children()) {
            CollectIdsAndProps(root, ids, seenIds, props);
        }
    }

    std::error_code ec;
    fs::create_directories(outHppPath.parent_path(), ec);
    fs::create_directories(outCppPath.parent_path(), ec);

    const std::string nsName = SanitizeIdent(name) + "Gen";

    // 1. Stable interface header (.gen.hpp) — unchanged when only .nss/.nxml styling/copy edits occur
    std::ostringstream hpp;
    hpp << "// ============================================================================\n";
    hpp << "// AUTO-GENERATED BY NovaUIC — DO NOT EDIT MANUALLY\n";
    hpp << "// Source Manifest: " << uiPath.filename().string() << "\n";
    hpp << "// ============================================================================\n";
    hpp << "#pragma once\n\n";
    hpp << "#include <memory>\n";
    hpp << "#include <string_view>\n";
    hpp << "#include \"NovaUI3/Element.h\"\n\n";
    hpp << "namespace novaui3::generated::" << nsName << " {\n\n";
    hpp << "inline constexpr std::string_view kWidgetName = \"" << name << "\";\n";
    hpp << "inline constexpr std::string_view kTagName = \"" << tagName << "\";\n";
    hpp << "inline constexpr std::string_view kClassName = \"" << className << "\";\n";
    hpp << "inline constexpr std::string_view kManifestFile = \"" << uiPath.filename().string() << "\";\n\n";
    hpp << "[[nodiscard]] std::string_view DefaultNxml() noexcept;\n";
    hpp << "[[nodiscard]] std::string_view DefaultNss() noexcept;\n\n";

    hpp << "struct Props {\n";
    for (const auto& [pname, pdef] : props) {
        hpp << "    static constexpr std::string_view k" << SanitizeIdent(pname) << " = \"" << pname << "\";\n";
        hpp << "    static constexpr std::string_view kDefault" << SanitizeIdent(pname) << " = \"" << pdef << "\";\n";
    }
    hpp << "};\n\n";

    hpp << "struct Refs {\n";
    for (const auto& id : ids) {
        hpp << "    std::shared_ptr<::novaui3::UIElement> " << SanitizeIdent(id) << ";\n";
    }
    hpp << "\n    static Refs Bind(const std::shared_ptr<::novaui3::UIElement>& root) {\n";
    hpp << "        Refs r{};\n";
    hpp << "        if (!root) return r;\n";
    for (const auto& id : ids) {
        hpp << "        r." << SanitizeIdent(id) << " = root->FindById(\"" << id << "\");\n";
    }
    hpp << "        return r;\n";
    hpp << "    }\n";
    hpp << "};\n\n";
    hpp << "} // namespace novaui3::generated::" << nsName << "\n";

    // 2. Embedded asset implementation (.gen.cpp) — fast incremental recompile when .nxml/.nss changes
    std::ostringstream cpp;
    cpp << "// AUTO-GENERATED BY NovaUIC — DO NOT EDIT MANUALLY\n";
    cpp << "#include \"NovaUI3/Widgets/" << outHppPath.filename().string() << "\"\n\n";
    cpp << "namespace novaui3::generated::" << nsName << " {\n\n";
    cpp << "std::string_view DefaultNxml() noexcept {\n";
    cpp << "    static constexpr std::string_view kData = R\"NOVAUI_GEN(" << nxmlText << ")NOVAUI_GEN\";\n";
    cpp << "    return kData;\n";
    cpp << "}\n\n";
    cpp << "std::string_view DefaultNss() noexcept {\n";
    cpp << "    static constexpr std::string_view kData = R\"NOVAUI_GEN(" << nssText << ")NOVAUI_GEN\";\n";
    cpp << "    return kData;\n";
    cpp << "}\n\n";
    cpp << "} // namespace novaui3::generated::" << nsName << "\n";

    bool changedHpp = false;
    bool changedCpp = false;
    if (!WriteIfChanged(outHppPath, hpp.str(), changedHpp)) {
        std::cerr << "[NovaUIC] Failed to write header: " << outHppPath.string() << "\n";
        return 5;
    }
    if (!WriteIfChanged(outCppPath, cpp.str(), changedCpp)) {
        std::cerr << "[NovaUIC] Failed to write source: " << outCppPath.string() << "\n";
        return 6;
    }

    stats.updatedFiles += (changedHpp ? 1 : 0) + (changedCpp ? 1 : 0);
    stats.unchangedFiles += (changedHpp ? 0 : 1) + (changedCpp ? 0 : 1);
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    bool batchMode = false;
    fs::path uiPath;
    fs::path outHppPath;
    fs::path outCppPath;
    fs::path outHppDir;
    fs::path outCppDir;
    std::vector<fs::path> batchManifests;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--batch") {
            batchMode = true;
        } else if (arg == "--ui" && i + 1 < argc) {
            uiPath = fs::path(argv[++i]);
        } else if (arg == "--out" && i + 1 < argc) {
            outHppPath = fs::path(argv[++i]);
        } else if (arg == "--out-cpp" && i + 1 < argc) {
            outCppPath = fs::path(argv[++i]);
        } else if (arg == "--out-hpp-dir" && i + 1 < argc) {
            outHppDir = fs::path(argv[++i]);
        } else if (arg == "--out-cpp-dir" && i + 1 < argc) {
            outCppDir = fs::path(argv[++i]);
        } else if (!arg.empty() && arg[0] != '-') {
            batchManifests.emplace_back(argv[i]);
        }
    }

    CompileStats stats{};

    if (batchMode) {
        if (outHppDir.empty() || outCppDir.empty() || batchManifests.empty()) {
            std::cerr << "Usage (batch): NovaUIC --batch --out-hpp-dir <dir> --out-cpp-dir <dir> <a.ui> <b.ui> ...\n";
            return 1;
        }
        std::vector<std::string> anchorNames;
        anchorNames.reserve(batchManifests.size());
        for (const auto& manifest : batchManifests) {
            const std::string stem = manifest.stem().string();
            const fs::path hpp = outHppDir / (stem + ".gen.hpp");
            const fs::path cpp = outCppDir / (stem + ".gen.cpp");
            const int rc = CompileManifest(manifest, hpp, cpp, stats);
            if (rc != 0) return rc;
            anchorNames.push_back(SanitizeIdent(stem));
        }

        // Emit WidgetAutoAnchors.gen.cpp so static-lib linkers retain every
        // self-registering widget translation unit without central #includes.
        std::ostringstream anchors;
        anchors << "// AUTO-GENERATED BY NovaUIC --batch — DO NOT EDIT MANUALLY\n";
        anchors << "namespace novaui3::detail {\n";
        for (const auto& n : anchorNames) {
            anchors << "void NovaUI_LinkAnchor_" << n << "() noexcept;\n";
        }
        anchors << "\nvoid ForceLinkBuiltInWidgets() noexcept {\n";
        for (const auto& n : anchorNames) {
            anchors << "    NovaUI_LinkAnchor_" << n << "();\n";
        }
        anchors << "}\n} // namespace novaui3::detail\n";

        bool anchorsChanged = false;
        const fs::path anchorsPath = outCppDir / "WidgetAutoAnchors.gen.cpp";
        if (!WriteIfChanged(anchorsPath, anchors.str(), anchorsChanged)) {
            std::cerr << "[NovaUIC] Failed to write anchors file: " << anchorsPath.string() << "\n";
            return 7;
        }
        stats.updatedFiles += anchorsChanged ? 1 : 0;
        stats.unchangedFiles += anchorsChanged ? 0 : 1;

        std::cout << "[NovaUIC] Batch compiled " << batchManifests.size()
                  << " manifests (updated: " << stats.updatedFiles
                  << ", unchanged: " << stats.unchangedFiles << ")\n";
        return 0;
    }

    if (uiPath.empty() || outHppPath.empty() || outCppPath.empty()) {
        std::cerr << "Usage: NovaUIC --ui <Widget.ui> --out <Widget.gen.hpp> --out-cpp <Widget.gen.cpp>\n"
                  << "   or: NovaUIC --batch --out-hpp-dir <dir> --out-cpp-dir <dir> <a.ui> ...\n";
        return 1;
    }

    return CompileManifest(uiPath, outHppPath, outCppPath, stats);
}
