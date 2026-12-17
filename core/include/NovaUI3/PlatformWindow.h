#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Document.h"
#include "NovaUI3/RenderBackend.h"
#include "NovaUI3/Widgets/System/GlobalHotkey.h"

namespace novaui3 {

// ============================================================================
// Platform-Agnostic Window & OS Integration Facade (ZERO <Windows.h> / HWND!)
// External applications MUST ONLY include this header — never platform backends.
// ============================================================================
struct WindowDesc {
    std::string title{"NovaUI Application"};
    int widthDip{1080};
    int heightDip{720};
    bool frameless{false};
    bool micaBackdrop{true};
    bool resizable{true};
    bool acceptFileDrop{true};
    float captionHeightDip{36.0f};
};

class IPlatformWindow {
public:
    virtual ~IPlatformWindow() = default;

    virtual bool Create(const WindowDesc& desc, UIDocument* doc) = 0;
    virtual void Show() = 0;
    virtual void Close() = 0;
    virtual void RequestRender() = 0;
    virtual int Run(const std::function<bool(float dt)>& onTick = nullptr) = 0;

    [[nodiscard]] virtual float DpiScale() const noexcept = 0;
    [[nodiscard]] virtual IRenderBackend& Backend() noexcept = 0;

    // Headless / offscreen PNG snapshot for automated visual QA
    virtual bool CaptureToPng(
        const std::filesystem::path& outputPath,
        float widthDip,
        float heightDip,
        float dpiScale = 1.0f,
        bool isDarkBackdrop = true) = 0;

    // Platform OS integrations (no HWND exposed)
    virtual bool AddTrayIcon(unsigned int iconId, const std::string& tooltip) = 0;
    virtual void RemoveTrayIcon() = 0;
    virtual bool RegisterGlobalHotkey(int hotkeyId, const HotkeySpec& spec) = 0;
    virtual void UnregisterAllHotkeys() = 0;

    virtual Delegate<const std::vector<std::string>&>& OnFilesDropped() noexcept = 0;
    virtual Delegate<int>& OnHotkeyPressed() noexcept = 0;
};

// Implemented by the linked runtime backend (Win32D2D, future macOS/Linux/SDL)
[[nodiscard]] std::unique_ptr<IPlatformWindow> CreatePlatformWindow();

} // namespace novaui3
