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
    if (tag == "Divider") return ElementType::Divider;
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
    m_viewPath = path;
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) return false;
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return LoadViewFromString(oss.str());
}

bool UIDocument::LoadViewFromString(const std::string& xmlText) {
    m_lastViewXml = xmlText;
    pugi::xml_document doc;
    if (!doc.load_string(xmlText.c_str())) return false;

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
    }
    return static_cast<bool>(m_root);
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
    const std::string& itemTemplateXml) {
    if (!host || !m_viewModel) return;
    ObservableCollection* col = m_viewModel->FindCollection(collectionKey);
    if (!col) return;

    auto rebuild = [this, weakHost = std::weak_ptr<UIElement>(host), col, itemTemplateXml]() {
        auto h = weakHost.lock();
        if (!h) return;
        h->ClearChildren();

        pugi::xml_document tplDoc;
        if (!tplDoc.load_string(itemTemplateXml.c_str())) return;

        for (const auto& record : col->Items()) {
            BuildContext itemCtx;
            itemCtx.itemData = &record;
            for (const auto& childTpl : tplDoc.children()) {
                if (auto itemElem = BuildNode(childTpl, itemCtx)) {
                    // Inherit item's full DataRecord into element's ParamBag so Command receives everything!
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

    rebuild();
    host->AddSubscription(col->Subscribe(rebuild));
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

    // Copy item data into params if present
    if (ctx.itemData) {
        elem->params = *ctx.itemData;
    }

    std::string itemsSourceKey;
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
        PopulateItemsControl(elem, itemsSourceKey, itemTemplateXml);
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
    const bool animChanged = m_root->TickAnimations(dt);
    if (animChanged) m_dirty = true;
    return animChanged;
}

void UIDocument::Paint(RenderCommandList& out) const {
    out.Clear();
    if (!m_root) return;
    m_root->Paint(out, m_styleSheet);
}

bool UIDocument::HasActiveAnimations() const noexcept {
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

bool UIDocument::OnMouseMove(float x, float y) {
    if (!m_root) return false;
    auto hit = m_root->HitTest(x, y);
    auto prev = m_hovered.lock();
    if (hit == prev) return false;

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
    } else {
        DispatchEvent(hit, hit->onRightClick);
    }
    m_dirty = true;
    return true;
}

bool UIDocument::OnMouseUp(float x, float y, bool rightButton) {
    if (rightButton) return false;
    auto prevPressed = m_pressed.lock();
    m_pressed.reset();
    if (!prevPressed) return false;

    prevPressed->pressed = false;
    prevPressed->RefreshStyle(m_styleSheet, false);
    DispatchEvent(prevPressed, prevPressed->onMouseRelease);

    auto hit = m_root ? m_root->HitTest(x, y) : nullptr;
    if (hit == prevPressed && prevPressed->enabled) {
        DispatchEvent(prevPressed, prevPressed->onClick);
    }
    m_dirty = true;
    return true;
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
        elem->RefreshStyle(m_styleSheet, false);
    }
    m_dirty = true;
}

bool UIDocument::OnTextInput(wchar_t ch) {
    auto f = m_focused.lock();
    if (!f || f->type != ElementType::TextInput) return false;
    if (ch == L'\b') {
        if (!f->text.empty()) {
            f->text.pop_back();
            m_dirty = true;
            return true;
        }
        return false;
    }
    if (ch == L'\r' || ch == L'\n') {
        DispatchEvent(f, f->onSubmit);
        return true;
    }
    if (ch >= 32) {
        f->text.push_back(ch);
        m_dirty = true;
        return true;
    }
    return false;
}

bool UIDocument::OnKeyDown(std::uint32_t /*vkCode*/) {
    return false;
}

} // namespace novaui3
