#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>
#include "NovaUI3/Types.h"

namespace novaui3 {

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
    std::string logicalName;
    std::wstring nativeIconPath;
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
    CmdBackdropHint>;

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

class IRenderBackend {
public:
    virtual ~IRenderBackend() = default;

    [[nodiscard]] virtual Vec2 MeasureText(
        const std::wstring& text,
        const std::wstring& fontFamily,
        float fontSize,
        FontWeight weight,
        float maxWidth = 10000.0f) = 0;

    virtual bool RenderFrame(
        const RenderCommandList& commands,
        float viewportWidthDip,
        float viewportHeightDip,
        float dpiScale) = 0;
};

} // namespace novaui3
