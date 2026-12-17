#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "NovaUI3/Document.h"

namespace novaui3::win32 {

// Standard Windows UI Automation ControlType IDs (uiautomationcore.h compatible)
enum class UiaControlType : std::uint32_t {
    Button    = 50000,
    CheckBox  = 50002,
    ComboBox  = 50003,
    Edit      = 50004,
    Image     = 50006,
    List      = 50008,
    MenuBar   = 50010,
    Progress  = 50012,
    Radio     = 50013,
    Slider    = 50015,
    StatusBar = 50017,
    Tab       = 50018,
    Text      = 50020,
    ToolBar   = 50021,
    Tree      = 50023,
    DataGrid  = 50028,
    Pane      = 50033,
    Window    = 50032
};

struct UiaNodeSnapshot {
    std::string id;
    std::string tag;
    std::wstring name;
    UiaControlType controlType{UiaControlType::Pane};
    Rect bounds{};
    bool enabled{true};
    bool focusable{false};
    bool focused{false};
    bool checked{false};
    std::vector<UiaNodeSnapshot> children;
};

// Exports a live UIDocument into a Windows UI Automation compatible node tree
// for screen readers (Narrator/NVDA) and automated desktop UI testing.
class Win32AccessibilityBridge final {
public:
    [[nodiscard]] static UiaControlType MapControlType(const UIElement& elem) noexcept;
    [[nodiscard]] static UiaNodeSnapshot BuildTree(const UIDocument& doc);
    [[nodiscard]] static std::size_t CountNodes(const UiaNodeSnapshot& root) noexcept;

private:
    static UiaNodeSnapshot BuildNode(const UIElement& elem);
};

} // namespace novaui3::win32
