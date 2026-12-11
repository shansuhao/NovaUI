#include "NovaUI3BackendD3D12/D3D12BatchBuilder.h"
#include <cmath>

namespace novaui3::d3d12 {

namespace {
[[nodiscard]] bool RectEqual(const Rect& a, const Rect& b) noexcept {
    return std::fabs(a.x - b.x) < 0.01f && std::fabs(a.y - b.y) < 0.01f
        && std::fabs(a.w - b.w) < 0.01f && std::fabs(a.h - b.h) < 0.01f;
}
} // namespace

void D3D12BatchBuilder::AppendInstance(BatchPassKind pass, const Rect& clip, const D3D12InstanceData& inst) {
    const auto idx = static_cast<std::uint32_t>(m_instances.size());
    m_instances.push_back(inst);

    if (!m_batches.empty()) {
        auto& last = m_batches.back();
        if (last.pass == pass && RectEqual(last.clipRect, clip)) {
            ++last.instanceCount;
            return;
        }
    }

    m_batches.push_back(D3D12DrawBatch{pass, clip, idx, 1u});
}

void D3D12BatchBuilder::BuildFromSnapshot(const RenderSnapshot& snapshot) {
    m_batches.clear();
    m_instances.clear();

    const Rect fullClip{0.0f, 0.0f, snapshot.Metrics().logicalWidth, snapshot.Metrics().logicalHeight};
    std::vector<Rect> clipStack{fullClip};
    float currentOpacity = 1.0f;

    // Two-tier coalescing: collect contiguous commands by pass kind to minimize DrawCalls
    snapshot.ForEach([&](const SnapshotCmd& c) {
        if (c.kind == SnapshotCmdKind::PushClip) {
            clipStack.push_back(c.rect);
        } else if (c.kind == SnapshotCmdKind::PopClip) {
            if (clipStack.size() > 1u) clipStack.pop_back();
        } else if (c.kind == SnapshotCmdKind::PushTransform) {
            currentOpacity = c.opacity;
        } else if (c.kind == SnapshotCmdKind::PopTransform) {
            currentOpacity = 1.0f;
        } else if (c.kind == SnapshotCmdKind::Shadow) {
            D3D12InstanceData inst{};
            inst.bounds  = c.rect;
            inst.radius  = c.radius;
            inst.fill    = c.fill;
            inst.opacity = currentOpacity;
            AppendInstance(BatchPassKind::ShadowInstance, clipStack.back(), inst);
        } else if (c.kind == SnapshotCmdKind::RoundedRect) {
            D3D12InstanceData inst{};
            inst.bounds      = c.rect;
            inst.radius      = c.radius;
            inst.borderWidth = c.borderWidth;
            inst.fill        = c.fill;
            inst.border      = c.borderColor;
            inst.opacity     = currentOpacity;
            AppendInstance(BatchPassKind::SdfRoundedRect, clipStack.back(), inst);
        } else if (c.kind == SnapshotCmdKind::TextUtf8) {
            D3D12InstanceData inst{};
            inst.bounds  = c.rect;
            inst.fill    = c.textColor;
            inst.opacity = currentOpacity;
            AppendInstance(BatchPassKind::GlyphQuad, clipStack.back(), inst);
        }
    });
}

} // namespace novaui3::d3d12
