#include "NovaUI3/Document.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

namespace novaui3 {

namespace {

std::string Trim(std::string_view s) {
    std::size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    std::size_t b = s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return std::string(s.substr(a, b - a));
}

std::vector<std::string> SplitClasses(std::string_view s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
        std::size_t start = i;
        while (i < s.size() && !std::isspace(static_cast<unsigned char>(s[i]))) ++i;
        if (i > start) out.emplace_back(s.substr(start, i - start));
    }
    return out;
}

std::string SerializeNodeXml(const pugi::xml_node& node) {
    std::ostringstream oss;
    node.print(oss, "", pugi::format_raw);
    return oss.str();
}

ElementType TagToElementType(std::string_view tag) {
    if (tag == "Border") return ElementType::Border;
    if (tag == "VStack" || tag == "StackPanel") return ElementType::VStack;
    if (tag == "HStack") return ElementType::HStack;
    if (tag == "Text" || tag == "Label") return ElementType::Text;
    if (tag == "Icon") return ElementType::Icon;
    if (tag == "Button") return ElementType::Button;
    if (tag == "TextInput" || tag == "SearchInput") return ElementType::TextInput;
    if (tag == "ToggleSwitch" || tag == "Toggle") return ElementType::ToggleSwitch;
    if (tag == "Slider") return ElementType::Slider;
    if (tag == "Divider") return ElementType::Divider;
    if (tag == "ScrollView") return ElementType::ScrollView;
    if (tag == "VirtualizingList") return ElementType::VirtualizingList;
    if (tag == "ItemsControl") return ElementType::ItemsControl;
    if (tag == "Slot") return ElementType::Slot;
    return ElementType::Box;
}

} // namespace

bool UIDocument::LoadComponentLibraryFromFile(const std::filesystem::path& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) return false;
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return LoadComponentLibraryFromString(oss.str());
}

bool UIDocument::LoadComponentLibraryFromString(const std::string& xmlText) {
    pugi::xml_document doc;
    if (!doc.load_string(xmlText.c_str())) return false;

    auto registerComp = [&](const pugi::xml_node& compNode) {
        const std::string name = compNode.attribute("Name").as_string();
        if (name.empty()) return;
        ComponentDefinition def;
        def.name = name;
        for (const auto& child : compNode.children()) {
            const std::string cname = child.name();
            if (cname == "Props") {
                for (const auto& prop : child.children("Prop")) {
                    const std::string pname = prop.attribute("Name").as_string();
                    const std::string pdef = prop.attribute("Default").as_string();
                    if (!pname.empty()) def.defaultProps[pname] = pdef;
                }
            } else if (def.templateXml.empty()) {
                def.templateXml = SerializeNodeXml(child);
            }
        }
        if (!def.templateXml.empty()) {
            m_components[def.name] = std::move(def);
        }
    };

    for (const auto& child : doc.children()) {
        const std::string n = child.name();
        if (n == "Component") {
            registerComp(child);
        } else if (n == "Components" || n == "ComponentLibrary") {
            for (const auto& c : child.children("Component")) {
                registerComp(c);
            }
        }
    }
    return true;
}

bool UIDocument::LoadStyleSheetFromFile(const std::filesystem::path& path) {
    const bool ok = m_styleSheet.LoadFromFile(path);
    if (ok && m_root) {
        m_root->RefreshStyle(m_styleSheet, true);
        m_layoutDirty = true;
        m_dirty = true;
    }
    return ok;
}

bool UIDocument::LoadStyleSheetFromString(const std::string& nssText) {
    const bool ok = m_styleSheet.LoadFromString(nssText);
    if (ok && m_root) {
        m_root->RefreshStyle(m_styleSheet, true);
        m_layoutDirty = true;
        m_dirty = true;
    }
    return ok;
}

void UIDocument::SetTheme(const std::string& themeName) {
    m_styleSheet.SetTheme(themeName);
    if (m_root) {
        m_root->RefreshStyle(m_styleSheet, false);
        m_dirty = true;
    }
}

bool UIDocument::LoadViewFromFile(const std::filesystem::path& path) {
    return ExceptionBoundary::Guard([&]() -> bool {
        m_viewPath = path;
        std::ifstream ifs(path, std::ios::binary);
        if (!ifs.is_open()) {
            DiagnosticsEngine::Instance().ReportError(
                NovaError::Make(ErrorCode::FileNotFound, ErrorCategory::ParseXml,
                                "Failed to open .nxml view file: " + path.string()),
                false);
            return false;
        }
        std::ostringstream oss;
        oss << ifs.rdbuf();
        return LoadViewFromString(oss.str());
    }, false, ErrorCategory::ParseXml);
}

bool UIDocument::LoadViewFromString(const std::string& xmlText) {
    return ExceptionBoundary::Guard([&]() -> bool {
        m_lastViewXml = xmlText;
        pugi::xml_document doc;
        const auto parseRes = doc.load_string(xmlText.c_str());
        if (!parseRes) {
            DiagnosticsEngine::Instance().ReportError(
                NovaError::Make(ErrorCode::ParseSyntaxError, ErrorCategory::ParseXml,
                                std::string("XML parse error: ") + parseRes.description()),
                false);
            return false;
        }

        pugi::xml_node rootNode = doc.first_child();
        if (!rootNode) return false;

        // Optional <View> wrapper with inline <Components> / <Style>
        if (std::string_view(rootNode.name()) == "View") {
            for (const auto& c : rootNode.children()) {
                const std::string cname = c.name();
                if (cname == "Component") {
                    LoadComponentLibraryFromString(SerializeNodeXml(c));
                } else if (cname == "Style") {
                    m_styleSheet.LoadFromString(c.child_value());
                } else {
                    rootNode = c;
                    break;
                }
            }
        }

        m_hovered.reset();
        m_pressed.reset();
        m_focused.reset();

        BuildContext ctx;
        m_root = BuildNode(rootNode, ctx);
        if (m_root) {
            m_root->RefreshStyle(m_styleSheet, true);
            m_layoutDirty = true;
            m_dirty = true;
            NOVAUI_LOG_INFO(ErrorCategory::ParseXml, "Loaded .nxml view successfully");
        }
        return static_cast<bool>(m_root);
    }, false, ErrorCategory::ParseXml);
}

