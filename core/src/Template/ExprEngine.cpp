#include "NovaUI3/Template/ExprEngine.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <vector>

namespace novaui3 {

namespace {

enum class TokKind : std::uint8_t {
    End = 0,
    Number,
    String,
    Ident,
    LParen, RParen, LBracket, RBracket,
    Dot, Comma, Question, Colon,
    Plus, Minus, Star, Slash, Percent,
    Bang, EqEq, BangEq, Less, LessEq, Greater, GreaterEq,
    AndAnd, OrOr
};

struct Token {
    TokKind kind{TokKind::End};
    std::string text;
    double numVal{0.0};
};

std::vector<Token> Tokenize(std::string_view src) {
    std::vector<Token> out;
    std::size_t i = 0;
    const std::size_t n = src.size();

    while (i < n) {
        while (i < n && std::isspace(static_cast<unsigned char>(src[i]))) ++i;
        if (i >= n) break;

        const char c = src[i];
        // String literal ('...' or "...")
        if (c == '\'' || c == '"') {
            const char quote = c;
            ++i;
            std::string s;
            while (i < n && src[i] != quote) {
                if (src[i] == '\\' && i + 1 < n) {
                    ++i;
                    s.push_back(src[i++]);
                } else {
                    s.push_back(src[i++]);
                }
            }
            if (i < n && src[i] == quote) ++i;
            out.push_back(Token{TokKind::String, std::move(s), 0.0});
            continue;
        }
        // Number literal
        if (std::isdigit(static_cast<unsigned char>(c)) || (c == '.' && i + 1 < n && std::isdigit(static_cast<unsigned char>(src[i + 1])))) {
            const std::size_t start = i;
            while (i < n && (std::isdigit(static_cast<unsigned char>(src[i])) || src[i] == '.')) ++i;
            std::string raw(src.substr(start, i - start));
            double v = 0.0;
            try { v = std::stod(raw); } catch (...) {}
            out.push_back(Token{TokKind::Number, std::move(raw), v});
            continue;
        }
        // Identifier
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            const std::size_t start = i;
            while (i < n && (std::isalnum(static_cast<unsigned char>(src[i])) || src[i] == '_' || src[i] == '-')) ++i;
            out.push_back(Token{TokKind::Ident, std::string(src.substr(start, i - start)), 0.0});
            continue;
        }
        // Two-char operators
        if (i + 1 < n) {
            const std::string_view two = src.substr(i, 2);
            if (two == "==") { out.push_back(Token{TokKind::EqEq, "=="}); i += 2; continue; }
            if (two == "!=") { out.push_back(Token{TokKind::BangEq, "!="}); i += 2; continue; }
            if (two == "<=") { out.push_back(Token{TokKind::LessEq, "<="}); i += 2; continue; }
            if (two == ">=") { out.push_back(Token{TokKind::GreaterEq, ">="}); i += 2; continue; }
            if (two == "&&") { out.push_back(Token{TokKind::AndAnd, "&&"}); i += 2; continue; }
            if (two == "||") { out.push_back(Token{TokKind::OrOr, "||"}); i += 2; continue; }
        }
        // Single-char tokens
        ++i;
        switch (c) {
            case '(': out.push_back(Token{TokKind::LParen}); break;
            case ')': out.push_back(Token{TokKind::RParen}); break;
            case '[': out.push_back(Token{TokKind::LBracket}); break;
            case ']': out.push_back(Token{TokKind::RBracket}); break;
            case '.': out.push_back(Token{TokKind::Dot}); break;
            case ',': out.push_back(Token{TokKind::Comma}); break;
            case '?': out.push_back(Token{TokKind::Question}); break;
            case ':': out.push_back(Token{TokKind::Colon}); break;
            case '+': out.push_back(Token{TokKind::Plus}); break;
            case '-': out.push_back(Token{TokKind::Minus}); break;
            case '*': out.push_back(Token{TokKind::Star}); break;
            case '/': out.push_back(Token{TokKind::Slash}); break;
            case '%': out.push_back(Token{TokKind::Percent}); break;
            case '!': out.push_back(Token{TokKind::Bang}); break;
            case '<': out.push_back(Token{TokKind::Less}); break;
            case '>': out.push_back(Token{TokKind::Greater}); break;
            default: break;
        }
    }
    out.push_back(Token{TokKind::End});
    return out;
}

bool IsNumericVariant(const Variant& v) noexcept {
    return std::holds_alternative<int>(v)
        || std::holds_alternative<float>(v)
        || std::holds_alternative<double>(v);
}

double ToDouble(const Variant& v) {
    return static_cast<double>(VariantToFloat(v, 0.0f));
}

bool VariantsEqual(const Variant& a, const Variant& b) {
    if (std::holds_alternative<std::monostate>(a) && std::holds_alternative<std::monostate>(b)) return true;
    if (std::holds_alternative<bool>(a) && std::holds_alternative<bool>(b)) {
        return std::get<bool>(a) == std::get<bool>(b);
    }
    if (IsNumericVariant(a) && IsNumericVariant(b)) {
        return std::fabs(ToDouble(a) - ToDouble(b)) < 1e-6;
    }
    return VariantToUtf8(a) == VariantToUtf8(b);
}

class Parser final {
public:
    Parser(std::vector<Token> tokens, const EvalContext& ctx, std::unordered_set<std::string>* deps)
        : m_tokens(std::move(tokens)), m_ctx(ctx), m_deps(deps) {}

