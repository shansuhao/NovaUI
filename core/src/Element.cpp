#include "NovaUI3/Element.h"
#include <algorithm>
#include <cmath>

namespace novaui3 {

UIElement::UIElement(std::string t, ElementType et)
    : tag(std::move(t)), type(et), m_ygNode(YGNodeNew()) {
    YGNodeSetContext(m_ygNode, this);
    if (type == ElementType::HStack) {
        resolvedStyle.flexDirection = FlexDirection::Row;
    } else if (type == ElementType::Button || type == ElementType::TextInput
               || type == ElementType::ToggleSwitch || type == ElementType::Slider) {
        interactive = true;
        focusable = true;
    }
}

UIElement::~UIElement() {
    m_subs.Clear();
    ClearChildren();
    if (m_registry && handle.Valid()) {
        m_registry->Unregister(handle);
        handle = ElementHandle{};
    }
    if (m_ygNode) {
        YGNodeSetContext(m_ygNode, nullptr);
        YGNodeFree(m_ygNode);
        m_ygNode = nullptr;
    }
}

void UIElement::AttachRegistry(ElementHandleRegistry* registry) {
    if (m_registry && handle.Valid()) {
        m_registry->Unregister(handle);
        handle = ElementHandle{};
    }
    m_registry = registry;
    if (m_registry) {
        handle = m_registry->Register(this);
    }
}

void UIElement::AddChild(std::shared_ptr<UIElement> child) {
    if (!child || child.get() == this) return;
    if (child->m_parent == this) return;
    if (child->m_parent) {
        UIElement* oldParent = child->m_parent;
        YGNodeRemoveChild(oldParent->m_ygNode, child->m_ygNode);
        auto& siblings = oldParent->m_children;
        siblings.erase(
            std::remove_if(siblings.begin(), siblings.end(), [&](const std::shared_ptr<UIElement>& p) {
                return p.get() == child.get();
            }),
            siblings.end());
        child->m_parent = nullptr;
    }
    child->m_parent = this;
    YGNodeInsertChild(m_ygNode, child->m_ygNode, YGNodeGetChildCount(m_ygNode));
    m_children.push_back(std::move(child));
}

void UIElement::ClearChildren() {
    YGNodeRemoveAllChildren(m_ygNode);
    for (auto& c : m_children) {
        c->m_parent = nullptr;
    }
    m_children.clear();
}

void UIElement::RefreshStyle(const StyleSheet& sheet, bool immediateAnim) {
    auto buildStates = [](const UIElement* el) {
        std::vector<PseudoState> st;
        if (!el->enabled) {
            st.push_back(PseudoState::Disabled);
        } else {
            if (el->hovered) st.push_back(PseudoState::Hover);
            if (el->selected) st.push_back(PseudoState::Selected);
            if (el->focused) st.push_back(PseudoState::Focused);
            if (el->pressed) st.push_back(PseudoState::Pressed);
        }
        return st;
    };

    std::vector<PseudoState> states = buildStates(this);

    std::vector<AncestorSnapshot> ancestors;
    for (UIElement* p = m_parent; p != nullptr; p = p->m_parent) {
        AncestorSnapshot snap;
        snap.tag = p->tag;
        snap.classes = &p->classes;
        snap.states = buildStates(p);
        ancestors.push_back(std::move(snap));
    }

    ComputedStyle target = sheet.Resolve(tag, classes, states, &inlineStyle, &ancestors);
    if (type == ElementType::HStack && !inlineStyle.flexDirection.has_value()) {
        bool hasRuleRow = (target.flexDirection == FlexDirection::Row);
        if (!hasRuleRow) {
            target.flexDirection = FlexDirection::Row;
        }
    }
    if (type == ElementType::ScrollView || type == ElementType::VirtualizingList) {
        target.clipContent = true;
    }

    resolvedStyle = target;
    animator.SyncTargets(resolvedStyle, immediateAnim);
    animator.ApplyTo(resolvedStyle);
    if (type == ElementType::ToggleSwitch && immediateAnim) {
        toggleAnim = checked ? 1.0f : 0.0f;
    }

    for (auto& c : m_children) {
        c->RefreshStyle(sheet, immediateAnim);
    }
}

YGSize UIElement::MeasureTextNodeCallback(
    YGNodeConstRef node,
    float width,
    YGMeasureMode widthMode,
    float /*height*/,
    YGMeasureMode /*heightMode*/) {
    auto* self = static_cast<UIElement*>(YGNodeGetContext(node));
    if (!self) return YGSize{0.0f, 0.0f};

    const std::wstring& txt = !self->text.empty() ? self->text : self->placeholder;
    const float maxW = (widthMode == YGMeasureModeUndefined) ? 10000.0f : std::max(1.0f, width);

    Vec2 sz{0.0f, self->resolvedStyle.fontSize * 1.35f};
    if (self->m_measureBackend && !txt.empty()) {
        sz = self->m_measureBackend->MeasureText(
            txt,
            self->resolvedStyle.fontFamily,
            self->resolvedStyle.fontSize,
            self->resolvedStyle.fontWeight,
            maxW);
    } else if (!txt.empty()) {
        sz.x = static_cast<float>(txt.size()) * self->resolvedStyle.fontSize * 0.6f;
        sz.y = self->resolvedStyle.fontSize * 1.35f;
    }

    if (widthMode == YGMeasureModeExactly) sz.x = width;
    else if (widthMode == YGMeasureModeAtMost) sz.x = std::min(sz.x, width);

    return YGSize{std::ceil(sz.x), std::ceil(sz.y)};
}

void UIElement::ApplyYogaDimensions() {
    const auto& s = resolvedStyle;
    YGNodeStyleSetDisplay(m_ygNode, visible ? YGDisplayFlex : YGDisplayNone);

    YGNodeStyleSetFlexDirection(
        m_ygNode,
        s.flexDirection == FlexDirection::Row ? YGFlexDirectionRow : YGFlexDirectionColumn);

    switch (s.alignItems) {
    case AlignItems::FlexStart: YGNodeStyleSetAlignItems(m_ygNode, YGAlignFlexStart); break;
    case AlignItems::Center:    YGNodeStyleSetAlignItems(m_ygNode, YGAlignCenter); break;
    case AlignItems::FlexEnd:   YGNodeStyleSetAlignItems(m_ygNode, YGAlignFlexEnd); break;
    case AlignItems::Stretch:   YGNodeStyleSetAlignItems(m_ygNode, YGAlignStretch); break;
    }

    switch (s.justifyContent) {
    case JustifyContent::FlexStart:    YGNodeStyleSetJustifyContent(m_ygNode, YGJustifyFlexStart); break;
    case JustifyContent::Center:       YGNodeStyleSetJustifyContent(m_ygNode, YGJustifyCenter); break;
    case JustifyContent::FlexEnd:      YGNodeStyleSetJustifyContent(m_ygNode, YGJustifyFlexEnd); break;
    case JustifyContent::SpaceBetween: YGNodeStyleSetJustifyContent(m_ygNode, YGJustifySpaceBetween); break;
    }

    if (s.widthPercent >= 0.0f) YGNodeStyleSetWidthPercent(m_ygNode, s.widthPercent);
    else if (s.width >= 0.0f)   YGNodeStyleSetWidth(m_ygNode, s.width);
    else                        YGNodeStyleSetWidthAuto(m_ygNode);

    if (s.heightPercent >= 0.0f) YGNodeStyleSetHeightPercent(m_ygNode, s.heightPercent);
    else if (s.height >= 0.0f)   YGNodeStyleSetHeight(m_ygNode, s.height);
    else                         YGNodeStyleSetHeightAuto(m_ygNode);

    if (s.minWidth > 0.0f)  YGNodeStyleSetMinWidth(m_ygNode, s.minWidth);
    if (s.maxWidth > 0.0f)  YGNodeStyleSetMaxWidth(m_ygNode, s.maxWidth);
    if (s.minHeight > 0.0f) YGNodeStyleSetMinHeight(m_ygNode, s.minHeight);
    if (s.maxHeight > 0.0f) YGNodeStyleSetMaxHeight(m_ygNode, s.maxHeight);

    YGNodeStyleSetFlexGrow(m_ygNode, s.flexGrow);
    YGNodeStyleSetFlexShrink(m_ygNode, s.flexShrink);

    YGNodeStyleSetPadding(m_ygNode, YGEdgeTop, s.padding.top);
    YGNodeStyleSetPadding(m_ygNode, YGEdgeRight, s.padding.right);
    YGNodeStyleSetPadding(m_ygNode, YGEdgeBottom, s.padding.bottom);
    YGNodeStyleSetPadding(m_ygNode, YGEdgeLeft, s.padding.left);

    YGNodeStyleSetMargin(m_ygNode, YGEdgeTop, s.margin.top);
    YGNodeStyleSetMargin(m_ygNode, YGEdgeRight, s.margin.right);
    YGNodeStyleSetMargin(m_ygNode, YGEdgeBottom, s.margin.bottom);
    YGNodeStyleSetMargin(m_ygNode, YGEdgeLeft, s.margin.left);

    YGNodeStyleSetGap(m_ygNode, YGGutterAll, s.gap);
}

void UIElement::SyncYogaStyle(IRenderBackend* backend) {
    m_measureBackend = backend;
    ApplyYogaDimensions();

    const bool needsTextMeasure =
        m_children.empty() &&
        (type == ElementType::Text || type == ElementType::TextInput ||
         ((type == ElementType::Button || type == ElementType::Box) && !text.empty()));
    if (needsTextMeasure) {
        if (!YGNodeHasMeasureFunc(m_ygNode)) {
            YGNodeSetMeasureFunc(m_ygNode, &UIElement::MeasureTextNodeCallback);
            m_textMeasureStamp.valid = false;
        }
        if (!m_textMeasureStamp.Matches(*this)) {
            m_textMeasureStamp.Capture(*this);
            YGNodeMarkDirty(m_ygNode);
        }
    } else {
        if (YGNodeHasMeasureFunc(m_ygNode)) {
            YGNodeSetMeasureFunc(m_ygNode, nullptr);
        }
        m_textMeasureStamp.valid = false;
    }

    for (auto& c : m_children) {
        c->SyncYogaStyle(backend);
    }
}

void UIElement::ComputeLayout(float availableW, float availableH, IRenderBackend* backend) {
    SyncYogaStyle(backend);
    const float w = (availableW > 0.0f) ? availableW : YGUndefined;
    const float h = (availableH > 0.0f) ? availableH : YGUndefined;
    YGNodeCalculateLayout(m_ygNode, w, h, YGDirectionLTR);
    CollectLayoutRects(0.0f, 0.0f);
}

float UIElement::MaxScrollY() const noexcept {
    return std::max(0.0f, contentHeight - m_layoutRect.h);
}

bool UIElement::ScrollBy(float deltaY) {
    if (type != ElementType::ScrollView && type != ElementType::VirtualizingList) return false;
    const float maxY = MaxScrollY();
    const float next = std::clamp(targetScrollOffsetY + deltaY, 0.0f, maxY);
    scrollbarOpacity = 1.0f;
    scrollbarIdleTimer = 0.0f;
    if (std::fabs(next - targetScrollOffsetY) < 0.05f && std::fabs(next - scrollOffsetY) < 0.05f) {
        return false;
    }
    targetScrollOffsetY = next;
    return true;
}

std::shared_ptr<UIElement> UIElement::HitTestScrollContainer(float x, float y) {
    if (!visible || !m_layoutRect.Contains(x, y)) return nullptr;
    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it) {
        if (auto hit = (*it)->HitTestScrollContainer(x, y)) return hit;
    }
    if (type == ElementType::ScrollView || type == ElementType::VirtualizingList) {
        return shared_from_this();
    }
    return nullptr;
}