bool UIDocument::Reload() {
    if (!m_viewPath.empty()) return LoadViewFromFile(m_viewPath);
    if (!m_lastViewXml.empty()) return LoadViewFromString(m_lastViewXml);
    return false;
}

std::string UIDocument::EvaluateExprString(std::string_view raw, const BuildContext& ctx) const {
    const std::string trimmed = Trim(raw);
    if (trimmed.size() < 3 || trimmed.front() != '{' || trimmed.back() != '}') {
        return std::string(raw);
    }
    const std::string inner = Trim(trimmed.substr(1, trimmed.size() - 2));

    if (inner.starts_with("Prop ") && ctx.props) {
        const std::string key = Trim(inner.substr(5));
        if (auto it = ctx.props->find(key); it != ctx.props->end()) {
            return VariantToUtf8(it->second);
        }
        return {};
    }
    if (inner.starts_with("Item.") && ctx.itemData) {
        const std::string key = Trim(inner.substr(5));
        if (auto it = ctx.itemData->find(key); it != ctx.itemData->end()) {
            return VariantToUtf8(it->second);
        }
        return {};
    }
    if (inner.starts_with("Binding ") && m_viewModel) {
        std::string key = Trim(inner.substr(8));
        if (const std::size_t comma = key.find(','); comma != std::string::npos) {
            key = Trim(key.substr(0, comma));
        }
        if (auto acc = m_viewModel->FindProp(key)) {
            return VariantToUtf8(acc->Get());
        }
        return {};
    }
    return std::string(raw);
}

void UIDocument::ParseEventBinding(std::string_view raw, EventBinding& out) const {
    const std::string s = Trim(raw);
    if (s.empty()) return;

    if (s.starts_with("{Command ") && s.back() == '}') {
        out.commandId = Trim(s.substr(9, s.size() - 10));
    } else if (s.starts_with("Anim.Play(") && s.back() == ')') {
        std::string name = Trim(s.substr(10, s.size() - 11));
        if (name.size() >= 2 && (name.front() == '\'' || name.front() == '"')) {
            name = name.substr(1, name.size() - 2);
        }
        out.playKeyframe = name;
    } else {
        out.methodName = s;
    }
}

std::shared_ptr<UIElement> UIDocument::InstantiateComponent(
    const ComponentDefinition& def,
    const pugi::xml_node& callSite,
    const BuildContext& parentCtx) {
    ParamBag resolvedProps;
    for (const auto& [k, v] : def.defaultProps) {
        resolvedProps[k] = v;
    }
    for (const auto& attr : callSite.attributes()) {
        const std::string k = attr.name();
        resolvedProps[k] = EvaluateExprString(attr.value(), parentCtx);
    }

    pugi::xml_document tplDoc;
    if (!tplDoc.load_string(def.templateXml.c_str())) return nullptr;

    BuildContext compCtx;
    compCtx.props = &resolvedProps;
    compCtx.itemData = parentCtx.itemData;

    auto elem = BuildNode(tplDoc.first_child(), compCtx);
    if (!elem) return nullptr;

    // Propagate standard call-site attributes (Visible, Id, Class) & custom <Params> onto component root!
    if (const auto visAttr = callSite.attribute("Visible")) {
        const std::string v = EvaluateExprString(visAttr.value(), parentCtx);
        elem->visible = !(v == "false" || v == "0" || v.empty());
    }
    if (const auto idAttr = callSite.attribute("Id")) {
        const std::string v = EvaluateExprString(idAttr.value(), parentCtx);
        if (!v.empty()) elem->id = v;
    }
    if (const auto clsAttr = callSite.attribute("Class")) {
        const auto extra = SplitClasses(EvaluateExprString(clsAttr.value(), parentCtx));
        elem->classes.insert(elem->classes.end(), extra.begin(), extra.end());
    }

    for (const auto& [k, v] : resolvedProps) {
        if (elem->params.find(k) == elem->params.end()) {
            elem->params[k] = v;
        }
    }
    if (const auto paramsNode = callSite.child("Params")) {
        for (const auto& p : paramsNode.children("Param")) {
            const std::string pk = p.attribute("Key").as_string();
            const std::string pv = EvaluateExprString(p.attribute("Value").as_string(), parentCtx);
            if (!pk.empty()) elem->params[pk] = pv;
        }
    }
    return elem;
}

void UIDocument::PopulateItemsControl(
    const std::shared_ptr<UIElement>& host,
    const std::string& collectionKey,
    const std::string& itemTemplateXml,
    const std::string& keyField) {
    if (!host || !m_viewModel) return;
    ObservableCollection* col = m_viewModel->FindCollection(collectionKey);
    if (!col) return;

    auto rebuild = [this, weakHost = std::weak_ptr<UIElement>(host), col, itemTemplateXml, keyField]() {
        auto h = weakHost.lock();
        if (!h) return;

        // Index previous children by keyValue for incremental diff reuse
        std::unordered_map<std::string, std::shared_ptr<UIElement>> prevByKey;
        if (!keyField.empty()) {
            for (const auto& c : h->Children()) {
                if (!c->keyValue.empty()) {
                    prevByKey[c->keyValue] = c;
                }
            }
        }

        h->ClearChildren();

        pugi::xml_document tplDoc;
        if (!tplDoc.load_string(itemTemplateXml.c_str())) return;

        for (const auto& record : col->Items()) {
            std::string keyVal;
            if (!keyField.empty()) {
                if (auto kit = record.find(keyField); kit != record.end()) {
                    keyVal = VariantToUtf8(kit->second);
                }
            }

            // Fast-path incremental reuse when single-root template & key matches
            std::size_t tplChildCount = 0;
            for (const auto& tc : tplDoc.children()) {
                if (tc.type() == pugi::node_element) ++tplChildCount;
            }
            if (!keyVal.empty() && tplChildCount == 1) {
                if (auto pit = prevByKey.find(keyVal); pit != prevByKey.end()) {
                    auto reused = pit->second;
                    for (const auto& [k, v] : record) {
                        reused->params[k] = v;
                    }
                    if (auto sit = record.find("Selected"); sit != record.end()) {
                        reused->selected = VariantToBool(sit->second);
                    }
                    if (auto cit = record.find("RowClass"); cit != record.end()) {
                        reused->classes = SplitClasses(VariantToUtf8(cit->second));
                    }
                    h->AddChild(std::move(reused));
                    prevByKey.erase(pit);
                    continue;
                }
            }

            BuildContext itemCtx;
            itemCtx.itemData = &record;
            for (const auto& childTpl : tplDoc.children()) {
                if (auto itemElem = BuildNode(childTpl, itemCtx)) {
                    itemElem->keyValue = keyVal;
                    for (const auto& [k, v] : record) {
                        itemElem->params[k] = v;
                    }
                    h->AddChild(std::move(itemElem));
                }
            }
        }
        h->RefreshStyle(m_styleSheet, false);
        m_layoutDirty = true;
        m_dirty = true;
    };

    rebuild();
    host->AddSubscription(col->Subscribe(rebuild));
}

