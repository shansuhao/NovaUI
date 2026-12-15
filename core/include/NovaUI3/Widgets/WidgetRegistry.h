#pragma once

#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// WidgetRegistry: O(1) plugin-extensible factory registry for NXML & C++ widgets
// Eliminates monolithic TagToElementType switch/if-else chains.
// ============================================================================
class WidgetRegistry final {
public:
    using FactoryFn = std::function<std::shared_ptr<UIElement>()>;

    static WidgetRegistry& Instance();

    void RegisterFactory(
        std::string_view tagName,
        FactoryFn factory,
        std::initializer_list<std::string_view> aliases = {});

    template <typename WidgetT>
    void Register(std::string_view tagName, std::initializer_list<std::string_view> aliases = {}) {
        RegisterFactory(tagName, []() -> std::shared_ptr<UIElement> {
            return std::make_shared<WidgetT>();
        }, aliases);
    }

    [[nodiscard]] std::shared_ptr<UIElement> Create(std::string_view tagName) const;
    [[nodiscard]] bool Contains(std::string_view tagName) const noexcept;
    [[nodiscard]] std::size_t RegisteredCount() const noexcept { return m_factories.size(); }

private:
    WidgetRegistry() = default;
    std::unordered_map<std::string, FactoryFn> m_factories;
};

// Registers all built-in Wave 1 primitives and layout panels (idempotent)
void RegisterBuiltInWidgets();

} // namespace novaui3
