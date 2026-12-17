#include "NovaUI3/Rendering/RenderModelStrategies.h"

namespace novaui3::rendering {

bool RetainedDirtyRectStrategy::ExecuteFrame(
    IRenderBackend& backend,
    const RenderCommandList& commands,
    float widthDip,
    float heightDip,
    float dpiScale) {
    const size_t cmdCount = commands.Commands().size();
    if (!m_forceNextFrame && !m_hasDirty && cmdCount == m_lastCmdCount) {
        ++m_stats.framesSkippedIdle;
        return true;
    }

    if (m_hasDirty) {
        backend.SetDirtyRect(m_dirtyRect);
    } else {
        backend.SetDirtyRect(std::nullopt);
    }

    const bool ok = backend.RenderFrame(commands, widthDip, heightDip, dpiScale);

    m_lastCmdCount = cmdCount;
    m_hasDirty = false;
    m_forceNextFrame = false;
    ++m_stats.framesSubmitted;
    ++m_stats.passesExecuted;
    m_stats.lastCommandCount = cmdCount;
    return ok;
}

bool ImmediateModeBatchStrategy::ExecuteFrame(
    IRenderBackend& backend,
    const RenderCommandList& commands,
    float widthDip,
    float heightDip,
    float dpiScale) {
    backend.SetDirtyRect(std::nullopt);
    const bool ok = backend.RenderFrame(commands, widthDip, heightDip, dpiScale);

    ++m_stats.framesSubmitted;
    ++m_stats.passesExecuted;
    m_stats.lastCommandCount = commands.Commands().size();
    return ok;
}

bool PartialScanlineTileStrategy::ExecuteFrame(
    IRenderBackend& backend,
    const RenderCommandList& commands,
    float widthDip,
    float heightDip,
    float dpiScale) {
    bool allOk = true;
    const float bandH = heightDip / static_cast<float>(m_bandCount);
    for (int i = 0; i < m_bandCount; ++i) {
        const float y = bandH * static_cast<float>(i);
        backend.SetDirtyRect(Rect{0.0f, y, widthDip, bandH});
        allOk = backend.RenderFrame(commands, widthDip, heightDip, dpiScale) && allOk;
        ++m_stats.passesExecuted;
    }
    ++m_stats.framesSubmitted;
    m_stats.lastCommandCount = commands.Commands().size();
    return allOk;
}

bool TileBasedDisplayListStrategy::ExecuteFrame(
    IRenderBackend& backend,
    const RenderCommandList& commands,
    float widthDip,
    float heightDip,
    float dpiScale) {
    bool allOk = true;
    const float tileW = widthDip / static_cast<float>(m_cols);
    const float tileH = heightDip / static_cast<float>(m_rows);
    for (int r = 0; r < m_rows; ++r) {
        for (int c = 0; c < m_cols; ++c) {
            backend.SetDirtyRect(Rect{tileW * static_cast<float>(c), tileH * static_cast<float>(r), tileW, tileH});
            allOk = backend.RenderFrame(commands, widthDip, heightDip, dpiScale) && allOk;
            ++m_stats.passesExecuted;
        }
    }
    ++m_stats.framesSubmitted;
    m_stats.lastCommandCount = commands.Commands().size();
    return allOk;
}

bool ZeroCopyVideoOverlayStrategy::ExecuteFrame(
    IRenderBackend& backend,
    const RenderCommandList& commands,
    float widthDip,
    float heightDip,
    float dpiScale) {
    backend.SetDirtyRect(std::nullopt);
    const bool ok = backend.RenderFrame(commands, widthDip, heightDip, dpiScale);

    ++m_stats.framesSubmitted;
    ++m_stats.passesExecuted;
    m_stats.lastCommandCount = commands.Commands().size();
    return ok;
}

bool HeadlessSnapshotStrategy::ExecuteFrame(
    IRenderBackend& backend,
    const RenderCommandList& commands,
    float widthDip,
    float heightDip,
    float dpiScale) {
    backend.SetDirtyRect(std::nullopt);
    const bool ok = backend.RenderFrame(commands, widthDip, heightDip, dpiScale);

    ++m_stats.framesSubmitted;
    ++m_stats.passesExecuted;
    m_stats.lastCommandCount = commands.Commands().size();
    return ok;
}

void RegisterBuiltInRenderStrategies() {
    auto& reg = RenderModelRegistry::Instance();
    reg.RegisterStrategy(RenderModelId::RetainedDirtyRect, std::make_shared<RetainedDirtyRectStrategy>());
    reg.RegisterStrategy(RenderModelId::ImmediateModeBatching, std::make_shared<ImmediateModeBatchStrategy>());
    reg.RegisterStrategy(RenderModelId::PartialScanlineBuffer, std::make_shared<PartialScanlineTileStrategy>(4));
    reg.RegisterStrategy(RenderModelId::TileBasedDisplayList, std::make_shared<TileBasedDisplayListStrategy>(2, 2));
    reg.RegisterStrategy(RenderModelId::ZeroCopyVideoOverlay, std::make_shared<ZeroCopyVideoOverlayStrategy>());
    reg.RegisterStrategy(RenderModelId::HeadlessDeterministicSnapshot, std::make_shared<HeadlessSnapshotStrategy>());
}

} // namespace novaui3::rendering
