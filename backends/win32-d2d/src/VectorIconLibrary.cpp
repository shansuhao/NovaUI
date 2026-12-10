#include "NovaUI3BackendWin32/VectorIconLibrary.h"
#include <string>

namespace novaui3::win32 {

namespace {

std::string WrapSvg(std::string_view body, std::string_view strokeHex) {
    std::string out;
    out.reserve(body.size() + 220);
    out += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\" "
           "fill=\"none\" stroke=\"";
    out += strokeHex;
    out += "\" stroke-width=\"1.85\" stroke-linecap=\"round\" stroke-linejoin=\"round\">";
    out += body;
    out += "</svg>";
    return out;
}

} // namespace

std::string GetVectorIconSvg(std::string_view name, std::string_view strokeHex) {
    if (name == "git") {
        // Git branch icon (crisp circles + smooth bezier branch)
        return WrapSvg(
            "<line x1=\"6\" y1=\"3\" x2=\"6\" y2=\"15\"/>"
            "<circle cx=\"18\" cy=\"6\" r=\"3\"/>"
            "<circle cx=\"6\" cy=\"18\" r=\"3\"/>"
            "<path d=\"M18 9a9 9 0 0 1-9 9\"/>",
            strokeHex);
    }
    if (name == "code") {
        return WrapSvg(
            "<polyline points=\"16 18 22 12 16 6\"/>"
            "<polyline points=\"8 6 2 12 8 18\"/>"
            "<line x1=\"14\" y1=\"4\" x2=\"10\" y2=\"20\"/>",
            strokeHex);
    }
    if (name == "terminal") {
        return WrapSvg(
            "<rect x=\"2.5\" y=\"4\" width=\"19\" height=\"16\" rx=\"3\"/>"
            "<polyline points=\"7 10 10 12.5 7 15\"/>"
            "<line x1=\"12.5\" y1=\"15\" x2=\"16.5\" y2=\"15\"/>",
            strokeHex);
    }
    if (name == "folder") {
        return WrapSvg(
            "<path d=\"M3 6.5A2.5 2.5 0 0 1 5.5 4h3.9a2 2 0 0 1 1.56.75l1.08 1.35a1.5 1.5 0 0 0 1.17.56H18.5A2.5 2.5 0 0 1 21 9.16V17.5a2.5 2.5 0 0 1-2.5 2.5h-13A2.5 2.5 0 0 1 3 17.5z\"/>",
            strokeHex);
    }
    if (name == "folder-plus") {
        return WrapSvg(
            "<path d=\"M3 6.5A2.5 2.5 0 0 1 5.5 4h3.9a2 2 0 0 1 1.56.75l1.08 1.35a1.5 1.5 0 0 0 1.17.56H18.5A2.5 2.5 0 0 1 21 9.16V17.5a2.5 2.5 0 0 1-2.5 2.5h-13A2.5 2.5 0 0 1 3 17.5z\"/>"
            "<line x1=\"12\" y1=\"10.5\" x2=\"12\" y2=\"16.5\"/>"
            "<line x1=\"9\" y1=\"13.5\" x2=\"15\" y2=\"13.5\"/>",
            strokeHex);
    }
    if (name == "search") {
        return WrapSvg(
            "<circle cx=\"11\" cy=\"11\" r=\"7\"/>"
            "<line x1=\"20.5\" y1=\"20.5\" x2=\"16.1\" y2=\"16.1\"/>",
            strokeHex);
    }
    if (name == "copy") {
        return WrapSvg(
            "<rect x=\"9\" y=\"9\" width=\"11\" height=\"11\" rx=\"2.2\"/>"
            "<path d=\"M5 15H4.5A1.5 1.5 0 0 1 3 13.5v-9A1.5 1.5 0 0 1 4.5 3h9A1.5 1.5 0 0 1 15 4.5V5\"/>",
            strokeHex);
    }
    if (name == "refresh") {
        return WrapSvg(
            "<path d=\"M20 11a8 8 0 1 0 2 5.3\"/>"
            "<polyline points=\"20 4 20 11 13 11\"/>",
            strokeHex);
    }
    if (name == "trash") {
        return WrapSvg(
            "<polyline points=\"3.5 6 5.5 6 20.5 6\"/>"
            "<path d=\"M18.5 6v13a2 2 0 0 1-2 2h-9a2 2 0 0 1-2-2V6\"/>"
            "<path d=\"M8.5 6V4.5A1.5 1.5 0 0 1 10 3h4a1.5 1.5 0 0 1 1.5 1.5V6\"/>"
            "<line x1=\"10\" y1=\"10.5\" x2=\"10\" y2=\"16.5\"/>"
            "<line x1=\"14\" y1=\"10.5\" x2=\"14\" y2=\"16.5\"/>",
            strokeHex);
    }
    if (name == "sliders") {
        return WrapSvg(
            "<line x1=\"4\" y1=\"6\" x2=\"20\" y2=\"6\"/>"
            "<circle cx=\"9\" cy=\"6\" r=\"2\" fill=\"none\"/>"
            "<line x1=\"4\" y1=\"12\" x2=\"20\" y2=\"12\"/>"
            "<circle cx=\"15\" cy=\"12\" r=\"2\" fill=\"none\"/>"
            "<line x1=\"4\" y1=\"18\" x2=\"20\" y2=\"18\"/>"
            "<circle cx=\"11\" cy=\"18\" r=\"2\" fill=\"none\"/>",
            strokeHex);
    }
    if (name == "lock") {
        return WrapSvg(
            "<rect x=\"4\" y=\"10.5\" width=\"16\" height=\"10.5\" rx=\"2.5\"/>"
            "<path d=\"M8 10.5V7.5a4 4 0 0 1 8 0v3\"/>",
            strokeHex);
    }
    if (name == "info") {
        return WrapSvg(
            "<circle cx=\"12\" cy=\"12\" r=\"9\"/>"
            "<line x1=\"12\" y1=\"16\" x2=\"12\" y2=\"11.5\"/>"
            "<circle cx=\"12\" cy=\"8.2\" r=\"0.7\" fill=\"" + std::string(strokeHex) + "\"/>",
            strokeHex);
    }
    if (name == "layers") {
        return WrapSvg(
            "<polygon points=\"12 3 2.5 8 12 13 21.5 8 12 3\"/>"
            "<polyline points=\"2.5 12.5 12 17.5 21.5 12.5\"/>"
            "<polyline points=\"2.5 16.5 12 21.5 21.5 16.5\"/>",
            strokeHex);
    }
    if (name == "archive") {
        return WrapSvg(
            "<rect x=\"3\" y=\"4\" width=\"18\" height=\"5\" rx=\"1.5\"/>"
            "<path d=\"M5 9v9.5A1.5 1.5 0 0 0 6.5 20h11a1.5 1.5 0 0 0 1.5-1.5V9\"/>"
            "<line x1=\"10\" y1=\"13.5\" x2=\"14\" y2=\"13.5\"/>",
            strokeHex);
    }
    if (name == "edit") {
        return WrapSvg(
            "<path d=\"M12 20h9\"/>"
            "<path d=\"M16.5 3.5a2.12 2.12 0 1 1 3 3L7 19l-4 1 1-4Z\"/>",
            strokeHex);
    }
    if (name == "chevron-right") {
        return WrapSvg("<polyline points=\"9 6 15 12 9 18\"/>", strokeHex);
    }
    // Default: external-link / open
    return WrapSvg(
        "<path d=\"M14 4h6v6\"/>"
        "<line x1=\"10\" y1=\"14\" x2=\"20\" y2=\"4\"/>"
        "<path d=\"M18 13v5a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h5\"/>",
        strokeHex);
}

} // namespace novaui3::win32