void UIElement::CollectLayoutRects(float parentX, float parentY) {
    const float lx = YGNodeLayoutGetLeft(m_ygNode);
    const float ly = YGNodeLayoutGetTop(m_ygNode);
    const float lw = YGNodeLayoutGetWidth(m_ygNode);
    const float lh = YGNodeLayoutGetHeight(m_ygNode);

    m_layoutRect = Rect{parentX + lx, parentY + ly, lw, lh};

    if (type == ElementType::ScrollView) {
        float maxBottom = 0.0f;
        for (const auto& c : m_children) {
            if (!c->visible) continue;
            const float cb = YGNodeLayoutGetTop(c->m_ygNode) + YGNodeLayoutGetHeight(c->m_ygNode);
            maxBottom = std::max(maxBottom, cb);
        }
        contentHeight = maxBottom + resolvedStyle.padding.bottom;
        const float maxY = MaxScrollY();
        scrollOffsetY = std::clamp(scrollOffsetY, 0.0f, maxY);
        targetScrollOffsetY = std::clamp(targetScrollOffsetY, 0.0f, maxY);
        for (auto& c : m_children) {
            c->CollectLayoutRects(m_layoutRect.x, m_layoutRect.y - scrollOffsetY);
        }
        return;
    }

    if (type == ElementType::VirtualizingList) {
        contentHeight = static_cast<float>(virtualTotalCount) * std::max(1.0f, virtualItemHeight)
            + resolvedStyle.padding.top + resolvedStyle.padding.bottom;
        const float maxY = MaxScrollY();
        scrollOffsetY = std::clamp(scrollOffsetY, 0.0f, maxY);
        targetScrollOffsetY = std::clamp(targetScrollOffsetY, 0.0f, maxY);

        // Compute visible index range with overscan=3
        if (virtualTotalCount > 0 && virtualItemHeight > 0.5f && m_layoutRect.h > 0.5f) {
            const int firstVis = std::max(0, static_cast<int>(std::floor(scrollOffsetY / virtualItemHeight)) - 3);
            const int lastVis = std::min(
                static_cast<int>(virtualTotalCount),
                static_cast<int>(std::ceil((scrollOffsetY + m_layoutRect.h) / virtualItemHeight)) + 3);
            if (onVirtualRangeChanged &&
                (static_cast<std::size_t>(firstVis) != virtualStartIndex ||
                 static_cast<std::size_t>(lastVis) != virtualEndIndex)) {
                onVirtualRangeChanged(static_cast<std::size_t>(firstVis), static_cast<std::size_t>(lastVis));
                // Newly materialized children need immediate Yoga layout within this viewport!
                for (auto& c : m_children) {
                    c->SyncYogaStyle(m_measureBackend);
                    YGNodeStyleSetFlexShrink(c->m_ygNode, 0.0f);
                }
                const float availW = std::max(0.0f, m_layoutRect.w - resolvedStyle.padding.left - resolvedStyle.padding.right);
                for (auto& c : m_children) {
                    YGNodeCalculateLayout(c->m_ygNode, availW, virtualItemHeight, YGDirectionLTR);
                }
            }
        }

        const float padLeft = resolvedStyle.padding.left;
        for (std::size_t i = 0; i < m_children.size(); ++i) {
            const float rowTop = resolvedStyle.padding.top
                + static_cast<float>(virtualStartIndex + i) * virtualItemHeight - scrollOffsetY;
            const float childTopYoga = YGNodeLayoutGetTop(m_children[i]->m_ygNode);
            const float childLeftYoga = YGNodeLayoutGetLeft(m_children[i]->m_ygNode);
            m_children[i]->CollectLayoutRects(
                m_layoutRect.x + padLeft - childLeftYoga,
                m_layoutRect.y + rowTop - childTopYoga);
        }
        return;
    }

    if (OnCustomArrange(m_layoutRect, m_measureBackend)) {
        return;
    }

    for (auto& c : m_children) {
        c->CollectLayoutRects(m_layoutRect.x, m_layoutRect.y);
    }
}

