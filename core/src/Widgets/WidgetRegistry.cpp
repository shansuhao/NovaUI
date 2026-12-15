#include "NovaUI3/Widgets/WidgetRegistry.h"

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
    // Non-invasive: concrete widgets self-register in their own .cpp via
    // NOVAUI_REGISTER_WIDGET(...). This anchor call solely prevents static-lib
    // linker dead-stripping without any central widget #includes.
    detail::ForceLinkBuiltInWidgets();
}

} // namespace novaui3
