# NovaUI 3.0 开发者手册（Developer Guide）

> **适用版本**：`NovaUI 3.0 (v0.1 · Slice 0/1)`  
> **目标定位**：现代 C++20 跨场景声明式 UI 框架（兼顾 **Windows 原生桌面外壳** 与 **D3D12 / 游戏引擎 HUD**）  
> **核心理念**：`.nxml`（结构与组件复用）+ `.nss`（样式状态机与动效）+ C++20 `ViewModel`（纯业务逻辑）+ 可插拔 `IRenderBackend`

---

## 目录

1. [架构总览与分层铁律](#1-架构总览与分层铁律)
2. [环境依赖与 CMake 快速接入](#2-环境依赖与-cmake-快速接入)
3. [10 分钟快速上手（Hello NovaUI3）](#3-10-分钟快速上手hello-novaui3)
4. [`.nxml` 声明式视图与组件模板参考](#4-nxml-声明式视图与组件模板参考)
5. [`.nss` 样式表、主题 Token 与动画参考](#5-nss-样式表主题-token-与动画参考)
6. [全局功能编排与 MVVM 通信规范](#6-全局功能编排与-mvvm-通信规范)
7. [实现自定义 `IRenderBackend`（接入 D3D12 游戏引擎指南）](#7-实现自定义-irenderbackend接入-d3d12-游戏引擎指南)
8. [4 区分组动态 Shell 菜单配置规范（`context_menus.json`）](#8-4-区分组动态-shell-菜单配置规范context_menusjson)
9. [工程红线、性能基线与调试验收](#9-工程红线性能基线与调试验收)
10. [当前框架能力边界与演进路线图（v0.1 → v1.0）](#10-当前框架能力边界与演进路线图v01--v10)

---

## 1. 架构总览与分层铁律

`NovaUI 3.0` 将传统容易腐化的单体 GUI 严格解耦为 **4 层正交架构**：

```mermaid
flowchart TB
    subgraph L4["4. 宿主应用 / 游戏场景"]
        A1["桌面进程: NovaMenu / NovaDock / NovaBar / NovaFiles"]
        A2["游戏引擎场景: D3D12 HUD / 背包 / 对话框"]
    end

    subgraph L3["3. 声明式资产与全局编排层"]
        O1[".nxml 视图与可复用 <Component> 模板"]
        O2[".nss 主题 Token / 伪类状态 / Spring & Keyframe 动效"]
        O3["CommandRegistry(ParamBag) / SlotRegistry / ServiceContainer"]
    end

    subgraph L2["2. libs/NovaUI3 — 平台与图形无关内核 (零 <Windows.h>)"]
        K1["pugixml 解析器 + ViewModel 双向通信"]
        K2["Facebook Yoga 3.2.2 Flexbox 布局引擎"]
        K3["StyleSheet 级联 + ElementAnimator (弹簧/关键帧)"]
        K4["RenderCommandList (8 大标准图形原语)"]
    end

    subgraph L1["1. 可插拔渲染后端 (IRenderBackend)"]
        B1["libs/NovaUI3BackendWin32: Direct2D 1.3 + DirectWrite + DirectComposition + LunaSVG"]
        B2["未来游戏后端: D3D12RenderBackend (HLSL SDF + 字形图集)"]
    end

    L4 --> L3 --> L2 --> L1
```

### 三条不可违背的分层铁律
1. **内核零平台污染**：`libs/NovaUI3` 严禁 `#include <Windows.h>`、`<d2d1.h>`、`<d3d12.h>` 或任何 TGUI/SFML 头文件，确保一套内核 100% 跨桌面与游戏通用。
2. **业务层零硬编码样式**：业务 `.cpp` 中严禁手写颜色常量、圆角半径、坐标像素或 `setColor`；所有外观、主题配色、悬停/按下态与动效曲线必须写在 `.nss` 中。
3. **跨模块能力走统一编排**：一切交互动作走 `CommandRegistry(ParamBag)`，一切可扩展挂载区走 `<Slot>` / `SlotRegistry`，一切横切服务（弹窗/Toast/IPC/配置）走 `ServiceContainer`。

---

## 2. 环境依赖与 CMake 快速接入

### 2.1 底层开源基石（已托管于 `D:\Tools\cpp-sdk-repo`）

| 依赖库 | 版本 | 协议 | 用途 | CMake 目标 |
| :--- | :--- | :--- | :--- | :--- |
| **`pugixml`** | `v1.16` | MIT | 高速 `.nxml` 解析 | `pugixml::pugixml` |
| **`Facebook Yoga`** | `v3.2.2` | MIT | 工业级 Flexbox 布局 | `yoga::yogacore` |
| **`LunaSVG`** | `v3.5.0` | MIT | 跨后端 SVG 矢量图标光栅化 | `lunasvg::lunasvg` |

> **注意**：`cpp-sdk-repo` 中这 3 个库均采用静态构建并启用 `CMAKE_DEBUG_POSTFIX="d"`，确保 MSVC Debug (`/MDd`) 与 Release (`/MD`) 零 CRT 冲突。

### 2.2 在目标项目中链接 `NovaUI3`

```cmake
find_package(pugixml CONFIG REQUIRED)
find_package(yoga CONFIG REQUIRED)
find_package(Threads REQUIRED)
find_package(lunasvg CONFIG REQUIRED)

# 纯逻辑/单元测试或自研游戏后端，仅需链接内核：
target_link_libraries(MyGameApp PRIVATE NovaUI3)

# Windows 原生桌面浮层/窗口应用，追加桌面 GPU 后端：
target_link_libraries(MyDesktopApp PRIVATE NovaUI3BackendWin32 NovaUI3)
```

---

## 3. 10 分钟快速上手（Hello NovaUI3）

### 第一步：编写样式与动画表（`demo.nss`）
```css
:root {
    --card-bg: rgba(28, 29, 34, 0.88);
    --rim-top: rgba(255, 255, 255, 0.24);
    --rim-bottom: rgba(255, 255, 255, 0.05);
    --accent: #0A84FF;
    --text: #F5F5F7;
}
:root[theme="light"] {
    --card-bg: rgba(247, 248, 251, 0.90);
    --rim-top: rgba(255, 255, 255, 0.92);
    --text: #1D1D1F;
}

.card {
    width: 280px;
    padding: 12px;
    border-radius: 12px;
    background: var(--card-bg);
    specular-rim-top: var(--rim-top);
    specular-rim-bottom: var(--rim-bottom);
    shadow: 0px 14px 32px rgba(0, 0, 0, 0.50), 0px 2px 6px rgba(0, 0, 0, 0.30);
    gap: 8px;
}

.action-btn {
    flex-direction: row;
    align-items: center;
    height: 32px;
    padding: 0px 10px;
    border-radius: 8px;
    background: rgba(255, 255, 255, 0.08);
    transition: background 110ms ease-out, scale 150ms spring(380, 26);
}
.action-btn:hover   { background: var(--accent); scale: 1.02; }
.action-btn:pressed { scale: 0.97; }
```

### 第二步：定义可复用组件（`components.nxml`）
```xml
<ComponentLibrary>
    <Component Name="LaunchButton">
        <Props>
            <Prop Name="Label"    Default="启动" />
            <Prop Name="Icon"     Default="terminal" />
            <Prop Name="ShellCmd" Default="" />
            <Prop Name="AppUrl"   Default="" />
        </Props>
        <HStack Class="action-btn" Interactive="true" Tooltip="{Prop Label}"
                OnClick="{Command app.launch}">
            <Params>
                <Param Key="shellCmd" Value="{Prop ShellCmd}" />
                <Param Key="appUrl"   Value="{Prop AppUrl}" />
            </Params>
            <Icon Icon="{Prop Icon}" Width="15" Height="15" />
            <Text Text="{Prop Label}" FlexGrow="1" />
        </HStack>
    </Component>
</ComponentLibrary>
```

### 第三步：编写业务视图（`view.nxml`）与 C++ ViewModel
```xml
<VStack Class="card">
    <Text Text="{Binding HeaderTitle}" FontSize="14" />
    <LaunchButton Label="Open Git Bash Here" Icon="git" ShellCmd="git-bash.exe" />
    <LaunchButton Label="打开文档主页" Icon="external-link" AppUrl="https://github.com" />
</VStack>
```

```cpp
class DemoViewModel : public novaui3::ViewModel {
public:
    novaui3::Observable<std::wstring> HeaderTitle{L"快捷工具箱"};
    DemoViewModel() {
        BindProp("HeaderTitle", HeaderTitle);
    }
};

auto cmdReg = std::make_shared<novaui3::CommandRegistry>();
cmdReg->Register("app.launch", [](const novaui3::ParamBag& params) {
    const std::string cmd = novaui3::GetParamString(params, "shellCmd");
    const std::string url = novaui3::GetParamString(params, "appUrl");
    // 在此执行后台请求、弹窗提示、启动进程或刷新 ViewModel 状态
});

novaui3::UIDocument doc;
doc.SetCommandRegistry(cmdReg);
doc.SetViewModel(std::make_shared<DemoViewModel>());
doc.LoadStyleSheetFromFile("demo.nss");
doc.LoadComponentLibraryFromFile("components.nxml");
doc.LoadViewFromFile("view.nxml");
```

---

## 4. `.nxml` 声明式视图与组件模板参考

### 4.1 内置原子标签

| 标签名 | 说明 | 常用专属属性 |
| :--- | :--- | :--- |
| `<VStack>` / `<Box>` | 垂直 Flexbox 容器（默认 `flex-direction: column`） | `Class`, `Gap`, `Width`, `Height`, `Visible` |
| `<HStack>` | 水平 Flexbox 容器（默认 `flex-direction: row`） | `Class`, `Gap`, `Width`, `Height`, `Visible` |
| `<Border>` | 带圆角/阴影/边框/裁切的表面容器 | `CornerRadius`, `Background`, `Visible` |
| `<Text>` / `<Label>` | DirectWrite 文本节点（自动测宽 + 末尾省略号） | `Text`, `FontSize`, `Color` |
| `<Icon>` | 矢量 SVG 或原生应用图标节点 | `Icon`（逻辑名）, `NativeIconPath`（`.exe/.ico` 路径） |
| `<Button>` | 默认可交互（`Interactive="true"`）的容器按钮 | `OnClick`, `OnRightClick`, `Tooltip` |
| `<TextInput>` | 单行文本输入节点（支持占位符与 `OnSubmit`） | `Text`, `Placeholder`, `Focusable="true"`, `OnSubmit` |
| `<Divider>` | 1px 细分割线 | `Class`, `Visible` |
| `<ItemsControl>` | 数据驱动动态集合容器 | `ItemsSource="{Binding CollectionKey}"` + `<ItemTemplate>` |
| `<Slot>` | 全局微功能扩展插槽 | `Name="TopBar.RightTray"` |

### 4.2 表达式与数据绑定语法

| 语法形式 | 作用域 | 说明 |
| :--- | :--- | :--- |
| `{Binding PropName}` | 视图 `ViewModel` | 绑定 `Observable<T>`，值更新自动驱动局部重排与重绘 |
| `{Prop PropName}` | `<Component>` 内部 | 引用组件调用方传入的属性值或 `<Prop Default="..." />` |
| `{Item.FieldName}` | `<ItemTemplate>` 内部 | 引用 `ObservableCollection` 当前项 `DataRecord` 字段 |
| `{Command cmd.id}` | 事件属性（如 `OnClick`） | 优先路由 `ViewModel` 本地命令，未命中则路由全局 `CommandRegistry`，自动携带节点 `ParamBag` |
| `MethodName` | 事件属性（如 `OnMouseEnter`） | 直接调用 `ViewModel::BindMethod("MethodName", ...)` 注册的 C++ 回调函数 |
| `Anim.Play('name')` | 事件属性 | 触发 `.nss` 中定义的 `@keyframes name` 一次性关键帧动画 |

### 4.3 自定义扩展变量（`<Params>`）与附加属性（Attached Props）
- **自定义参数**：任意元素下可嵌套 `<Params><Param Key="shellCmd" Value="..." /></Params>`，或直接写自定义属性（如 `AppUrl="https://..."`）；触发任何事件/命令时，`elem->params` 会自动作为 `const ParamBag&` 传入 C++ 逻辑层。
- **附加属性**：带点号的属性（如 `Grid.Row="1"`、`Menu.Zone="Tools"`）自动存入 `elem->attachedProps`，供父容器布局或全局编排器读取。

---

## 5. `.nss` 样式表、主题 Token 与动画参考

### 5.1 主题 Token 变量与 O(1) 动态换肤
```css
:root { --surface: rgba(28, 29, 34, 0.88); --text: #F5F5F7; }
:root[theme="light"] { --surface: rgba(247, 248, 251, 0.90); --text: #1D1D1F; }
```
运行期调用 `doc.SetTheme("light")` / `doc.SetTheme("dark")`，`StyleSheet` 自动重算全部 `var(--token)` 并按过渡曲线平滑刷新整棵视图树。

### 5.2 选择器与伪类优先级
- 支持元素标签（`Button`）、单类（`.menu-row`）、组合修饰类（`.menu-row.destructive`）、主题限定（`[theme="light"]`）以及五大伪类：`:hover`、`:pressed`、`:selected`、`:focused`、`:disabled`。
- 优先级计算：`Tag (+1)` < `Theme (+5)` < `Class (+10)` < `ModifierClass (+10)` < `PseudoState (+100)` < XML 内联覆写。

### 5.3 核心视觉与布局属性速查

| 分类 | 支持属性 | 示例 |
| :--- | :--- | :--- |
| **Yoga Flexbox** | `width`, `height`, `min/max-width/height`, `flex-direction`, `flex-grow`, `flex-shrink`, `align-items`, `justify-content`, `padding`, `margin`, `gap` | `flex-direction: row; flex-shrink: 0; padding: 6px 10px;` |
| **macOS 玻璃与光影** | `background`（支持 `linear-gradient(...)`）, `border`, `border-radius`, `specular-rim-top`, `specular-rim-bottom`, `shadow`（支持逗号分隔双层阴影）, `backdrop-blur`, `overflow: hidden` | `specular-rim-top: rgba(255,255,255,0.24); shadow: 0 14px 32px rgba(0,0,0,0.5), 0 2px 6px rgba(0,0,0,0.3);` |
| **排版** | `color`, `font-family`, `font-size`, `font-weight` (`400/500/600/700`), `text-align` | `font-weight: 600; font-size: 12.5px;` |
| **变换与动效** | `opacity`, `scale`, `translate-x`, `translate-y`, `transition`, `@keyframes` | `transition: background 95ms ease-out, scale 140ms spring(420, 28);` |

---

## 6. 全局功能编排与 MVVM 通信规范

为避免多页面/多进程代码耦合成巨石，遵循 **3 大全局编排机制**：

1. **`CommandRegistry`（全局命令总线）**：
   - 将高频动作（如 `shell.exec`、`file.newFolder`、`ui.showToast`、`sys.toggleTheme`）注册在全局 `CommandRegistry`，任何按钮、右键菜单、快捷键或插件只发命令 ID + `ParamBag`，实现“一次逻辑、处处复用”。
2. **`SlotRegistry`（声明式扩展插槽）**：
   - 宿主视图在 `.nxml` 预留 `<Slot Name="TopBar.RightTray" />`，独立微功能模块启动时向 `SlotRegistry::Contribute("TopBar.RightTray", { id, componentName, priority, props })` 注册自身，主窗口代码**零修改**。
3. **`ServiceContainer`（轻量依赖注入）**：
   - 业务 ViewModel 不直接持有窗口句柄或平台 API，而是通过 `services.Get<IDialogService>()` / `services.Get<IIpcService>()` 调用系统能力，保持 ViewModel 100% 可无头单元测试。

---

## 7. 实现自定义 `IRenderBackend`（接入 D3D12 游戏引擎指南）

`libs/NovaUI3` 对外仅依赖 `IRenderBackend` 两个虚函数（见 [RenderBackend.h](file:///E:/MyProject/D3D12Learn/NovaShell/libs/NovaUI3/include/NovaUI3/RenderBackend.h)）：

```cpp
class D3D12RenderBackend final : public novaui3::IRenderBackend {
public:
    // 1. 接入游戏内字形图集（DirectWrite / FreeType + HarfBuzz）返回精确测宽
    novaui3::Vec2 MeasureText(
        const std::wstring& text, const std::wstring& fontFamily,
        float fontSize, novaui3::FontWeight weight, float maxWidth) override;

    // 2. 遍历 commands.Commands()，按原语批处理录进 ID3D12GraphicsCommandList
    bool RenderFrame(
        const novaui3::RenderCommandList& commands,
        float viewportWidthDip, float viewportHeightDip, float dpiScale) override;
};
```

**D3D12 游戏端落地建议**：
- **`CmdRoundedRect` + `CmdShadow`**：合并为同一个 **Instanced SDF Uber-Shader**（单 DrawCall 批绘圆角矩形、渐变、1px 顶部高光边与解析高斯阴影）；
- **`CmdText` / `CmdIcon`**：使用动态合批纹理图集（DirectWrite/FreeType 字形图集 + `LunaSVG` 图标图集）；
- **`CmdPushClip`**：通过 GPU Scissor（直角）或 Stencil/SDF Mask（圆角）实现；
- **渲染时机**：在游戏后处理之后、Present 之前调用 `doc.Paint(cmdList); d3d12Backend.RenderFrame(cmdList, ...);` 即可原生 120–240Hz 叠加 HUD，或输出到 `RenderTarget` 贴到 3D 世界空间面板。

---

## 8. 4 区分组动态 Shell 菜单配置规范（`context_menus.json`）

用户自定义菜单路径：`%APPDATA%\NovaShell\context_menus.json`（由 [ShellContextMenu.h](file:///E:/MyProject/D3D12Learn/NovaShell/libs/NovaCore/include/NovaCore/ShellContextMenu.h) 读写）：

```json
{
  "schemaVersion": 1,
  "pinnedIds": ["reg.git_bash", "reg.vscode"],
  "hiddenIds": ["desktop.refresh"],
  "customItems": [
    {
      "id": "user.open_repo_docs",
      "label": "打开项目文档库",
      "shortcut": "Ctrl+Shift+D",
      "icon": "external-link",
      "zone": "tools",
      "contexts": ["desktop", "directory"],
      "extensions": [],
      "commandId": "shell.openUrl",
      "params": { "appUrl": "https://github.com" },
      "priority": 30
    },
    {
      "id": "user.git_status",
      "label": "在此运行 Git Status",
      "icon": "git",
      "zone": "tools",
      "contexts": ["directory"],
      "commandId": "shell.exec",
      "params": { "shellCmd": "wt.exe -d \"%V\" cmd /k git status" },
      "priority": 35
    }
  ]
}
```

- **支持的上下文（`contexts`）**：`"desktop"`、`"directory"`、`"file"`、`"dock"`、` "*"`；
- **支持的占位符**：`%1` / `%L`（目标路径）、`%V` / `%W`（工作目录）；
- **注册表自动发现**：`ShellContextMenuService::ScanRegistryShellVerbs` 自动扫描 `HKCR\Directory\Background\shell`、`Directory\shell`、`*\shell`，自动提取图标与命令并清洗 Win32 助记符 `(&V)`。

---

## 9. 工程红线、性能基线与调试验收

- **编译标准**：C++20，MSVC `/W4 /utf-8` 零告警，禁止裸 `new/delete`（COM 一律 `Microsoft::WRL::ComPtr`，Yoga 节点 RAII 托管）。
- **静默节能红线**：桌面窗口必须使用事件阻塞循环（`MsgWaitForMultipleObjects(INFINITE)`），仅在 `doc.HasActiveAnimations()` 为真时开启高刷泵，静止 CPU `< 0.5%`。
- **自动化测试与视觉抓图**：
  - 无头单元测试：`ctest --test-dir build -C Debug --output-on-failure`（覆盖 `NovaCoreTests` + `NovaUI3Tests`）。
  - 离屏高清视觉回归：`NovaMenu.exe --context directory --path <dir> --theme dark|light --capture <out.png>`，自动在 1.5x HiDPI 下渲染输出 PNG 供多模态视觉审查。

---

## 10. 当前框架能力边界与演进路线图（v0.1 → v1.0）

| 版本里程碑 | 阶段定位 | 核心补强项 | 对应解锁场景 |
| :--- | :--- | :--- | :--- |
| **v0.1（已完成）** | **MVP 内核与桌面验证** | `.nxml` + `.nss` + `pugixml` + `Yoga` + `LunaSVG` + `Win32 D2D/DComp` + `CommandRegistry`/`SlotRegistry`/`ParamBag` + 无头 CTest + `NovaMenu` | 顶层弹窗、分组右键菜单、独立 `NovaUI` 私有仓库发布 |
| **v0.5（当前已完成）** | **基础框架搭建完成** | ① 父→子/后代级联选择器（`.row:hover > .label`）；② `ScrollView` + `VirtualizingList` 10k 虚拟化 + `<ItemsControl KeyField>` 增量 Diff；③ 完整基础控件库（`ToggleSwitch` / `Slider` / `TextInput` 光标选区+IME 中文输入法 / `Tooltip`）；④ Win11 真系统背板实时模糊（Acrylic/Mica）；⑤ 键盘/手柄焦点导航（`FocusGraph`）与文件拖拽（`OnDrop`）；⑥ 线程安全 `UiDispatcher` 与 `.nxml`/`.nss` 热重载（`HotReloadWatcher`） | 解锁 `NovaDock`、`NovaBar`、`NovaSettings`、`NovaFiles` 全量迁移 |
| **v0.9（开源开发者就绪）** | **支持开源开发者开发** | ① 标准化 CMake `install`/`find_package(NovaUI)` 与 `FetchContent`/`vcpkg` 集成；② `NovaUI::D3D12` 游戏引擎后端（HLSL Instanced SDF + DirectWrite 字形图集 + `NineSlice`）；③ 阴影缓存与脏区域重绘优化；④ 完整中英文 API 文档、Contribution Guide 与 CI | 解锁 `D3D12Learn` / `nature-force-rpg` 游戏 HUD 与外部开源开发者接入 |
| **v1.0（正式发布）** | **发布使用与 Example 生态** | 稳定 ABI / 声明式语法契约冻结，引入完整 `examples/` 套件（桌面 Dock、灵动岛胶囊、设置面板、文件浏览器、游戏 HUD） | 面向生产与开源社区正式发布 |
