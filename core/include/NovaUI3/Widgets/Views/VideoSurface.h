#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// VideoSurfaceWidget: 60fps RGBA Streaming Video Frame & Bitmap Surface
// Backed by IRenderBackend::UploadTextureRgba + CmdBitmap (zero-reallocation).
// ============================================================================
class VideoSurfaceWidget : public UIElement {
public:
    VideoSurfaceWidget();

    bool UploadFrameRgba(IRenderBackend& backend, std::uint32_t w, std::uint32_t h, const std::uint8_t* rgba);
    void ReleaseFrame(IRenderBackend& backend);

    [[nodiscard]] std::uint64_t TextureId() const noexcept { return m_textureId; }
    [[nodiscard]] std::uint32_t FrameWidth() const noexcept { return m_frameW; }
    [[nodiscard]] std::uint32_t FrameHeight() const noexcept { return m_frameH; }
    [[nodiscard]] std::uint64_t UploadedFrames() const noexcept { return m_frameCount; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::uint64_t m_textureId{0};
    std::uint32_t m_frameW{0};
    std::uint32_t m_frameH{0};
    std::uint64_t m_frameCount{0};
    std::string m_aspectMode{"contain"};
};

} // namespace novaui3
