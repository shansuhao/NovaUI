#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "NovaUI3/Diagnostics.h"

namespace novaui3 {

struct FallbackTextureRgba {
    std::uint32_t width{16};
    std::uint32_t height{16};
    bool isFallback{false};
    std::vector<std::uint8_t> rgbaPixels;
};

// ============================================================================
// VfsAssetManager (PRD REQ-09: Local Dir + PAK Mount + Corrupt Fallback)
// ============================================================================
class VfsAssetManager {
public:
    void MountDirectory(std::string virtualPrefix, std::filesystem::path localDir);
    void MountMemoryEntry(std::string virtualPath, std::vector<std::byte> data);

    // Mounts a simple PAK archive; returns Err on corrupted magic header without crashing
    Result<std::size_t> MountPakBytes(std::string_view pakName, const std::vector<std::byte>& pakBytes);

    [[nodiscard]] Result<std::vector<std::byte>> ReadBytes(std::string_view virtualPath) const;

    // Guaranteed non-null fallback: returns built-in 16x16 checkerboard RGBA texture if missing/corrupt
    [[nodiscard]] FallbackTextureRgba LoadRgbaOrFallback(std::string_view virtualPath) const;

    [[nodiscard]] static FallbackTextureRgba BuiltinCheckerboard16x16();

private:
    struct DirMount {
        std::string prefix;
        std::filesystem::path rootDir;
    };
    std::vector<DirMount> m_dirMounts;
    std::unordered_map<std::string, std::vector<std::byte>> m_memoryEntries;
};

} // namespace novaui3