    Variant ParseTernary() {
        Variant cond = ParseOr();
        if (Match(TokKind::Question)) {
            Variant thenVal = ParseTernary();
            (void)Match(TokKind::Colon);
            Variant elseVal = ParseTernary();
            return VariantToBool(cond) ? thenVal : elseVal;
        }
        return cond;
    }

private:
    const Token& Peek() const noexcept { return m_tokens[m_pos]; }
    const Token& Advance() noexcept {
        if (m_pos + 1 < m_tokens.size()) return m_tokens[m_pos++];
        return m_tokens.back();
    }
    bool Match(TokKind k) noexcept {
        if (Peek().kind == k) {
            Advance();
            return true;
        }
        return false;
    }

    Variant ParseOr() {
        Variant lhs = ParseAnd();
        while (Match(TokKind::OrOr)) {
            Variant rhs = ParseAnd();
            lhs = Variant{VariantToBool(lhs) || VariantToBool(rhs)};
        }
        return lhs;
    }

    Variant ParseAnd() {
        Variant lhs = ParseEquality();
        while (Match(TokKind::AndAnd)) {
            Variant rhs = ParseEquality();
            lhs = Variant{VariantToBool(lhs) && VariantToBool(rhs)};
        }
        return lhs;
    }

    Variant ParseEquality() {
        Variant lhs = ParseComparison();
        while (true) {
            if (Match(TokKind::EqEq)) {
                lhs = Variant{VariantsEqual(lhs, ParseComparison())};
            } else if (Match(TokKind::BangEq)) {
                lhs = Variant{!VariantsEqual(lhs, ParseComparison())};
            } else {
                break;
            }
        }
        return lhs;
    }

    Variant ParseComparison() {
        Variant lhs = ParseAdditive();
        while (true) {
            if (Match(TokKind::Less)) lhs = Variant{ToDouble(lhs) < ToDouble(ParseAdditive())};
            else if (Match(TokKind::LessEq)) lhs = Variant{ToDouble(lhs) <= ToDouble(ParseAdditive())};
            else if (Match(TokKind::Greater)) lhs = Variant{ToDouble(lhs) > ToDouble(ParseAdditive())};
            else if (Match(TokKind::GreaterEq)) lhs = Variant{ToDouble(lhs) >= ToDouble(ParseAdditive())};
            else break;
        }
        return lhs;
    }

    Variant ParseAdditive() {
        Variant lhs = ParseMultiplicative();
        while (true) {
            if (Match(TokKind::Plus)) {
                Variant rhs = ParseMultiplicative();
                if (std::holds_alternative<std::string>(lhs) || std::holds_alternative<std::string>(rhs)
                    || std::holds_alternative<std::wstring>(lhs) || std::holds_alternative<std::wstring>(rhs)) {
                    lhs = Variant{VariantToUtf8(lhs) + VariantToUtf8(rhs)};
                } else {
                    lhs = Variant{ToDouble(lhs) + ToDouble(rhs)};
                }
            } else if (Match(TokKind::Minus)) {
                lhs = Variant{ToDouble(lhs) - ToDouble(ParseMultiplicative())};
            } else {
                break;
            }
        }
        return lhs;
    }

