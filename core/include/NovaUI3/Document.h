#pragma once

#include <pugixml.hpp>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "NovaUI3/AnimationEngine.h"
#include "NovaUI3/Diagnostics.h"
#include "NovaUI3/Element.h"
#include "NovaUI3/FrameArena.h"
#include "NovaUI3/Reactive.h"
#include "NovaUI3/RenderBackend.h"
#include "NovaUI3/StyleSheet.h"

namespace novaui3 {

struct ComponentDefinition {
    std::string name;
    std::unordered_map<std::string, std::string> defaultProps;
    std::string templateXml; // Serialized root element inside <Component>
};

// ============================================================================
// UIDocument: Loads .nxml Views + <Component> Templates + .nss StyleSheet,
// wires {Binding}/{Item.*}/{Prop *}/{Command}/Direct Methods, Handles Input & Layout
// ============================================================================
class UIDocument {
public:
    UIDocument() : m_animEngine(&m_handleRegistry) {}

    // Register reusable <Component Name="..."> templates from XML files or strings
    bool LoadComponentLibraryFromFile(const std::filesystem::path& path);
    bool LoadComponentLibraryFromString(const std::string& xmlText);

    // Load .nss stylesheet
    bool LoadStyleSheetFromFile(const std::filesystem::path& path);
    bool LoadStyleSheetFromString(const std::string& nssText);

    // Bind global orchestrators & ViewModel
    void SetCommandRegistry(std::shared_ptr<CommandRegistry> reg) { m_globalCommands = std::move(reg); }
    void SetSlotRegistry(std::shared_ptr<SlotRegistry> reg) { m_slots = std::move(reg); }
    void SetViewModel(std::shared_ptr<ViewModel> vm) { m_viewModel = std::move(vm); }
    void SetTheme(const std::string& themeName);

    // Load main .nxml View
    bool LoadViewFromFile(const std::filesystem::path& path);
    bool LoadViewFromString(const std::string& xmlText);
    bool Reload();

    // Layout, Update, Paint & Unified RenderSnapshot (v0.6.5)
    void Layout(float widthDip, float heightDip, IRenderBackend* backend);
    bool Update(float dt);
    void Paint(RenderCommandList& out) const;
    RenderSnapshot& BuildSnapshot(std::uint64_t frameIndex, const ViewportMetrics& metrics);

    // Unified v0.6.5 Subsystems
    [[nodiscard]] ElementHandleRegistry& HandleRegistry() noexcept { return m_handleRegistry; }
    [[nodiscard]] const ElementHandleRegistry& HandleRegistry() const noexcept { return m_handleRegistry; }
    [[nodiscard]] AnimationEngine& Animations() noexcept { return m_animEngine; }
    [[nodiscard]] const AnimationEngine& Animations() const noexcept { return m_animEngine; }
    [[nodiscard]] FrameRingBuffer& FrameRing() noexcept { return m_frameRing; }

    // Canonical EventReply input routing (v0.6.5)
    EventReply DispatchMouseMove(float x, float y);
    EventReply DispatchMouseDown(float x, float y, bool rightButton);
    EventReply DispatchMouseUp(float x, float y, bool rightButton);
    EventReply DispatchMouseWheel(float x, float y, float deltaY);
    EventReply DispatchKeyDown(std::uint32_t vkCode, bool shiftDown = false, bool ctrlDown = false);
    EventReply DispatchTextInput(wchar_t ch);
    EventReply DispatchDropFiles(float x, float y, const std::vector<std::wstring>& paths);

    [[nodiscard]] bool NeedsRedraw() const noexcept { return m_dirty || HasActiveAnimations(); }
    void ClearDirty() noexcept { m_dirty = false; }
    void MarkDirty() noexcept { m_dirty = true; }
    [[nodiscard]] bool HasActiveAnimations() const noexcept;

