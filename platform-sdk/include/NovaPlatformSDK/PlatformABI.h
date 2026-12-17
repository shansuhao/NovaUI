#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// NovaPlatformSDK — Pure C ABI Layer (Win32 DLL -> SDK -> Framework Boundary)
// Zero <Windows.h>, zero COM, zero STL types across the binary DLL boundary.
// ============================================================================

#define NOVA_PLATFORM_ABI_VERSION 0x00030200u

#if defined(_WIN32)
    #if defined(NOVA_PLATFORM_DLL_BUILD)
        #define NOVA_PLATFORM_API __declspec(dllexport)
    #else
        #define NOVA_PLATFORM_API __declspec(dllimport)
    #endif
#else
    #define NOVA_PLATFORM_API __attribute__((visibility("default")))
#endif

typedef enum NovaPlatformCapBits : uint32_t {
    NOVA_CAP_NONE          = 0u,
    NOVA_CAP_D2D_GPU       = 1u << 0,
    NOVA_CAP_HIGH_DPI      = 1u << 1,
    NOVA_CAP_MICA_BACKDROP = 1u << 2,
    NOVA_CAP_SYSTEM_TRAY   = 1u << 3,
    NOVA_CAP_GLOBAL_HOTKEY = 1u << 4,
    NOVA_CAP_UIA_A11Y      = 1u << 5,
    NOVA_CAP_FILE_DROP     = 1u << 6,
    NOVA_CAP_CLIPBOARD     = 1u << 7
} NovaPlatformCapBits;

typedef struct NovaPlatformRect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} NovaPlatformRect;

typedef struct NovaPlatformInfo {
    uint32_t abiVersion;
    uint32_t capabilities;
    char backendName[64];
    char osName[64];
} NovaPlatformInfo;

// Pure C function-pointer dispatch table exported by NovaPlatformWin32.dll
typedef struct NovaPlatformVTable {
    uint32_t abiVersion;
    uint32_t structSize;

    int  (*getInfo)(NovaPlatformInfo* outInfo);
    double (*getMonotonicTimeMs)(void);
    float (*getPrimaryDpiScale)(void);
    int  (*isSystemDarkTheme)(void);
    int  (*getPrimaryWorkArea)(NovaPlatformRect* outRect);

    // UTF-8 clipboard APIs (returns bytes written/required, -1 on error)
    int32_t (*getClipboardUtf8)(char* outBuf, uint32_t bufCapacity);
    int     (*setClipboardUtf8)(const char* utf8Text);
} NovaPlatformVTable;

typedef int (*NovaPlatformGetVTableFn)(uint32_t expectedAbiVersion, NovaPlatformVTable* outTable);

#if defined(NOVA_PLATFORM_DLL_BUILD)
NOVA_PLATFORM_API int NovaPlatform_GetVTable(uint32_t expectedAbiVersion, NovaPlatformVTable* outTable);
#endif

#ifdef __cplusplus
}
#endif
