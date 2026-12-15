#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>
#include "NovaUI3/Reactive.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Types.h"

namespace novaui3 {

// ============================================================================
// EvalContext: Hierarchical variable & container resolution scope stack
// Search order:
//   Local scopes (innermost -> outermost) -> Named records -> Props -> Item -> ViewModel
// ============================================================================
struct EvalContext {
    const ViewModel* viewModel{nullptr};
    const ParamBag* props{nullptr};
    const DataRecord* itemData{nullptr};

    std::vector<ParamBag> localScopes;
    std::vector<std::pair<std::string, const DataRecord*>> recordScopes;

    void PushLocal(ParamBag scope) { localScopes.push_back(std::move(scope)); }
    void PopLocal() {
        if (!localScopes.empty()) localScopes.pop_back();
    }

    void PushRecord(std::string varName, const DataRecord* rec) {
        recordScopes.emplace_back(std::move(varName), rec);
    }
    void PopRecord() {
        if (!recordScopes.empty()) recordScopes.pop_back();
    }

    [[nodiscard]] Variant ResolveIdentifier(
        std::string_view name,
        std::unordered_set<std::string>* outDeps = nullptr) const {
        const std::string key(name);

        // 1. Local scopes (innermost first)
        for (auto it = localScopes.rbegin(); it != localScopes.rend(); ++it) {
            if (auto fit = it->find(key); fit != it->end()) return fit->second;
        }
        // 2. Component Props
        if (props) {
            if (auto fit = props->find(key); fit != props->end()) return fit->second;
        }
        // 3. Current ItemData
        if (itemData) {
            if (auto fit = itemData->find(key); fit != itemData->end()) return fit->second;
        }
        // 4. ViewModel properties
        if (viewModel) {
            if (auto acc = viewModel->FindProp(key)) {
                if (outDeps) outDeps->insert(key);
                return acc->Get();
            }
            // Also allow referencing a collection directly as its size in numeric contexts if needed
            if (const auto* col = viewModel->FindCollection(key)) {
                if (outDeps) outDeps->insert(key);
                return static_cast<int>(col->Size());
            }
        }
        return std::monostate{};
    }

    [[nodiscard]] Variant ResolveMember(
        std::string_view baseName,
        std::string_view fieldName,
        std::unordered_set<std::string>* outDeps = nullptr) const {
        const std::string base(baseName);
        const std::string field(fieldName);

        // Named DataRecord (e.g. ForEach Var="app" -> app.name)
        for (auto it = recordScopes.rbegin(); it != recordScopes.rend(); ++it) {
            if (it->first == base && it->second) {
                if (auto fit = it->second->find(field); fit != it->second->end()) {
                    return fit->second;
                }
                return std::monostate{};
            }
        }
        // Legacy Item.Field / Prop.Field compatibility
        if (base == "Item" && itemData) {
            if (auto fit = itemData->find(field); fit != itemData->end()) return fit->second;
            return std::monostate{};
        }
        if (base == "Prop" && props) {
            if (auto fit = props->find(field); fit != props->end()) return fit->second;
            return std::monostate{};
        }
        // Collection built-in properties: apps.length / apps.size / apps.empty
        if (viewModel) {
            if (const auto* col = viewModel->FindCollection(base)) {
                if (outDeps) outDeps->insert(base);
                if (field == "length" || field == "size" || field == "count") {
                    return static_cast<int>(col->Size());
                }
                if (field == "empty") {
                    return col->Size() == 0;
                }
            }
        }
        // String built-in properties: title.length / title.empty
        const Variant v = ResolveIdentifier(baseName, outDeps);
        if (!std::holds_alternative<std::monostate>(v)) {
            const std::string s = VariantToUtf8(v);
            if (field == "length" || field == "size") return static_cast<int>(s.size());
            if (field == "empty") return s.empty();
        }
        return std::monostate{};
    }

    [[nodiscard]] Variant ResolveIndexedMember(
        std::string_view colName,
        std::int64_t index,
        std::string_view fieldName,
        std::unordered_set<std::string>* outDeps = nullptr) const {
        if (!viewModel || index < 0) return std::monostate{};
        const std::string key(colName);
        if (const auto* col = viewModel->FindCollection(key)) {
            if (outDeps) outDeps->insert(key);
            const auto& items = col->Items();
            if (static_cast<std::size_t>(index) < items.size()) {
                const auto& rec = items[static_cast<std::size_t>(index)];
                if (fieldName.empty()) {
                    if (auto fit = rec.find("value"); fit != rec.end()) return fit->second;
                    return std::monostate{};
                }
                if (auto fit = rec.find(std::string(fieldName)); fit != rec.end()) {
                    return fit->second;
                }
            }
        }
        return std::monostate{};
    }

    [[nodiscard]] const ObservableCollection* FindCollection(
        std::string_view name,
        std::unordered_set<std::string>* outDeps = nullptr) const {
        if (!viewModel) return nullptr;
        const std::string key(name);
        if (const auto* col = viewModel->FindCollection(key)) {
            if (outDeps) outDeps->insert(key);
            return col;
        }
        return nullptr;
    }
};

} // namespace novaui3