void UIDocument::PopulateVirtualizingList(
    const std::shared_ptr<UIElement>& host,
    const std::string& collectionKey,
    const std::string& itemTemplateXml) {
    if (!host || !m_viewModel) return;
    ObservableCollection* col = m_viewModel->FindCollection(collectionKey);
    if (!col) return;

    auto materializeRange = [this, weakHost = std::weak_ptr<UIElement>(host), col, itemTemplateXml](
        std::size_t startIdx, std::size_t endIdx) {
        auto h = weakHost.lock();
        if (!h) return;
        const auto& items = col->Items();
        h->virtualTotalCount = items.size();
        const std::size_t clampedStart = std::min(startIdx, items.size());
        const std::size_t clampedEnd = std::min(endIdx, items.size());
        h->virtualStartIndex = clampedStart;
        h->virtualEndIndex = clampedEnd;
        h->ClearChildren();

        pugi::xml_document tplDoc;
        if (!tplDoc.load_string(itemTemplateXml.c_str())) return;

        for (std::size_t i = clampedStart; i < clampedEnd; ++i) {
            const auto& record = items[i];
            BuildContext itemCtx;
            itemCtx.itemData = &record;
            for (const auto& childTpl : tplDoc.children()) {
                if (auto itemElem = BuildNode(childTpl, itemCtx)) {
                    for (const auto& [k, v] : record) {
                        itemElem->params[k] = v;
                    }
                    h->AddChild(std::move(itemElem));
                }
            }
        }
        h->RefreshStyle(m_styleSheet, true);
        m_layoutDirty = true;
        m_dirty = true;
    };

    host->onVirtualRangeChanged = materializeRange;

    auto onCollectionChanged = [weakHost = std::weak_ptr<UIElement>(host), col, materializeRange]() {
        auto h = weakHost.lock();
        if (!h) return;
        const std::size_t total = col->Size();
        h->virtualTotalCount = total;
        const std::size_t initialEnd = std::min<std::size_t>(total, 24);
        materializeRange(0, initialEnd);
    };

    onCollectionChanged();
    host->AddSubscription(col->Subscribe(onCollectionChanged));
}

void UIDocument::PopulateSlot(const std::shared_ptr<UIElement>& host, const std::string& slotName) {
    if (!host || !m_slots) return;
    for (const auto& contrib : m_slots->Contributions(slotName)) {
        auto it = m_components.find(contrib.componentName);
        if (it == m_components.end()) continue;

        pugi::xml_document tplDoc;
        if (!tplDoc.load_string(it->second.templateXml.c_str())) continue;

        ParamBag mergedProps;
        for (const auto& [k, v] : it->second.defaultProps) mergedProps[k] = v;
        for (const auto& [k, v] : contrib.props) mergedProps[k] = v;

        BuildContext compCtx;
        compCtx.props = &mergedProps;
        if (auto elem = BuildNode(tplDoc.first_child(), compCtx)) {
            elem->params = mergedProps;
            host->AddChild(std::move(elem));
        }
    }
}

