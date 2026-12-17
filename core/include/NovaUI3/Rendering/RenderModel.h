#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "NovaUI3/RenderBackend.h"

namespace novaui3::rendering {

enum class RenderDomain : std::uint8_t {
    Desktop = 0,
    Embedded,
    Game,
    MobileAndroid,
    CrossPlatform
};

// 16 Commercial Cross-Platform Rendering Models
enum class RenderModelId : std::uint8_t {
    RetainedDirtyRect = 0,          // 01. Desktop: WPF/WinUI3/NovaUI default retained + dirty rect
    LayerTreeCompositor,            // 02. Desktop Shell: DirectComposition / CoreAnimation Mica/Acrylic
    MultiWindowVirtualCompositor,   // 03. Desktop IDE: multi-window shared context + virtual surface
    RetainedSubtreeLayerCache,      // 04. Desktop High-Freq: static subtree offscreen bitmap bake
    ImmediateModeBatching,          // 05. Game Tools: ImGui-style per-frame vertex batching
    GpuSdfVectorAndMsdfText,        // 06. Game HUD: GPU SDF vector + MSDF infinite-scale text
    DiegeticWorldSpace3D,           // 07. Game/XR: 3D world-space quad projection + raycast hit
    HybridComputeShaderVfx,         // 08. Game/Creative: UI command stream + compute/shader VFX
    SoftwareDoubleBuffer,           // 09. Embedded HMI: zero-GPU CPU double-buffer rasterizer
    PartialScanlineBuffer,          // 10. Embedded MCU: 1/10-RAM partial scanline flush (OLED/Watch)
    Hardware2DBlitterOverlay,       // 11. Embedded Auto: DMA2D / PXP / DRM hardware 2D planes
    TileBasedDisplayList,           // 12. Mobile/Cross: Flutter Impeller-style tile DisplayList
    AndroidRenderThreadHwui,        // 13. Android: UI thread DisplayList + async RenderThread SkiaVK
    ZeroCopyVideoOverlay,           // 14. Multimedia: 60fps RGBA/NV12 external texture + UI overlay
    HeadlessDeterministicSnapshot,  // 15. CI/Server: deterministic headless snapshot / Golden PNG
    RemoteThinClientStream          // 16. Cloud/Web: delta DisplayList network streaming
};

struct RenderModelProfile {
    RenderModelId id{RenderModelId::RetainedDirtyRect};
    std::string name;
    RenderDomain domain{RenderDomain::Desktop};
    std::string referenceEngines;
    int targetFps{60};
    bool supportsIdleZeroFps{true};
    bool requiresGpu{true};
    bool supportsDirtyRect{true};
    bool supportsExternalVideoTexture{false};
    std::uint32_t estimatedRamKb{16384};
};

// Pluggable Strategy Interface for Executing a Rendering Model
class IRenderModelStrategy {
public:
    virtual ~IRenderModelStrategy() = default;
    [[nodiscard]] virtual RenderModelId ModelId() const noexcept = 0;
    virtual bool ExecuteFrame(
        IRenderBackend& backend,
        const RenderCommandList& commands,
        float widthDip,
        float heightDip,
        float dpiScale) = 0;
};

class RenderModelRegistry final {
public:
    static RenderModelRegistry& Instance();

    [[nodiscard]] const RenderModelProfile* Find(RenderModelId id) const noexcept;
    [[nodiscard]] const RenderModelProfile& RecommendFor(RenderDomain domain) const noexcept;
    [[nodiscard]] std::vector<RenderModelProfile> ListByDomain(RenderDomain domain) const;
    [[nodiscard]] std::vector<RenderModelProfile> ListAll() const;
    [[nodiscard]] std::size_t ModelCount() const noexcept { return m_profiles.size(); }

    void RegisterStrategy(RenderModelId id, std::shared_ptr<IRenderModelStrategy> strategy);
    [[nodiscard]] std::shared_ptr<IRenderModelStrategy> FindStrategy(RenderModelId id) const;

private:
    RenderModelRegistry();
    void SeedBuiltInModels();

    std::unordered_map<RenderModelId, RenderModelProfile> m_profiles;
    std::unordered_map<RenderModelId, std::shared_ptr<IRenderModelStrategy>> m_strategies;
};

} // namespace novaui3::rendering