    // Input routing (returns true if UI state changed and needs redraw)
    bool OnMouseMove(float x, float y);
    bool OnMouseDown(float x, float y, bool rightButton);
    bool OnMouseUp(float x, float y, bool rightButton);
    bool OnMouseWheel(float x, float y, float deltaY);
    bool OnMouseLeaveWindow();
    bool OnTextInput(wchar_t ch);
    bool OnKeyDown(std::uint32_t vkCode, bool shiftDown = false, bool ctrlDown = false);
    bool OnDropFiles(float x, float y, const std::vector<std::wstring>& paths);

    // FocusGraph navigation (Tab / Shift+Tab / Gamepad)
    bool MoveFocus(int delta);
    [[nodiscard]] std::optional<Rect> GetFocusedCaretRect() const;

    [[nodiscard]] std::shared_ptr<UIElement> Root() const noexcept { return m_root; }
    [[nodiscard]] StyleSheet& Styles() noexcept { return m_styleSheet; }
    [[nodiscard]] const StyleSheet& Styles() const noexcept { return m_styleSheet; }
    [[nodiscard]] std::shared_ptr<UIElement> HoveredElement() const noexcept { return m_hovered.lock(); }
    [[nodiscard]] std::shared_ptr<UIElement> FocusedElement() const noexcept { return m_focused.lock(); }
    void FocusElement(const std::shared_ptr<UIElement>& elem);

private:
    struct BuildContext {
        const ParamBag* props{nullptr};
        const DataRecord* itemData{nullptr};
    };

    std::shared_ptr<UIElement> BuildNode(const pugi::xml_node& node, const BuildContext& ctx);
    std::shared_ptr<UIElement> InstantiateComponent(
        const ComponentDefinition& def,
        const pugi::xml_node& callSite,
        const BuildContext& parentCtx);
    void PopulateItemsControl(
        const std::shared_ptr<UIElement>& host,
        const std::string& collectionKey,
        const std::string& itemTemplateXml,
        const std::string& keyField);
    void PopulateVirtualizingList(
        const std::shared_ptr<UIElement>& host,
        const std::string& collectionKey,
        const std::string& itemTemplateXml);
    void PopulateSlot(const std::shared_ptr<UIElement>& host, const std::string& slotName);
    void CollectFocusableElements(const std::shared_ptr<UIElement>& node, std::vector<std::shared_ptr<UIElement>>& out) const;
    void UpdateSliderFromX(const std::shared_ptr<UIElement>& slider, float x);
    void PaintTooltipOverlay(RenderCommandList& out) const;

    std::string EvaluateExprString(std::string_view raw, const BuildContext& ctx) const;
    void ParseEventBinding(std::string_view raw, EventBinding& out) const;
    void DispatchEvent(const std::shared_ptr<UIElement>& elem, const EventBinding& binding);
    void UpdateElementStatesRecursive(const std::shared_ptr<UIElement>& elem, bool immediate);

    std::unordered_map<std::string, ComponentDefinition> m_components;
    StyleSheet m_styleSheet;
    ElementHandleRegistry m_handleRegistry;
    AnimationEngine m_animEngine;
    FrameRingBuffer m_frameRing{3};
    std::shared_ptr<CommandRegistry> m_globalCommands;
    std::shared_ptr<SlotRegistry> m_slots;
    std::shared_ptr<ViewModel> m_viewModel;

    std::filesystem::path m_viewPath;
    std::string m_lastViewXml;
    std::shared_ptr<UIElement> m_root;

    std::weak_ptr<UIElement> m_hovered;
    std::weak_ptr<UIElement> m_pressed;
    std::weak_ptr<UIElement> m_focused;
    std::weak_ptr<UIElement> m_draggingSlider;
    float m_hoverTimeSec{0.0f};
    bool m_tooltipVisible{false};
    Vec2 m_lastMousePos{0.0f, 0.0f};

    bool m_dirty{true};
    bool m_layoutDirty{true};
    float m_lastW{0.0f};
    float m_lastH{0.0f};
};

} // namespace novaui3
