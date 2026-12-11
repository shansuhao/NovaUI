#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "NovaUI3/Types.h"

namespace novaui3 {

enum class FlexDirection : std::uint8_t { Column = 0, Row };
enum class AlignItems : std::uint8_t { Stretch = 0, FlexStart, Center, FlexEnd };
enum class JustifyContent : std::uint8_t { FlexStart = 0, Center, FlexEnd, SpaceBetween };

enum class PseudoState : std::uint8_t {
    Normal = 0,
    Hover,
    Pressed,
    Selected,
    Focused,
    Disabled
};

enum class TransitionCurve : std::uint8_t {
    Linear = 0,
    EaseOutCubic,
    Spring
};

struct TransitionSpec {
    std::string property;
    float durationSec{0.14f};
    TransitionCurve curve{TransitionCurve::EaseOutCubic};
    float springStiffness{380.0f};
    float springDamping{26.0f};
};

struct KeyframeStep {
    float t{0.0f};
    std::optional<float> opacity;
    std::optional<float> scale;
    std::optional<float> translateX;
    std::optional<float> translateY;
};

struct KeyframeAnimation {
    std::string name;
    float durationSec{0.22f};
    std::vector<KeyframeStep> steps;
};

struct StyleProps {
    std::optional<float> width;
    std::optional<float> height;
    std::optional<float> minWidth;
    std::optional<float> maxWidth;
    std::optional<float> minHeight;
    std::optional<float> maxHeight;
    std::optional<float> widthPercent;
    std::optional<float> heightPercent;
    std::optional<float> flexGrow;
    std::optional<float> flexShrink;
    std::optional<FlexDirection> flexDirection;
    std::optional<AlignItems> alignItems;
    std::optional<JustifyContent> justifyContent;
    std::optional<Edges> padding;
    std::optional<Edges> margin;
    std::optional<float> gap;

    std::optional<Color> background;
    std::optional<LinearGradientSpec> backgroundGradient;
    std::optional<float> borderWidth;
    std::optional<Color> borderColor;
    std::optional<Color> specularRimTop;
    std::optional<Color> specularRimBottom;
    std::optional<float> borderRadius;
    std::optional<ShadowSpec> shadowAmbient;
    std::optional<ShadowSpec> shadowContact;
    std::optional<bool> backdropBlur;
    std::optional<float> backdropBlurSigma;
    std::optional<bool> clipContent;

    std::optional<Color> color;
    std::optional<std::wstring> fontFamily;
    std::optional<float> fontSize;
    std::optional<FontWeight> fontWeight;
    std::optional<TextAlign> textAlign;

    std::optional<float> opacity;
    std::optional<float> scale;
    std::optional<float> translateX;
    std::optional<float> translateY;

    std::vector<TransitionSpec> transitions;
};

struct ComputedStyle {
    float width{-1.0f};
    float height{-1.0f};
    float minWidth{0.0f};
    float maxWidth{-1.0f};
    float minHeight{0.0f};
    float maxHeight{-1.0f};
    float widthPercent{-1.0f};
    float heightPercent{-1.0f};
    float flexGrow{0.0f};
    float flexShrink{1.0f};
    FlexDirection flexDirection{FlexDirection::Column};
    AlignItems alignItems{AlignItems::Stretch};
    JustifyContent justifyContent{JustifyContent::FlexStart};
    Edges padding{};
    Edges margin{};
    float gap{0.0f};

    Color background{0, 0, 0, 0};
    LinearGradientSpec backgroundGradient{};
    float borderWidth{0.0f};
    Color borderColor{0, 0, 0, 0};
    Color specularRimTop{0, 0, 0, 0};
    Color specularRimBottom{0, 0, 0, 0};
    float borderRadius{0.0f};
    ShadowSpec shadowAmbient{};
    ShadowSpec shadowContact{};
    bool backdropBlur{false};
    float backdropBlurSigma{28.0f};
    bool clipContent{false};

    Color color{245, 245, 247, 255};
    std::wstring fontFamily{L"Segoe UI Variable"};
    float fontSize{13.0f};
    FontWeight fontWeight{FontWeight::Regular};
    TextAlign textAlign{TextAlign::Left};

    float opacity{1.0f};
    float scale{1.0f};
    float translateX{0.0f};
    float translateY{0.0f};

    std::vector<TransitionSpec> transitions;
};

struct SimpleSelector {
    std::string tag;
    std::string className;
    std::string modifierClass;
    PseudoState pseudo{PseudoState::Normal};
    std::string themeFilter;

    [[nodiscard]] bool Empty() const noexcept {
        return tag.empty() && className.empty() && modifierClass.empty()
            && pseudo == PseudoState::Normal && themeFilter.empty();
    }
};

struct AncestorSnapshot {
    std::string tag;
    const std::vector<std::string>* classes{nullptr};
    std::vector<PseudoState> states;
};

struct StyleRule {
    SimpleSelector target;
    std::optional<SimpleSelector> ancestor;
    bool directChildOnly{false};
    StyleProps props;
    int specificity{0};
};

class StyleSheet {
public:
    bool LoadFromFile(const std::filesystem::path& path);
    bool LoadFromString(std::string_view nssText);
    void Clear();

    void SetTheme(std::string themeName);
    [[nodiscard]] const std::string& Theme() const noexcept { return m_theme; }

    [[nodiscard]] ComputedStyle Resolve(
        const std::string& tag,
        const std::vector<std::string>& classes,
        const std::vector<PseudoState>& activeStates,
        const StyleProps* inlineOverride = nullptr,
        const std::vector<AncestorSnapshot>* ancestors = nullptr) const;

    [[nodiscard]] const KeyframeAnimation* FindKeyframe(const std::string& name) const;
    [[nodiscard]] std::optional<Color> ParseColorValue(std::string_view raw) const;

    static void MergeProps(ComputedStyle& dst, const StyleProps& src);

private:
    std::string ResolveTokenVars(std::string_view raw) const;
    void ParseDeclaration(std::string_view key, std::string_view val, StyleProps& out) const;

    std::string m_theme{"dark"};
    std::vector<std::string> m_rawSources;
    std::unordered_map<std::string, std::string> m_rootTokens;
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> m_themeTokens;
    std::vector<StyleRule> m_rules;
    std::unordered_map<std::string, KeyframeAnimation> m_keyframes;
    bool ParseIntoInternal(std::string_view nssText);
};

} // namespace novaui3