std::shared_ptr<UIElement> UIDocument::BuildNode(const pugi::xml_node& node, const BuildContext& ctx) {
    if (!node || node.type() != pugi::node_element) return nullptr;
    const std::string tagName = node.name();

    // Check if tag refers to a registered reusable <Component Name="...">
    if (auto cit = m_components.find(tagName); cit != m_components.end()) {
        return InstantiateComponent(cit->second, node, ctx);
    }

    const ElementType et = TagToElementType(tagName);
    auto elem = std::make_shared<UIElement>(tagName, et);
    elem->AttachRegistry(&m_handleRegistry);

    // Copy item data into params if present
    if (ctx.itemData) {
        elem->params = *ctx.itemData;
    }

    std::string itemsSourceKey;
    std::string keyField;
    std::string slotName;

    for (const auto& attr : node.attributes()) {
        const std::string name = attr.name();
        const std::string rawVal = attr.value();
        const std::string evalVal = EvaluateExprString(rawVal, ctx);

        if (name == "Id" || name == "id") {
            elem->id = evalVal;
        } else if (name == "Class" || name == "class") {
            auto cls = SplitClasses(evalVal);
            elem->classes.insert(elem->classes.end(), cls.begin(), cls.end());
        } else if (name == "Text" || name == "text") {
            elem->text = Utf8ToWide(evalVal);
            // Live {Binding Key} subscription
            const std::string tr = Trim(rawVal);
            if (tr.starts_with("{Binding ") && tr.back() == '}' && m_viewModel) {
                std::string key = Trim(tr.substr(9, tr.size() - 10));
                if (auto comma = key.find(','); comma != std::string::npos) key = Trim(key.substr(0, comma));
                if (auto acc = m_viewModel->FindProp(key)) {
                    elem->AddSubscription(acc->Subscribe([this, w = std::weak_ptr<UIElement>(elem)](const Variant& v) {
                        if (auto e = w.lock()) {
                            e->text = VariantToWide(v);
                            m_layoutDirty = true;
                            m_dirty = true;
                        }
                    }));
                }
            }
        } else if (name == "Placeholder") {
            elem->placeholder = Utf8ToWide(evalVal);
        } else if (name == "Tooltip") {
            elem->tooltip = Utf8ToWide(evalVal);
        } else if (name == "Icon" || name == "Source") {
            elem->iconName = evalVal;
        } else if (name == "NativeIconPath") {
            elem->nativeIconPath = Utf8ToWide(evalVal);
        } else if (name == "Visible") {
            elem->visible = !(evalVal == "false" || evalVal == "0" || evalVal.empty());
            const std::string tr = Trim(rawVal);
            if (tr.starts_with("{Binding ") && tr.back() == '}' && m_viewModel) {
                std::string key = Trim(tr.substr(9, tr.size() - 10));
                if (auto acc = m_viewModel->FindProp(key)) {
                    elem->AddSubscription(acc->Subscribe([this, w = std::weak_ptr<UIElement>(elem)](const Variant& v) {
                        if (auto e = w.lock()) {
                            e->visible = VariantToBool(v);
                            m_layoutDirty = true;
                            m_dirty = true;
                        }
                    }));
                }
            }
        } else if (name == "Enabled") {
            elem->enabled = !(evalVal == "false" || evalVal == "0");
        } else if (name == "Interactive") {
            elem->interactive = (evalVal == "true" || evalVal == "1");
        } else if (name == "Focusable") {
            elem->focusable = (evalVal == "true" || evalVal == "1");
        } else if (name == "Width") {
            if (evalVal.ends_with("%")) elem->inlineStyle.widthPercent = VariantToFloat(evalVal.substr(0, evalVal.size() - 1));
            else if (!evalVal.empty()) elem->inlineStyle.width = VariantToFloat(evalVal);
        } else if (name == "Height") {
            if (evalVal.ends_with("%")) elem->inlineStyle.heightPercent = VariantToFloat(evalVal.substr(0, evalVal.size() - 1));
            else if (!evalVal.empty()) elem->inlineStyle.height = VariantToFloat(evalVal);
        } else if (name == "Gap") {
            elem->inlineStyle.gap = VariantToFloat(evalVal);
        } else if (name == "FlexGrow") {
            elem->inlineStyle.flexGrow = VariantToFloat(evalVal);
        } else if (name == "CornerRadius" || name == "Radius") {
            elem->inlineStyle.borderRadius = VariantToFloat(evalVal);
        } else if (name == "Color") {
            if (auto c = m_styleSheet.ParseColorValue(evalVal)) elem->inlineStyle.color = *c;
        } else if (name == "Background") {
            if (auto c = m_styleSheet.ParseColorValue(evalVal)) elem->inlineStyle.background = *c;
        } else if (name == "FontSize") {
            elem->inlineStyle.fontSize = VariantToFloat(evalVal, 13.0f);
        } else if (name == "OnClick" || name == "Command") {
            elem->interactive = true;
            ParseEventBinding(evalVal, elem->onClick);
        } else if (name == "OnRightClick") {
            elem->interactive = true;
            ParseEventBinding(evalVal, elem->onRightClick);
        } else if (name == "OnMouseEnter") {
            elem->interactive = true;
            ParseEventBinding(evalVal, elem->onMouseEnter);
        } else if (name == "OnMouseLeave") {
            elem->interactive = true;
            ParseEventBinding(evalVal, elem->onMouseLeave);
        } else if (name == "OnMouseRelease") {
            elem->interactive = true;
            ParseEventBinding(evalVal, elem->onMouseRelease);
        } else if (name == "OnSubmit") {
            ParseEventBinding(evalVal, elem->onSubmit);
        } else if (name == "OnChange") {
            ParseEventBinding(evalVal, elem->onChange);
        } else if (name == "OnDrop") {
            ParseEventBinding(evalVal, elem->onDrop);
        } else if (name == "Selected") {
            elem->selected = (evalVal == "true" || evalVal == "1");
        } else if (name == "Checked") {
            elem->checked = (evalVal == "true" || evalVal == "1");
            elem->toggleAnim = elem->checked ? 1.0f : 0.0f;
            const std::string tr = Trim(rawVal);
            if (tr.starts_with("{Binding ") && tr.back() == '}' && m_viewModel) {
                std::string key = Trim(tr.substr(9, tr.size() - 10));
                if (auto acc = m_viewModel->FindProp(key)) {
                    elem->params["__bindChecked"] = key;
                    elem->AddSubscription(acc->Subscribe([this, w = std::weak_ptr<UIElement>(elem)](const Variant& v) {
                        if (auto e = w.lock()) {
                            e->checked = VariantToBool(v);
                            m_dirty = true;
                        }
                    }));
                }
            }
        } else if (name == "Value") {
            elem->sliderValue = VariantToFloat(evalVal, 0.5f);
            const std::string tr = Trim(rawVal);
            if (tr.starts_with("{Binding ") && tr.back() == '}' && m_viewModel) {
                std::string key = Trim(tr.substr(9, tr.size() - 10));
                if (auto acc = m_viewModel->FindProp(key)) {
                    elem->params["__bindValue"] = key;
                    elem->AddSubscription(acc->Subscribe([this, w = std::weak_ptr<UIElement>(elem)](const Variant& v) {
                        if (auto e = w.lock()) {
                            e->sliderValue = VariantToFloat(v, e->sliderValue);
                            m_dirty = true;
                        }
                    }));
                }
            }
        } else if (name == "Min") {
            elem->sliderMin = VariantToFloat(evalVal, 0.0f);
        } else if (name == "Max") {
            elem->sliderMax = VariantToFloat(evalVal, 1.0f);
        } else if (name == "ItemHeight") {
            elem->virtualItemHeight = std::max(8.0f, VariantToFloat(evalVal, 32.0f));
        } else if (name == "KeyField") {
            keyField = evalVal;
        } else if (name == "ItemsSource") {
            const std::string tr = Trim(rawVal);
            if (tr.starts_with("{Binding ") && tr.back() == '}') {
                itemsSourceKey = Trim(tr.substr(9, tr.size() - 10));
            }
        } else if (name == "Name" && et == ElementType::Slot) {
            slotName = evalVal;
        } else if (name.find('.') != std::string::npos) {
            // Attached property (e.g. Grid.Row, Menu.Zone)
            elem->attachedProps[name] = evalVal;
        } else {
            // Any other custom attribute becomes a ParamBag variable (e.g. ShellCmd, AppUrl)
            elem->params[name] = evalVal;
        }
    }

    // Parse children & special child blocks (<Params>, <ItemTemplate>)
    std::string itemTemplateXml;
    for (const auto& child : node.children()) {
        if (child.type() != pugi::node_element) continue;
        const std::string cname = child.name();
        if (cname == "Params") {
            for (const auto& p : child.children("Param")) {
                const std::string pk = p.attribute("Key").as_string();
                const std::string pv = EvaluateExprString(p.attribute("Value").as_string(), ctx);
                if (!pk.empty()) elem->params[pk] = pv;
            }
        } else if (cname == "ItemTemplate") {
            for (const auto& tplChild : child.children()) {
                if (tplChild.type() == pugi::node_element) {
                    itemTemplateXml += SerializeNodeXml(tplChild);
                }
            }
        } else {
            if (auto childElem = BuildNode(child, ctx)) {
                elem->AddChild(std::move(childElem));
            }
        }
    }

    if (et == ElementType::ItemsControl && !itemsSourceKey.empty() && !itemTemplateXml.empty()) {
        PopulateItemsControl(elem, itemsSourceKey, itemTemplateXml, keyField);
    } else if (et == ElementType::VirtualizingList && !itemsSourceKey.empty() && !itemTemplateXml.empty()) {
        PopulateVirtualizingList(elem, itemsSourceKey, itemTemplateXml);
    } else if (et == ElementType::Slot && !slotName.empty()) {
        PopulateSlot(elem, slotName);
    }

    return elem;
}

