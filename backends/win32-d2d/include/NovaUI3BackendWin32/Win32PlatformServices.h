#pragma once

#include "NovaUI3/PlatformServices.h"

namespace novaui3::win32 {

class Win32PlatformServices final : public IPlatformServices {
public:
    [[nodiscard]] std::string GetClipboardUtf8(std::size_t maxBytes = kDefaultMaxClipboardBytes) override;
    bool SetClipboardUtf8(std::string_view utf8) override;
    void SetCursor(CursorShape shape) override;
    [[nodiscard]] SystemPreferences QuerySystemPreferences() override;
    [[nodiscard]] ViewportMetrics QueryViewportMetricsForPoint(int screenX, int screenY) override;
};

} // namespace novaui3::win32
