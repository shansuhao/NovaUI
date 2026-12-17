#include "NovaUI3BackendWin32/Win32SystemHosts.h"
#include <algorithm>
#include <cwchar>

namespace novaui3::win32 {

bool Win32TrayHost::Add(HWND owner, UINT iconId, const std::wstring& tooltip) {
    if (!owner) return false;
    Remove();
    m_nid = {};
    m_nid.cbSize = sizeof(m_nid);
    m_nid.hWnd = owner;
    m_nid.uID = iconId;
    m_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    m_nid.uCallbackMessage = kTrayCallbackMsg;
    m_nid.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wcsncpy_s(m_nid.szTip, tooltip.c_str(), _TRUNCATE);
    m_active = (Shell_NotifyIconW(NIM_ADD, &m_nid) != FALSE);
    return m_active;
}

void Win32TrayHost::UpdateTooltip(const std::wstring& tooltip) {
    if (!m_active) return;
    wcsncpy_s(m_nid.szTip, tooltip.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &m_nid);
}

void Win32TrayHost::Remove() {
    if (!m_active) return;
    Shell_NotifyIconW(NIM_DELETE, &m_nid);
    m_active = false;
}

bool Win32HotkeyHost::Register(HWND owner, int hotkeyId, const HotkeySpec& spec) {
    if (!owner || spec.key.empty()) return false;
    m_owner = owner;
    UINT mods = 0;
    if (spec.ctrl) mods |= MOD_CONTROL;
    if (spec.alt) mods |= MOD_ALT;
    if (spec.shift) mods |= MOD_SHIFT;
    if (spec.win) mods |= MOD_WIN;

    UINT vk = 0;
    if (spec.key == "space") vk = VK_SPACE;
    else if (spec.key == "escape" || spec.key == "esc") vk = VK_ESCAPE;
    else if (spec.key.size() == 1) vk = static_cast<UINT>(std::toupper(static_cast<unsigned char>(spec.key[0])));
    if (vk == 0) return false;

    if (!RegisterHotKey(owner, hotkeyId, mods, vk)) return false;
    m_registeredIds.push_back(hotkeyId);
    return true;
}

void Win32HotkeyHost::Unregister(int hotkeyId) {
    if (!m_owner) return;
    UnregisterHotKey(m_owner, hotkeyId);
    m_registeredIds.erase(std::remove(m_registeredIds.begin(), m_registeredIds.end(), hotkeyId), m_registeredIds.end());
}

void Win32HotkeyHost::UnregisterAll() {
    if (!m_owner) return;
    for (int id : m_registeredIds) UnregisterHotKey(m_owner, id);
    m_registeredIds.clear();
}

} // namespace novaui3::win32