void UIDocument::Layout(float widthDip, float heightDip, IRenderBackend* backend) {
    if (!m_root) return;
    if (m_layoutDirty || std::fabs(widthDip - m_lastW) > 0.25f || std::fabs(heightDip - m_lastH) > 0.25f) {
        m_lastW = widthDip;
        m_lastH = heightDip;
        m_root->ComputeLayout(widthDip, heightDip, backend);
        m_layoutDirty = false;
    }
}

bool UIDocument::Update(float dt) {
    if (!m_root) return false;
    bool changed = m_root->TickAnimations(dt);

    const auto animSummary = m_animEngine.Tick(dt);
    if (animSummary.layoutAffectingUpdates > 0) {
        m_layoutDirty = true;
        changed = true;
    } else if (animSummary.paintOnlyUpdates > 0) {
        changed = true;
    }

    // Native hover Tooltip delay (0.45s hover intent)
    if (auto hov = m_hovered.lock(); hov && !hov->tooltip.empty()) {
        if (!m_tooltipVisible) {
            m_hoverTimeSec += dt;
            if (m_hoverTimeSec >= 0.45f) {
                m_tooltipVisible = true;
                changed = true;
            }
        }
    } else if (m_tooltipVisible) {
        m_tooltipVisible = false;
        m_hoverTimeSec = 0.0f;
        changed = true;
    }

    if (changed) m_dirty = true;
    return changed;
}

void UIDocument::Paint(RenderCommandList& out) const {
    out.Clear();
    if (!m_root) return;
    m_root->Paint(out, m_styleSheet);
    if (m_tooltipVisible) {
        PaintTooltipOverlay(out);
    }
}

RenderSnapshot& UIDocument::BuildSnapshot(std::uint64_t frameIndex, const ViewportMetrics& metrics) {
    auto& snap = m_frameRing.BeginFrame(frameIndex, metrics);
    if (m_root) {
        m_root->EmitSnapshot(snap, m_styleSheet);
    }
    return snap;
}

void UIDocument::PaintTooltipOverlay(RenderCommandList& out) const {
    auto hov = m_hovered.lock();
    if (!hov || hov->tooltip.empty()) return;

    const bool isLight = (m_styleSheet.Theme() == "light");
    const float fontSize = 11.5f;
    const float padH = 9.0f;
    const float padV = 5.0f;
    const float estW = std::clamp(static_cast<float>(hov->tooltip.size()) * fontSize * 0.72f + padH * 2.0f, 52.0f, 260.0f);
    const float estH = fontSize * 1.4f + padV * 2.0f;

    const Rect hr = hov->LayoutRect();
    float tx = std::clamp(hr.x + (hr.w - estW) * 0.5f, 8.0f, std::max(8.0f, m_lastW - estW - 8.0f));
    float ty = hr.y - estH - 6.0f;
    if (ty < 6.0f) ty = hr.y + hr.h + 6.0f;

    const Rect tipRect{tx, ty, estW, estH};
    CmdRoundedRect bg;
    bg.rect = tipRect;
    bg.radius = 6.0f;
    bg.fill = isLight ? Color(250, 251, 254, 245) : Color(38, 40, 48, 245);
    bg.borderWidth = 1.0f;
    bg.borderColor = isLight ? Color(0, 0, 0, 28) : Color(255, 255, 255, 36);
    bg.specularRimTop = Color(255, 255, 255, isLight ? 160 : 48);
    out.Push(bg);

    CmdText ct;
    ct.rect = Rect{tx + padH, ty + padV, estW - padH * 2.0f, estH - padV * 2.0f};
    ct.text = hov->tooltip;
    ct.fontSize = fontSize;
    ct.align = TextAlign::Center;
    ct.color = isLight ? Color(28, 30, 36, 255) : Color(242, 244, 248, 255);
    ct.singleLine = true;
    out.Push(std::move(ct));
}

