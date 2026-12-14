#include "NovaUI3/StyleSheet.h"
#include "NovaUI3/StringUtils.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <sstream>
#include <type_traits>

namespace novaui3 {

namespace {

std::string StripComments(std::string_view src) {
    std::string out;
    out.reserve(src.size());
    std::size_t i = 0;
    while (i < src.size()) {
        if (i + 1 < src.size() && src[i] == '/' && src[i + 1] == '*') {
            i += 2;
            while (i + 1 < src.size() && !(src[i] == '*' && src[i + 1] == '/')) ++i;
            i = std::min(src.size(), i + 2);
        } else if (i + 1 < src.size() && src[i] == '/' && src[i + 1] == '/') {
            while (i < src.size() && src[i] != '\n') ++i;
        } else {
            out.push_back(src[i++]);
        }
    }
    return out;
}

std::vector<std::string> SplitWhitespace(std::string_view s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
        if (i >= s.size()) break;
        std::size_t start = i;
        int parenDepth = 0;
        while (i < s.size()) {
            const char c = s[i];
            if (c == '(') ++parenDepth;
            else if (c == ')') parenDepth = std::max(0, parenDepth - 1);
            else if (parenDepth == 0 && std::isspace(static_cast<unsigned char>(c))) break;
            ++i;
        }
        out.emplace_back(s.substr(start, i - start));
    }
    return out;
}

std::vector<std::string> SplitTopLevelCommas(std::string_view s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    int depth = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '(') ++depth;
        else if (s[i] == ')') depth = std::max(0, depth - 1);
        else if (s[i] == ',' && depth == 0) {
            out.push_back(Trim(s.substr(start, i - start)));
            start = i + 1;
        }
    }
    out.push_back(Trim(s.substr(start)));
    return out;
}

float ParsePx(std::string_view raw, float fallback = 0.0f) {
    std::string s = Trim(raw);
    if (s.ends_with("px")) s.resize(s.size() - 2);
    else if (s.ends_with("ms")) s.resize(s.size() - 2);
    else if (s.ends_with("deg")) s.resize(s.size() - 3);
    try { return std::stof(s); } catch (...) { return fallback; }
}

Edges ParseEdges(std::string_view raw) {
    auto parts = SplitWhitespace(raw);
    if (parts.size() == 1) return Edges::All(ParsePx(parts[0]));
    if (parts.size() == 2) return Edges::VH(ParsePx(parts[0]), ParsePx(parts[1]));
    if (parts.size() == 4) {
        return Edges{ParsePx(parts[0]), ParsePx(parts[1]), ParsePx(parts[2]), ParsePx(parts[3])};
    }
    return {};
}

std::optional<Color> ParseRawColor(std::string_view raw) {
    std::string s = ToLower(Trim(raw));
    if (s.empty()) return std::nullopt;
    if (s == "transparent") return Color::Transparent();
    if (s == "white") return Color(255, 255, 255, 255);
    if (s == "black") return Color(0, 0, 0, 255);

    if (s[0] == '#') {
        auto hexByte = [&](std::size_t pos) -> std::uint8_t {
            return static_cast<std::uint8_t>(std::stoul(s.substr(pos, 2), nullptr, 16));
        };
        try {
            if (s.size() == 7) return Color(hexByte(1), hexByte(3), hexByte(5), 255);
            if (s.size() == 9) return Color(hexByte(1), hexByte(3), hexByte(5), hexByte(7));
        } catch (...) {
            return std::nullopt;
        }
    }

    if (s.starts_with("rgba(") && s.back() == ')') {
        auto args = SplitTopLevelCommas(s.substr(5, s.size() - 6));
        if (args.size() == 4) {
            try {
                const auto r = static_cast<std::uint8_t>(std::clamp(std::stoi(args[0]), 0, 255));
                const auto g = static_cast<std::uint8_t>(std::clamp(std::stoi(args[1]), 0, 255));
                const auto b = static_cast<std::uint8_t>(std::clamp(std::stoi(args[2]), 0, 255));
                const float af = std::stof(args[3]);
                const auto a = static_cast<std::uint8_t>(
                    std::clamp(std::lround(af <= 1.0f ? af * 255.0f : af), 0l, 255l));
                return Color(r, g, b, a);
            } catch (...) {
                return std::nullopt;
            }
        }
    } else if (s.starts_with("rgb(") && s.back() == ')') {
        auto args = SplitTopLevelCommas(s.substr(4, s.size() - 5));
        if (args.size() == 3) {
            try {
                const auto r = static_cast<std::uint8_t>(std::clamp(std::stoi(args[0]), 0, 255));
                const auto g = static_cast<std::uint8_t>(std::clamp(std::stoi(args[1]), 0, 255));
                const auto b = static_cast<std::uint8_t>(std::clamp(std::stoi(args[2]), 0, 255));
                return Color(r, g, b, 255);
            } catch (...) {
                return std::nullopt;
            }
        }
    }
    return std::nullopt;
}

