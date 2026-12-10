#include <Windows.h>
#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include "NovaUI3/Document.h"
#include "NovaUI3/Reactive.h"
#include "NovaUI3BackendWin32/D2DRenderBackend.h"
#include "NovaUI3BackendWin32/PopupWindowHost.h"

namespace {

namespace fs = std::filesystem;

enum class DemoZone { Primary, FileOps, Tools, System };

struct DemoMenuItem {
    std::string id;
    std::wstring label;
    std::wstring shortcut;
    std::string iconName;
    DemoZone zone{DemoZone::Primary};
    std::string source{"builtin"}; // "builtin", "registry", "user"
    bool destructive{false};
    std::string commandId{"demo.action"};
    std::string shellCmd;
    std::string appUrl;
};

std::wstring ZoneTitle(DemoZone z) {
    switch (z) {
    case DemoZone::Primary: return L"常用操作";
    case DemoZone::FileOps: return L"文件与编辑";
    case DemoZone::Tools:   return L"开发工具与扩展";
    case DemoZone::System:  return L"系统";
    }
    return L"";
}

std::wstring ToLower(std::wstring s) {
    for (wchar_t& ch : s) ch = static_cast<wchar_t>(std::towlower(ch));
    return s;
}

fs::path ResolveAssetPath(const fs::path& rel) {
    wchar_t exeBuf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exeBuf, MAX_PATH);
    const fs::path exeDir = fs::path(exeBuf).parent_path();
    const fs::path candidates[] = {
        exeDir / L"assets" / rel,
        fs::current_path() / L"assets" / rel,
        fs::current_path() / L"examples" / L"macos_menu_demo" / L"assets" / rel
    };
    for (const auto& c : candidates) {
        std::error_code ec;
        if (fs::exists(c, ec)) return c;
    }
    return exeDir / L"assets" / rel;
}

class DemoMenuViewModel final : public novaui3::ViewModel {
public:
    novaui3::Observable<bool> ShowFilterBar{false};
    novaui3::Observable<std::wstring> FilterQueryDisplay{L""};
    novaui3::Observable<std::wstring> FooterLeft{L"键入关键词筛选 · ↑↓选择"};
    novaui3::Observable<std::wstring> FooterRight{L"Esc 关闭"};
    novaui3::ObservableCollection MenuRows;

    DemoMenuViewModel() {
        BindProp("ShowFilterBar", ShowFilterBar);
        BindProp("FilterQueryDisplay", FilterQueryDisplay);
        BindProp("FooterLeft", FooterLeft);
        BindProp("FooterRight", FooterRight);
        BindCollection("MenuRows", MenuRows);
    }

    void SetItems(std::vector<DemoMenuItem> items, int initialSelected = -1) {
        m_all = std::move(items);
        m_selectedIdx = initialSelected;
        RebuildRows();
    }

    void SetFilter(const std::wstring& q) {
        m_query = q;
        ShowFilterBar.Set(!m_query.empty());
        FilterQueryDisplay.Set(m_query.empty() ? L"" : (L"筛选: " + m_query));
        m_selectedIdx = m_query.empty() ? -1 : 0;
        RebuildRows();
    }

    [[nodiscard]] const std::wstring& FilterQuery() const noexcept { return m_query; }

    void MoveSelection(int delta) {
        if (m_filtered.empty()) return;
        const int n = static_cast<int>(m_filtered.size());
        m_selectedIdx = (m_selectedIdx < 0)
            ? ((delta > 0) ? 0 : (n - 1))
            : ((m_selectedIdx + delta + n) % n);
        RebuildRows();
    }

    void SelectById(const std::string& id) {
        for (int i = 0; i < static_cast<int>(m_filtered.size()); ++i) {
            if (m_filtered[static_cast<std::size_t>(i)].id == id) {
                if (m_selectedIdx != i) {
                    m_selectedIdx = i;
                    RebuildRows();
                }
                return;
            }
        }
    }