bool UIDocument::HasActiveAnimations() const noexcept {
    if (!m_animEngine.IsIdle()) return true;
    if (auto hov = m_hovered.lock(); hov && !hov->tooltip.empty() && !m_tooltipVisible) {
        return true;
    }
    return m_root ? m_root->HasActiveAnimations() : false;
}

void UIDocument::DispatchEvent(const std::shared_ptr<UIElement>& elem, const EventBinding& binding) {
    if (!elem) return;
    if (!binding.playKeyframe.empty()) {
        if (const auto* kf = m_styleSheet.FindKeyframe(binding.playKeyframe)) {
            elem->animator.PlayKeyframe(*kf);
            m_dirty = true;
        }
    }
    if (!binding.commandId.empty()) {
        bool handled = false;
        if (m_viewModel && m_viewModel->Commands().Has(binding.commandId)) {
            handled = m_viewModel->Commands().Execute(binding.commandId, elem->params);
        }
        if (!handled && m_globalCommands) {
            (void)m_globalCommands->Execute(binding.commandId, elem->params);
        }
    }
    if (!binding.methodName.empty() && m_viewModel) {
        (void)m_viewModel->InvokeMethod(binding.methodName, elem->params);
    }
}

void UIDocument::UpdateElementStatesRecursive(const std::shared_ptr<UIElement>& elem, bool immediate) {
    if (!elem) return;
    elem->RefreshStyle(m_styleSheet, immediate);
}

void UIDocument::UpdateSliderFromX(const std::shared_ptr<UIElement>& slider, float x) {
    if (!slider || slider->type != ElementType::Slider) return;
    const Rect r = slider->LayoutRect();
    const float knobD = 16.0f;
    const float usableW = std::max(1.0f, r.w - knobD);
    const float ratio = std::clamp((x - (r.x + knobD * 0.5f)) / usableW, 0.0f, 1.0f);
    const float nextVal = slider->sliderMin + (slider->sliderMax - slider->sliderMin) * ratio;
    if (std::fabs(nextVal - slider->sliderValue) < 1e-4f) return;
    slider->sliderValue = nextVal;
    slider->params["value"] = nextVal;
    if (m_viewModel) {
        const std::string bindKey = GetParamString(slider->params, "__bindValue");
        if (!bindKey.empty()) {
            if (auto acc = m_viewModel->FindProp(bindKey)) {
                acc->Set(nextVal);
            }
        }
    }
    DispatchEvent(slider, slider->onChange);
    m_dirty = true;
}

bool UIDocument::OnMouseMove(float x, float y) {
    m_lastMousePos = Vec2{x, y};
    if (!m_root) return false;

    if (auto drag = m_draggingSlider.lock()) {
        UpdateSliderFromX(drag, x);
        return true;
    }

    auto hit = m_root->HitTest(x, y);
    auto prev = m_hovered.lock();
    if (hit == prev) return false;

    m_hoverTimeSec = 0.0f;
    if (m_tooltipVisible) {
        m_tooltipVisible = false;
        m_dirty = true;
    }

    if (prev) {
        prev->hovered = false;
        prev->pressed = false;
        prev->RefreshStyle(m_styleSheet, false);
        DispatchEvent(prev, prev->onMouseLeave);
    }
    m_hovered = hit;
    if (hit && hit->enabled) {
        hit->hovered = true;
        hit->RefreshStyle(m_styleSheet, false);
        DispatchEvent(hit, hit->onMouseEnter);
    }
    m_dirty = true;
    return true;
}

bool UIDocument::OnMouseLeaveWindow() {
    m_hoverTimeSec = 0.0f;
    m_tooltipVisible = false;
    m_draggingSlider.reset();
    auto prev = m_hovered.lock();
    if (!prev) return false;
    prev->hovered = false;
    prev->pressed = false;
    prev->RefreshStyle(m_styleSheet, false);
    DispatchEvent(prev, prev->onMouseLeave);
    m_hovered.reset();
    m_pressed.reset();
    m_dirty = true;
    return true;
}

bool UIDocument::OnMouseDown(float x, float y, bool rightButton) {
    if (!m_root) return false;
    auto hit = m_root->HitTest(x, y);
    if (!hit || !hit->enabled) return false;

    if (hit->focusable) {
        FocusElement(hit);
    }
    if (!rightButton) {
        hit->pressed = true;
        hit->RefreshStyle(m_styleSheet, false);
        m_pressed = hit;

        if (hit->type == ElementType::Slider) {
            m_draggingSlider = hit;
            UpdateSliderFromX(hit, x);
        } else if (hit->type == ElementType::TextInput) {
            hit->caretPos = hit->text.size();
            hit->selectionAnchor = hit->caretPos;
            hit->caretBlinkTimer = 0.0f;
        }
    } else {
        DispatchEvent(hit, hit->onRightClick);
    }
    m_dirty = true;
    return true;
}

bool UIDocument::OnMouseUp(float x, float y, bool rightButton) {
    if (rightButton) return false;
    m_draggingSlider.reset();
    auto prevPressed = m_pressed.lock();
    m_pressed.reset();
    if (!prevPressed) return false;

    prevPressed->pressed = false;
    prevPressed->RefreshStyle(m_styleSheet, false);
    DispatchEvent(prevPressed, prevPressed->onMouseRelease);

    auto hit = m_root ? m_root->HitTest(x, y) : nullptr;
    if (hit == prevPressed && prevPressed->enabled) {
        if (prevPressed->type == ElementType::ToggleSwitch) {
            prevPressed->checked = !prevPressed->checked;
            prevPressed->params["checked"] = prevPressed->checked;
            if (m_viewModel) {
                const std::string bindKey = GetParamString(prevPressed->params, "__bindChecked");
                if (!bindKey.empty()) {
                    if (auto acc = m_viewModel->FindProp(bindKey)) {
                        acc->Set(prevPressed->checked);
                    }
                }
            }
            DispatchEvent(prevPressed, prevPressed->onChange);
        }
        DispatchEvent(prevPressed, prevPressed->onClick);
    }
    m_dirty = true;
    return true;
}

