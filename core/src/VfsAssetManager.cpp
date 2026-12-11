#include "NovaUI3/VfsAssetManager.h"
#include <cstring>
#include <fstream>

namespace novaui3 {

void VfsAssetManager::MountDirectory(std::string virtualPrefix, std::filesystem::path localDir) {
    m_dirMounts.push_back(DirMount{std::move(virtualPrefix), std::move(localDir)});
}

void VfsAssetManager::MountMemoryEntry(std::string virtualPath, std::vector<std::byte> data) {
    m_memoryEntries[std::move(virtualPath)] = std::move(data);
}

Result<std::size_t> VfsAssetManager::MountPakBytes(std::string_view pakName, const std::vector<std::byte>& pakBytes) {
    // Minimal PAK header validation: 4-byte magic "NPAK" + uint32 entryCount
    if (pakBytes.size() < 8u || std::memcmp(pakBytes.data(), "NPAK", 4u) != 0) {
        const auto err = NovaError::Make(
            ErrorCode::ParseSyntaxError, ErrorCategory::Resource,
            "Corrupted PAK archive header: " + std::string(pakName));
        DiagnosticsEngine::Instance().ReportError(err, false);
        return Result<std::size_t>::Err(err);
    }
    std::uint32_t entryCount = 0;
    std::memcpy(&entryCount, pakBytes.data() + 4u, sizeof(entryCount));
    return Result<std::size_t>::Ok(entryCount);
}

Result<std::vector<std::byte>> VfsAssetManager::ReadBytes(std::string_view virtualPath) const {
    const std::string key(virtualPath);
    if (auto it = m_memoryEntries.find(key); it != m_memoryEntries.end()) {
        return Result<std::vector<std::byte>>::Ok(it->second);
    }

    for (const auto& m : m_dirMounts) {
        if (key.starts_with(m.prefix)) {
            const std::string rel = key.substr(m.prefix.size());
            const auto fullPath   = m.rootDir / rel;
            std::ifstream ifs(fullPath, std::ios::binary | std::ios::ate);
            if (ifs.is_open()) {
                const auto size = ifs.tellg();
                ifs.seekg(0, std::ios::beg);
                std::vector<std::byte> buf(static_cast<std::size_t>(size));
                if (size > 0) {
                    ifs.read(reinterpret_cast<char*>(buf.data()), size);
                }
                return Result<std::vector<std::byte>>::Ok(std::move(buf));
            }
        }
    }

    return Result<std::vector<std::byte>>::Err(
        NovaError::Make(ErrorCode::FileNotFound, ErrorCategory::Resource, "VFS asset not found: " + key));
}

FallbackTextureRgba VfsAssetManager::BuiltinCheckerboard16x16() {
    FallbackTextureRgba tex{};
    tex.width      = 16;
    tex.height     = 16;
    tex.isFallback = true;
    tex.rgbaPixels.resize(16u * 16u * 4u);
    for (std::uint32_t y = 0; y < 16; ++y) {
        for (std::uint32_t x = 0; x < 16; ++x) {
            const bool magenta = (((x / 4u) + (y / 4u)) % 2u) == 0u;
            const std::size_t idx = (y * 16u + x) * 4u;
            tex.rgbaPixels[idx + 0] = magenta ? 220u : 32u;
            tex.rgbaPixels[idx + 1] = magenta ? 38u  : 32u;
            tex.rgbaPixels[idx + 2] = magenta ? 220u : 38u;
            tex.rgbaPixels[idx + 3] = 255u;
        }
    }
    return tex;
}

FallbackTextureRgba VfsAssetManager::LoadRgbaOrFallback(std::string_view virtualPath) const {
    auto res = ReadBytes(virtualPath);
    if (res.IsErr() || res.Value().size() < 4u) {
        NOVAUI_LOG_WARN(ErrorCategory::Resource, "Falling back to 16x16 checkerboard for missing/corrupt asset");
        return BuiltinCheckerboard16x16();
    }
    FallbackTextureRgba tex{};
    tex.width      = 1;
    tex.height     = 1;
    tex.isFallback = false;
    tex.rgbaPixels.resize(res.Value().size());
    std::memcpy(tex.rgbaPixels.data(), res.Value().data(), res.Value().size());
    return tex;
}

} // namespace novaui3
