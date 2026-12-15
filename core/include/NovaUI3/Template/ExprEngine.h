#pragma once

#include <string>
#include <string_view>
#include <unordered_set>
#include "NovaUI3/Template/EvalContext.h"

namespace novaui3 {

// ============================================================================
// ExprEngine: Zero-dependency recursive-descent expression & template evaluator
// Supports:
//   - Literals: numbers, 'str'/"str", true/false/null
//   - Paths & indexing: x, app.name, apps.length, apps[0].title
//   - Operators: !, unary -/+, * / %, + -, < <= > >=, == !=, &&, ||, cond ? a : b
//   - Built-ins: len(x), empty(x), notEmpty(x), min(a,b), max(a,b), clamp(v,lo,hi), str(x), num(x)
//   - Legacy shorthands: Binding Key, Prop Name, Item.Field
//   - Automatic ViewModel dependency tracking via outDeps
// ============================================================================
class ExprEngine final {
public:
    [[nodiscard]] static Variant Evaluate(
        std::string_view expr,
        const EvalContext& ctx,
        std::unordered_set<std::string>* outDeps = nullptr);

    // Evaluates template strings with embedded {...} expressions (e.g. "Count: {n + 1}")
    [[nodiscard]] static std::string EvaluateTemplate(
        std::string_view raw,
        const EvalContext& ctx,
        std::unordered_set<std::string>* outDeps = nullptr);
};

} // namespace novaui3