bool UIDocument::OnMouseWheel(float x, float y, float deltaY) {
    if (!m_root) return false;
    auto scroller = m_root->HitTestScrollContainer(x, y);
    if (!scroller) return false;
    if (scroller->ScrollBy(deltaY)) {
        m_dirty = true;
        return true;
    }
    return false;
}

void UIDocument::FocusElement(const std::shared_ptr<UIElement>& elem) {
    auto prev = m_focused.lock();
    if (prev == elem) return;
    if (prev) {
        prev->focused = false;
        prev->RefreshStyle(m_styleSheet, false);
    }
    m_focused = elem;
    if (elem) {
        elem->focused = true;
        if (elem->type == ElementType::TextInput) {
            elem->caretPos = std::min(elem->caretPos, elem->text.size());
            elem->selectionAnchor = elem->caretPos;
            elem->caretBlinkTimer = 0.0f;
        }
        elem->RefreshStyle(m_styleSheet, false);
    }
    m_dirty = true;
}

void UIDocument::CollectFocusableElements(
    const std::shared_ptr<UIElement>& node,
    std::vector<std::shared_ptr<UIElement>>& out) const {
    if (!node || !node->visible || !node->enabled) return;
    if (node->focusable) {
        out.push_back(node);
    }
    for (const auto& c : node->Children()) {
        CollectFocusableElements(c, out);
    }
}

bool UIDocument::MoveFocus(int delta) {
    if (!m_root || delta == 0) return false;
    std::vector<std::shared_ptr<UIElement>> list;
    CollectFocusableElements(m_root, list);
    if (list.empty()) return false;

    auto cur = m_focused.lock();
    int idx = -1;
    for (int i = 0; i < static_cast<int>(list.size()); ++i) {
        if (list[static_cast<std::size_t>(i)] == cur) {
            idx = i;
            break;
        }
    }
    const int n = static_cast<int>(list.size());
    const int nextIdx = (idx < 0)
        ? ((delta > 0) ? 0 : (n - 1))
        : ((idx + delta) % n + n) % n;
    FocusElement(list[static_cast<std::size_t>(nextIdx)]);
    return true;
}

std::optional<Rect> UIDocument::GetFocusedCaretRect() const {
    auto f = m_focused.lock();
    if (!f || f->type != ElementType::TextInput) return std::nullopt;
    const Rect r = f->LayoutRect();
    const float estX = r.x + f->resolvedStyle.padding.left
        + static_cast<float>(std::min(f->caretPos, f->text.size())) * f->resolvedStyle.fontSize * 0.56f;
    return Rect{std::min(estX, r.x + r.w - 4.0f), r.y, 2.0f, r.h};
}

bool UIDocument::OnTextInput(wchar_t ch) {
    auto f = m_focused.lock();
    if (!f || f->type != ElementType::TextInput) return false;

    auto deleteSelection = [&]() -> bool {
        if (f->selectionAnchor == f->caretPos) return false;
        const std::size_t a = std::min(f->selectionAnchor, f->caretPos);
        const std::size_t b = std::max(f->selectionAnchor, f->caretPos);
        f->text.erase(a, b - a);
        f->caretPos = a;
        f->selectionAnchor = a;
        return true;
    };

    if (ch == L'\b') {
        bool modified = deleteSelection();
        if (!modified && f->caretPos > 0 && !f->text.empty()) {
            const std::size_t idx = std::min(f->caretPos, f->text.size());
            f->text.erase(idx - 1, 1);
            f->caretPos = idx - 1;
            f->selectionAnchor = f->caretPos;
            modified = true;
        }
        if (modified) {
            f->caretBlinkTimer = 0.0f;
            f->params["text"] = f->text;
            DispatchEvent(f, f->onChange);
            m_dirty = true;
            return true;
        }
        return false;
    }
    if (ch == L'\r' || ch == L'\n') {
        f->params["text"] = f->text;
        DispatchEvent(f, f->onSubmit);
        return true;
    }
    if (ch >= 32) {
        (void)deleteSelection();
        const std::size_t idx = std::min(f->caretPos, f->text.size());
        f->text.insert(idx, 1, ch);
        f->caretPos = idx + 1;
        f->selectionAnchor = f->caretPos;
        f->caretBlinkTimer = 0.0f;
        f->params["text"] = f->text;
        DispatchEvent(f, f->onChange);
        m_dirty = true;
        return true;
    }
    return false;
}

