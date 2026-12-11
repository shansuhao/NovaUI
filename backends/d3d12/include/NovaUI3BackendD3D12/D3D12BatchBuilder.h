#pragma once

#include <cstdint>
#include <vector>
#include "NovaUI3/FrameArena.h"
#include "NovaUI3BackendD3D12/D3D12BackendStub.h"

namespace novaui3::d3d12 {

enum class BatchPassKind : std::uint8_t {
    SdfRoundedRect = 0,
    ShadowInstance,
    GlyphQuad
};

struct D3D12InstanceData {
    Rect bounds{};
    float radius{0.0f};
    float borderWidth{0.0f};
    Color fill{};
    Color border{};
    float opacity{1.0f};
};

struct D3D12DrawBatch {
    BatchPassKind pass{BatchPassKind::SdfRoundedRect};
    Rect clipRect{};
    std::uint32_t instanceOffset{0};
    std::uint32_t instanceCount{0};
};

// ============================================================================
// D3D12BatchBuilder (PRD REQ-08: 200-Node HUD <= 15 DrawCalls + Separate Shadow Pass)
// ============================================================================
class D3D12BatchBuilder {
public:
    void BuildFromSnapshot(const RenderSnapshot& snapshot);

    [[nodiscard]] const std::vector<D3D12DrawBatch>& Batches() const noexcept { return m_batches; }
    [[nodiscard]] const std::vector<D3D12InstanceData>& Instances() const noexcept { return m_instances; }
    [[nodiscard]] std::size_t DrawCallCount() const noexcept { return m_batches.size(); }

private:
    void AppendInstance(BatchPassKind pass, const Rect& clip, const D3D12InstanceData& inst);

    std::vector<D3D12DrawBatch> m_batches;
    std::vector<D3D12InstanceData> m_instances;
};

} // namespace novaui3::d3d12