void UIElement::ArrangeToRect(const Rect& r, IRenderBackend* backend) {
    m_measureBackend = backend;
    m_layoutRect = r;
    if (OnCustomArrange(m_layoutRect, backend)) {
        return;
    }
    if (!m_children.empty()) {
        SyncYogaStyle(backend);
        YGNodeCalculateLayout(m_ygNode, std::max(0.0f, r.w), std::max(0.0f, r.h), YGDirectionLTR);
        for (auto& c : m_children) {
            c->CollectLayoutRects(r.x, r.y);
        }
    }
}

bool UIElement::TickAnimations(float dt) {
    bool changed = animator.Update(dt);
    if (changed) {
        animator.ApplyTo(resolvedStyle);
    }
    changed |= OnTickCustom(dt);

    // Smooth scroll interpolation & overlay scrollbar fade
    if (type == ElementType::ScrollView || type == ElementType::VirtualizingList) {
        const float diff = targetScrollOffsetY - scrollOffsetY;
        if (std::fabs(diff) > 0.25f) {
            const float alpha = 1.0f - std::exp(-18.0f * dt);
            scrollOffsetY += diff * alpha;
            CollectLayoutRects(m_layoutRect.x - YGNodeLayoutGetLeft(m_ygNode),
                               m_layoutRect.y - YGNodeLayoutGetTop(m_ygNode));
            changed = true;
        } else if (std::fabs(diff) > 0.001f) {
            scrollOffsetY = targetScrollOffsetY;
            CollectLayoutRects(m_layoutRect.x - YGNodeLayoutGetLeft(m_ygNode),
                               m_layoutRect.y - YGNodeLayoutGetTop(m_ygNode));
            changed = true;
        }
        if (scrollbarOpacity > 0.001f) {
            scrollbarIdleTimer += dt;
            if (scrollbarIdleTimer > 0.9f) {
                scrollbarOpacity = std::max(0.0f, scrollbarOpacity - dt * 2.5f);
                changed = true;
            }
        }
    }

    // ToggleSwitch thumb spring
    if (type == ElementType::ToggleSwitch) {
        const float target = checked ? 1.0f : 0.0f;
        const float diff = target - toggleAnim;
        if (std::fabs(diff) > 0.002f) {
            toggleAnim += diff * (1.0f - std::exp(-16.0f * dt));
            changed = true;
        } else {
            toggleAnim = target;
        }
    }

    // TextInput caret blink
    if (type == ElementType::TextInput && focused) {
        caretBlinkTimer += dt;
        if (caretBlinkTimer >= 1.0f) caretBlinkTimer -= 1.0f;
        changed = true;
    }

    for (auto& c : m_children) {
        changed |= c->TickAnimations(dt);
    }
    return changed;
}