PseudoState ParsePseudo(std::string_view p) {
    const std::string low = ToLower(p);
    if (low == "hover") return PseudoState::Hover;
    if (low == "pressed" || low == "active") return PseudoState::Pressed;
    if (low == "selected") return PseudoState::Selected;
    if (low == "focused" || low == "focus") return PseudoState::Focused;
    if (low == "disabled") return PseudoState::Disabled;
    return PseudoState::Normal;
}

// ============================================================================
// Generic Style Value Parsers (Single-Responsibility per Value Type)
// ============================================================================

template <typename T>
struct StyleValueParser;

template <>
struct StyleValueParser<float> {
    static std::optional<float> Parse(std::string_view v) { return ParsePx(v, 0.0f); }
};

template <>
struct StyleValueParser<Color> {
    static std::optional<Color> Parse(std::string_view v) { return ParseRawColor(v); }
};

template <>
struct StyleValueParser<Edges> {
    static std::optional<Edges> Parse(std::string_view v) { return ParseEdges(v); }
};

template <>
struct StyleValueParser<bool> {
    static std::optional<bool> Parse(std::string_view v) {
        const std::string low = ToLower(v);
        return (low == "hidden" || low == "true" || low == "1");
    }
};

template <>
struct StyleValueParser<std::wstring> {
    static std::optional<std::wstring> Parse(std::string_view v) { return Utf8ToWide(v); }
};

template <>
struct StyleValueParser<FlexDirection> {
    static std::optional<FlexDirection> Parse(std::string_view v) {
        return (ToLower(v) == "row") ? FlexDirection::Row : FlexDirection::Column;
    }
};

template <>
struct StyleValueParser<AlignItems> {
    static std::optional<AlignItems> Parse(std::string_view v) {
        const std::string low = ToLower(v);
        if (low == "center") return AlignItems::Center;
        if (low == "flex-start" || low == "start") return AlignItems::FlexStart;
        if (low == "flex-end" || low == "end") return AlignItems::FlexEnd;
        return AlignItems::Stretch;
    }
};

template <>
struct StyleValueParser<JustifyContent> {
    static std::optional<JustifyContent> Parse(std::string_view v) {
        const std::string low = ToLower(v);
        if (low == "center") return JustifyContent::Center;
        if (low == "flex-end" || low == "end") return JustifyContent::FlexEnd;
        if (low == "space-between") return JustifyContent::SpaceBetween;
        return JustifyContent::FlexStart;
    }
};

template <>
struct StyleValueParser<FontWeight> {
    static std::optional<FontWeight> Parse(std::string_view v) {
        const int w = static_cast<int>(ParsePx(v, 400.0f));
        if (w >= 700) return FontWeight::Bold;
        if (w >= 600) return FontWeight::SemiBold;
        if (w >= 500) return FontWeight::Medium;
        return FontWeight::Regular;
    }
};

template <>
struct StyleValueParser<TextAlign> {
    static std::optional<TextAlign> Parse(std::string_view v) {
        const std::string low = ToLower(v);
        if (low == "center") return TextAlign::Center;
        if (low == "right") return TextAlign::Right;
        return TextAlign::Left;
    }
};

