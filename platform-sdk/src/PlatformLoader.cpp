#include "NovaPlatformSDK/PlatformLoader.h"

#include <cstring>
#include <vector>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <Windows.h>
#else
    #include <dlfcn.h>
#endif

namespace novaui3::platform {

PlatformLibrary::~PlatformLibrary() {
    Unload();
}

bool PlatformLibrary::Load(const std::string& dllPath) {
    Unload();
    if (dllPath.empty()) return false;

#if defined(_WIN32)
    HMODULE mod = ::LoadLibraryA(dllPath.c_str());
    if (!mod) return false;
    auto fn = reinterpret_cast<NovaPlatformGetVTableFn>(::GetProcAddress(mod, "NovaPlatform_GetVTable"));
    if (!fn) {
        ::FreeLibrary(mod);
        return false;
    }
    NovaPlatformVTable table{};
    if (fn(NOVA_PLATFORM_ABI_VERSION, &table) != 0 || table.abiVersion != NOVA_PLATFORM_ABI_VERSION) {
        ::FreeLibrary(mod);
        return false;
    }
    m_module = static_cast<void*>(mod);
    m_vtable = table;
    return true;
#else
    void* mod = ::dlopen(dllPath.c_str(), RTLD_NOW);
    if (!mod) return false;
    auto fn = reinterpret_cast<NovaPlatformGetVTableFn>(::dlsym(mod, "NovaPlatform_GetVTable"));
    if (!fn) {
        ::dlclose(mod);
        return false;
    }
    NovaPlatformVTable table{};
    if (fn(NOVA_PLATFORM_ABI_VERSION, &table) != 0 || table.abiVersion != NOVA_PLATFORM_ABI_VERSION) {
        ::dlclose(mod);
        return false;
    }
    m_module = mod;
    m_vtable = table;
    return true;
#endif
}

void PlatformLibrary::Unload() {
    if (m_module) {
#if defined(_WIN32)
        ::FreeLibrary(static_cast<HMODULE>(m_module));
#else
        ::dlclose(m_module);
#endif
        m_module = nullptr;
    }
    std::memset(&m_vtable, 0, sizeof(m_vtable));
}

NovaPlatformInfo PlatformLibrary::GetInfo() const {
    NovaPlatformInfo info{};
    if (IsLoaded() && m_vtable.getInfo) {
        m_vtable.getInfo(&info);
    }
    return info;
}

bool PlatformLibrary::HasCapability(NovaPlatformCapBits cap) const {
    return (GetInfo().capabilities & static_cast<uint32_t>(cap)) != 0u;
}

double PlatformLibrary::MonotonicTimeMs() const {
    return (IsLoaded() && m_vtable.getMonotonicTimeMs) ? m_vtable.getMonotonicTimeMs() : 0.0;
}

float PlatformLibrary::PrimaryDpiScale() const {
    return (IsLoaded() && m_vtable.getPrimaryDpiScale) ? m_vtable.getPrimaryDpiScale() : 1.0f;
}

bool PlatformLibrary::IsSystemDarkTheme() const {
    return (IsLoaded() && m_vtable.isSystemDarkTheme) ? (m_vtable.isSystemDarkTheme() != 0) : true;
}

NovaPlatformRect PlatformLibrary::PrimaryWorkArea() const {
    NovaPlatformRect rc{};
    if (IsLoaded() && m_vtable.getPrimaryWorkArea) {
        m_vtable.getPrimaryWorkArea(&rc);
    }
    return rc;
}

std::string PlatformLibrary::GetClipboardText() const {
    if (!IsLoaded() || !m_vtable.getClipboardUtf8) return {};
    const int32_t required = m_vtable.getClipboardUtf8(nullptr, 0);
    if (required <= 0) return {};
    std::vector<char> buf(static_cast<size_t>(required) + 1u, '\0');
    const int32_t written = m_vtable.getClipboardUtf8(buf.data(), static_cast<uint32_t>(buf.size()));
    if (written <= 0) return {};
    return std::string(buf.data(), static_cast<size_t>(written));
}

bool PlatformLibrary::SetClipboardText(const std::string& utf8Text) const {
    if (!IsLoaded() || !m_vtable.setClipboardUtf8) return false;
    return m_vtable.setClipboardUtf8(utf8Text.c_str()) != 0;
}

} // namespace novaui3::platform
