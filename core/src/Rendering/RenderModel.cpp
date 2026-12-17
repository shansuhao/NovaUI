#include "NovaUI3/Rendering/RenderModel.h"

namespace novaui3::rendering {

RenderModelRegistry& RenderModelRegistry::Instance() {
    static RenderModelRegistry s_instance;
    return s_instance;
}

RenderModelRegistry::RenderModelRegistry() {
    SeedBuiltInModels();
}

void RenderModelRegistry::SeedBuiltInModels() {
    const RenderModelProfile kBuiltIns[] = {
        {RenderModelId::RetainedDirtyRect, "RetainedDirtyRect", RenderDomain::Desktop, "WPF / WinUI3 / NovaUI", 60, true, true, true, true, 16384},
        {RenderModelId::LayerTreeCompositor, "LayerTreeCompositor", RenderDomain::Desktop, "DirectComposition / CoreAnimation", 120, true, true, true, true, 24576},
        {RenderModelId::MultiWindowVirtualCompositor, "MultiWindowVirtualCompositor", RenderDomain::Desktop, "VS / JetBrains / Wayland", 60, true, true, true, false, 32768},
        {RenderModelId::RetainedSubtreeLayerCache, "RetainedSubtreeLayerCache", RenderDomain::Desktop, "Chromium cc / Skia Layer", 120, true, true, true, false, 40960},
        {RenderModelId::ImmediateModeBatching, "ImmediateModeBatching", RenderDomain::Game, "Dear ImGui / Nuklear", 144, false, true, false, false, 8192},
        {RenderModelId::GpuSdfVectorAndMsdfText, "GpuSdfVectorAndMsdfText", RenderDomain::Game, "Unreal Slate / Valve MSDF", 144, false, true, false, false, 16384},
        {RenderModelId::DiegeticWorldSpace3D, "DiegeticWorldSpace3D", RenderDomain::Game, "Unreal UMG 3D / visionOS", 90, false, true, false, true, 49152},
        {RenderModelId::HybridComputeShaderVfx, "HybridComputeShaderVfx", RenderDomain::Game, "Unity UI Toolkit Shader VFX", 120, false, true, false, true, 32768},
        {RenderModelId::SoftwareDoubleBuffer, "SoftwareDoubleBuffer", RenderDomain::Embedded, "LVGL / TouchGFX / Qt LinuxFB", 30, true, false, true, false, 2048},
        {RenderModelId::PartialScanlineBuffer, "PartialScanlineBuffer", RenderDomain::Embedded, "LVGL Partial / Embedded Wizard", 30, true, false, true, false, 128},
        {RenderModelId::Hardware2DBlitterOverlay, "Hardware2DBlitterOverlay", RenderDomain::Embedded, "STM32 DMA2D / NXP PXP / DRM", 60, true, false, true, true, 4096},
        {RenderModelId::TileBasedDisplayList, "TileBasedDisplayList", RenderDomain::MobileAndroid, "Flutter Impeller / Metal TBDR", 120, true, true, true, true, 24576},
        {RenderModelId::AndroidRenderThreadHwui, "AndroidRenderThreadHwui", RenderDomain::MobileAndroid, "Android HWUI / Jetpack Compose", 120, true, true, true, true, 28672},
        {RenderModelId::ZeroCopyVideoOverlay, "ZeroCopyVideoOverlay", RenderDomain::CrossPlatform, "mpv / DXGI / MediaCodec", 60, false, true, true, true, 32768},
        {RenderModelId::HeadlessDeterministicSnapshot, "HeadlessDeterministicSnapshot", RenderDomain::CrossPlatform, "NovaUI Headless / Flutter Golden", 60, true, false, false, false, 4096},
        {RenderModelId::RemoteThinClientStream, "RemoteThinClientStream", RenderDomain::CrossPlatform, "WASM Canvas / Scrcpy / Cloud HMI", 60, true, false, true, true, 8192},
    };
    for (const auto& p : kBuiltIns) {
        m_profiles[p.id] = p;
    }
}

const RenderModelProfile* RenderModelRegistry::Find(RenderModelId id) const noexcept {
    if (auto it = m_profiles.find(id); it != m_profiles.end()) return &it->second;
    return nullptr;
}

const RenderModelProfile& RenderModelRegistry::RecommendFor(RenderDomain domain) const noexcept {
    switch (domain) {
        case RenderDomain::Desktop: return m_profiles.at(RenderModelId::RetainedDirtyRect);
        case RenderDomain::Embedded: return m_profiles.at(RenderModelId::PartialScanlineBuffer);
        case RenderDomain::Game: return m_profiles.at(RenderModelId::GpuSdfVectorAndMsdfText);
        case RenderDomain::MobileAndroid: return m_profiles.at(RenderModelId::AndroidRenderThreadHwui);
        case RenderDomain::CrossPlatform: return m_profiles.at(RenderModelId::TileBasedDisplayList);
    }
    return m_profiles.at(RenderModelId::RetainedDirtyRect);
}

std::vector<RenderModelProfile> RenderModelRegistry::ListByDomain(RenderDomain domain) const {
    std::vector<RenderModelProfile> out;
    for (const auto& [id, p] : m_profiles) {
        if (p.domain == domain) out.push_back(p);
    }
    return out;
}

std::vector<RenderModelProfile> RenderModelRegistry::ListAll() const {
    std::vector<RenderModelProfile> out;
    out.reserve(m_profiles.size());
    for (const auto& [id, p] : m_profiles) out.push_back(p);
    return out;
}

void RenderModelRegistry::RegisterStrategy(RenderModelId id, std::shared_ptr<IRenderModelStrategy> strategy) {
    if (strategy) m_strategies[id] = std::move(strategy);
}

std::shared_ptr<IRenderModelStrategy> RenderModelRegistry::FindStrategy(RenderModelId id) const {
    if (auto it = m_strategies.find(id); it != m_strategies.end()) return it->second;
    return nullptr;
}

} // namespace novaui3::rendering
