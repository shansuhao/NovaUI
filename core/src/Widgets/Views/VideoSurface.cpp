#include "NovaUI3/Widgets/Views/VideoSurface.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/VideoSurface.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

VideoSurfaceWidget::VideoSurfaceWidget()
    : UIElement(std::string(generated::VideoSurfaceGen::kTagName), ElementType::Box) {}

bool VideoSurfaceWidget::UploadFrameRgba(
    IRenderBackend& backend, std::uint32_t w, std::uint32_t h, const std::uint8_t* rgba) {
    if (!backend.UploadTextureRgba(m_textureId, w, h, rgba)) return false;
    m_frameW = w;
    m_frameH = h;
    ++m_frameCount;
    MarkDirty(DirtyFlags::Paint);
    return true;
}

void VideoSurfaceWidget::ReleaseFrame(IRenderBackend& backend) {
    if (m_textureId != 0) {
        backend.ReleaseTextureId(m_textureId);
        m_textureId = 0;
    }
    m_frameW = 0;
    m_frameH = 0;
}

bool VideoSurfaceWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::VideoSurfaceGen::Props;
    if (name == Props::kAspectMode) { m_aspectMode = ToLower(evalVal); return true; }
    if (name == Props::kCornerRadius) {
        inlineStyle.borderRadius = VariantToFloat(Variant{std::string(evalVal)}, 8.0f);
        return true;
    }
    return false;
}

void VideoSurfaceWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& /*sheet*/) const {
    const Rect r = LayoutRect();
    if (m_textureId == 0 || m_frameW == 0 || m_frameH == 0) return;

    Rect dst = r;
    if (m_aspectMode == "contain" && r.w > 1.0f && r.h > 1.0f) {
        const float srcAspect = static_cast<float>(m_frameW) / static_cast<float>(m_frameH);
        const float dstAspect = r.w / r.h;
        if (srcAspect > dstAspect) {
            const float nh = r.w / srcAspect;
            dst = Rect{r.x, r.y + (r.h - nh) * 0.5f, r.w, nh};
        } else {
            const float nw = r.h * srcAspect;
            dst = Rect{r.x + (r.w - nw) * 0.5f, r.y, nw, r.h};
        }
    }
    out.Push(CmdBitmap{dst, m_textureId, resolvedStyle.borderRadius, resolvedStyle.opacity});
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(VideoSurface, ::novaui3::VideoSurfaceWidget, "VideoSurface")