// ============================================================================
// Style Property Registry (Pointer-to-Member Binding + O(1) Dispatch)
// ============================================================================

template <typename MemberPtr>
struct OptionalMemberValueType;

template <typename Owner, typename T>
struct OptionalMemberValueType<std::optional<T> Owner::*> {
    using Type = T;
};

struct StylePropertyRegistry {
    using ParseFn = std::function<void(std::string_view val, StyleProps& out)>;
    using MergeFn = void (*)(ComputedStyle& dst, const StyleProps& src);

    std::unordered_map<std::string_view, ParseFn> parsers;
    std::vector<MergeFn> mergers;

    template <auto SrcPtr, auto DstPtr>
    void BindMerger() {
        mergers.push_back([](ComputedStyle& dst, const StyleProps& src) {
            if (const auto& v = src.*SrcPtr) {
                dst.*DstPtr = *v;
            }
        });
    }

    void BindParser(
        std::string_view cssName,
        ParseFn fn,
        std::initializer_list<std::string_view> aliases = {}) {
        parsers[cssName] = fn;
        for (std::string_view alias : aliases) {
            parsers[alias] = fn;
        }
    }

    template <auto SrcPtr, auto DstPtr>
    void Bind(std::string_view cssName, std::initializer_list<std::string_view> aliases = {}) {
        using ValueT = typename OptionalMemberValueType<decltype(SrcPtr)>::Type;
        BindParser(
            cssName,
            [](std::string_view val, StyleProps& out) {
                if (auto parsed = StyleValueParser<ValueT>::Parse(val)) {
                    out.*SrcPtr = std::move(*parsed);
                }
            },
            aliases);
        BindMerger<SrcPtr, DstPtr>();
    }

    template <auto SrcPtr, auto DstPtr>
    void BindPx(
        std::string_view cssName,
        float fallback,
        std::initializer_list<std::string_view> aliases = {}) {
        BindParser(
            cssName,
            [fallback](std::string_view val, StyleProps& out) {
                out.*SrcPtr = ParsePx(val, fallback);
            },
            aliases);
        BindMerger<SrcPtr, DstPtr>();
    }
};

void RegisterLayoutProps(StylePropertyRegistry& reg) {
    reg.BindMerger<&StyleProps::width, &ComputedStyle::width>();
    reg.BindMerger<&StyleProps::widthPercent, &ComputedStyle::widthPercent>();
    reg.BindParser("width", [](std::string_view val, StyleProps& out) {
        if (val.ends_with("%")) {
            out.widthPercent = ParsePx(val.substr(0, val.size() - 1));
            out.width = -1.0f;
        } else if (val == "auto") {
            out.width = -1.0f;
            out.widthPercent = -1.0f;
        } else {
            out.width = ParsePx(val);
            out.widthPercent = -1.0f;
        }
    });

    reg.BindMerger<&StyleProps::height, &ComputedStyle::height>();
    reg.BindMerger<&StyleProps::heightPercent, &ComputedStyle::heightPercent>();
    reg.BindParser("height", [](std::string_view val, StyleProps& out) {
        if (val.ends_with("%")) {
            out.heightPercent = ParsePx(val.substr(0, val.size() - 1));
            out.height = -1.0f;
        } else if (val == "auto") {
            out.height = -1.0f;
            out.heightPercent = -1.0f;
        } else {
            out.height = ParsePx(val);
            out.heightPercent = -1.0f;
        }
    });

    reg.Bind<&StyleProps::minWidth, &ComputedStyle::minWidth>("min-width");
    reg.Bind<&StyleProps::maxWidth, &ComputedStyle::maxWidth>("max-width");
    reg.Bind<&StyleProps::minHeight, &ComputedStyle::minHeight>("min-height");
    reg.Bind<&StyleProps::maxHeight, &ComputedStyle::maxHeight>("max-height");
    reg.Bind<&StyleProps::flexGrow, &ComputedStyle::flexGrow>("flex-grow");
    reg.BindPx<&StyleProps::flexShrink, &ComputedStyle::flexShrink>("flex-shrink", 1.0f);
    reg.Bind<&StyleProps::flexDirection, &ComputedStyle::flexDirection>("flex-direction");
    reg.Bind<&StyleProps::alignItems, &ComputedStyle::alignItems>("align-items");
    reg.Bind<&StyleProps::justifyContent, &ComputedStyle::justifyContent>("justify-content");
    reg.Bind<&StyleProps::padding, &ComputedStyle::padding>("padding");
    reg.Bind<&StyleProps::margin, &ComputedStyle::margin>("margin");
    reg.Bind<&StyleProps::gap, &ComputedStyle::gap>("gap");
}