    [[nodiscard]] const DemoMenuItem* SelectedItem() const noexcept {
        if (m_selectedIdx < 0 || m_selectedIdx >= static_cast<int>(m_filtered.size())) return nullptr;
        return &m_filtered[static_cast<std::size_t>(m_selectedIdx)];
    }

private:
    void RebuildRows() {
        m_filtered.clear();
        const std::wstring qLower = ToLower(m_query);
        for (const auto& it : m_all) {
            if (qLower.empty() || ToLower(it.label).find(qLower) != std::wstring::npos ||
                ToLower(novaui3::Utf8ToWide(it.id)).find(qLower) != std::wstring::npos) {
                m_filtered.push_back(it);
            }
        }
        if (m_selectedIdx >= static_cast<int>(m_filtered.size())) {
            m_selectedIdx = m_filtered.empty() ? -1 : static_cast<int>(m_filtered.size()) - 1;
        }

        std::vector<novaui3::DataRecord> rows;
        bool hasLastZone = false;
        DemoZone lastZone = DemoZone::Primary;

        for (std::size_t i = 0; i < m_filtered.size(); ++i) {
            const auto& item = m_filtered[i];
            if (!hasLastZone || item.zone != lastZone) {
                if (hasLastZone) {
                    novaui3::DataRecord div;
                    div["IsDivider"] = true;
                    div["IsSectionHeader"] = false;
                    div["IsAction"] = false;
                    rows.push_back(std::move(div));
                }
                novaui3::DataRecord hdr;
                hdr["IsDivider"] = false;
                hdr["IsSectionHeader"] = true;
                hdr["IsAction"] = false;
                hdr["SectionTitle"] = ZoneTitle(item.zone);
                rows.push_back(std::move(hdr));
                lastZone = item.zone;
                hasLastZone = true;
            }

            const bool isSelected = (static_cast<int>(i) == m_selectedIdx);
            std::string rowCls = "menu-row";
            if (item.destructive) rowCls += " destructive";
            if (isSelected) rowCls += " selected";

            std::string iconCls = "menu-row-icon";
            std::string lblCls = "menu-row-label";
            std::string scCls = "menu-row-shortcut";
            std::string badgeCls = "menu-source-badge";
            std::string badgeTxtCls = "menu-source-badge-text";
            if (isSelected) {
                iconCls += " on-accent";
                lblCls += " on-accent";
                scCls += " on-accent";
                badgeCls += " on-accent";
                badgeTxtCls += " on-accent";
            } else if (item.destructive) {
                iconCls += " destructive";
                lblCls += " destructive";
            }

            novaui3::DataRecord r;
            r["IsDivider"] = false;
            r["IsSectionHeader"] = false;
            r["IsAction"] = true;
            r["Id"] = item.id;
            r["Label"] = item.label;
            r["Shortcut"] = item.shortcut;
            r["Icon"] = item.iconName;
            r["NativeIconPath"] = std::wstring{};
            r["RowClass"] = rowCls;
            r["IconClass"] = iconCls;
            r["LabelClass"] = lblCls;
            r["ShortcutClass"] = scCls;
            r["BadgeClass"] = badgeCls;
            r["BadgeTextClass"] = badgeTxtCls;
            r["CommandId"] = item.commandId;
            r["ShowBadge"] = (item.source == "user" || item.source == "registry") && item.shortcut.empty();
            r["SourceBadge"] = (item.source == "user") ? std::string("自定义")
                             : (item.source == "registry" ? std::string("扩展") : std::string(""));
            r["ShellCmd"] = item.shellCmd;
            r["AppUrl"] = item.appUrl;
            rows.push_back(std::move(r));
        }

        if (rows.empty()) {
            novaui3::DataRecord emptyHdr;
            emptyHdr["IsDivider"] = false;
            emptyHdr["IsSectionHeader"] = true;
            emptyHdr["IsAction"] = false;
            emptyHdr["SectionTitle"] = std::wstring(L"未找到匹配的菜单项");
            rows.push_back(std::move(emptyHdr));
        }

        FooterLeft.Set(L"共 " + std::to_wstring(m_filtered.size()) + L" 项 · 直接打字筛选");
        MenuRows.SetItems(std::move(rows));
    }

    std::vector<DemoMenuItem> m_all;
    std::vector<DemoMenuItem> m_filtered;
    std::wstring m_query;
    int m_selectedIdx{-1};
};

