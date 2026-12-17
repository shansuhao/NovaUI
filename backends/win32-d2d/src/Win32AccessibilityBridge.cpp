#include "NovaUI3BackendWin32/Win32AccessibilityBridge.h"
#include <unordered_map>
#include "NovaUI3/StringUtils.h"

namespace novaui3::win32 {

UiaControlType Win32AccessibilityBridge::MapControlType(const UIElement& elem) noexcept {
    static const std::unordered_map<std::string_view, UiaControlType> kMap = {
        {"Button", UiaControlType::Button},
        {"ToggleButton", UiaControlType::Button},
        {"RepeatButton", UiaControlType::Button},
        {"CheckBox", UiaControlType::CheckBox},
        {"ToggleSwitch", UiaControlType::CheckBox},
        {"RadioButton", UiaControlType::Radio},
        {"ComboBox", UiaControlType::ComboBox},
        {"TextBox", UiaControlType::Edit},
        {"TextInput", UiaControlType::Edit},
        {"NumberBox", UiaControlType::Edit},
        {"Image", UiaControlType::Image},
        {"ListView", UiaControlType::List},
        {"MenuBar", UiaControlType::MenuBar},
        {"ProgressBar", UiaControlType::Progress},
        {"Slider", UiaControlType::Slider},
        {"RangeSlider", UiaControlType::Slider},
        {"StatusBar", UiaControlType::StatusBar},
        {"TabView", UiaControlType::Tab},
        {"TextBlock", UiaControlType::Text},
        {"Text", UiaControlType::Text},
        {"RichText", UiaControlType::Text},
        {"ToolBar", UiaControlType::ToolBar},
        {"TreeView", UiaControlType::Tree},
        {"DataGrid", UiaControlType::DataGrid},
        {"Window", UiaControlType::Window},
        {"FramelessWindow", UiaControlType::Window},
    };
    if (auto it = kMap.find(elem.tag); it != kMap.end()) return it->second;
    return UiaControlType::Pane;
}

UiaNodeSnapshot Win32AccessibilityBridge::BuildNode(const UIElement& elem) {
    UiaNodeSnapshot node;
    node.id = elem.id;
    node.tag = elem.tag;
    node.name = !elem.text.empty() ? elem.text : Utf8ToWide(elem.id.empty() ? elem.tag : elem.id);
    node.controlType = MapControlType(elem);
    node.bounds = elem.LayoutRect();
    node.enabled = elem.enabled;
    node.focusable = elem.focusable;
    node.focused = elem.focused;
    node.checked = elem.checked;
    for (const auto& c : elem.Children()) {
        if (c && c->visible) node.children.push_back(BuildNode(*c));
    }
    return node;
}

UiaNodeSnapshot Win32AccessibilityBridge::BuildTree(const UIDocument& doc) {
    if (!doc.Root()) return {};
    return BuildNode(*doc.Root());
}

std::size_t Win32AccessibilityBridge::CountNodes(const UiaNodeSnapshot& root) noexcept {
    std::size_t n = 1;
    for (const auto& c : root.children) n += CountNodes(c);
    return n;
}

} // namespace novaui3::win32