void RegisterVisualProps(StylePropertyRegistry& reg) {
    reg.BindMerger<&StyleProps::background, &ComputedStyle::background>();
    reg.BindMerger<&StyleProps::backgroundGradient, &ComputedStyle::backgroundGradient>();
    reg.BindParser(
        "background",
        [](std::string_view val, StyleProps& out) {
            if (ToLower(val).starts_with("linear-gradient(") && val.back() == ')') {
                auto parts = SplitTopLevelCommas(val.substr(16, val.size() - 17));
                if (parts.size() >= 3) {
                    LinearGradientSpec g;
                    g.enabled = true;
                    g.angleDeg = ParsePx(parts[0], 180.0f);
                    if (auto c0 = ParseRawColor(parts[1])) g.startColor = *c0;
                    if (auto c1 = ParseRawColor(parts[2])) g.endColor = *c1;
                    out.backgroundGradient = g;
                }
            } else if (auto c = ParseRawColor(val)) {
                out.background = *c;
            }
        },
        {"background-color"});

    reg.Bind<&StyleProps::borderWidth, &ComputedStyle::borderWidth>("border-width");
    reg.Bind<&StyleProps::borderColor, &ComputedStyle::borderColor>("border-color");
    reg.BindParser("border", [](std::string_view val, StyleProps& out) {
        auto parts = SplitWhitespace(val);
        if (!parts.empty()) out.borderWidth = ParsePx(parts[0]);
        if (parts.size() >= 2) {
            if (auto c = ParseRawColor(parts.back())) out.borderColor = *c;
        }
    });

    reg.Bind<&StyleProps::specularRimTop, &ComputedStyle::specularRimTop>("specular-rim-top");
    reg.Bind<&StyleProps::specularRimBottom, &ComputedStyle::specularRimBottom>("specular-rim-bottom");
    reg.Bind<&StyleProps::borderRadius, &ComputedStyle::borderRadius>("border-radius", {"radius"});

    reg.BindMerger<&StyleProps::shadowAmbient, &ComputedStyle::shadowAmbient>();
    reg.BindMerger<&StyleProps::shadowContact, &ComputedStyle::shadowContact>();
    reg.BindParser(
        "shadow",
        [](std::string_view val, StyleProps& out) {
            auto layers = SplitTopLevelCommas(val);
            auto parseOne = [](std::string_view layer) -> ShadowSpec {
                auto toks = SplitWhitespace(layer);
                ShadowSpec sp;
                if (toks.size() >= 4) {
                    sp.offsetX = ParsePx(toks[0]);
                    sp.offsetY = ParsePx(toks[1]);
                    sp.blurRadius = ParsePx(toks[2]);
                    if (auto c = ParseRawColor(toks[3])) sp.color = *c;
                }
                return sp;
            };
            if (!layers.empty()) out.shadowAmbient = parseOne(layers[0]);
            if (layers.size() >= 2) out.shadowContact = parseOne(layers[1]);
        },
        {"box-shadow"});

    reg.BindMerger<&StyleProps::backdropBlur, &ComputedStyle::backdropBlur>();
    reg.BindMerger<&StyleProps::backdropBlurSigma, &ComputedStyle::backdropBlurSigma>();
    reg.BindParser("backdrop-blur", [](std::string_view val, StyleProps& out) {
        const std::string low = ToLower(val);
        if (low == "none" || low == "0" || low == "false") {
            out.backdropBlur = false;
        } else {
            out.backdropBlur = true;
            out.backdropBlurSigma = ParsePx(val, 28.0f);
        }
    });

    reg.Bind<&StyleProps::clipContent, &ComputedStyle::clipContent>("overflow", {"clip"});
}

