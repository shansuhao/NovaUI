#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include "NovaUI3/Primitives.h"

namespace novaui3 {

enum class CursorShape : std::uint8_t {
    Arrow = 0,
    Hand,
    IBeam,
    ResizeNS,
    ResizeEW,
    ResizeNWSE,
    ResizeNESW,
    NotAllowed
};

struct SystemPreferences {
    bool darkTheme{true};
    bool reducedMotion{false};
    float primaryDpiScale{1.0f};
};

// ============================================================================
// IPlatformServices (PAL — Platform Abstraction Layer, ZERO <Windows.h>)
// ============================================================================
class IPlatformServices {
public:
    static constexpr std::size_t kDefaultMaxClipboardBytes = 64u * 1024u; // 64KB safety cap (PRD Boundary #2)

    virtual ~IPlatformServices() = default;

    // Reads UTF-8 clipboard text; truncates safely at maxBytes & replaces invalid UTF-8
    [[nodiscard]] virtual std::string GetClipboardUtf8(std::size_t maxBytes = kDefaultMaxClipboardBytes) = 0;
    virtual bool SetClipboardUtf8(std::string_view utf8) = 0;

    virtual void SetCursor(CursorShape shape) = 0;
    [[nodiscard]] virtual SystemPreferences QuerySystemPreferences() = 0;

    // Per-Monitor heterogeneous DPI query (100% / 125% / 150% / 200%)
    [[nodiscard]] virtual ViewportMetrics QueryViewportMetricsForPoint(int screenX, int screenY) = 0;
};

// Safely truncates a UTF-8 string to <= maxBytes without splitting a multi-byte code point
[[nodiscard]] inline std::string TruncateUtf8Safe(std::string_view input, std::size_t maxBytes) {
    if (input.size() <= maxBytes) return std::string(input);
    std::size_t cut = maxBytes;
    // Step back over UTF-8 continuation bytes (10xxxxxx)
    while (cut > 0 && (static_cast<std::uint8_t>(input[cut]) & 0xC0u) == 0x80u) {
        --cut;
    }
    return std::string(input.substr(0, cut));
}

} // namespace novaui3
