#pragma once

#include <string>
#include <string_view>

namespace novaui3::win32 {

// Returns a clean 24x24 SF-Symbols / Lucide style SVG string tinted with currentColor hex.
[[nodiscard]] std::string GetVectorIconSvg(std::string_view logicalName, std::string_view strokeHex);

// Registers or overrides a custom vector icon (SVG inner paths or full <svg> document).
void RegisterVectorIcon(std::string logicalName, std::string svgBody, bool isFullDocument = false);

} // namespace novaui3::win32