void RegisterTypographyProps(StylePropertyRegistry& reg) {
    reg.Bind<&StyleProps::color, &ComputedStyle::color>("color");
    reg.Bind<&StyleProps::fontFamily, &ComputedStyle::fontFamily>("font-family");
    reg.BindPx<&StyleProps::fontSize, &ComputedStyle::fontSize>("font-size", 13.0f);
    reg.Bind<&StyleProps::fontWeight, &ComputedStyle::fontWeight>("font-weight");
    reg.Bind<&StyleProps::textAlign, &ComputedStyle::textAlign>("text-align");
}

void RegisterTransformProps(StylePropertyRegistry& reg) {
    reg.BindPx<&StyleProps::opacity, &ComputedStyle::opacity>("opacity", 1.0f);
    reg.BindPx<&StyleProps::scale, &ComputedStyle::scale>("scale", 1.0f);
    reg.Bind<&StyleProps::translateX, &ComputedStyle::translateX>("translate-x");
    reg.Bind<&StyleProps::translateY, &ComputedStyle::translateY>("translate-y");

    reg.BindParser("transition", [](std::string_view val, StyleProps& out) {
        for (const auto& entry : SplitTopLevelCommas(val)) {
            auto toks = SplitWhitespace(entry);
            if (toks.size() < 2) continue;
            TransitionSpec ts;
            ts.property = ToLower(toks[0]);
            std::string durStr = ToLower(toks[1]);
            if (durStr.ends_with("ms")) ts.durationSec = ParsePx(durStr) * 0.001f;
            else if (durStr.ends_with("s")) ts.durationSec = ParsePx(durStr.substr(0, durStr.size() - 1));
            if (toks.size() >= 3) {
                const std::string curve = ToLower(toks[2]);
                if (curve.starts_with("spring(") && curve.back() == ')') {
                    ts.curve = TransitionCurve::Spring;
                    auto sp = SplitTopLevelCommas(curve.substr(7, curve.size() - 8));
                    if (sp.size() >= 2) {
                        ts.springStiffness = ParsePx(sp[0], 380.0f);
                        ts.springDamping = ParsePx(sp[1], 26.0f);
                    }
                } else if (curve == "linear") {
                    ts.curve = TransitionCurve::Linear;
                } else {
                    ts.curve = TransitionCurve::EaseOutCubic;
                }
            }
            out.transitions.push_back(std::move(ts));
        }
    });
}

const StylePropertyRegistry& GetStylePropertyRegistry() {
    static const StylePropertyRegistry registry = []() {
        StylePropertyRegistry reg;
        RegisterLayoutProps(reg);
        RegisterVisualProps(reg);
        RegisterTypographyProps(reg);
        RegisterTransformProps(reg);
        return reg;
    }();
    return registry;
}

} // namespace

void StyleSheet::Clear() {
    m_rawSources.clear();
    m_rootTokens.clear();
    m_themeTokens.clear();
    m_rules.clear();
    m_keyframes.clear();
}

void StyleSheet::SetTheme(std::string themeName) {
    const std::string lower = ToLower(themeName);
    if (m_theme == lower) return;
    m_theme = lower;
    m_rootTokens.clear();
    m_themeTokens.clear();
    m_rules.clear();
    m_keyframes.clear();
    for (const auto& src : m_rawSources) {
        (void)ParseIntoInternal(src);
    }
}

bool StyleSheet::LoadFromFile(const std::filesystem::path& path) {
    std::string text;
    return ReadFileToString(path, text) && LoadFromString(text);
}

