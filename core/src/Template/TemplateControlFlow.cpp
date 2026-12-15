#include "NovaUI3/Document.h"
#include <sstream>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Template/ExprEngine.h"

namespace novaui3 {

namespace {

std::string SerializeNodeRaw(const pugi::xml_node& node) {
    std::ostringstream oss;
    node.print(oss, "", pugi::format_raw);
    return oss.str();
}

std::string SerializeChildrenXml(const pugi::xml_node& parent) {
    std::string out;
    for (const auto& c : parent.children()) {
        if (c.type() == pugi::node_element) {
            out += SerializeNodeRaw(c);
        }
    }
    return out;
}

std::string UnwrapBraces(std::string_view raw) {
    const std::string t = Trim(raw);
    if (t.size() >= 2 && t.front() == '{' && t.back() == '}') {
        return Trim(std::string_view(t).substr(1, t.size() - 2));
    }
    return t;
}

} // namespace

EvalContext UIDocument::MakeEvalContext(const BuildContext& ctx) const {
    EvalContext ec = ctx.eval;
    ec.viewModel = m_viewModel.get();
    ec.props = ctx.props;
    ec.itemData = ctx.itemData;
    return ec;
}

std::string UIDocument::EvaluateExprString(
    std::string_view raw,
    const BuildContext& ctx,
    std::unordered_set<std::string>* outDeps) const {
    return ExprEngine::EvaluateTemplate(raw, MakeEvalContext(ctx), outDeps);
}

void UIDocument::SubscribeDependencies(
    const std::shared_ptr<UIElement>& host,
    const std::unordered_set<std::string>& deps,
    std::function<void()> onInvalidate) {
    if (!host || !m_viewModel || deps.empty() || !onInvalidate) return;
    std::weak_ptr<bool> weakAlive = m_aliveToken;
    for (const auto& depKey : deps) {
        if (auto acc = m_viewModel->FindProp(depKey)) {
            host->AddSubscription(acc->Subscribe([weakAlive, fn = onInvalidate](const Variant&) {
                if (!weakAlive.expired()) fn();
            }));
        } else if (auto* col = m_viewModel->FindCollection(depKey)) {
            host->AddSubscription(col->Subscribe([weakAlive, fn = onInvalidate]() {
                if (!weakAlive.expired()) fn();
            }));
        }
    }
}

void UIDocument::BuildChildrenWithControlFlow(
    const std::shared_ptr<UIElement>& parent,
    const pugi::xml_node& xmlParent,
    const BuildContext& ctx,
    std::string& outItemTemplateXml) {
    std::vector<pugi::xml_node> children;
    for (const auto& c : xmlParent.children()) {
        if (c.type() == pugi::node_element) children.push_back(c);
    }

    using DirectiveFn = void (*)(
        UIDocument&,
        const std::shared_ptr<UIElement>&,
        const std::vector<pugi::xml_node>&,
        std::size_t&,
        const BuildContext&,
        std::string&);

    static const std::unordered_map<std::string_view, DirectiveFn> kDirectives = {
        {"Params", [](UIDocument& doc, const std::shared_ptr<UIElement>& parent,
                      const std::vector<pugi::xml_node>& kids, std::size_t& idx,
                      const BuildContext& ctx, std::string&) {
            for (const auto& p : kids[idx].children("Param")) {
                const std::string pk = p.attribute("Key").as_string();
                const std::string pv = doc.EvaluateExprString(p.attribute("Value").as_string(), ctx);
                if (!pk.empty()) parent->params[pk] = pv;
            }
        }},
        {"ItemTemplate", [](UIDocument&, const std::shared_ptr<UIElement>&,
                            const std::vector<pugi::xml_node>& kids, std::size_t& idx,
                            const BuildContext&, std::string& outTpl) {
            outTpl += SerializeChildrenXml(kids[idx]);
        }},
        {"If", [](UIDocument& doc, const std::shared_ptr<UIElement>& parent,
                  const std::vector<pugi::xml_node>& kids, std::size_t& idx,
                  const BuildContext& ctx, std::string&) {
            std::vector<pugi::xml_node> chain;
            chain.push_back(kids[idx]);
            while (idx + 1 < kids.size()) {
                const std::string_view nextName = kids[idx + 1].name();
                if (nextName == "ElseIf" || nextName == "Else") {
                    chain.push_back(kids[++idx]);
                    if (nextName == "Else") break;
                } else {
                    break;
                }
            }
            if (auto anchor = doc.BuildIfChainAnchor(chain, ctx)) {
                parent->AddChild(std::move(anchor));
            }
        }},
        {"ElseIf", [](UIDocument&, const std::shared_ptr<UIElement>&,
                      const std::vector<pugi::xml_node>&, std::size_t&,
                      const BuildContext&, std::string&) {}},
        {"Else", [](UIDocument&, const std::shared_ptr<UIElement>&,
                    const std::vector<pugi::xml_node>&, std::size_t&,
                    const BuildContext&, std::string&) {}},
        {"Switch", [](UIDocument& doc, const std::shared_ptr<UIElement>& parent,
                      const std::vector<pugi::xml_node>& kids, std::size_t& idx,
                      const BuildContext& ctx, std::string&) {
            if (auto anchor = doc.BuildSwitchAnchor(kids[idx], ctx)) parent->AddChild(std::move(anchor));
        }},
        {"ForEach", [](UIDocument& doc, const std::shared_ptr<UIElement>& parent,
                       const std::vector<pugi::xml_node>& kids, std::size_t& idx,
                       const BuildContext& ctx, std::string&) {
            if (auto anchor = doc.BuildForEachAnchor(kids[idx], ctx)) parent->AddChild(std::move(anchor));
        }},
        {"While", [](UIDocument& doc, const std::shared_ptr<UIElement>& parent,
                     const std::vector<pugi::xml_node>& kids, std::size_t& idx,
                     const BuildContext& ctx, std::string&) {
            if (auto anchor = doc.BuildWhileAnchor(kids[idx], ctx)) parent->AddChild(std::move(anchor));
        }},
        {"Include", [](UIDocument& doc, const std::shared_ptr<UIElement>& parent,
                       const std::vector<pugi::xml_node>& kids, std::size_t& idx,
                       const BuildContext& ctx, std::string&) {
            if (auto inc = doc.BuildIncludeNode(kids[idx], ctx)) parent->AddChild(std::move(inc));
        }},
    };

    for (std::size_t i = 0; i < children.size(); ++i) {
        const std::string_view cname = children[i].name();
        if (auto it = kDirectives.find(cname); it != kDirectives.end()) {
            it->second(*this, parent, children, i, ctx, outItemTemplateXml);
        } else if (auto childElem = BuildNode(children[i], ctx)) {
            parent->AddChild(std::move(childElem));
        }
    }
}

std::shared_ptr<UIElement> UIDocument::BuildIfChainAnchor(
    const std::vector<pugi::xml_node>& branchNodes,
    const BuildContext& ctx) {
    struct BranchSpec {
        bool isElse{false};
        std::string condExpr;
        std::string bodyXml;
    };

    std::vector<BranchSpec> branches;
    branches.reserve(branchNodes.size());
    std::unordered_set<std::string> allDeps;
    const EvalContext probeCtx = MakeEvalContext(ctx);

    for (const auto& bn : branchNodes) {
        BranchSpec spec;
        spec.isElse = (std::string_view(bn.name()) == "Else");
        if (!spec.isElse) {
            spec.condExpr = UnwrapBraces(bn.attribute("Cond").as_string());
            (void)ExprEngine::Evaluate(spec.condExpr, probeCtx, &allDeps);
        }
        spec.bodyXml = SerializeChildrenXml(bn);
        branches.push_back(std::move(spec));
    }

    auto anchor = std::make_shared<UIElement>("VStack", ElementType::VStack);
    anchor->AttachRegistry(&m_handleRegistry);

    EvalContext capturedEval = ctx.eval;
    std::weak_ptr<UIElement> weakAnchor = anchor;
    auto rebuild = [this, weakAnchor, branches = std::move(branches), capturedEval]() {
        auto h = weakAnchor.lock();
        if (!h) return;
        h->ClearChildren();

        BuildContext localCtx;
        localCtx.eval = capturedEval;
        const EvalContext ec = MakeEvalContext(localCtx);

        for (const auto& b : branches) {
            const bool matched = b.isElse || VariantToBool(ExprEngine::Evaluate(b.condExpr, ec));
            if (matched) {
                pugi::xml_document doc;
                const std::string wrapped = "<_Wrap>" + b.bodyXml + "</_Wrap>";
                if (doc.load_string(wrapped.c_str())) {
                    std::string dummyTpl;
                    BuildChildrenWithControlFlow(h, doc.first_child(), localCtx, dummyTpl);
                }
                break;
            }
        }
        h->RefreshStyle(m_styleSheet, true);
        m_layoutDirty = true;
        m_dirty = true;
    };

    rebuild();
    SubscribeDependencies(anchor, allDeps, rebuild);
    return anchor;
}

std::shared_ptr<UIElement> UIDocument::BuildSwitchAnchor(
    const pugi::xml_node& switchNode,
    const BuildContext& ctx) {
    struct CaseSpec {
        bool isDefault{false};
        std::string matchVal;
        std::string bodyXml;
    };

    const std::string valueExpr = UnwrapBraces(switchNode.attribute("Value").as_string());
    std::unordered_set<std::string> deps;
    (void)ExprEngine::Evaluate(valueExpr, MakeEvalContext(ctx), &deps);

    std::vector<CaseSpec> cases;
    for (const auto& c : switchNode.children()) {
        if (c.type() != pugi::node_element) continue;
        const std::string_view cname = c.name();
        if (cname == "Case") {
            cases.push_back(CaseSpec{false, c.attribute("Match").as_string(), SerializeChildrenXml(c)});
        } else if (cname == "Default") {
            cases.push_back(CaseSpec{true, {}, SerializeChildrenXml(c)});
        }
    }

    auto anchor = std::make_shared<UIElement>("VStack", ElementType::VStack);
    anchor->AttachRegistry(&m_handleRegistry);

    EvalContext capturedEval = ctx.eval;
    std::weak_ptr<UIElement> weakAnchor = anchor;
    auto rebuild = [this, weakAnchor, valueExpr, cases = std::move(cases), capturedEval]() {
        auto h = weakAnchor.lock();
        if (!h) return;
        h->ClearChildren();

        BuildContext localCtx;
        localCtx.eval = capturedEval;
        const std::string current = VariantToUtf8(ExprEngine::Evaluate(valueExpr, MakeEvalContext(localCtx)));

        const CaseSpec* chosen = nullptr;
        const CaseSpec* defCase = nullptr;
        for (const auto& cs : cases) {
            if (cs.isDefault) {
                defCase = &cs;
            } else if (cs.matchVal == current) {
                chosen = &cs;
                break;
            }
        }
        if (!chosen) chosen = defCase;
        if (chosen) {
            pugi::xml_document doc;
            const std::string wrapped = "<_Wrap>" + chosen->bodyXml + "</_Wrap>";
            if (doc.load_string(wrapped.c_str())) {
                std::string dummyTpl;
                BuildChildrenWithControlFlow(h, doc.first_child(), localCtx, dummyTpl);
            }
        }
        h->RefreshStyle(m_styleSheet, true);
        m_layoutDirty = true;
        m_dirty = true;
    };

    rebuild();
    SubscribeDependencies(anchor, deps, rebuild);
    return anchor;
}

std::shared_ptr<UIElement> UIDocument::BuildForEachAnchor(
    const pugi::xml_node& forEachNode,
    const BuildContext& ctx) {
    std::string itemsKey = UnwrapBraces(forEachNode.attribute("Items").as_string());
    if (itemsKey.starts_with("Binding ")) {
        itemsKey = Trim(std::string_view(itemsKey).substr(8));
    }
    const std::string varName = forEachNode.attribute("Var").as_string("item");
    const std::string indexName = forEachNode.attribute("Index").as_string("index");
    const std::string bodyXml = SerializeChildrenXml(forEachNode);

    auto anchor = std::make_shared<UIElement>("VStack", ElementType::VStack);
    anchor->AttachRegistry(&m_handleRegistry);

    EvalContext capturedEval = ctx.eval;
    std::weak_ptr<UIElement> weakAnchor = anchor;
    auto rebuild = [this, weakAnchor, itemsKey, varName, indexName, bodyXml, capturedEval]() {
        auto h = weakAnchor.lock();
        if (!h || !m_viewModel) return;
        h->ClearChildren();

        const auto* col = m_viewModel->FindCollection(itemsKey);
        if (!col) return;

        pugi::xml_document doc;
        const std::string wrapped = "<_Wrap>" + bodyXml + "</_Wrap>";
        if (!doc.load_string(wrapped.c_str())) return;

        const auto& items = col->Items();
        for (std::size_t idx = 0; idx < items.size(); ++idx) {
            BuildContext iterCtx;
            iterCtx.itemData = &items[idx];
            iterCtx.eval = capturedEval;
            iterCtx.eval.PushRecord(varName, &items[idx]);
            ParamBag locals;
            locals[indexName] = static_cast<int>(idx);
            iterCtx.eval.PushLocal(std::move(locals));

            std::string dummyTpl;
            BuildChildrenWithControlFlow(h, doc.first_child(), iterCtx, dummyTpl);
        }
        h->RefreshStyle(m_styleSheet, true);
        m_layoutDirty = true;
        m_dirty = true;
    };

    rebuild();
    std::unordered_set<std::string> deps;
    if (!itemsKey.empty()) deps.insert(itemsKey);
    SubscribeDependencies(anchor, deps, rebuild);
    return anchor;
}

std::shared_ptr<UIElement> UIDocument::BuildWhileAnchor(
    const pugi::xml_node& whileNode,
    const BuildContext& ctx) {
    const std::string condExpr = UnwrapBraces(whileNode.attribute("Cond").as_string());
    const std::string varName = whileNode.attribute("Var").as_string("i");
    const std::string initExpr = UnwrapBraces(whileNode.attribute("Init").as_string("0"));
    const std::string stepExpr = UnwrapBraces(whileNode.attribute("Step").as_string(""));
    const int cfgCap = m_config ? m_config->GetInt("template", "max_loop_iterations", 256) : 256;
    const int maxIter = std::clamp(whileNode.attribute("MaxIterations").as_int(cfgCap), 1, cfgCap);
    const std::string bodyXml = SerializeChildrenXml(whileNode);

    std::unordered_set<std::string> deps;
    {
        EvalContext probe = MakeEvalContext(ctx);
        ParamBag initScope;
        initScope[varName] = ExprEngine::Evaluate(initExpr, probe, &deps);
        probe.PushLocal(std::move(initScope));
        (void)ExprEngine::Evaluate(condExpr, probe, &deps);
    }

    auto anchor = std::make_shared<UIElement>("VStack", ElementType::VStack);
    anchor->AttachRegistry(&m_handleRegistry);

    EvalContext capturedEval = ctx.eval;
    std::weak_ptr<UIElement> weakAnchor = anchor;
    auto rebuild = [this, weakAnchor, condExpr, varName, initExpr, stepExpr, maxIter, bodyXml, capturedEval]() {
        auto h = weakAnchor.lock();
        if (!h) return;
        h->ClearChildren();

        pugi::xml_document doc;
        const std::string wrapped = "<_Wrap>" + bodyXml + "</_Wrap>";
        if (!doc.load_string(wrapped.c_str())) return;

        BuildContext baseCtx;
        baseCtx.eval = capturedEval;
        Variant curVal = ExprEngine::Evaluate(initExpr, MakeEvalContext(baseCtx));

        for (int iter = 0; iter < maxIter; ++iter) {
            BuildContext iterCtx;
            iterCtx.eval = capturedEval;
            ParamBag locals;
            locals[varName] = curVal;
            iterCtx.eval.PushLocal(std::move(locals));

            const EvalContext ec = MakeEvalContext(iterCtx);
            if (!VariantToBool(ExprEngine::Evaluate(condExpr, ec))) {
                break;
            }

            std::string dummyTpl;
            BuildChildrenWithControlFlow(h, doc.first_child(), iterCtx, dummyTpl);

            if (!stepExpr.empty()) {
                curVal = ExprEngine::Evaluate(stepExpr, ec);
            } else {
                curVal = Variant{static_cast<int>(VariantToFloat(curVal, 0.0f)) + 1};
            }
        }
        h->RefreshStyle(m_styleSheet, true);
        m_layoutDirty = true;
        m_dirty = true;
    };

    rebuild();
    SubscribeDependencies(anchor, deps, rebuild);
    return anchor;
}

std::shared_ptr<UIElement> UIDocument::BuildIncludeNode(
    const pugi::xml_node& includeNode,
    const BuildContext& ctx) {
    const std::string src = EvaluateExprString(includeNode.attribute("Src").as_string(), ctx);
    if (src.empty()) return nullptr;

    // Circular include guard
    std::unordered_set<std::string> localVisited;
    auto* visited = ctx.activeIncludes ? ctx.activeIncludes : &localVisited;
    if (!visited->insert(src).second) {
        NOVAUI_LOG_WARN(ErrorCategory::ParseXml, "Circular <Include> detected and skipped: " + src);
        return nullptr;
    }

    std::string xmlText;
    bool loaded = false;
    if (m_vfs) {
        if (auto res = m_vfs->ReadBytes(src); res.IsOk()) {
            const auto& bytes = res.Value();
            xmlText.assign(reinterpret_cast<const char*>(bytes.data()), bytes.size());
            loaded = true;
        }
    }
    if (!loaded) {
        loaded = ReadFileToString(std::filesystem::path(Utf8ToWide(src)), xmlText);
    }
    if (!loaded) {
        visited->erase(src);
        return nullptr;
    }

    pugi::xml_document incDoc;
    if (!incDoc.load_string(xmlText.c_str()) || !incDoc.first_child()) {
        visited->erase(src);
        return nullptr;
    }

    ParamBag passedProps;
    for (const auto& attr : includeNode.attributes()) {
        const std::string k = attr.name();
        if (k == "Src") continue;
        passedProps[k] = EvaluateExprString(attr.value(), ctx);
    }

    BuildContext incCtx;
    incCtx.props = &passedProps;
    incCtx.itemData = ctx.itemData;
    incCtx.eval = ctx.eval;
    incCtx.activeIncludes = visited;

    auto result = BuildNode(incDoc.first_child(), incCtx);
    visited->erase(src);
    return result;
}

void UIDocument::PopulateSlotContent(
    const std::shared_ptr<UIElement>& host,
    const std::string& slotName,
    const BuildContext& ctx) {
    if (!host) return;
    if (ctx.slotContents) {
        if (auto it = ctx.slotContents->find(slotName); it != ctx.slotContents->end()) {
            for (const auto& childXml : it->second) {
                pugi::xml_document d;
                if (d.load_string(childXml.c_str()) && d.first_child()) {
                    BuildContext projCtx;
                    projCtx.itemData = ctx.itemData;
                    projCtx.eval = ctx.eval;
                    projCtx.activeIncludes = ctx.activeIncludes;
                    if (auto elem = BuildNode(d.first_child(), projCtx)) {
                        host->AddChild(std::move(elem));
                    }
                }
            }
            return;
        }
    }
    if (!slotName.empty()) {
        PopulateSlot(host, slotName);
    }
}

} // namespace novaui3