bool UIDocument::OnKeyDown(std::uint32_t vkCode, bool shiftDown, bool ctrlDown) {
    // Win32 standard VK constants (pure numeric values — zero <Windows.h> dependency!)
    constexpr std::uint32_t kVkTab    = 0x09;
    constexpr std::uint32_t kVkReturn = 0x0D;
    constexpr std::uint32_t kVkSpace  = 0x20;
    constexpr std::uint32_t kVkEnd    = 0x23;
    constexpr std::uint32_t kVkHome   = 0x24;
    constexpr std::uint32_t kVkLeft   = 0x25;
    constexpr std::uint32_t kVkRight  = 0x27;
    constexpr std::uint32_t kVkDelete = 0x2E;
    constexpr std::uint32_t kVkA      = 0x41;

    if (vkCode == kVkTab) {
        return MoveFocus(shiftDown ? -1 : +1);
    }

    auto f = m_focused.lock();
    if (!f || !f->enabled) return false;

    if (f->type == ElementType::ToggleSwitch && (vkCode == kVkSpace || vkCode == kVkReturn)) {
        f->checked = !f->checked;
        f->params["checked"] = f->checked;
        if (m_viewModel) {
            const std::string bindKey = GetParamString(f->params, "__bindChecked");
            if (!bindKey.empty()) {
                if (auto acc = m_viewModel->FindProp(bindKey)) acc->Set(f->checked);
            }
        }
        DispatchEvent(f, f->onChange);
        m_dirty = true;
        return true;
    }

    if (f->type == ElementType::Button && (vkCode == kVkSpace || vkCode == kVkReturn)) {
        DispatchEvent(f, f->onClick);
        return true;
    }

    if (f->type == ElementType::Slider && (vkCode == kVkLeft || vkCode == kVkRight)) {
        const float step = (f->sliderMax - f->sliderMin) * 0.05f;
        const float nextVal = std::clamp(
            f->sliderValue + (vkCode == kVkRight ? step : -step),
            f->sliderMin, f->sliderMax);
        f->sliderValue = nextVal;
        f->params["value"] = nextVal;
        if (m_viewModel) {
            const std::string bindKey = GetParamString(f->params, "__bindValue");
            if (!bindKey.empty()) {
                if (auto acc = m_viewModel->FindProp(bindKey)) acc->Set(nextVal);
            }
        }
        DispatchEvent(f, f->onChange);
        m_dirty = true;
        return true;
    }

    if (f->type == ElementType::TextInput) {
        if (ctrlDown && vkCode == kVkA) {
            f->selectionAnchor = 0;
            f->caretPos = f->text.size();
            m_dirty = true;
            return true;
        }
        if (vkCode == kVkLeft) {
            if (f->caretPos > 0) --f->caretPos;
            if (!shiftDown) f->selectionAnchor = f->caretPos;
            f->caretBlinkTimer = 0.0f;
            m_dirty = true;
            return true;
        }
        if (vkCode == kVkRight) {
            if (f->caretPos < f->text.size()) ++f->caretPos;
            if (!shiftDown) f->selectionAnchor = f->caretPos;
            f->caretBlinkTimer = 0.0f;
            m_dirty = true;
            return true;
        }
        if (vkCode == kVkHome) {
            f->caretPos = 0;
            if (!shiftDown) f->selectionAnchor = 0;
            f->caretBlinkTimer = 0.0f;
            m_dirty = true;
            return true;
        }
        if (vkCode == kVkEnd) {
            f->caretPos = f->text.size();
            if (!shiftDown) f->selectionAnchor = f->caretPos;
            f->caretBlinkTimer = 0.0f;
            m_dirty = true;
            return true;
        }
        if (vkCode == kVkDelete) {
            if (f->selectionAnchor != f->caretPos) {
                const std::size_t a = std::min(f->selectionAnchor, f->caretPos);
                const std::size_t b = std::max(f->selectionAnchor, f->caretPos);
                f->text.erase(a, b - a);
                f->caretPos = a;
                f->selectionAnchor = a;
                f->params["text"] = f->text;
                DispatchEvent(f, f->onChange);
                m_dirty = true;
                return true;
            } else if (f->caretPos < f->text.size()) {
                f->text.erase(f->caretPos, 1);
                f->params["text"] = f->text;
                DispatchEvent(f, f->onChange);
                m_dirty = true;
                return true;
            }
        }
    }

    return false;
}

bool UIDocument::OnDropFiles(float x, float y, const std::vector<std::wstring>& paths) {
    if (!m_root || paths.empty()) return false;
    // Find deepest element at (x, y) with an onDrop handler, or walk ancestors up to root
    auto hit = m_root->HitTest(x, y);
    UIElement* target = hit ? hit.get() : m_root.get();
    while (target && target->onDrop.commandId.empty() && target->onDrop.methodName.empty()) {
        target = target->Parent();
    }
    if (!target) target = m_root.get();
    if (target->onDrop.commandId.empty() && target->onDrop.methodName.empty()) return false;

    std::wstring joined;
    for (std::size_t i = 0; i < paths.size(); ++i) {
        if (i > 0) joined.push_back(L'\n');
        joined += paths[i];
    }
    target->params["droppedFile"] = paths.front();
    target->params["droppedFiles"] = joined;
    target->params["droppedCount"] = static_cast<int>(paths.size());
    DispatchEvent(target->shared_from_this(), target->onDrop);
    m_dirty = true;
    return true;
}

EventReply UIDocument::DispatchMouseMove(float x, float y) {
    const bool redraw = OnMouseMove(x, y);
    const bool hit = !m_hovered.expired() || !m_draggingSlider.expired();
    return EventReply{hit || redraw, redraw, !m_draggingSlider.expired()};
}

EventReply UIDocument::DispatchMouseDown(float x, float y, bool rightButton) {
    const bool redraw = OnMouseDown(x, y, rightButton);
    const bool hit = !m_pressed.expired() || !m_focused.expired() || !m_draggingSlider.expired();
    return EventReply{hit || redraw, redraw, !m_draggingSlider.expired()};
}

EventReply UIDocument::DispatchMouseUp(float x, float y, bool rightButton) {
    const bool redraw = OnMouseUp(x, y, rightButton);
    return EventReply{redraw, redraw, false};
}

EventReply UIDocument::DispatchMouseWheel(float x, float y, float deltaY) {
    const bool redraw = OnMouseWheel(x, y, deltaY);
    return EventReply{redraw, redraw, false};
}

EventReply UIDocument::DispatchKeyDown(std::uint32_t vkCode, bool shiftDown, bool ctrlDown) {
    const bool redraw = OnKeyDown(vkCode, shiftDown, ctrlDown);
    return EventReply{redraw || !m_focused.expired(), redraw, false};
}

EventReply UIDocument::DispatchTextInput(wchar_t ch) {
    const bool redraw = OnTextInput(ch);
    return EventReply{redraw || !m_focused.expired(), redraw, false};
}

EventReply UIDocument::DispatchDropFiles(float x, float y, const std::vector<std::wstring>& paths) {
    const bool redraw = OnDropFiles(x, y, paths);
    return EventReply{redraw, redraw, false};
}

} // namespace novaui3