std::string StyleSheet::ResolveTokenVars(std::string_view raw) const {
    std::string cur(raw);
    std::size_t searchPos = 0;
    constexpr int kMaxReplacements = 32;
    for (int count = 0; count < kMaxReplacements; ++count) {
        const std::size_t pos = cur.find("var(", searchPos);
        if (pos == std::string::npos) break;
        const std::size_t end = cur.find(')', pos);
        if (end == std::string::npos) break;
        const std::string varName = Trim(cur.substr(pos + 4, end - pos - 4));
        std::string replacement;
        if (auto tit = m_themeTokens.find(m_theme); tit != m_themeTokens.end()) {
            if (auto vit = tit->second.find(varName); vit != tit->second.end()) {
                replacement = vit->second;
            }
        }
        if (replacement.empty()) {
            if (auto rit = m_rootTokens.find(varName); rit != m_rootTokens.end()) {
                replacement = rit->second;
            }
        }
        cur.replace(pos, end - pos + 1, replacement);
        searchPos = (replacement.find("var(") != std::string::npos) ? pos : (pos + replacement.size());
    }
    return cur;
}

std::optional<Color> StyleSheet::ParseColorValue(std::string_view raw) const {
    return ParseRawColor(ResolveTokenVars(raw));
}

void StyleSheet::ParseDeclaration(std::string_view rawKey, std::string_view rawVal, StyleProps& out) const {
    const std::string key = ToLower(Trim(rawKey));
    const std::string val = Trim(ResolveTokenVars(rawVal));
    if (key.empty() || val.empty()) return;

    const auto& reg = GetStylePropertyRegistry();
    if (auto it = reg.parsers.find(key); it != reg.parsers.end()) {
        it->second(val, out);
    }
}

bool StyleSheet::LoadFromString(std::string_view nssText) {
    m_rawSources.emplace_back(nssText);
    return ParseIntoInternal(nssText);
}

