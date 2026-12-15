#pragma once

#include <yoga/Yoga.h>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "NovaUI3/Animator.h"
#include "NovaUI3/FrameArena.h"
#include "NovaUI3/Primitives.h"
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
    std::string commandId;     // "{Command ...}"
    std::string methodName;    // Direct C++ ViewModel method name
    std::string playKeyframe;  // Optional "Anim.Play('name')"
};

class UIElement : public std::enable_shared_from_this<UIElement> {
public:
    UIElement(std::string tag, ElementType type);
    virtual ~UIElement();

    UIElement(const UIElement&) = delete;
    UIElement& operator=(const UIElement&) = delete;

    // Identity, generational handle & dirty tracking (v0.6.5 unified core)
    ElementHandle handle{};
    DirtyFlags dirtyFlags{DirtyFlags::Layout | DirtyFlags::Paint};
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

    // Control & Scroll/Virtualization state (v0.2 - v0.4)
    std::string keyValue;               // KeyField value for ItemsControl incremental diff
    bool checked{false};                // ToggleSwitch state
    float toggleAnim{0.0f};             // 0.0 (off) .. 1.0 (on) spring-interpolated
    float sliderValue{0.5f};            // Slider current value
    float sliderMin{0.0f};
    float sliderMax{1.0f};
    std::size_t caretPos{0};            // TextInput caret index
    std::size_t selectionAnchor{0};     // TextInput selection anchor
    float caretBlinkTimer{0.0f};
    float scrollOffsetY{0.0f};          // ScrollView / VirtualizingList current scroll Y
    float targetScrollOffsetY{0.0f};    // Smooth scroll target Y
    float contentHeight{0.0f};          // Full scrollable content height
    float scrollbarOpacity{0.0f};       // Overlay scrollbar fade (0..1)
    float scrollbarIdleTimer{0.0f};
    float virtualItemHeight{32.0f};     // VirtualizingList fixed row height
    std::size_t virtualTotalCount{0};
    std::size_t virtualStartIndex{0};
    std::size_t virtualEndIndex{0};
    std::function<void(std::size_t, std::size_t)> onVirtualRangeChanged;

    // Declarative events
    EventBinding onClick;
    EventBinding onRightClick;
    EventBinding onMouseEnter;
    EventBinding onMouseLeave;
    EventBinding onMouseRelease;
    EventBinding onSubmit;
    EventBinding onChange;              // ToggleSwitch / Slider / TextInput value changed
    EventBinding onDrop;                // File/path drag-and-drop (WM_DROPFILES)

    // Tree structure
    void AddChild(std::shared_ptr<UIElement> child);
    void ClearChildren();
    [[nodiscard]] const std::vector<std::shared_ptr<UIElement>>& Children() const noexcept { return m_children; }
    [[nodiscard]] UIElement* Parent() const noexcept { return m_parent; }

    // Scroll helpers
    [[nodiscard]] float MaxScrollY() const noexcept;
    bool ScrollBy(float deltaY);
    [[nodiscard]] std::shared_ptr<UIElement> HitTestScrollContainer(float x, float y);

    // Reactive subscriptions tied to element lifetime
    void AddSubscription(Subscription sub) { m_subs.Add(std::move(sub)); }

    // Style resolution & Yoga synchronization
    void RefreshStyle(const StyleSheet& sheet, bool immediateAnim = false);
    void SyncYogaStyle(IRenderBackend* backend);
    void ComputeLayout(float availableW, float availableH, IRenderBackend* backend);
    void CollectLayoutRects(float parentX, float parentY);

    [[nodiscard]] Rect LayoutRect() const noexcept { return m_layoutRect; }
    void SetLayoutRect(const Rect& r) noexcept { m_layoutRect = r; }
    void ArrangeToRect(const Rect& r, IRenderBackend* backend);
    [[nodiscard]] YGNodeRef YogaNode() const noexcept { return m_ygNode; }

    // Extensible Widget Hooks (Zero bloat in UIElement base class)
    virtual bool ApplyXmlAttribute(std::string_view /*name*/, std::string_view /*evalVal*/, const StyleSheet& /*sheet*/) { return false; }
    virtual bool OnCustomArrange(const Rect& /*bounds*/, IRenderBackend* /*backend*/) { return false; }
    virtual void PaintCustomContent(RenderCommandList& /*out*/, const StyleSheet& /*sheet*/) const {}
    virtual bool OnClickActivate() { return false; }
    virtual bool OnTickCustom(float /*dt*/) { return false; }
    [[nodiscard]] virtual bool HasCustomAnimation() const noexcept { return false; }

    // Animation tick
    bool TickAnimations(float dt);
    [[nodiscard]] bool HasActiveAnimations() const noexcept;

    // Hit testing (returns deepest visible interactive or matching element)
    [[nodiscard]] std::shared_ptr<UIElement> HitTest(float x, float y);

    // Generational handle lifecycle & 3-tier dirty tracking (v0.6.5)
    void AttachRegistry(ElementHandleRegistry* registry);
    void MarkDirty(DirtyFlags flags) noexcept { dirtyFlags |= flags; }
    void ClearDirtyFlags() noexcept { dirtyFlags = DirtyFlags::None; }

    // Emit platform-agnostic GPU RenderCommandList (legacy v0.5 path)
    void Paint(RenderCommandList& out, const StyleSheet& sheet) const;

    // Emit self-contained UTF-8 RenderSnapshot into ChunkedArena (v0.6.5 unified zero-alloc path)
    void EmitSnapshot(RenderSnapshot& out, const StyleSheet& sheet) const;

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

    struct TextMeasureStamp {
        std::wstring text;
        std::wstring placeholder;
        std::wstring fontFamily;
        float fontSize{-1.0f};
        FontWeight fontWeight{FontWeight::Regular};
        bool valid{false};

        bool Matches(const UIElement& el) const noexcept {
            return valid
                && text == el.text
                && placeholder == el.placeholder
                && fontFamily == el.resolvedStyle.fontFamily
                && fontSize == el.resolvedStyle.fontSize
                && fontWeight == el.resolvedStyle.fontWeight;
        }
        void Capture(const UIElement& el) {
            text = el.text;
            placeholder = el.placeholder;
            fontFamily = el.resolvedStyle.fontFamily;
            fontSize = el.resolvedStyle.fontSize;
            fontWeight = el.resolvedStyle.fontWeight;
            valid = true;
        }
    };

    YGNodeRef m_ygNode{nullptr};
    ElementHandleRegistry* m_registry{nullptr};
    UIElement* m_parent{nullptr};
    std::vector<std::shared_ptr<UIElement>> m_children;
    Rect m_layoutRect{};
    IRenderBackend* m_measureBackend{nullptr};
    TextMeasureStamp m_textMeasureStamp;
    SubscriptionScope m_subs;
};

} // namespace novaui3
