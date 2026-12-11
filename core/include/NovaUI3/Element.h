#pragma once

#include <yoga/Yoga.h>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "NovaUI3/Animator.h"
#include "NovaUI3/Reactive.h"
#include "NovaUI3/RenderBackend.h"
#include "NovaUI3/StyleSheet.h"
#include "NovaUI3/Types.h"

namespace novaui3 {

enum class ElementType : std::uint8_t {
    Box = 0,
    Border,
    VStack,
    HStack,
    Text,
    Icon,
    Button,
    TextInput,
    ToggleSwitch,
    Slider,
    Divider,
    ScrollView,
    VirtualizingList,
    ItemsControl,
    Slot
};

struct EventBinding {
    std::string commandId;
    std::string methodName;
    std::string playKeyframe;
};

class UIElement : public std::enable_shared_from_this<UIElement> {
public:
    UIElement(std::string tag, ElementType type);
    ~UIElement();

    UIElement(const UIElement&) = delete;
    UIElement& operator=(const UIElement&) = delete;

    std::string id;
    std::string tag;
    ElementType type{ElementType::Box};
    std::vector<std::string> classes;

    std::wstring text;
    std::wstring placeholder;
    std::wstring tooltip;
    std::string iconName;
    std::wstring nativeIconPath;
    int nativeIconIndex{0};
    bool visible{true};
    bool enabled{true};
    bool interactive{false};
    bool focusable{false};

    ParamBag params;
    ParamBag attachedProps;

    StyleProps inlineStyle;
    ComputedStyle resolvedStyle;
    ElementAnimator animator;

    bool hovered{false};
    bool pressed{false};
    bool selected{false};
    bool focused{false};

    std::string keyValue;
    bool checked{false};
    float toggleAnim{0.0f};
    float sliderValue{0.5f};
    float sliderMin{0.0f};
    float sliderMax{1.0f};
    std::size_t caretPos{0};
    std::size_t selectionAnchor{0};
    float caretBlinkTimer{0.0f};
    float scrollOffsetY{0.0f};
    float targetScrollOffsetY{0.0f};
    float contentHeight{0.0f};
    float scrollbarOpacity{0.0f};
    float scrollbarIdleTimer{0.0f};
    float virtualItemHeight{32.0f};
    std::size_t virtualTotalCount{0};
    std::size_t virtualStartIndex{0};
    std::size_t virtualEndIndex{0};
    std::function<void(std::size_t, std::size_t)> onVirtualRangeChanged;

    EventBinding onClick;
    EventBinding onRightClick;
    EventBinding onMouseEnter;
    EventBinding onMouseLeave;
    EventBinding onMouseRelease;
    EventBinding onSubmit;
    EventBinding onChange;
    EventBinding onDrop;

    void AddChild(std::shared_ptr<UIElement> child);
    void ClearChildren();
    [[nodiscard]] const std::vector<std::shared_ptr<UIElement>>& Children() const noexcept { return m_children; }
    [[nodiscard]] UIElement* Parent() const noexcept { return m_parent; }

    [[nodiscard]] float MaxScrollY() const noexcept;
    bool ScrollBy(float deltaY);
    [[nodiscard]] std::shared_ptr<UIElement> HitTestScrollContainer(float x, float y);

    void AddSubscription(Subscription sub) { m_subs.Add(std::move(sub)); }

    void RefreshStyle(const StyleSheet& sheet, bool immediateAnim = false);
    void SyncYogaStyle(IRenderBackend* backend);
    void ComputeLayout(float availableW, float availableH, IRenderBackend* backend);
    void CollectLayoutRects(float parentX, float parentY);

    [[nodiscard]] Rect LayoutRect() const noexcept { return m_layoutRect; }
    [[nodiscard]] YGNodeRef YogaNode() const noexcept { return m_ygNode; }

    bool TickAnimations(float dt);
    [[nodiscard]] bool HasActiveAnimations() const noexcept;

    [[nodiscard]] std::shared_ptr<UIElement> HitTest(float x, float y);
    void Paint(RenderCommandList& out, const StyleSheet& sheet) const;
    [[nodiscard]] std::shared_ptr<UIElement> FindById(const std::string& targetId);

private:
    void ApplyYogaDimensions();
    static YGSize MeasureTextNodeCallback(
        YGNodeConstRef node,
        float width,
        YGMeasureMode widthMode,
        float height,
        YGMeasureMode heightMode);

    YGNodeRef m_ygNode{nullptr};
    UIElement* m_parent{nullptr};
    std::vector<std::shared_ptr<UIElement>> m_children;
    Rect m_layoutRect{};
    IRenderBackend* m_measureBackend{nullptr};
    SubscriptionScope m_subs;
};

} // namespace novaui3