std::vector<DemoMenuItem> BuildSampleItems() {
    return {
        {"open",        L"打开",                   L"Enter",  "open",     DemoZone::Primary, "builtin",  false, "demo.open", "", ""},
        {"new_folder",  L"新建文件夹",              L"Ctrl+N", "folder",   DemoZone::FileOps, "builtin",  false, "demo.new_folder", "", ""},
        {"copy_path",   L"复制路径",                L"Ctrl+C", "copy",     DemoZone::FileOps, "builtin",  false, "demo.copy_path", "", ""},
        {"git_bash",    L"Open Git Bash Here",     L"",       "git",      DemoZone::Tools,   "registry", false, "shell.exec", "git-bash.exe", ""},
        {"vscode",      L"通过 Code 打开",          L"",       "code",     DemoZone::Tools,   "registry", false, "shell.exec", "code .", ""},
        {"git_status",  L"运行 Git Status",         L"",       "terminal", DemoZone::Tools,   "user",     false, "shell.exec", "git status", "https://git-scm.com"},
        {"delete",      L"移到回收站",              L"Del",    "trash",    DemoZone::System,  "builtin",  true,  "demo.delete", "", ""},
        {"properties",  L"显示简介 (属性)",          L"Alt+↵",  "info",     DemoZone::System,  "builtin",  false, "demo.props", "", ""},
    };
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    std::string theme = "dark";
    std::wstring filterArg;
    std::wstring capturePath;
    int highlightIndex = -1;

    for (int i = 1; i < argc; ++i) {
        const std::wstring arg = argv[i];
        auto nextVal = [&]() -> std::wstring {
            return (i + 1 < argc) ? std::wstring(argv[++i]) : std::wstring();
        };
        if (arg == L"--theme") theme = novaui3::WideToUtf8(nextVal());
        else if (arg == L"--filter") filterArg = nextVal();
        else if (arg == L"--capture") capturePath = nextVal();
        else if (arg == L"--highlight") {
            try { highlightIndex = std::stoi(nextVal()); } catch (...) {}
        }
    }

    auto vm = std::make_shared<DemoMenuViewModel>();
    auto cmdReg = std::make_shared<novaui3::CommandRegistry>();
    novaui3::win32::PopupWindowHost host;

    cmdReg->Register("menu.invoke", [&](const novaui3::ParamBag& params) {
        const std::string cmdId = novaui3::GetParamString(params, "commandId");
        const std::string shellCmd = novaui3::GetParamString(params, "shellCmd");
        std::cout << "[NovaUI Demo] Invoked command=" << cmdId;
        if (!shellCmd.empty()) std::cout << " shellCmd=\"" << shellCmd << "\"";
        std::cout << "\n";
        host.Close();
    });

    vm->BindMethod("OnRowHover", [vm](const novaui3::ParamBag& params) {
        vm->SelectById(novaui3::GetParamString(params, "itemId"));
    });

    novaui3::UIDocument doc;
    doc.SetViewModel(vm);
    doc.SetCommandRegistry(cmdReg);
    doc.SetTheme(theme);

    if (!doc.LoadStyleSheetFromFile(ResolveAssetPath(L"styles/macos_menu.nss")) ||
        !doc.LoadComponentLibraryFromFile(ResolveAssetPath(L"components/MenuComponents.nxml")) ||
        !doc.LoadViewFromFile(ResolveAssetPath(L"views/nova_menu.nxml"))) {
        std::cerr << "[NovaUI Demo] Failed to load declarative assets.\n";
        CoUninitialize();
        return 1;
    }

    vm->SetItems(BuildSampleItems(), highlightIndex);
    if (!filterArg.empty()) vm->SetFilter(filterArg);

    novaui3::win32::D2DRenderBackend backend;
    if (!backend.InitializeCore()) {
        CoUninitialize();
        return 2;
    }

    if (!capturePath.empty()) {
        doc.Layout(336.0f, 0.0f, &backend);
        const auto rootRect = doc.Root()->LayoutRect();
        novaui3::RenderCommandList cmds;
        doc.Paint(cmds);
        const bool ok = backend.CaptureToPng(
            cmds,
            std::ceil(rootRect.w),
            std::ceil(rootRect.h),
            1.5f,
            capturePath,
            true,
            theme != "light");
        CoUninitialize();
        return ok ? 0 : 3;
    }

    POINT cursor{};
    GetCursorPos(&cursor);
    novaui3::win32::PopupWindowOptions opts;
    opts.title = L"NovaUI macOS Menu Demo";
    opts.screenX = cursor.x;
    opts.screenY = cursor.y;
    opts.maxWidthDip = 336.0f;
    opts.maxHeightDip = 680.0f;
    opts.shadowMarginDip = 24.0f;
    opts.dismissOnDeactivate = true;

    if (!host.Create(doc, backend, opts)) {
        CoUninitialize();
        return 4;
    }

    if (auto card = doc.Root() ? doc.Root()->FindById("menu_card") : nullptr) {
        if (const auto* kf = doc.Styles().FindKeyframe("menuPopIn")) {
            card->animator.PlayKeyframe(*kf);
            doc.MarkDirty();
        }
    }

    host.SetOnKeyDown([&](std::uint32_t vk) -> bool {
        if (vk == VK_ESCAPE) {
            if (!vm->FilterQuery().empty()) vm->SetFilter(L"");
            else host.Close();
            return true;
        }
        if (vk == VK_DOWN) { vm->MoveSelection(+1); return true; }
        if (vk == VK_UP) { vm->MoveSelection(-1); return true; }
        if (vk == VK_RETURN) {
            if (const auto* sel = vm->SelectedItem()) {
                std::cout << "[NovaUI Demo] Enter -> " << sel->id << "\n";
                host.Close();
            }
            return true;
        }
        return false;
    });

    host.SetOnTextChar([&](wchar_t ch) -> bool {
        if (ch == L'\b') {
            if (!vm->FilterQuery().empty()) {
                std::wstring q = vm->FilterQuery();
                q.pop_back();
                vm->SetFilter(q);
                return true;
            }
            return false;
        }
        if (ch >= 32 && ch != 127) {
            vm->SetFilter(vm->FilterQuery() + ch);
            return true;
        }
        return false;
    });

    host.ShowAndRunModal();
    CoUninitialize();
    return 0;
}
