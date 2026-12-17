#pragma once

#include <Windows.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include "NovaUI3/Widgets/System/GlobalHotkey.h"

namespace novaui3::win32 {

// Real Win32 Shell_NotifyIconW System Tray Host
class Win32TrayHost final {
public:
    static constexpr UINT kTrayCallbackMsg = WM_APP + 0x41;

    ~Win32TrayHost() { Remove(); }

    bool Add(HWND owner, UINT iconId, const std::wstring& tooltip);
    void UpdateTooltip(const std::wstring& tooltip);
    void Remove();
    [[nodiscard]] bool IsActive() const noexcept { return m_active; }

private:
    NOTIFYICONDATAW m_nid{};
    bool m_active{false};
};

// Real Win32 RegisterHotKey / UnregisterHotKey Host
class Win32HotkeyHost final {
public:
    ~Win32HotkeyHost() { UnregisterAll(); }

    bool Register(HWND owner, int hotkeyId, const HotkeySpec& spec);
    void Unregister(int hotkeyId);
    void UnregisterAll();

private:
    HWND m_owner{nullptr};
    std::vector<int> m_registeredIds;
};

} // namespace novaui3::win32