    Variant ParseMultiplicative() {
        Variant lhs = ParseUnary();
        while (true) {
            if (Match(TokKind::Star)) {
                lhs = Variant{ToDouble(lhs) * ToDouble(ParseUnary())};
            } else if (Match(TokKind::Slash)) {
                const double r = ToDouble(ParseUnary());
                lhs = Variant{std::fabs(r) > 1e-9 ? (ToDouble(lhs) / r) : 0.0};
            } else if (Match(TokKind::Percent)) {
                const auto r = static_cast<int>(ToDouble(ParseUnary()));
                lhs = Variant{r != 0 ? (static_cast<int>(ToDouble(lhs)) % r) : 0};
            } else {
                break;
            }
        }
        return lhs;
    }

    Variant ParseUnary() {
        if (Match(TokKind::Bang)) return Variant{!VariantToBool(ParseUnary())};
        if (Match(TokKind::Minus)) return Variant{-ToDouble(ParseUnary())};
        if (Match(TokKind::Plus)) return Variant{ToDouble(ParseUnary())};
        return ParsePrimary();
    }

    Variant EvalBuiltin(const std::string& fn, const std::vector<Variant>& args) const {
        using BuiltinFn = Variant (*)(const std::vector<Variant>&);
        static const std::unordered_map<std::string_view, BuiltinFn> kBuiltins = {
            {"len", [](const std::vector<Variant>& a) -> Variant {
                if (a.size() != 1) return std::monostate{};
                return IsNumericVariant(a[0]) ? a[0] : Variant{static_cast<int>(VariantToUtf8(a[0]).size())};
            }},
            {"empty", [](const std::vector<Variant>& a) -> Variant {
                if (a.size() != 1) return std::monostate{};
                return IsNumericVariant(a[0]) ? Variant{ToDouble(a[0]) == 0.0} : Variant{VariantToUtf8(a[0]).empty()};
            }},
            {"notEmpty", [](const std::vector<Variant>& a) -> Variant {
                if (a.size() != 1) return std::monostate{};
                return IsNumericVariant(a[0]) ? Variant{ToDouble(a[0]) != 0.0} : Variant{!VariantToUtf8(a[0]).empty()};
            }},
            {"min", [](const std::vector<Variant>& a) -> Variant {
                return a.size() == 2 ? Variant{std::min(ToDouble(a[0]), ToDouble(a[1]))} : Variant{std::monostate{}};
            }},
            {"max", [](const std::vector<Variant>& a) -> Variant {
                return a.size() == 2 ? Variant{std::max(ToDouble(a[0]), ToDouble(a[1]))} : Variant{std::monostate{}};
            }},
            {"clamp", [](const std::vector<Variant>& a) -> Variant {
                return a.size() == 3 ? Variant{std::clamp(ToDouble(a[0]), ToDouble(a[1]), ToDouble(a[2]))} : Variant{std::monostate{}};
            }},
            {"str", [](const std::vector<Variant>& a) -> Variant {
                return a.size() == 1 ? Variant{VariantToUtf8(a[0])} : Variant{std::monostate{}};
            }},
            {"num", [](const std::vector<Variant>& a) -> Variant {
                return a.size() == 1 ? Variant{ToDouble(a[0])} : Variant{std::monostate{}};
            }},
        };
        if (auto it = kBuiltins.find(fn); it != kBuiltins.end()) {
            return it->second(args);
        }
        return std::monostate{};
    }

