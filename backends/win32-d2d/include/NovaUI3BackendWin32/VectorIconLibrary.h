#pragma once

#include <string>
#include <string_view>

namespace novaui3::win32 {

[[nodiscard]] std::string GetVectorIconSvg(std::string_view logicalName, std::string_view strokeHex);

} // namespace novaui3::win32
