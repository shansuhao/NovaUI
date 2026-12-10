#include "NovaUI3/StyleSheet.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

namespace novaui3 {

namespace {

std::string Trim(std::string_view s) {
    std::size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    std::size_t b = s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return std::string(s.substr(a, b - a));
}

std::string ToLower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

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
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) return false;
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return LoadFromString(oss.str());
}

std::string StyleSheet::ResolveTokenVars(std::string_view raw) const {
    std::string cur(raw);
    for (int pass = 0; pass < 4; ++pass) {
        const std::size_t pos = cur.find("var(");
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

    if (key == "width") {
        if (val.ends_with("%")) out.widthPercent = ParsePx(val.substr(0, val.size() - 1));
        else if (val != "auto") out.width = ParsePx(val);
    } else if (key == "height") {
        if (val.ends_with("%")) out.heightPercent = ParsePx(val.substr(0, val.size() - 1));
        else if (val != "auto") out.height = ParsePx(val);
    } else if (key == "min-width") {
        out.minWidth = ParsePx(val);
    } else if (key == "max-width") {
        out.maxWidth = ParsePx(val);
    } else if (key == "min-height") {
        out.minHeight = ParsePx(val);
    } else if (key == "max-height") {
        out.maxHeight = ParsePx(val);
    } else if (key == "flex-grow") {
        out.flexGrow = ParsePx(val);
    } else if (key == "flex-shrink") {
        out.flexShrink = ParsePx(val, 1.0f);
    } else if (key == "flex-direction") {
        out.flexDirection = (ToLower(val) == "row") ? FlexDirection::Row : FlexDirection::Column;
    } else if (key == "align-items") {
        const std::string low = ToLower(val);
        if (low == "center") out.alignItems = AlignItems::Center;
        else if (low == "flex-start" || low == "start") out.alignItems = AlignItems::FlexStart;
        else if (low == "flex-end" || low == "end") out.alignItems = AlignItems::FlexEnd;
        else out.alignItems = AlignItems::Stretch;
    } else if (key == "justify-content") {
        const std::string low = ToLower(val);
        if (low == "center") out.justifyContent = JustifyContent::Center;
        else if (low == "flex-end" || low == "end") out.justifyContent = JustifyContent::FlexEnd;
        else if (low == "space-between") out.justifyContent = JustifyContent::SpaceBetween;
        else out.justifyContent = JustifyContent::FlexStart;
    } else if (key == "padding") {
        out.padding = ParseEdges(val);
    } else if (key == "margin") {
        out.margin = ParseEdges(val);
    } else if (key == "gap") {
        out.gap = ParsePx(val);
    } else if (key == "background" || key == "background-color") {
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
    } else if (key == "border-width") {
        out.borderWidth = ParsePx(val);
    } else if (key == "border-color") {
        if (auto c = ParseRawColor(val)) out.borderColor = *c;
    } else if (key == "border") {
        auto parts = SplitWhitespace(val);
        if (!parts.empty()) out.borderWidth = ParsePx(parts[0]);
        if (parts.size() >= 2) {
            if (auto c = ParseRawColor(parts.back())) out.borderColor = *c;
        }
    } else if (key == "specular-rim-top") {
        if (auto c = ParseRawColor(val)) out.specularRimTop = *c;
    } else if (key == "specular-rim-bottom") {
        if (auto c = ParseRawColor(val)) out.specularRimBottom = *c;
    } else if (key == "border-radius" || key == "radius") {
        out.borderRadius = ParsePx(val);
    } else if (key == "shadow" || key == "box-shadow") {
        // Supports single or dual-layer comma-separated shadow: "0 14px 34px rgba(...), 0 2px 6px rgba(...)"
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
    } else if (key == "backdrop-blur") {
        const std::string low = ToLower(val);
        if (low == "none" || low == "0" || low == "false") {
            out.backdropBlur = false;
        } else {
            out.backdropBlur = true;
            out.backdropBlurSigma = ParsePx(val, 28.0f);
        }
    } else if (key == "overflow" || key == "clip") {
        const std::string low = ToLower(val);
        out.clipContent = (low == "hidden" || low == "true");
    } else if (key == "color") {
        if (auto c = ParseRawColor(val)) out.color = *c;
    } else if (key == "font-family") {
        out.fontFamily = Utf8ToWide(val);
    } else if (key == "font-size") {
        out.fontSize = ParsePx(val, 13.0f);
    } else if (key == "font-weight") {
        const int w = static_cast<int>(ParsePx(val, 400.0f));
        if (w >= 700) out.fontWeight = FontWeight::Bold;
        else if (w >= 600) out.fontWeight = FontWeight::SemiBold;
        else if (w >= 500) out.fontWeight = FontWeight::Medium;
        else out.fontWeight = FontWeight::Regular;
    } else if (key == "text-align") {
        const std::string low = ToLower(val);
        if (low == "center") out.textAlign = TextAlign::Center;
        else if (low == "right") out.textAlign = TextAlign::Right;
        else out.textAlign = TextAlign::Left;
    } else if (key == "opacity") {
        out.opacity = ParsePx(val, 1.0f);
    } else if (key == "scale") {
        out.scale = ParsePx(val, 1.0f);
    } else if (key == "translate-x") {
        out.translateX = ParsePx(val, 0.0f);
    } else if (key == "translate-y") {
        out.translateY = ParsePx(val, 0.0f);
    } else if (key == "transition") {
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
    if (src.width) dst.width = *src.width;
    if (src.height) dst.height = *src.height;
    if (src.minWidth) dst.minWidth = *src.minWidth;
    if (src.maxWidth) dst.maxWidth = *src.maxWidth;
    if (src.minHeight) dst.minHeight = *src.minHeight;
    if (src.maxHeight) dst.maxHeight = *src.maxHeight;
    if (src.widthPercent) dst.widthPercent = *src.widthPercent;
    if (src.heightPercent) dst.heightPercent = *src.heightPercent;
    if (src.flexGrow) dst.flexGrow = *src.flexGrow;
    if (src.flexShrink) dst.flexShrink = *src.flexShrink;
    if (src.flexDirection) dst.flexDirection = *src.flexDirection;
    if (src.alignItems) dst.alignItems = *src.alignItems;
    if (src.justifyContent) dst.justifyContent = *src.justifyContent;
    if (src.padding) dst.padding = *src.padding;
    if (src.margin) dst.margin = *src.margin;
    if (src.gap) dst.gap = *src.gap;

    if (src.background) dst.background = *src.background;
    if (src.backgroundGradient) dst.backgroundGradient = *src.backgroundGradient;
    if (src.borderWidth) dst.borderWidth = *src.borderWidth;
    if (src.borderColor) dst.borderColor = *src.borderColor;
    if (src.specularRimTop) dst.specularRimTop = *src.specularRimTop;
    if (src.specularRimBottom) dst.specularRimBottom = *src.specularRimBottom;
    if (src.borderRadius) dst.borderRadius = *src.borderRadius;
    if (src.shadowAmbient) dst.shadowAmbient = *src.shadowAmbient;
    if (src.shadowContact) dst.shadowContact = *src.shadowContact;
    if (src.backdropBlur) dst.backdropBlur = *src.backdropBlur;
    if (src.backdropBlurSigma) dst.backdropBlurSigma = *src.backdropBlurSigma;
    if (src.clipContent) dst.clipContent = *src.clipContent;

    if (src.color) dst.color = *src.color;
    if (src.fontFamily) dst.fontFamily = *src.fontFamily;
    if (src.fontSize) dst.fontSize = *src.fontSize;
    if (src.fontWeight) dst.fontWeight = *src.fontWeight;
    if (src.textAlign) dst.textAlign = *src.textAlign;

    if (src.opacity) dst.opacity = *src.opacity;
    if (src.scale) dst.scale = *src.scale;
    if (src.translateX) dst.translateX = *src.translateX;
    if (src.translateY) dst.translateY = *src.translateY;

    if (!src.transitions.empty()) {
        for (const auto& t : src.transitions) {
            dst.transitions.push_back(t);
        }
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
