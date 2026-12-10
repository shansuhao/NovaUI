#include "NovaUI3/Element.h"
#include <algorithm>
#include <cmath>

namespace novaui3 {

UIElement::UIElement(std::string t, ElementType et)
    : tag(std::move(t)), type(et), m_ygNode(YGNodeNew()) {
    YGNodeSetContext(m_ygNode, this);
    if (type == ElementType::HStack) {
        resolvedStyle.flexDirection = FlexDirection::Row;
    } else if (type == ElementType::Button || type == ElementType::TextInput) {
        interactive = true;
    }
}

UIElement::~UIElement() {
    m_subs.Clear();
    if (m_ygNode) {
        YGNodeSetContext(m_ygNode, nullptr);
        YGNodeFree(m_ygNode);
        m_ygNode = nullptr;
    }
}

void UIElement::AddChild(std::shared_ptr<UIElement> child) {
    if (!child) return;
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
    std::vector<PseudoState> states;
    if (!enabled) {
        states.push_back(PseudoState::Disabled);
    } else {
        if (hovered) states.push_back(PseudoState::Hover);
        if (selected) states.push_back(PseudoState::Selected);
        if (focused) states.push_back(PseudoState::Focused);
        if (pressed) states.push_back(PseudoState::Pressed);
    }

    ComputedStyle target = sheet.Resolve(tag, classes, states, &inlineStyle);
    if (type == ElementType::HStack && !inlineStyle.flexDirection.has_value()) {
        // Default HStack to Row unless explicitly overridden by a stylesheet rule
        // (If stylesheet left it Column default, ensure HStack stays Row)
        bool hasRuleRow = (target.flexDirection == FlexDirection::Row);
        if (!hasRuleRow) {
            target.flexDirection = FlexDirection::Row;
        }
    }

    resolvedStyle = target;
    animator.SyncTargets(resolvedStyle, immediateAnim);
    animator.ApplyTo(resolvedStyle);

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

    if ((type == ElementType::Text || type == ElementType::TextInput) && m_children.empty()) {
        YGNodeSetMeasureFunc(m_ygNode, &UIElement::MeasureTextNodeCallback);
        YGNodeMarkDirty(m_ygNode);
    } else {
        YGNodeSetMeasureFunc(m_ygNode, nullptr);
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

void UIElement::CollectLayoutRects(float parentX, float parentY) {
    const float lx = YGNodeLayoutGetLeft(m_ygNode);
    const float ly = YGNodeLayoutGetTop(m_ygNode);
    const float lw = YGNodeLayoutGetWidth(m_ygNode);
    const float lh = YGNodeLayoutGetHeight(m_ygNode);

    m_layoutRect = Rect{parentX + lx, parentY + ly, lw, lh};
    for (auto& c : m_children) {
        c->CollectLayoutRects(m_layoutRect.x, m_layoutRect.y);
    }
}

bool UIElement::TickAnimations(float dt) {
    bool changed = animator.Update(dt);
    if (changed) {
        animator.ApplyTo(resolvedStyle);
    }
    for (auto& c : m_children) {
        changed |= c->TickAnimations(dt);
    }
    return changed;
}

bool UIElement::HasActiveAnimations() const noexcept {
    if (animator.IsActive()) return true;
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

    // 5. Leaf content (Icon / Text / TextInput)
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
    } else if (type == ElementType::Text || type == ElementType::TextInput) {
        const bool isPlaceholder = (type == ElementType::TextInput && text.empty());
        const std::wstring& display = isPlaceholder ? placeholder : text;
        if (!display.empty() || type == ElementType::TextInput) {
            Rect textRect = m_layoutRect;
            if (type == ElementType::TextInput) {
                textRect.x += s.padding.left;
                textRect.w = std::max(1.0f, textRect.w - s.padding.left - s.padding.right);
            }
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
    }

    // 6. Children
    for (const auto& c : m_children) {
        c->Paint(out, sheet);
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

} // namespace novaui3
