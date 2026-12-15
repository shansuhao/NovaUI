#include "NovaUI3/Widgets/WidgetRegistry.h"
#include "NovaUI3/Widgets/Panels/Border.h"
#include "NovaUI3/Widgets/Panels/Canvas.h"
#include "NovaUI3/Widgets/Panels/DockPanel.h"
#include "NovaUI3/Widgets/Panels/Grid.h"
#include "NovaUI3/Widgets/Panels/StackPanel.h"
#include "NovaUI3/Widgets/Panels/WrapPanel.h"
#include "NovaUI3/Widgets/Primitives/Badge.h"
#include "NovaUI3/Widgets/Primitives/Button.h"
#include "NovaUI3/Widgets/Primitives/CheckBox.h"
#include "NovaUI3/Widgets/Primitives/Divider.h"
#include "NovaUI3/Widgets/Primitives/Icon.h"
#include "NovaUI3/Widgets/Primitives/Image.h"
#include "NovaUI3/Widgets/Primitives/ProgressBar.h"
#include "NovaUI3/Widgets/Primitives/RadioButton.h"
#include "NovaUI3/Widgets/Primitives/Spinner.h"
#include "NovaUI3/Widgets/Primitives/TextBlock.h"

namespace novaui3 {

WidgetRegistry& WidgetRegistry::Instance() {
    static WidgetRegistry s_instance;
    return s_instance;
}

void WidgetRegistry::RegisterFactory(
    std::string_view tagName,
    FactoryFn factory,
    std::initializer_list<std::string_view> aliases) {
    if (!factory) return;
    m_factories[std::string(tagName)] = factory;
    for (std::string_view alias : aliases) {
        m_factories[std::string(alias)] = factory;
    }
}

std::shared_ptr<UIElement> WidgetRegistry::Create(std::string_view tagName) const {
    if (auto it = m_factories.find(std::string(tagName)); it != m_factories.end()) {
        return it->second();
    }
    return nullptr;
}

bool WidgetRegistry::Contains(std::string_view tagName) const noexcept {
    return m_factories.find(std::string(tagName)) != m_factories.end();
}

void RegisterBuiltInWidgets() {
    static bool s_registered = false;
    if (s_registered) return;
    s_registered = true;

    auto& reg = WidgetRegistry::Instance();

    // L1 Primitives (10 Wave-1 widgets)
    reg.Register<TextBlockWidget>("TextBlock", {"Text", "Label"});
    reg.Register<IconWidget>("Icon");
    reg.Register<ImageWidget>("Image");
    reg.Register<DividerWidget>("Divider");
    reg.Register<BadgeWidget>("Badge");
    reg.Register<ProgressBarWidget>("ProgressBar");
    reg.Register<SpinnerWidget>("Spinner");
    reg.Register<ButtonWidget>("Button");
    reg.Register<CheckBoxWidget>("CheckBox", {"Checkbox"});
    reg.Register<RadioButtonWidget>("RadioButton", {"Radio"});

    // L2 Layout Panels (6 Wave-1 panels)
    reg.RegisterFactory("Border", []() { return std::make_shared<BorderPanel>("Border", ElementType::Border); });
    reg.RegisterFactory("Box", []() { return std::make_shared<BorderPanel>("Box", ElementType::Box); });
    reg.RegisterFactory("StackPanel", []() { return std::make_shared<StackPanelWidget>(StackOrientation::Vertical); }, {"VStack"});
    reg.RegisterFactory("HStack", []() { return std::make_shared<StackPanelWidget>(StackOrientation::Horizontal); });
    reg.Register<GridPanel>("Grid");
    reg.Register<WrapPanel>("WrapPanel");
    reg.Register<DockPanel>("DockPanel");
    reg.Register<CanvasPanel>("Canvas");
}

} // namespace novaui3
