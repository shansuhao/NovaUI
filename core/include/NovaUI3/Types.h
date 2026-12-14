#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

namespace novaui3 {

struct Vec2 {
    float x{0.0f};
    float y{0.0f};
};

struct Rect {
    float x{0.0f};
    float y{0.0f};
    float w{0.0f};
    float h{0.0f};

    [[nodiscard]] bool Contains(float px, float py) const noexcept {
        return px >= x && py >= y && px <= (x + w) && py <= (y + h);
    }
};

struct Edges {
    float top{0.0f};
    float right{0.0f};
    float bottom{0.0f};
    float left{0.0f};

    static constexpr Edges All(float v) noexcept { return {v, v, v, v}; }
    static constexpr Edges VH(float v, float h) noexcept { return {v, h, v, h}; }
};

struct Color {
    std::uint8_t r{0};
    std::uint8_t g{0};
    std::uint8_t b{0};
    std::uint8_t a{0};

    constexpr Color() noexcept = default;
    constexpr Color(std::uint8_t rr, std::uint8_t gg, std::uint8_t bb, std::uint8_t aa = 255) noexcept
        : r(rr), g(gg), b(bb), a(aa) {}

    [[nodiscard]] static constexpr Color Transparent() noexcept { return Color(0, 0, 0, 0); }

    [[nodiscard]] constexpr bool operator==(const Color&) const noexcept = default;

    [[nodiscard]] static Color Lerp(Color c0, Color c1, float t) noexcept {
        t = std::clamp(t, 0.0f, 1.0f);
        auto mix = [t](std::uint8_t a0, std::uint8_t a1) -> std::uint8_t {
            const float v = static_cast<float>(a0) + (static_cast<float>(a1) - static_cast<float>(a0)) * t;
            return static_cast<std::uint8_t>(std::clamp(std::lround(v), 0l, 255l));
        };
        return Color(mix(c0.r, c1.r), mix(c0.g, c1.g), mix(c0.b, c1.b), mix(c0.a, c1.a));
    }

    [[nodiscard]] Color WithAlphaMul(float mul) const noexcept {
        const float na = std::clamp(static_cast<float>(a) * mul, 0.0f, 255.0f);
        return Color(r, g, b, static_cast<std::uint8_t>(std::lround(na)));
    }
};

enum class TextAlign : std::uint8_t {
    Left = 0,
    Center,
    Right
};

enum class FontWeight : std::uint16_t {
    Regular = 400,
    Medium = 500,
    SemiBold = 600,
    Bold = 700
};

struct ShadowSpec {
    float offsetX{0.0f};
    float offsetY{0.0f};
    float blurRadius{0.0f};
    float spread{0.0f};
    Color color{0, 0, 0, 0};