bool StyleSheet::ParseIntoInternal(std::string_view nssText) {
    const std::string clean = StripComments(nssText);
    std::size_t i = 0;
    const std::size_t n = clean.size();

    while (i < n) {
        while (i < n && std::isspace(static_cast<unsigned char>(clean[i]))) ++i;
        if (i >= n) break;

        // Parse @keyframes block
        if (clean.compare(i, 10, "@keyframes") == 0) {
            i += 10;
            const std::size_t openBrace = clean.find('{', i);
            if (openBrace == std::string::npos) break;
            KeyframeAnimation anim;
            anim.name = Trim(clean.substr(i, openBrace - i));
            i = openBrace + 1;

            int depth = 1;
            const std::size_t bodyStart = i;
            while (i < n && depth > 0) {
                if (clean[i] == '{') ++depth;
                else if (clean[i] == '}') --depth;
                ++i;
            }
            const std::string body = clean.substr(bodyStart, (i > bodyStart ? i - bodyStart - 1 : 0));

            std::size_t k = 0;
            while (k < body.size()) {
                const std::size_t ob = body.find('{', k);
                if (ob == std::string::npos) break;
                const std::size_t cb = body.find('}', ob + 1);
                if (cb == std::string::npos) break;
                std::string pct = Trim(body.substr(k, ob - k));
                if (!pct.empty() && pct.back() == '%') pct.pop_back();
                KeyframeStep step;
                step.t = std::clamp(ParsePx(pct) * 0.01f, 0.0f, 1.0f);

                std::string decls = body.substr(ob + 1, cb - ob - 1);
                std::stringstream ss(decls);
                std::string item;
                while (std::getline(ss, item, ';')) {
                    const std::size_t col = item.find(':');
                    if (col == std::string::npos) continue;
                    const std::string dk = ToLower(Trim(item.substr(0, col)));
                    const std::string dv = Trim(item.substr(col + 1));
                    if (dk == "opacity") step.opacity = ParsePx(dv, 1.0f);
                    else if (dk == "scale") step.scale = ParsePx(dv, 1.0f);
                    else if (dk == "translate-x") step.translateX = ParsePx(dv, 0.0f);
                    else if (dk == "translate-y") step.translateY = ParsePx(dv, 0.0f);
                    else if (dk == "duration") anim.durationSec = ParsePx(dv, 220.0f) * 0.001f;
                }
                anim.steps.push_back(step);
                k = cb + 1;
            }
            std::sort(anim.steps.begin(), anim.steps.end(), [](const auto& a, const auto& b) { return a.t < b.t; });
            if (!anim.name.empty() && !anim.steps.empty()) {
                m_keyframes[anim.name] = std::move(anim);
            }
            continue;
        }

        const std::size_t openBrace = clean.find('{', i);
        if (openBrace == std::string::npos) break;
        const std::size_t closeBrace = clean.find('}', openBrace + 1);
        if (closeBrace == std::string::npos) break;

        const std::string selectorStr = Trim(clean.substr(i, openBrace - i));
        const std::string declBlock = clean.substr(openBrace + 1, closeBrace - openBrace - 1);
        i = closeBrace + 1;

        // Check :root / :root[theme="light"] token blocks
        if (selectorStr.starts_with(":root")) {
            std::string targetTheme;
            if (const std::size_t eq = selectorStr.find('='); eq != std::string::npos) {
                std::string rest = selectorStr.substr(eq + 1);
                for (char ch : rest) {
                    if (std::isalnum(static_cast<unsigned char>(ch))) targetTheme.push_back(static_cast<char>(std::tolower(ch)));
                }
            }
            std::stringstream ss(declBlock);
            std::string item;
            while (std::getline(ss, item, ';')) {
                const std::size_t col = item.find(':');
                if (col == std::string::npos) continue;
                const std::string k = Trim(item.substr(0, col));
                const std::string v = Trim(item.substr(col + 1));
                if (k.starts_with("--")) {
                    if (targetTheme.empty()) m_rootTokens[k] = v;
                    else m_themeTokens[targetTheme][k] = v;
                }
            }
            continue;
        }

        auto parseSimpleSelector = [](std::string s) -> SimpleSelector {
            SimpleSelector sel;
            s = Trim(s);
            if (const std::size_t lb = s.find("[theme="); lb != std::string::npos) {
                const std::size_t rb = s.find(']', lb);
                if (rb != std::string::npos) {
                    std::string inside = s.substr(lb + 7, rb - lb - 7);
                    for (char ch : inside) {
                        if (std::isalnum(static_cast<unsigned char>(ch))) {
                            sel.themeFilter.push_back(static_cast<char>(std::tolower(ch)));
                        }
                    }
                    s.erase(lb, rb - lb + 1);
                    s = Trim(s);
                }
            }
            if (const std::size_t col = s.find(':'); col != std::string::npos) {
                sel.pseudo = ParsePseudo(s.substr(col + 1));
                s = Trim(s.substr(0, col));
            }
            if (!s.empty() && s[0] != '.') {
                const std::size_t dot = s.find('.');
                if (dot == std::string::npos) {
                    sel.tag = s;
                    s.clear();
                } else {
                    sel.tag = s.substr(0, dot);
                    s = s.substr(dot);
                }
            }
            if (!s.empty() && s[0] == '.') {
                const std::size_t dot2 = s.find('.', 1);
                if (dot2 == std::string::npos) {
                    sel.className = s.substr(1);
                } else {
                    sel.className = s.substr(1, dot2 - 1);
                    sel.modifierClass = s.substr(dot2 + 1);
                }
            }
            return sel;
        };

        auto selectorSpec = [](const SimpleSelector& sel) -> int {
            return (sel.tag.empty() ? 0 : 1)
                + (sel.className.empty() ? 0 : 10)
                + (sel.modifierClass.empty() ? 0 : 10)
                + (sel.pseudo == PseudoState::Normal ? 0 : 100)
                + (sel.themeFilter.empty() ? 0 : 5);
        };

        // Standard style rule (supports comma-separated selectors, '>' child & space descendant combinators)
        for (const auto& singleSel : SplitTopLevelCommas(selectorStr)) {
            if (singleSel.empty()) continue;
            StyleRule rule;
            std::string s = Trim(singleSel);

            if (const std::size_t gt = s.rfind('>'); gt != std::string::npos) {
                rule.ancestor = parseSimpleSelector(s.substr(0, gt));
                rule.target = parseSimpleSelector(s.substr(gt + 1));
                rule.directChildOnly = true;
            } else {
                // Check for descendant combinator (whitespace outside brackets)
                int bracketDepth = 0;
                std::size_t splitPos = std::string::npos;
                for (std::size_t k = 0; k < s.size(); ++k) {
                    if (s[k] == '[') ++bracketDepth;
                    else if (s[k] == ']') bracketDepth = std::max(0, bracketDepth - 1);
                    else if (bracketDepth == 0 && std::isspace(static_cast<unsigned char>(s[k]))) {
                        splitPos = k;
                    }
                }
                if (splitPos != std::string::npos) {
                    rule.ancestor = parseSimpleSelector(s.substr(0, splitPos));
                    rule.target = parseSimpleSelector(s.substr(splitPos + 1));
                    rule.directChildOnly = false;
                } else {
                    rule.target = parseSimpleSelector(s);
                }
            }

            rule.specificity = selectorSpec(rule.target)
                + (rule.ancestor ? (selectorSpec(*rule.ancestor) + (rule.directChildOnly ? 2 : 1)) : 0);

            std::stringstream ss(declBlock);
            std::string item;
            while (std::getline(ss, item, ';')) {
                const std::size_t col = item.find(':');
                if (col == std::string::npos) continue;
                ParseDeclaration(item.substr(0, col), item.substr(col + 1), rule.props);
            }
            m_rules.push_back(std::move(rule));
        }
    }

    return true;
}