bool UIElement::HasActiveAnimations() const noexcept {
    if (animator.IsActive()) return true;
    if ((type == ElementType::ScrollView || type == ElementType::VirtualizingList) &&
        (std::fabs(targetScrollOffsetY - scrollOffsetY) > 0.25f || scrollbarOpacity > 0.001f)) {
        return true;
    }
    if (type == ElementType::ToggleSwitch && std::fabs((checked ? 1.0f : 0.0f) - toggleAnim) > 0.002f) {
        return true;
    }
    if (type == ElementType::TextInput && focused) return true;
    for (const auto& c : m_children) {
        if (c->HasActiveAnimations()) return true;
    }
    return false;
}

std::shared_ptr<UIElement> UIElement::HitTest(float x, float y) {
    if (!visible || !m_layoutRect.Contains(x, y)) return nullptr;

    // Reverse iterate children (front-most first)
    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it) {
        if (auto hit = (*it)->HitTest(x, y)) {
            return hit;
        }
    }
    if (interactive || focusable) {
        return shared_from_this();
    }
    return nullptr;
}

void UIElement::Paint(RenderCommandList& out, const StyleSheet& sheet) const {
    if (!visible || resolvedStyle.opacity <= 0.005f) return;

    const auto& s = resolvedStyle;
    const bool hasTransform = (std::fabs(s.scale - 1.0f) > 0.001f)
        || (std::fabs(s.translateX) > 0.05f)
        || (std::fabs(s.translateY) > 0.05f)
        || (s.opacity < 0.995f);

    if (hasTransform) {
        CmdPushTransform tr;
        tr.origin = Vec2{m_layoutRect.x + m_layoutRect.w * 0.5f, m_layoutRect.y + m_layoutRect.h * 0.5f};
        tr.translateX = s.translateX;
        tr.translateY = s.translateY;
        tr.scale = s.scale;
        tr.opacity = s.opacity;
        out.Push(tr);
    }

    // 1. Optional dual-layer soft shadow (drawn behind card)
    if (s.shadowAmbient.Active() || s.shadowContact.Active()) {
        out.Push(CmdShadow{m_layoutRect, s.borderRadius, s.shadowAmbient, s.shadowContact});
    }

    // 2. Optional Backdrop Vibrancy Hint
    if (s.backdropBlur) {
        out.Push(CmdBackdropHint{
            m_layoutRect,
            s.borderRadius,
            sheet.Theme() != "light",
            s.backdropBlurSigma,
            s.background});
    }

    // 3. Surface / Border / Directional 1px Specular Rim
    if (type == ElementType::Divider) {
        const float midY = m_layoutRect.y + m_layoutRect.h * 0.5f;
        out.Push(CmdLine{
            Vec2{m_layoutRect.x, midY},
            Vec2{m_layoutRect.x + m_layoutRect.w, midY},
            std::max(1.0f, m_layoutRect.h),
            s.background.a > 0 ? s.background : s.borderColor});
    } else if (s.background.a > 0 || s.backgroundGradient.enabled || s.borderWidth > 0.0f
               || s.specularRimTop.a > 0 || s.specularRimBottom.a > 0) {
        CmdRoundedRect rr;
        rr.rect = m_layoutRect;
        rr.radius = s.borderRadius;
        rr.fill = s.background;
        rr.gradient = s.backgroundGradient;
        rr.borderWidth = s.borderWidth;
        rr.borderColor = s.borderColor;
        rr.specularRimTop = s.specularRimTop;
        rr.specularRimBottom = s.specularRimBottom;
        out.Push(rr);
    }

    // 4. Optional rounded clip for child content
    if (s.clipContent) {
        out.Push(CmdPushClip{m_layoutRect, s.borderRadius});
    }

    // 5. Leaf content (Icon / Text / TextInput / ToggleSwitch / Slider / Custom Widget)
    PaintCustomContent(out, sheet);
    if (type == ElementType::Icon) {
        if (!iconName.empty() || !nativeIconPath.empty()) {
            CmdIcon ic;
            ic.rect = m_layoutRect;
            ic.logicalName = iconName;
            ic.nativeIconPath = nativeIconPath;
            ic.nativeIconIndex = nativeIconIndex;
            ic.tint = s.color;
            ic.opacity = s.opacity;
            out.Push(std::move(ic));
        }
    } else if (type == ElementType::ToggleSwitch) {
        const float trackH = std::clamp(m_layoutRect.h, 18.0f, 24.0f);
        const float trackW = std::clamp(m_layoutRect.w, 36.0f, 44.0f);
        const float trackY = m_layoutRect.y + (m_layoutRect.h - trackH) * 0.5f;
        const Rect trackRect{m_layoutRect.x, trackY, trackW, trackH};
        const Color offColor = (sheet.Theme() == "light")
            ? Color(180, 184, 194, 255) : Color(72, 75, 84, 255);
        const Color onColor = (sheet.Theme() == "light")
            ? Color(0, 122, 255, 255) : Color(10, 132, 255, 255);
        CmdRoundedRect track;
        track.rect = trackRect;
        track.radius = trackH * 0.5f;
        track.fill = Color::Lerp(offColor, onColor, toggleAnim);
        track.specularRimTop = Color(255, 255, 255, 45);
        out.Push(track);

        const float pad = 2.0f;
        const float knobD = trackH - pad * 2.0f;
        const float knobX = trackRect.x + pad + (trackW - knobD - pad * 2.0f) * toggleAnim;
        CmdRoundedRect knob;
        knob.rect = Rect{knobX, trackRect.y + pad, knobD, knobD};
        knob.radius = knobD * 0.5f;
        knob.fill = Color(255, 255, 255, 255);
        out.Push(knob);
    } else if (type == ElementType::Slider) {
        const float ratio = (sliderMax > sliderMin)
            ? std::clamp((sliderValue - sliderMin) / (sliderMax - sliderMin), 0.0f, 1.0f)
            : 0.0f;
        const float trackH = 4.0f;
        const float midY = m_layoutRect.y + m_layoutRect.h * 0.5f;
        const float knobD = 16.0f;
        const float usableW = std::max(1.0f, m_layoutRect.w - knobD);
        const float trackX = m_layoutRect.x + knobD * 0.5f;

        CmdRoundedRect bgTrack;
        bgTrack.rect = Rect{trackX, midY - trackH * 0.5f, usableW, trackH};
        bgTrack.radius = trackH * 0.5f;
        bgTrack.fill = (sheet.Theme() == "light")
            ? Color(0, 0, 0, 32) : Color(255, 255, 255, 38);
        out.Push(bgTrack);

        if (ratio > 0.005f) {
            CmdRoundedRect fillTrack;
            fillTrack.rect = Rect{trackX, midY - trackH * 0.5f, usableW * ratio, trackH};
            fillTrack.radius = trackH * 0.5f;
            fillTrack.fill = (sheet.Theme() == "light")
                ? Color(0, 122, 255, 255) : Color(10, 132, 255, 255);
            out.Push(fillTrack);
        }

        const float knobX = trackX + usableW * ratio - knobD * 0.5f;
        CmdRoundedRect knob;
        knob.rect = Rect{knobX, midY - knobD * 0.5f, knobD, knobD};
        knob.radius = knobD * 0.5f;
        knob.fill = Color(255, 255, 255, 255);
        knob.borderWidth = 1.0f;
        knob.borderColor = Color(0, 0, 0, 45);
        out.Push(knob);
    } else if (type == ElementType::Text || (type == ElementType::TextInput && tag != "TextBox")) {
        const bool isPlaceholder = (type == ElementType::TextInput && text.empty());
        const std::wstring& display = isPlaceholder ? placeholder : text;
        Rect textRect = m_layoutRect;
        if (type == ElementType::TextInput) {
            textRect.x += s.padding.left;
            textRect.w = std::max(1.0f, textRect.w - s.padding.left - s.padding.right);

            // Selection highlight rect
            if (focused && selectionAnchor != caretPos && !text.empty()) {
                const std::size_t selStart = std::min(selectionAnchor, caretPos);
                const std::size_t selEnd = std::max(selectionAnchor, caretPos);
                const float charW = s.fontSize * 0.56f;
                const float x0 = textRect.x + static_cast<float>(selStart) * charW;
                const float x1 = std::min(textRect.x + textRect.w, textRect.x + static_cast<float>(selEnd) * charW);
                if (x1 > x0) {
                    CmdRoundedRect selBg;
                    selBg.rect = Rect{x0, m_layoutRect.y + 4.0f, x1 - x0, std::max(4.0f, m_layoutRect.h - 8.0f)};
                    selBg.radius = 3.0f;
                    selBg.fill = Color(10, 132, 255, 95);
                    out.Push(selBg);
                }
            }
        }
        if (!display.empty() || type == ElementType::TextInput) {
            CmdText ct;
            ct.rect = textRect;
            ct.text = display;
            ct.fontFamily = s.fontFamily;
            ct.fontSize = s.fontSize;
            ct.weight = s.fontWeight;
            ct.align = s.textAlign;
            ct.color = isPlaceholder ? s.color.WithAlphaMul(0.45f) : s.color;
            ct.ellipsis = true;
            ct.singleLine = true;
            out.Push(std::move(ct));
        }
        // Blinking caret when focused
        if (type == ElementType::TextInput && focused && caretBlinkTimer < 0.55f) {
            float caretX = textRect.x;
            if (!text.empty() && caretPos > 0) {
                const std::size_t clamped = std::min(caretPos, text.size());
                if (m_measureBackend) {
                    const Vec2 sz = m_measureBackend->MeasureText(
                        text.substr(0, clamped), s.fontFamily, s.fontSize, s.fontWeight, 10000.0f);
                    caretX += sz.x;
                } else {
                    caretX += static_cast<float>(clamped) * s.fontSize * 0.56f;
                }
            }
            caretX = std::min(caretX, textRect.x + textRect.w - 1.0f);
            out.Push(CmdLine{
                Vec2{caretX, m_layoutRect.y + 5.0f},
                Vec2{caretX, m_layoutRect.y + m_layoutRect.h - 5.0f},
                1.5f,
                (sheet.Theme() == "light") ? Color(0, 122, 255, 255) : Color(10, 132, 255, 255)});
        }
    }

    // 6. Children (with viewport culling for ScrollView / VirtualizingList)
    const bool isScrollable = (type == ElementType::ScrollView || type == ElementType::VirtualizingList);
    for (const auto& c : m_children) {
        if (isScrollable) {
            const Rect cr = c->LayoutRect();
            if (cr.y + cr.h < m_layoutRect.y - 2.0f || cr.y > m_layoutRect.y + m_layoutRect.h + 2.0f) {
                continue;
            }
        }
        c->Paint(out, sheet);
    }

    // 7. Overlay macOS-style pill scrollbar
    if (isScrollable && contentHeight > m_layoutRect.h + 1.0f) {
        const float effectiveAlpha = std::max(scrollbarOpacity, 0.35f);
        const float ratio = m_layoutRect.h / contentHeight;
        const float thumbH = std::max(24.0f, m_layoutRect.h * ratio);
        const float maxScroll = std::max(1.0f, contentHeight - m_layoutRect.h);
        const float thumbY = m_layoutRect.y + (scrollOffsetY / maxScroll) * (m_layoutRect.h - thumbH - 4.0f) + 2.0f;
        const float thumbW = 4.0f;
        CmdRoundedRect sb;
        sb.rect = Rect{m_layoutRect.x + m_layoutRect.w - thumbW - 3.0f, thumbY, thumbW, thumbH};
        sb.radius = thumbW * 0.5f;
        sb.fill = (sheet.Theme() == "light")
            ? Color(0, 0, 0, static_cast<std::uint8_t>(95.0f * effectiveAlpha))
            : Color(255, 255, 255, static_cast<std::uint8_t>(110.0f * effectiveAlpha));
        out.Push(sb);
    }

    if (s.clipContent) {
        out.Push(CmdPopClip{});
    }
    if (hasTransform) {
        out.Push(CmdPopTransform{});
    }
}

