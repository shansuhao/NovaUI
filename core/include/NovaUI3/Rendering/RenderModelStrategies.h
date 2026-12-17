#pragma once

#include "NovaUI3/Rendering/RenderModel.h"

#include <cstdint>

namespace novaui3::rendering {

struct RenderExecutionStats {
    uint64_t framesSubmitted{0};
    uint64_t framesSkippedIdle{0};
    uint64_t passesExecuted{0};
    uint64_t lastCommandCount{0};
};

// 1. Desktop: Retained SceneGraph + DirtyRect with 0fps idle skip.
class RetainedDirtyRectStrategy final : public IRenderModelStrategy {
public:
    [[nodiscard]] RenderModelId ModelId() const noexcept override { return RenderModelId::RetainedDirtyRect; }
    void SetDirtyRegion(Rect dirty) noexcept { m_dirtyRect = dirty; m_hasDirty = true; }
    void MarkDirty() noexcept { m_forceNextFrame = true; }
    [[nodiscard]] const RenderExecutionStats& Stats() const noexcept { return m_stats; }

    bool ExecuteFrame(
        IRenderBackend& backend,
        const RenderCommandList& commands,
        float widthDip,
        float heightDip,
        float dpiScale) override;

private:
    Rect m_dirtyRect{};
    bool m_hasDirty{false};
    bool m_forceNextFrame{true};
    size_t m_lastCmdCount{0};
    RenderExecutionStats m_stats;
};

// 2. Game / Tooling: Immediate-Mode every-frame full batch submission.
class ImmediateModeBatchStrategy final : public IRenderModelStrategy {
public:
    [[nodiscard]] RenderModelId ModelId() const noexcept override { return RenderModelId::ImmediateModeBatching; }
    [[nodiscard]] const RenderExecutionStats& Stats() const noexcept { return m_stats; }

    bool ExecuteFrame(
        IRenderBackend& backend,
        const RenderCommandList& commands,
        float widthDip,
        float heightDip,
        float dpiScale) override;

private:
    RenderExecutionStats m_stats;
};

// 3. Embedded MCU / OLED: Partial Scanline Band Flushing (low-RAM 1/N framebuffer).
class PartialScanlineTileStrategy final : public IRenderModelStrategy {
public:
    explicit PartialScanlineTileStrategy(int bandCount = 4) : m_bandCount(bandCount > 0 ? bandCount : 4) {}

    [[nodiscard]] RenderModelId ModelId() const noexcept override { return RenderModelId::PartialScanlineBuffer; }
    [[nodiscard]] int BandCount() const noexcept { return m_bandCount; }
    [[nodiscard]] const RenderExecutionStats& Stats() const noexcept { return m_stats; }

    bool ExecuteFrame(
        IRenderBackend& backend,
        const RenderCommandList& commands,
        float widthDip,
        float heightDip,
        float dpiScale) override;

private:
    int m_bandCount{4};
    RenderExecutionStats m_stats;
};

// 4. Mobile / Android (Impeller / HWUI): 2D Tile-Based DisplayList Execution.
class TileBasedDisplayListStrategy final : public IRenderModelStrategy {
public:
    TileBasedDisplayListStrategy(int cols = 2, int rows = 2)
        : m_cols(cols > 0 ? cols : 2), m_rows(rows > 0 ? rows : 2) {}

    [[nodiscard]] RenderModelId ModelId() const noexcept override { return RenderModelId::TileBasedDisplayList; }
    [[nodiscard]] const RenderExecutionStats& Stats() const noexcept { return m_stats; }

    bool ExecuteFrame(
        IRenderBackend& backend,
        const RenderCommandList& commands,
        float widthDip,
        float heightDip,
        float dpiScale) override;

private:
    int m_cols{2};
    int m_rows{2};
    RenderExecutionStats m_stats;
};

// 5. Multimedia: Zero-Copy External Video Surface + UI Overlay.
class ZeroCopyVideoOverlayStrategy final : public IRenderModelStrategy {
public:
    [[nodiscard]] RenderModelId ModelId() const noexcept override { return RenderModelId::ZeroCopyVideoOverlay; }
    [[nodiscard]] const RenderExecutionStats& Stats() const noexcept { return m_stats; }

    bool ExecuteFrame(
        IRenderBackend& backend,
        const RenderCommandList& commands,
        float widthDip,
        float heightDip,
        float dpiScale) override;

private:
    RenderExecutionStats m_stats;
};

// 6. Cross-Platform CI / Golden PNG: Deterministic Single-Pass Headless Snapshot.
class HeadlessSnapshotStrategy final : public IRenderModelStrategy {
public:
    [[nodiscard]] RenderModelId ModelId() const noexcept override { return RenderModelId::HeadlessDeterministicSnapshot; }
    [[nodiscard]] const RenderExecutionStats& Stats() const noexcept { return m_stats; }

    bool ExecuteFrame(
        IRenderBackend& backend,
        const RenderCommandList& commands,
        float widthDip,
        float heightDip,
        float dpiScale) override;

private:
    RenderExecutionStats m_stats;
};

// Registers executable strategies for core rendering models into RenderModelRegistry::Instance().
void RegisterBuiltInRenderStrategies();

} // namespace novaui3::rendering