    [[nodiscard]] bool Active() const noexcept { return color.a > 0 && blurRadius > 0.0f; }
};

struct LinearGradientSpec {
    bool enabled{false};
    float angleDeg{180.0f}; // 180deg = top to bottom
    Color startColor{0, 0, 0, 0};
    Color endColor{0, 0, 0, 0};
};

// ============================================================================
// Variant & ParamBag: Extensible per-element custom variables (shellCmd, appUrl, etc.)
// ============================================================================
using Variant = std::variant<std::monostate, bool, int, float, double, std::string, std::wstring>;
using ParamBag = std::unordered_map<std::string, Variant>;

// Pure C++20 UTF-8 <-> UTF-16 conversion (zero <Windows.h> dependency, full CJK/Emoji)
[[nodiscard]] inline std::wstring Utf8ToWide(std::string_view s) {
    std::wstring out;
    out.reserve(s.size());
    std::size_t i = 0;
    const std::size_t n = s.size();
    while (i < n) {
        const auto c0 = static_cast<std::uint8_t>(s[i]);
        std::uint32_t cp = 0xFFFDu;
        if (c0 < 0x80u) {
            cp = c0;
            ++i;
        } else if ((c0 & 0xE0u) == 0xC0u && i + 1 < n) {
            cp = ((c0 & 0x1Fu) << 6) | (static_cast<std::uint8_t>(s[i + 1]) & 0x3Fu);
            i += 2;
        } else if ((c0 & 0xF0u) == 0xE0u && i + 2 < n) {
            cp = ((c0 & 0x0Fu) << 12)
                | ((static_cast<std::uint8_t>(s[i + 1]) & 0x3Fu) << 6)
                | (static_cast<std::uint8_t>(s[i + 2]) & 0x3Fu);
            i += 3;
        } else if ((c0 & 0xF8u) == 0xF0u && i + 3 < n) {
            cp = ((c0 & 0x07u) << 18)
                | ((static_cast<std::uint8_t>(s[i + 1]) & 0x3Fu) << 12)
                | ((static_cast<std::uint8_t>(s[i + 2]) & 0x3Fu) << 6)
                | (static_cast<std::uint8_t>(s[i + 3]) & 0x3Fu);
            i += 4;
        } else {
            ++i;
        }
        if (cp <= 0xFFFFu) {
            out.push_back(static_cast<wchar_t>(cp));
        } else if (cp <= 0x10FFFFu) {
            const std::uint32_t v = cp - 0x10000u;
            out.push_back(static_cast<wchar_t>(0xD800u + (v >> 10)));
            out.push_back(static_cast<wchar_t>(0xDC00u + (v & 0x3FFu)));
        }
    }
    return out;
}

[[nodiscard]] inline std::string WideToUtf8(std::wstring_view s) {
    std::string out;
    out.reserve(s.size() * 2);
    for (std::size_t i = 0; i < s.size(); ++i) {
        std::uint32_t cp = static_cast<std::uint16_t>(s[i]);
        if (cp >= 0xD800u && cp <= 0xDBFFu && i + 1 < s.size()) {
            const std::uint32_t low = static_cast<std::uint16_t>(s[i + 1]);
            if (low >= 0xDC00u && low <= 0xDFFFu) {
                cp = 0x10000u + (((cp - 0xD800u) << 10) | (low - 0xDC00u));
                ++i;
            }
        }
        if (cp < 0x80u) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800u) {
            out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else if (cp < 0x10000u) {
            out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else {
            out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        }
    }
    return out;
}

[[nodiscard]] inline std::string VariantToUtf8(const Variant& v) {
    return std::visit([](const auto& val) -> std::string {
        using T = std::decay_t<decltype(val)>;
        if constexpr (std::is_same_v<T, std::monostate>) return {};
        else if constexpr (std::is_same_v<T, std::string>) return val;
        else if constexpr (std::is_same_v<T, std::wstring>) return WideToUtf8(val);
        else if constexpr (std::is_same_v<T, bool>) return val ? "true" : "false";
        else {
            std::ostringstream oss;
            oss << val;
            return oss.str();
        }
    }, v);
}

[[nodiscard]] inline std::wstring VariantToWide(const Variant& v) {
    return std::visit([](const auto& val) -> std::wstring {
        using T = std::decay_t<decltype(val)>;
        if constexpr (std::is_same_v<T, std::monostate>) return {};
        else if constexpr (std::is_same_v<T, std::wstring>) return val;
        else if constexpr (std::is_same_v<T, std::string>) return Utf8ToWide(val);
        else if constexpr (std::is_same_v<T, bool>) return val ? L"true" : L"false";
        else {
            std::wostringstream oss;
            oss << val;
            return oss.str();
        }
    }, v);
}

[[nodiscard]] inline bool VariantToBool(const Variant& v) {
    return std::visit([](const auto& val) -> bool {
        using T = std::decay_t<decltype(val)>;
        if constexpr (std::is_same_v<T, std::monostate>) return false;
        else if constexpr (std::is_same_v<T, bool>) return val;
        else if constexpr (std::is_arithmetic_v<T>) return val != static_cast<T>(0);
        else if constexpr (std::is_same_v<T, std::string>) {
            std::string s;
            s.reserve(val.size());
            for (unsigned char c : val) {
                if (c != ' ' && c != '\t' && c != '\r' && c != '\n') {
                    s.push_back(static_cast<char>(c >= 'A' && c <= 'Z' ? (c - 'A' + 'a') : c));
                }
            }
            return !s.empty() && s != "false" && s != "0";
        } else if constexpr (std::is_same_v<T, std::wstring>) {
            std::wstring s;
            s.reserve(val.size());
            for (wchar_t c : val) {
                if (c != L' ' && c != L'\t' && c != L'\r' && c != L'\n') {
                    s.push_back(c >= L'A' && c <= L'Z' ? static_cast<wchar_t>(c - L'A' + L'a') : c);
                }
            }
            return !s.empty() && s != L"false" && s != L"0";
        } else {
            return false;
        }
    }, v);
}

[[nodiscard]] inline float VariantToFloat(const Variant& v, float fallback = 0.0f) {
    return std::visit([fallback](const auto& val) -> float {
        using T = std::decay_t<decltype(val)>;
        if constexpr (std::is_same_v<T, bool>) return val ? 1.0f : 0.0f;
        else if constexpr (std::is_arithmetic_v<T>) return static_cast<float>(val);
        else if constexpr (std::is_same_v<T, std::string> || std::is_same_v<T, std::wstring>) {
            try { return std::stof(val); } catch (...) { return fallback; }
        } else {
            return fallback;
        }
    }, v);
}

[[nodiscard]] inline std::string GetParamString(const ParamBag& bag, const std::string& key, std::string fallback = {}) {
    auto it = bag.find(key);
    return (it != bag.end()) ? VariantToUtf8(it->second) : std::move(fallback);
}

} // namespace novaui3