    Variant ParsePrimary() {
        if (Match(TokKind::LParen)) {
            Variant v = ParseTernary();
            (void)Match(TokKind::RParen);
            return v;
        }
        if (Peek().kind == TokKind::Number) {
            const Token t = Advance();
            if (t.text.find('.') == std::string::npos) {
                return static_cast<int>(std::llround(t.numVal));
            }
            return t.numVal;
        }
        if (Peek().kind == TokKind::String) {
            return Advance().text;
        }
        if (Peek().kind == TokKind::Ident) {
            const std::string id = Advance().text;
            if (id == "true") return true;
            if (id == "false") return false;
            if (id == "null") return std::monostate{};

            // Built-in function call: fn(a, b, ...)
            if (Match(TokKind::LParen)) {
                std::vector<Variant> args;
                if (Peek().kind != TokKind::RParen) {
                    args.push_back(ParseTernary());
                    while (Match(TokKind::Comma)) {
                        args.push_back(ParseTernary());
                    }
                }
                (void)Match(TokKind::RParen);
                return EvalBuiltin(id, args);
            }

            // Indexed collection access: apps[i] or apps[i].field
            if (Match(TokKind::LBracket)) {
                const auto idx = static_cast<std::int64_t>(ToDouble(ParseTernary()));
                (void)Match(TokKind::RBracket);
                std::string field;
                if (Match(TokKind::Dot) && Peek().kind == TokKind::Ident) {
                    field = Advance().text;
                }
                return m_ctx.ResolveIndexedMember(id, idx, field, m_deps);
            }

            // Member access: obj.field
            if (Match(TokKind::Dot) && Peek().kind == TokKind::Ident) {
                const std::string field = Advance().text;
                return m_ctx.ResolveMember(id, field, m_deps);
            }

            return m_ctx.ResolveIdentifier(id, m_deps);
        }
        return std::monostate{};
    }

    std::vector<Token> m_tokens;
    std::size_t m_pos{0};
    const EvalContext& m_ctx;
    std::unordered_set<std::string>* m_deps{nullptr};
};

} // namespace

Variant ExprEngine::Evaluate(
    std::string_view expr,
    const EvalContext& ctx,
    std::unordered_set<std::string>* outDeps) {
    const std::string trimmed = Trim(expr);
    if (trimmed.empty()) return std::monostate{};

    // Backward-compatible shorthands: "Prop X", "Binding X[, Mode=...]"
    if (trimmed.starts_with("Prop ")) {
        return ctx.ResolveMember("Prop", TrimView(std::string_view(trimmed).substr(5)), outDeps);
    }
    if (trimmed.starts_with("Binding ")) {
        std::string key = Trim(std::string_view(trimmed).substr(8));
        if (const std::size_t comma = key.find(','); comma != std::string::npos) {
            key = Trim(std::string_view(key).substr(0, comma));
        }
        return ctx.ResolveIdentifier(key, outDeps);
    }

    Parser p(Tokenize(trimmed), ctx, outDeps);
    return p.ParseTernary();
}

std::string ExprEngine::EvaluateTemplate(
    std::string_view raw,
    const EvalContext& ctx,
    std::unordered_set<std::string>* outDeps) {
    // Preserve event bindings like "{Command ...}" unchanged
    const std::string_view tv = TrimView(raw);
    if (tv.starts_with("{Command ") && tv.ends_with("}")) {
        return std::string(raw);
    }

    std::string out;
    out.reserve(raw.size());
    std::size_t pos = 0;
    while (pos < raw.size()) {
        const std::size_t open = raw.find('{', pos);
        if (open == std::string_view::npos) {
            out.append(raw.substr(pos));
            break;
        }
        out.append(raw.substr(pos, open - pos));

        // Find matching '}' respecting quotes & nested braces
        int depth = 1;
        char inQuote = '\0';
        std::size_t cur = open + 1;
        while (cur < raw.size() && depth > 0) {
            const char ch = raw[cur];
            if (inQuote != '\0') {
                if (ch == '\\' && cur + 1 < raw.size()) ++cur;
                else if (ch == inQuote) inQuote = '\0';
            } else {
                if (ch == '\'' || ch == '"') inQuote = ch;
                else if (ch == '{') ++depth;
                else if (ch == '}') --depth;
            }
            ++cur;
        }
        if (depth != 0) {
            out.append(raw.substr(open));
            break;
        }
        const std::string_view inner = raw.substr(open + 1, cur - open - 2);
        const Variant val = Evaluate(inner, ctx, outDeps);
        out.append(VariantToUtf8(val));
        pos = cur;
    }
    return out;
}

} // namespace novaui3