std::shared_ptr<UIElement> UIElement::FindById(const std::string& targetId) {
    if (id == targetId) return shared_from_this();
    for (auto& c : m_children) {
        if (auto found = c->FindById(targetId)) return found;
    }
    return nullptr;
}

void UIElement::EmitSnapshot(RenderSnapshot& out, const StyleSheet& sheet) const {
    if (!visible) return;
    const auto& s = resolvedStyle;
    const bool hasTransform = (std::fabs(s.scale - 1.0f) > 0.0005f)
        || (std::fabs(s.translateX) > 0.05f)
        || (std::fabs(s.translateY) > 0.05f)
        || (s.opacity < 0.999f);

    if (hasTransform) {
        SnapshotCmd tr{};
        tr.kind      = SnapshotCmdKind::PushTransform;
        tr.rect      = m_layoutRect;
        tr.translate = Vec2{s.translateX, s.translateY};
        tr.scale     = s.scale;
        tr.opacity   = s.opacity;
        out.Push(tr);
    }

    if (s.clipContent) {
        SnapshotCmd clip{};
        clip.kind   = SnapshotCmdKind::PushClip;
        clip.rect   = m_layoutRect;
        clip.radius = s.borderRadius;
        out.Push(clip);
    }

    if (s.background.a > 0 || s.borderWidth > 0.0f) {
        SnapshotCmd bg{};
        bg.kind        = SnapshotCmdKind::RoundedRect;
        bg.rect        = m_layoutRect;
        bg.radius      = s.borderRadius;
        bg.fill        = s.background;
        bg.borderWidth = s.borderWidth;
        bg.borderColor = s.borderColor;
        out.Push(bg);
    }

    if (!text.empty()) {
        SnapshotCmd txt{};
        txt.kind      = SnapshotCmdKind::TextUtf8;
        txt.rect      = m_layoutRect;
        txt.textColor = s.color;
        txt.fontSize  = s.fontSize;
        const std::string utf8 = WideToUtf8(text);
        txt.utf8Text  = utf8; // RenderSnapshot::Push copies into ChunkedArena!
        out.Push(txt);
    }

    const bool isScrollable = (type == ElementType::ScrollView || type == ElementType::VirtualizingList);
    for (const auto& c : m_children) {
        if (isScrollable) {
            const Rect cr = c->LayoutRect();
            if (cr.y + cr.h < m_layoutRect.y - 2.0f || cr.y > m_layoutRect.y + m_layoutRect.h + 2.0f) {
                continue;
            }
        }
        c->EmitSnapshot(out, sheet);
    }

    if (s.clipContent) {
        SnapshotCmd popClip{};
        popClip.kind = SnapshotCmdKind::PopClip;
        out.Push(popClip);
    }
    if (hasTransform) {
        SnapshotCmd popTr{};
        popTr.kind = SnapshotCmdKind::PopTransform;
        out.Push(popTr);
    }
}

} // namespace novaui3
