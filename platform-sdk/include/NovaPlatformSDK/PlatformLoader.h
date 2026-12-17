#pragma once

#include "NovaPlatformSDK/PlatformABI.h"

#include <string>

namespace novaui3::platform {

// Safe C++ wrapper over dynamically loaded NovaPlatformWin32.dll (zero OS headers exposed).
class PlatformLibrary {
public:
    PlatformLibrary() = default;
    ~PlatformLibrary();

    PlatformLibrary(const PlatformLibrary&) = delete;
    PlatformLibrary& operator=(const PlatformLibrary&) = delete;

    // Loads the platform DLL (e.g. "NovaPlatformWin32.dll") and verifies NOVA_PLATFORM_ABI_VERSION.
    bool Load(const std::string& dllPath = "NovaPlatformWin32.dll");
    void Unload();

    [[nodiscard]] bool IsLoaded() const noexcept { return m_module != nullptr && m_vtable.abiVersion == NOVA_PLATFORM_ABI_VERSION; }
    [[nodiscard]] const NovaPlatformVTable& VTable() const noexcept { return m_vtable; }

    [[nodiscard]] NovaPlatformInfo GetInfo() const;
    [[nodiscard]] bool HasCapability(NovaPlatformCapBits cap) const;
    [[nodiscard]] double MonotonicTimeMs() const;
    [[nodiscard]] float PrimaryDpiScale() const;
    [[nodiscard]] bool IsSystemDarkTheme() const;
    [[nodiscard]] NovaPlatformRect PrimaryWorkArea() const;

    [[nodiscard]] std::string GetClipboardText() const;
    bool SetClipboardText(const std::string& utf8Text) const;

private:
    void* m_module{nullptr};
    NovaPlatformVTable m_vtable{};
};

} // namespace novaui3::platform
