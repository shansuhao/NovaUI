#include "NovaUI3/PlatformWindow.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3BackendWin32/Win32SystemHosts.h"
#include "NovaUI3BackendWin32/Win32WindowHost.h"

namespace novaui3 {

namespace {

// Private Win32 adapter hidden behind IPlatformWindow — external apps NEVER see Win32/HWND/D2D!
class Win32PlatformWindowAdapter final : public IPlatformWindow {
public:
    bool Create(const WindowDesc& desc, UIDocument* doc) override {
        m_doc = doc;
        win32::Win32WindowOptions opts;
        opts.title = Utf8ToWide(desc.title);
        opts.widthDip = desc.widthDip;
        opts.heightDip = desc.heightDip;
        opts.frameless = desc.frameless;
        opts.micaBackdrop = desc.micaBackdrop;
        opts.resizable = desc.resizable;
        opts.acceptFileDrop = desc.acceptFileDrop;
        opts.captionHeightDip = desc.captionHeightDip;
        return m_host.Create(opts, doc);
    }

    void Show() override { m_host.Show(SW_SHOW); }
    void Close() override { m_host.Close(); }
    void RequestRender() override { m_host.RequestRender(); }
    int Run(const std::function<bool(float dt)>& onTick) override { return m_host.RunMessageLoop(onTick); }

    float DpiScale() const noexcept override { return m_host.DpiScale(); }
    IRenderBackend& Backend() noexcept override { return m_host.Backend(); }

    bool CaptureToPng(
        const std::filesystem::path& outputPath,
        float widthDip,
        float heightDip,
        float dpiScale,
        bool isDarkBackdrop) override {
        if (!m_doc) return false;
        m_host.Backend().InitializeCore();
        m_doc->Layout(widthDip, heightDip, &m_host.Backend());
        RenderCommandList list;
        m_doc->Paint(list);
        return m_host.Backend().CaptureToPng(list, widthDip, heightDip, dpiScale, outputPath, true, isDarkBackdrop);
    }

    bool AddTrayIcon(unsigned int iconId, const std::string& tooltip) override {
        return m_tray.Add(m_host.Hwnd(), iconId, Utf8ToWide(tooltip));
    }

    void RemoveTrayIcon() override { m_tray.Remove(); }

    bool RegisterGlobalHotkey(int hotkeyId, const HotkeySpec& spec) override {
        return m_hotkeys.Register(m_host.Hwnd(), hotkeyId, spec);
    }

    void UnregisterAllHotkeys() override { m_hotkeys.UnregisterAll(); }

    Delegate<const std::vector<std::string>&>& OnFilesDropped() noexcept override { return m_host.OnFilesDropped(); }
    Delegate<int>& OnHotkeyPressed() noexcept override { return m_host.OnHotkeyPressed(); }

private:
    UIDocument* m_doc{nullptr};
    win32::Win32WindowHost m_host;
    win32::Win32TrayHost m_tray;
    win32::Win32HotkeyHost m_hotkeys;
};

} // namespace

std::unique_ptr<IPlatformWindow> CreatePlatformWindow() {
    return std::make_unique<Win32PlatformWindowAdapter>();
}

} // namespace novaui3
