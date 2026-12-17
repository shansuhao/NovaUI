#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include "NovaUI3/Types.h"

namespace novaui3 {

// ============================================================================
// Platform- & Graphics-API-Agnostic Render Command List
// Executed by:
//   - Desktop Backend: Direct2D 1.3 + DirectWrite + DirectComposition (Win32)
//   - Future Game Backend: Direct3D 12 HLSL SDF + Glyph Atlas (D3D12Learn)
// ============================================================================

struct CmdShadow {
    Rect rect{};
    float radius{0.0f};
    ShadowSpec ambient{};
    ShadowSpec contact{};
};

struct CmdRoundedRect {
    Rect rect{};
    float radius{0.0f};
    Color fill{0, 0, 0, 0};
    LinearGradientSpec gradient{};
    float borderWidth{0.0f};
    Color borderColor{0, 0, 0, 0};
    // macOS directional 1px inner specular rim (top brighter than bottom)
    Color specularRimTop{0, 0, 0, 0};
    Color specularRimBottom{0, 0, 0, 0};
};

struct CmdText {
    Rect rect{};
    std::wstring text;
    std::wstring fontFamily{L"Segoe UI Variable"};
    float fontSize{13.0f};
    FontWeight weight{FontWeight::Regular};
    TextAlign align{TextAlign::Left};
    Color color{255, 255, 255, 255};
    bool ellipsis{true};
    bool singleLine{true};
};

struct CmdIcon {
    Rect rect{};
    std::string logicalName;      // Built-in / LunaSVG vector icon (e.g. "git", "code", "terminal", "folder")
    std::wstring nativeIconPath;  // Optional .exe / .ico path for 256px SHIL_JUMBO extraction
    int nativeIconIndex{0};
    Color tint{255, 255, 255, 255};
    float opacity{1.0f};
};

struct CmdLine {
    Vec2 p0{};
    Vec2 p1{};
    float thickness{1.0f};
    Color color{255, 255, 255, 25};
};

struct CmdPushClip {
    Rect rect{};
    float radius{0.0f};
};

struct CmdPopClip {};

struct CmdPushTransform {
    Vec2 origin{};
    float translateX{0.0f};
    float translateY{0.0f};
    float scale{1.0f};
    float opacity{1.0f};
};

struct CmdPopTransform {};

struct CmdBackdropHint {
    Rect rect{};
    float radius{12.0f};
    bool isDark{true};
    float blurSigma{28.0f};
    Color tintColor{24, 24, 28, 214};
};

// External RGBA/BGRA bitmap or 60fps streaming video frame texture command
struct CmdBitmap {
    Rect rect{};
    std::uint64_t textureId{0};
    float radius{0.0f};
    float opacity{1.0f};
};

using RenderCommand = std::variant<
    CmdShadow,
    CmdRoundedRect,
    CmdText,
    CmdIcon,
    CmdLine,
    CmdPushClip,
    CmdPopClip,
    CmdPushTransform,
    CmdPopTransform,
    CmdBackdropHint,
    CmdBitmap>;

class RenderCommandList {
public:
    void Clear() noexcept { m_commands.clear(); }
    void Reserve(std::size_t n) { m_commands.reserve(n); }

    template <typename T>
    void Push(T&& cmd) {
        m_commands.emplace_back(std::forward<T>(cmd));
    }

    [[nodiscard]] const std::vector<RenderCommand>& Commands() const noexcept { return m_commands; }
    [[nodiscard]] bool Empty() const noexcept { return m_commands.empty(); }

private:
    std::vector<RenderCommand> m_commands;
};

struct TextHitInfo {
    std::size_t index{0};
    float caretX{0.0f};
    float caretY{0.0f};
    bool trailing{false};
};

// ============================================================================
// IRenderBackend: Pluggable Renderer Interface (Desktop D2D/DComp & Game D3D12)
// ============================================================================
class IRenderBackend {
public:
    virtual ~IRenderBackend() = default;

    // Exact text measurement (DirectWrite on Desktop, Glyph Atlas on Game)
    [[nodiscard]] virtual Vec2 MeasureText(
        const std::wstring& text,
        const std::wstring& fontFamily,
        float fontSize,
        FontWeight weight,
        float maxWidth = 10000.0f) = 0;

    // Pixel-accurate text hit-testing & caret position (DirectWrite on Win32, deterministic fallback elsewhere)
    [[nodiscard]] virtual TextHitInfo HitTestTextPoint(
        const std::wstring& text,
        const std::wstring& /*fontFamily*/,
        float fontSize,
        FontWeight /*weight*/,
        float /*maxWidth*/,
        float localX,
        float /*localY*/) {
        const float adv = std::max(1.0f, fontSize * 0.56f);
        const std::size_t idx = static_cast<std::size_t>(std::clamp(
            static_cast<int>(std::round(localX / adv)), 0, static_cast<int>(text.size())));
        return TextHitInfo{idx, static_cast<float>(idx) * adv, 0.0f, false};
    }

    [[nodiscard]] virtual Vec2 GetTextCaretPosition(
        const std::wstring& text,
        const std::wstring& /*fontFamily*/,
        float fontSize,
        FontWeight /*weight*/,
        float /*maxWidth*/,
        std::size_t charIndex) {
        const float adv = std::max(1.0f, fontSize * 0.56f);
        const std::size_t clamped = std::min(charIndex, text.size());
        return Vec2{static_cast<float>(clamped) * adv, 0.0f};
    }

    // Streaming RGBA texture upload (in-place CopyFromMemory on GPU when size matches — 60fps video ready)
    virtual bool UploadTextureRgba(
        std::uint64_t& /*textureId*/,
        std::uint32_t /*width*/,
        std::uint32_t /*height*/,
        const std::uint8_t* /*rgbaPixels*/) {
        return false;
    }

    virtual void ReleaseTextureId(std::uint64_t /*textureId*/) {}

    // Optional dirty-rect hint for partial repaint clipping
    virtual void SetDirtyRect(std::optional<Rect> /*dirtyRect*/) {}

    // Submit the command list for a frame
    virtual bool RenderFrame(
        const RenderCommandList& commands,
        float viewportWidthDip,
        float viewportHeightDip,
        float dpiScale) = 0;
};

} // namespace novaui3
