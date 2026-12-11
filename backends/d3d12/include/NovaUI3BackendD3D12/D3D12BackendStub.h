#pragma once

#include <cstdint>
#include "NovaUI3/FrameArena.h"
#include "NovaUI3/Primitives.h"

namespace novaui3 {

// v0.6.0 Interface Scaffold for v0.9.0 Direct3D 12 Game Render Backend
// Guarantees host engines (e.g. D3D12Learn) inject SRV DescriptorHeap slices without owning Device/SwapChain.
struct D3D12BackendConfig {
    std::uint32_t maxFramesInFlight{3};
    std::uint32_t glyphAtlasSizePx{2048}; // 2048x2048 R8 single-channel = 4MB VRAM (Shelf/Row + Epoch Reset)
};

class ID3D12SnapshotRenderer {
public:
    virtual ~ID3D12SnapshotRenderer() = default;
    virtual bool Initialize(const D3D12BackendConfig& cfg) = 0;
    virtual bool SubmitSnapshot(const RenderSnapshot& snapshot) = 0;
    virtual void NotifyGpuFenceCompleted(std::uint64_t completedFrame) = 0;
};

} // namespace novaui3
