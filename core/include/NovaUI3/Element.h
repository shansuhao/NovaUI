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
    Divider,
    ItemsControl,
    Slot
};

struct EventBinding {
    std::string commandId;     // "{Command ...}"
    std::string methodName;    // Direct C++ ViewModel method name
    std::string playKeyframe;  // Optional "Anim.Play('name')"
};

class UIElement : public std::enable_shared_from_this<UIElement> {
public:
    UIElement(std::string tag, ElementType type);
    ~UIElement();

    UIElement(const UIElement&) = delete;
    UIElement& operator=(const UIElement&) = delete;

    // Identity & classes
    std::string id;
    std::string tag;
    ElementType type{ElementType::Box};
    std::vector<std::string> classes;

    // Content & semantics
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

    // Extensible custom variables & attached properties (shellCmd, appUrl, Grid.Row, etc.)
    ParamBag params;
    ParamBag attachedProps;

    // Style & animation
    StyleProps inlineStyle;
    ComputedStyle resolvedStyle;
    ElementAnimator animator;

    // Visual states
    bool hovered{false};
    bool pressed{false};
    bool selected{false};
    bool focused{false};

    // Declarative events
    EventBinding onClick;
    EventBinding onRightClick;
    EventBinding onMouseEnter;
    EventBinding onMouseLeave;
    EventBinding onMouseRelease;
    EventBinding onSubmit;

    // Tree structure
    void AddChild(std::shared_ptr<UIElement> child);
    void ClearChildren();
    [[nodiscard]] const std::vector<std::shared_ptr<UIElement>>& Children() const noexcept { return m_children; }
    [[nodiscard]] UIElement* Parent() const noexcept { return m_parent; }

    // Reactive subscriptions tied to element lifetime
    void AddSubscription(Subscription sub) { m_subs.Add(std::move(sub)); }

    // Style resolution & Yoga synchronization
    void RefreshStyle(const StyleSheet& sheet, bool immediateAnim = false);
    void SyncYogaStyle(IRenderBackend* backend);
    void ComputeLayout(float availableW, float availableH, IRenderBackend* backend);
    void CollectLayoutRects(float parentX, float parentY);

    [[nodiscard]] Rect LayoutRect() const noexcept { return m_layoutRect; }
    [[nodiscard]] YGNodeRef YogaNode() const noexcept { return m_ygNode; }

    // Animation tick
    bool TickAnimations(float dt);
    [[nodiscard]] bool HasActiveAnimations() const noexcept;

    // Hit testing (returns deepest visible interactive or matching element)
    [[nodiscard]] std::shared_ptr<UIElement> HitTest(float x, float y);

    // Emit platform-agnostic GPU RenderCommandList
    void Paint(RenderCommandList& out, const StyleSheet& sheet) const;

    // Lookup by id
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