void StyleSheet::MergeProps(ComputedStyle& dst, const StyleProps& src) {
    for (const auto mergeFn : GetStylePropertyRegistry().mergers) {
        mergeFn(dst, src);
    }
    if (!src.transitions.empty()) {
        dst.transitions.insert(dst.transitions.end(), src.transitions.begin(), src.transitions.end());
    }
}

ComputedStyle StyleSheet::Resolve(
    const std::string& tag,
    const std::vector<std::string>& classes,
    const std::vector<PseudoState>& activeStates,
    const StyleProps* inlineOverride,
    const std::vector<AncestorSnapshot>* ancestors) const {
    auto matchesSimple = [&](const SimpleSelector& sel,
                             const std::string& elTag,
                             const std::vector<std::string>& elClasses,
                             const std::vector<PseudoState>& elStates) -> bool {
        if (!sel.themeFilter.empty() && sel.themeFilter != m_theme) return false;
        if (!sel.tag.empty() && sel.tag != elTag) return false;
        if (!sel.className.empty() &&
            std::find(elClasses.begin(), elClasses.end(), sel.className) == elClasses.end()) {
            return false;
        }
        if (!sel.modifierClass.empty() &&
            std::find(elClasses.begin(), elClasses.end(), sel.modifierClass) == elClasses.end()) {
            return false;
        }
        if (sel.pseudo != PseudoState::Normal &&
            std::find(elStates.begin(), elStates.end(), sel.pseudo) == elStates.end()) {
            return false;
        }
        return true;
    };

    std::vector<const StyleRule*> matched;
    for (const auto& rule : m_rules) {
        if (!matchesSimple(rule.target, tag, classes, activeStates)) continue;
        if (rule.ancestor) {
            if (!ancestors || ancestors->empty()) continue;
            bool ancMatched = false;
            const std::size_t limit = rule.directChildOnly ? 1 : ancestors->size();
            for (std::size_t i = 0; i < limit; ++i) {
                const auto& a = (*ancestors)[i];
                if (a.classes && matchesSimple(*rule.ancestor, a.tag, *a.classes, a.states)) {
                    ancMatched = true;
                    break;
                }
            }
            if (!ancMatched) continue;
        }
        matched.push_back(&rule);
    }

    std::stable_sort(matched.begin(), matched.end(), [](const StyleRule* a, const StyleRule* b) {
        return a->specificity < b->specificity;
    });

    ComputedStyle out;
    for (const StyleRule* r : matched) {
        MergeProps(out, r->props);
    }
    if (inlineOverride) {
        MergeProps(out, *inlineOverride);
    }
    return out;
}

const KeyframeAnimation* StyleSheet::FindKeyframe(const std::string& name) const {
    auto it = m_keyframes.find(name);
    return (it != m_keyframes.end()) ? &it->second : nullptr;
}

} // namespace novaui3
