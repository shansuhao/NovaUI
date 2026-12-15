#include "NovaUI3BackendWin32/VectorIconLibrary.h"
#include <string>
#include <unordered_map>

namespace novaui3::win32 {

namespace {

struct IconDef {
    std::string_view svg;
    bool isFullDocument{false};
};

std::string ExpandColorToken(std::string_view src, std::string_view strokeHex) {
    constexpr std::string_view kToken = "{c}";
    std::string out;
    out.reserve(src.size() + 32);
    std::size_t pos = 0;
    while (pos < src.size()) {
        const std::size_t hit = src.find(kToken, pos);
        if (hit == std::string_view::npos) {
            out.append(src.substr(pos));
            break;
        }
        out.append(src.substr(pos, hit - pos));
        out.append(strokeHex);
        pos = hit + kToken.size();
    }
    return out;
}

std::string WrapSvg(std::string_view body, std::string_view strokeHex) {
    const std::string expanded = ExpandColorToken(body, strokeHex);
    std::string out;
    out.reserve(expanded.size() + 220);
    out += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\" "
           "fill=\"none\" stroke=\"";
    out += strokeHex;
    out += "\" stroke-width=\"1.85\" stroke-linecap=\"round\" stroke-linejoin=\"round\">";
    out += expanded;
    out += "</svg>";
    return out;
}

const std::unordered_map<std::string_view, IconDef>& IconTable() {
    static const std::unordered_map<std::string_view, IconDef> kIcons = {
        {"novashell", {
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\" fill=\"none\">"
            "<rect x=\"2.2\" y=\"2.2\" width=\"19.6\" height=\"19.6\" rx=\"5.2\" stroke=\"{c}\" stroke-width=\"1.7\"/>"
            "<path d=\"M12 5.2C12.7 9.1 14.9 11.3 18.8 12C14.9 12.7 12.7 14.9 12 18.8C11.3 14.9 9.1 12.7 5.2 12C9.1 11.3 11.3 9.1 12 5.2Z\" fill=\"{c}\"/>"
            "</svg>", true}},
        {"git", {
            "<line x1=\"6\" y1=\"3\" x2=\"6\" y2=\"15\"/>"
            "<circle cx=\"18\" cy=\"6\" r=\"3\"/>"
            "<circle cx=\"6\" cy=\"18\" r=\"3\"/>"
            "<path d=\"M18 9a9 9 0 0 1-9 9\"/>"}},
        {"code", {
            "<polyline points=\"16 18 22 12 16 6\"/>"
            "<polyline points=\"8 6 2 12 8 18\"/>"
            "<line x1=\"14\" y1=\"4\" x2=\"10\" y2=\"20\"/>"}},
        {"terminal", {
            "<rect x=\"2.5\" y=\"4\" width=\"19\" height=\"16\" rx=\"3\"/>"
            "<polyline points=\"7 10 10 12.5 7 15\"/>"
            "<line x1=\"12.5\" y1=\"15\" x2=\"16.5\" y2=\"15\"/>"}},
        {"folder", {
            "<path d=\"M3 6.5A2.5 2.5 0 0 1 5.5 4h3.9a2 2 0 0 1 1.56.75l1.08 1.35a1.5 1.5 0 0 0 1.17.56H18.5A2.5 2.5 0 0 1 21 9.16V17.5a2.5 2.5 0 0 1-2.5 2.5h-13A2.5 2.5 0 0 1 3 17.5z\"/>"}},
        {"folder-plus", {
            "<path d=\"M3 6.5A2.5 2.5 0 0 1 5.5 4h3.9a2 2 0 0 1 1.56.75l1.08 1.35a1.5 1.5 0 0 0 1.17.56H18.5A2.5 2.5 0 0 1 21 9.16V17.5a2.5 2.5 0 0 1-2.5 2.5h-13A2.5 2.5 0 0 1 3 17.5z\"/>"
            "<line x1=\"12\" y1=\"10.5\" x2=\"12\" y2=\"16.5\"/>"
            "<line x1=\"9\" y1=\"13.5\" x2=\"15\" y2=\"13.5\"/>"}},
        {"search", {
            "<circle cx=\"11\" cy=\"11\" r=\"7\"/>"
            "<line x1=\"20.5\" y1=\"20.5\" x2=\"16.1\" y2=\"16.1\"/>"}},
        {"copy", {
            "<rect x=\"9\" y=\"9\" width=\"11\" height=\"11\" rx=\"2.2\"/>"
            "<path d=\"M5 15H4.5A1.5 1.5 0 0 1 3 13.5v-9A1.5 1.5 0 0 1 4.5 3h9A1.5 1.5 0 0 1 15 4.5V5\"/>"}},
        {"refresh", {
            "<path d=\"M20 11a8 8 0 1 0 2 5.3\"/>"
            "<polyline points=\"20 4 20 11 13 11\"/>"}},
        {"trash", {
            "<polyline points=\"3.5 6 5.5 6 20.5 6\"/>"
            "<path d=\"M18.5 6v13a2 2 0 0 1-2 2h-9a2 2 0 0 1-2-2V6\"/>"
            "<path d=\"M8.5 6V4.5A1.5 1.5 0 0 1 10 3h4a1.5 1.5 0 0 1 1.5 1.5V6\"/>"
            "<line x1=\"10\" y1=\"10.5\" x2=\"10\" y2=\"16.5\"/>"
            "<line x1=\"14\" y1=\"10.5\" x2=\"14\" y2=\"16.5\"/>"}},
        {"sliders", {
            "<line x1=\"4\" y1=\"6\" x2=\"20\" y2=\"6\"/>"
            "<circle cx=\"9\" cy=\"6\" r=\"2\" fill=\"none\"/>"
            "<line x1=\"4\" y1=\"12\" x2=\"20\" y2=\"12\"/>"
            "<circle cx=\"15\" cy=\"12\" r=\"2\" fill=\"none\"/>"
            "<line x1=\"4\" y1=\"18\" x2=\"20\" y2=\"18\"/>"
            "<circle cx=\"11\" cy=\"18\" r=\"2\" fill=\"none\"/>"}},
        {"lock", {
            "<rect x=\"4\" y=\"10.5\" width=\"16\" height=\"10.5\" rx=\"2.5\"/>"
            "<path d=\"M8 10.5V7.5a4 4 0 0 1 8 0v3\"/>"}},
        {"info", {
            "<circle cx=\"12\" cy=\"12\" r=\"9\"/>"
            "<line x1=\"12\" y1=\"16\" x2=\"12\" y2=\"11.5\"/>"
            "<circle cx=\"12\" cy=\"8.2\" r=\"0.7\" fill=\"{c}\"/>"}},
        {"layers", {
            "<polygon points=\"12 3 2.5 8 12 13 21.5 8 12 3\"/>"
            "<polyline points=\"2.5 12.5 12 17.5 21.5 12.5\"/>"
            "<polyline points=\"2.5 16.5 12 21.5 21.5 16.5\"/>"}},
        {"archive", {
            "<rect x=\"3\" y=\"4\" width=\"18\" height=\"5\" rx=\"1.5\"/>"
            "<path d=\"M5 9v9.5A1.5 1.5 0 0 0 6.5 20h11a1.5 1.5 0 0 0 1.5-1.5V9\"/>"
            "<line x1=\"10\" y1=\"13.5\" x2=\"14\" y2=\"13.5\"/>"}},
        {"edit", {
            "<path d=\"M12 20h9\"/>"
            "<path d=\"M16.5 3.5a2.12 2.12 0 1 1 3 3L7 19l-4 1 1-4Z\"/>"}},
        {"chevron-right", {"<polyline points=\"9 6 15 12 9 18\"/>"}},
        {"arrow-left", {"<line x1=\"19\" y1=\"12\" x2=\"5\" y2=\"12\"/><polyline points=\"12 19 5 12 12 5\"/>"}},
        {"arrow-up", {"<line x1=\"12\" y1=\"19\" x2=\"12\" y2=\"5\"/><polyline points=\"5 12 12 5 19 12\"/>"}},
        {"plus", {"<line x1=\"12\" y1=\"5\" x2=\"12\" y2=\"19\"/><line x1=\"5\" y1=\"12\" x2=\"19\" y2=\"12\"/>"}},
        {"close", {"<line x1=\"6\" y1=\"6\" x2=\"18\" y2=\"18\"/><line x1=\"18\" y1=\"6\" x2=\"6\" y2=\"18\"/>"}},
        {"power", {"<path d=\"M18.36 6.64a9 9 0 1 1-12.73 0\"/><line x1=\"12\" y1=\"2\" x2=\"12\" y2=\"12\"/>"}},
        {"restart", {"<path d=\"M3 12a9 9 0 1 0 3-6.7L3 8\"/><polyline points=\"3 3 3 8 8 8\"/>"}},
        {"keyboard", {
            "<rect x=\"2\" y=\"5\" width=\"20\" height=\"14\" rx=\"2.5\"/>"
            "<line x1=\"6\" y1=\"9.5\" x2=\"6.01\" y2=\"9.5\"/>"
            "<line x1=\"10\" y1=\"9.5\" x2=\"10.01\" y2=\"9.5\"/>"
            "<line x1=\"14\" y1=\"9.5\" x2=\"14.01\" y2=\"9.5\"/>"
            "<line x1=\"18\" y1=\"9.5\" x2=\"18.01\" y2=\"9.5\"/>"
            "<line x1=\"7\" y1=\"14.5\" x2=\"17\" y2=\"14.5\"/>"}},
        {"volume", {
            "<polygon points=\"11 5 6 9 2 9 2 15 6 15 11 19 11 5\"/>"
            "<path d=\"M15.54 8.46a5 5 0 0 1 0 7.07\"/>"
            "<path d=\"M19.07 4.93a10 10 0 0 1 0 14.14\"/>"}},
        {"wifi", {
            "<path d=\"M5 12.55a11 11 0 0 1 14.08 0\"/>"
            "<path d=\"M1.42 9a16 16 0 0 1 21.16 0\"/>"
            "<path d=\"M8.53 16.11a6 6 0 0 1 6.95 0\"/>"
            "<circle cx=\"12\" cy=\"20\" r=\"0.8\" fill=\"{c}\"/>"}},
        {"battery", {
            "<rect x=\"2\" y=\"7\" width=\"17\" height=\"10\" rx=\"2\"/>"
            "<line x1=\"21.5\" y1=\"10.5\" x2=\"21.5\" y2=\"13.5\"/>"
            "<rect x=\"4.5\" y=\"9.5\" width=\"11\" height=\"5\" rx=\"0.8\" fill=\"{c}\" stroke=\"none\"/>"}},
        {"sun", {
            "<circle cx=\"12\" cy=\"12\" r=\"4\"/>"
            "<line x1=\"12\" y1=\"2\" x2=\"12\" y2=\"4.5\"/>"
            "<line x1=\"12\" y1=\"19.5\" x2=\"12\" y2=\"22\"/>"
            "<line x1=\"4.93\" y1=\"4.93\" x2=\"6.7\" y2=\"6.7\"/>"
            "<line x1=\"17.3\" y1=\"17.3\" x2=\"19.07\" y2=\"19.07\"/>"
            "<line x1=\"2\" y1=\"12\" x2=\"4.5\" y2=\"12\"/>"
            "<line x1=\"19.5\" y1=\"12\" x2=\"22\" y2=\"12\"/>"
            "<line x1=\"4.93\" y1=\"19.07\" x2=\"6.7\" y2=\"17.3\"/>"
            "<line x1=\"17.3\" y1=\"6.7\" x2=\"19.07\" y2=\"4.93\"/>"}},
        {"moon", {"<path d=\"M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z\"/>"}},
        {"home", {
            "<path d=\"M3 10.5L12 3l9 7.5V20a1.5 1.5 0 0 1-1.5 1.5h-15A1.5 1.5 0 0 1 3 20z\"/>"
            "<polyline points=\"9 21.5 9 13 15 13 15 21.5\"/>"}},
        {"drive", {
            "<rect x=\"2.5\" y=\"5\" width=\"19\" height=\"14\" rx=\"3\"/>"
            "<line x1=\"2.5\" y1=\"14\" x2=\"21.5\" y2=\"14\"/>"
            "<circle cx=\"17.5\" cy=\"16.5\" r=\"0.8\" fill=\"{c}\"/>"}},
        {"file", {
            "<path d=\"M14 2.5H6.5A2 2 0 0 0 4.5 4.5v15a2 2 0 0 0 2 2h11a2 2 0 0 0 2-2V8z\"/>"
            "<polyline points=\"14 2.5 14 8 19.5 8\"/>"}},
        {"desktop", {
            "<rect x=\"2.5\" y=\"4\" width=\"19\" height=\"13\" rx=\"2.2\"/>"
            "<line x1=\"8\" y1=\"20.5\" x2=\"16\" y2=\"20.5\"/>"
            "<line x1=\"12\" y1=\"17\" x2=\"12\" y2=\"20.5\"/>"}},
        {"user", {
            "<circle cx=\"12\" cy=\"8\" r=\"4\"/>"
            "<path d=\"M4.5 20a7.5 7.5 0 0 1 15 0\"/>"}},
    };
    return kIcons;
}

struct CustomIconDef {
    std::string svg;
    bool isFullDocument{false};
};

std::unordered_map<std::string, CustomIconDef>& CustomIconTable() {
    static std::unordered_map<std::string, CustomIconDef> s_custom;
    return s_custom;
}

} // namespace

void RegisterVectorIcon(std::string logicalName, std::string svgBody, bool isFullDocument) {
    if (logicalName.empty() || svgBody.empty()) return;
    CustomIconTable()[std::move(logicalName)] = CustomIconDef{std::move(svgBody), isFullDocument};
}

std::string GetVectorIconSvg(std::string_view name, std::string_view strokeHex) {
    const auto& custom = CustomIconTable();
    if (auto cit = custom.find(std::string(name)); cit != custom.end()) {
        return cit->second.isFullDocument
            ? ExpandColorToken(cit->second.svg, strokeHex)
            : WrapSvg(cit->second.svg, strokeHex);
    }
    const auto& table = IconTable();
    if (auto it = table.find(name); it != table.end()) {
        return it->second.isFullDocument
            ? ExpandColorToken(it->second.svg, strokeHex)
            : WrapSvg(it->second.svg, strokeHex);
    }
    // Default: external-link / open
    return WrapSvg(
        "<path d=\"M14 4h6v6\"/>"
        "<line x1=\"10\" y1=\"14\" x2=\"20\" y2=\"4\"/>"
        "<path d=\"M18 13v5a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h5\"/>",
        strokeHex);
}

} // namespace novaui3::win32
