#include <cassert>
#include <iostream>
#include <vector>
#include "NovaUI3/Document.h"
#include "NovaUI3/Widgets/Inputs/TextBox.h"
#include "NovaUI3/Widgets/Views/VideoSurface.h"
#include "NovaUI3/Widgets/WidgetRegistry.h"
#include "NovaUI3BackendWin32/D2DRenderBackend.h"
#include "NovaUI3BackendWin32/Win32AccessibilityBridge.h"
#include "NovaUI3DevTools/DevToolsInspector.h"

int main() {
    novaui3::RegisterBuiltInWidgets();

    novaui3::win32::D2DRenderBackend backend;
    assert(backend.InitializeCore());

    // 1. DirectWrite pixel-accurate HitTestTextPoint & GetTextCaretPosition
    const std::wstring sample = L"NovaUI Commercial";
    const auto caretPos = backend.GetTextCaretPosition(sample, L"Segoe UI Variable", 14.0f, novaui3::FontWeight::Regular, 500.0f, 6);
    assert(caretPos.x > 20.0f);
    const auto hit = backend.HitTestTextPoint(sample, L"Segoe UI Variable", 14.0f, novaui3::FontWeight::Regular, 500.0f, caretPos.x, 4.0f);
    assert(hit.index >= 5 && hit.index <= 7);

    // 2. Document + VideoSurface + UIA Accessibility Tree + DevTools Inspector
    novaui3::UIDocument doc;
    assert(doc.LoadViewFromString(R"XML(
<VStack Id="root" Width="640" Height="400">
    <Button Id="okBtn" Text="Confirm" />
    <TextBox Id="codeBox" Multiline="false" />
    <VideoSurface Id="vid" Width="320" Height="180" />
</VStack>
)XML"));
    doc.Layout(640.0f, 400.0f, &backend);

    auto tb = std::dynamic_pointer_cast<novaui3::TextBoxWidget>(doc.Root()->FindById("codeBox"));
    assert(tb != nullptr);
    tb->SetTextValue("Hello DirectWrite");
    tb->HitTestPointer(&backend, 42.0f, 8.0f, false);
    assert(tb->caretPos > 0);

    // 3. Win32 UIA Accessibility Bridge
    const auto uiaTree = novaui3::win32::Win32AccessibilityBridge::BuildTree(doc);
    assert(novaui3::win32::Win32AccessibilityBridge::CountNodes(uiaTree) == 4);
    assert(uiaTree.children[0].controlType == novaui3::win32::UiaControlType::Button);
    assert(uiaTree.children[1].controlType == novaui3::win32::UiaControlType::Edit);

    // 4. Live F12 DevTools Inspector Overlay
    novaui3::devtools::DevToolsInspector inspector;
    assert(!inspector.IsVisible());
    inspector.Toggle(doc);
    assert(inspector.IsVisible() && doc.Overlays().Count() == 1);
    inspector.Refresh(doc, 1.25f);
    inspector.Toggle(doc);
    assert(!inspector.IsVisible() && doc.Overlays().Empty());

    std::cout << "[PASS] ALL NovaUIM3CommercialTests PASSED!\n";
    return 0;
}
