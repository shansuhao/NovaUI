# 01 · NovaUI 竞品官方文档全景分析与能力差距报告

> **文档角色**：首席架构师 × 产品调研联合产出  
> **方法论声明**：**严禁带着预设的“6 大引擎”框框倒推竞品**。本文严格从 **Qt 6、WPF & Avalonia UI、Unreal Engine Slate & Common UI、Unity UI Toolkit、RmlUi 6.0** 五大成熟框架的**官方开发文档全集**出发，先完整罗列它们的全部核心子系统，再归纳出工业级 GUI 框架的 **16 大子系统完整能力全景**，最后诚实对标 `NovaUI v0.5.0`（1–2 岁刚起步）与成熟竞品（10–25 年科研与工业沉淀），明确我们的**必补缺口、差异化壁垒与主动裁剪边界（Non-Goals）**。

---

## 一、五大竞品官方开发文档全量模块盘点（真实文档溯源）

### 1. Qt 6（官方模块化全栈 GUI · 15 大核心子系统）
- **官方文档基线**：https://doc.qt.io/qt-6/ | https://doc.qt.io/qt-6/qtmodules.html | https://doc.qt.io/qt-6/qtquick-visualcanvas-scenegraph-renderer.html
- **官方文档真实模块全集**：
  1. **`QtCore`（非图形底座）**：`QEventLoop`、元对象与反射（MOC / `QMetaObject` / 信号槽 / `QProperty<T>` 自动依赖追踪）、多线程、容器、`QResource`。
  2. **QPA (`QPlatformIntegration` / `QPlatformWindow`)**：平台抽象插件层，隔离 Win32/Cocoa/Wayland/XCB/Android/iOS。
  3. **`QtGui` & `QRhi`**：窗口、多屏 DPI、光标与 Qt 6 统一硬件图形抽象层 **QRhi**（Vulkan / Metal / D3D11 / D3D12 / OpenGL）。
  4. **`QtQuick` Scene Graph**：保留模式 `QSGNode` 树、`QSGBatchRenderer` 自动合批、**GUI 线程 ↔ 独立渲染线程**双缓冲同步。
  5. **`QtShaderTools` (`qsb`)**：离线着色器交叉编译为统一 `.qsb` 容器，支撑 `ShaderEffect`。
  6. **文本排版与复杂脚本引擎**：`QTextLayout` + **HarfBuzz** 整形 + FreeType/原生字体 + 字形缓存。
  7. **输入法子系统 (`QInputMethod`)**：跨平台 IME、光标矩形上报、预编辑文本合成。
  8. **布局、控件与弹出层 (`Qt Quick Controls / Layouts / Popup / Overlay`)**：Anchor/Flex/Grid、多套原生主题样式、弹窗/覆层。
  9. **国际化与 RTL (`Qt Linguist` / `QTranslator` / `LayoutMirroring`)**：`.ts`/`.qm` 动态热切换与原生 RTL 镜像。
  10. **无障碍子系统 (`QAccessibleInterface`)**：桥接 Windows UIA / macOS NSAccessibility / Linux AT-SPI。
  11. **数据交换 (`QMimeData` / `QClipboard` / `QDrag`)**：基于 MIME 的跨进程剪贴板与拖放。
  12. **虚拟文件系统 (`QResource` / `.rcc`)**：将资源编译进二进制或热挂载资源包。
  13. **动画与状态机**：`PropertyAnimation`、`SpringAnimation`、`State`/`Transition` 与渲染线程 `Animator`。
  14. **插件扩展系统 (`QPluginLoader`)**：动态加载平台、图像格式、样式、无障碍插件。
  15. **调试与性能剖析**：**QML Profiler**（Timeline 剖析绑定/信号/场景图耗时）+ GammaRay Inspector。

---

### 2. WPF & Avalonia UI（.NET 声明式保留模式双雄 · 14 大核心子系统）
- **官方文档基线**：
  - WPF：https://learn.microsoft.com/en-us/dotnet/desktop/wpf/advanced/wpf-architecture | https://learn.microsoft.com/en-us/dotnet/desktop/wpf/advanced/dependency-properties-overview | https://learn.microsoft.com/en-us/dotnet/desktop/wpf/ui-automation/ui-automation-overview | https://learn.microsoft.com/en-us/dotnet/desktop/wpf/advanced/globalization-wpf | https://learn.microsoft.com/en-us/dotnet/desktop/wpf/advanced/drag-and-drop-overview
  - Avalonia：https://docs.avaloniaui.net/
- **官方文档真实模块全集**：
  1. **`WindowsBase`**：稀疏存储 `DependencyProperty`（值优先级栈）、STA 优先级 `Dispatcher`、`Freezable` 跨线程只读对象。
  2. **`PresentationCore`**：`Visual`/`UIElement` 视觉树、三阶段路由事件（Tunneling/Bubbling/Direct）、输入与几何笔刷。
  3. **`PresentationFramework`**：逻辑树、Lookless `ControlTemplate`/`DataTemplate`、数据绑定与校验、布局面板。
  4. **`milcore.dll`（非托管 C++ 合成引擎）**：绕过 GC，独立渲染线程直驱 DirectX 保留模式合成。
  5. **两阶段布局引擎**：`MeasureOverride` → `ArrangeOverride`。
  6. **分级资源与主题系统 (`ResourceDictionary` / `BAML`)**：元素→窗口→应用→系统主题查找链与动态换肤。
  7. **覆盖层与多窗口 (`AdornerLayer` / `Popup`)**：独立于视觉树的顶层装饰层与跨窗口弹出 HWND。
  8. **文本引擎 (`TextFormatter` / `GlyphRun`)**：多字体富文本、BiDi、DirectWrite/ClearType。
  9. **全球化与 RTL (`FlowDirection`)**：沿依赖属性树自动继承的一键布局镜像。
  10. **无障碍与自动化 (`AutomationPeer` / UIA)**：一等公民设计，完整支撑屏幕阅读器与 UI 自动化测试。
  11. **剪贴板与拖放 (`IDataObject` / `DragDrop` / `Clipboard`)**：OLE/COM 多格式数据交换。
  12. **时钟树动画与媒体 (`Storyboard` / `Timeline`)**。
  13. **命令与焦点作用域 (`ICommand` / `FocusManager` / `FocusScope`)**。
  14. **诊断与无头测试**：Live Visual Tree / **Avalonia DevTools** + **Avalonia Headless Backend**（CI 内存级自动化测试）+ `{CompiledBinding}` 编译期零反射绑定。

---

### 3. Unreal Engine Slate & UMG & Common UI（实时引擎双端 GUI · 14 大核心子系统）
- **官方文档基线**：https://dev.epicgames.com/documentation/en-us/unreal-engine/slate-overview-for-unreal-engine | https://dev.epicgames.com/documentation/en-us/unreal-engine/slate-architecture | https://dev.epicgames.com/documentation/en-us/unreal-engine/optimization-guidelines-for-slate | https://dev.epicgames.com/documentation/en-us/unreal-engine/common-ui-plugin-for-cross-platform-user-interfaces
- **官方文档真实模块全集**：
  1. **`ApplicationCore`**：OS 消息循环、`FGenericWindow` 多窗口、光标与剪贴板。
  2. **`InputCore`**：统一键鼠/触摸/手柄键码抽象（`FKey`）。
  3. **`SlateCore`**：`SWidget`/`SPanel`/`SLeafWidget`、几何结构与 `SlateAttribute`。
  4. **`Slate`**：C++ 声明式 DSL（`SNew`）、多窗口 Docking/TabManager。
  5. **`SlateRHIRenderer` & 合批管线**：`OnPaint` 产出 `FSlateDrawElement`，按材质/状态合批提交 RHI。
  6. **2D 空间命中网格 (`HitTestGrid`)**：将鼠标命中查询从 $O(N)$ 树遍历降至近 $O(1)$。
  7. **失效缓存与离屏降频 (`Global Invalidation` & `Retainer Panel`)**：追踪 L/P/U 脏标志跳过未变子树；`Retainer Panel` 支持离屏 RT 缓存与分帧刷新。
  8. **文本整形与图集 (`FSlateFontCache` + HarfBuzz + FreeType + ICU)**。
  9. **空间焦点导航 (`FNavigationConfig`)**：支持键盘方向键、手柄 D-Pad 与本地多人分屏多焦点路径。
  10. **`Common UI` 跨平台交互层**：`CommonActivatableWidget` 模态焦点栈、键鼠/手柄动态切换与按键图标自动替换。
  11. **UMG 反射与 MVVM 插件 (`UMG Viewmodel`)**：事件驱动 Push 通知，替代每帧轮询。
  12. **Active Timer + UI Sleep 混合调度**：编辑器（桌面）空闲休眠零功耗，游戏/动画自动唤醒。
  13. **无障碍 (`FSlateAccessibleMessageHandler`)** 与 **拖放 (`FDragDropOperation`)**。
  14. **实时调试器 (`Widget Reflector`)**：控件拾取、源码跳转、**Invalidation 热力图**与 **HitTestGrid 可视化**。

---

### 4. Unity UI Toolkit（Web 范式 + 游戏引擎保留模式 · 12 大核心子系统）
- **官方文档基线**：https://docs.unity3d.com/Manual/UIElements.html | https://docs.unity3d.com/Manual/UIE-Visual-Tree.html | https://docs.unity3d.com/Manual/UIE-USS-Properties.html | https://docs.unity3d.com/Manual/UIE-ui-debugger.html
- **官方文档真实模块全集**：
  1. **`VisualTree` & `VisualElement`**：统一服务 Editor 与 Runtime 的保留模式对象图。
  2. **UXML & USS 样式引擎**：类 HTML 模板 + CSS 选择器/伪类/CSS 变量。
  3. **Yoga Flexbox 布局引擎**：工业级弹性排版。
  4. **`RenderChain` 增量渲染管线**：节点级脏位图 + 顶点块分页池 + `RenderHints`。
  5. **`Dynamic Atlas` 动态图集装箱**：运行时自动合图/扩容/回收，根治合批打断。
  6. **`TextCore` SDF 字体引擎**：基于有向距离场（SDF）任意缩放无锯齿 + 回退字体链 + 富文本/Emoji。
  7. **`EventSystem` + `Manipulator`**：Trickle-down → Target → Bubble-up 三阶段派发 + 策略模式交互手势。
  8. **Runtime & Editor 双轨 Data Binding**：零 GC 属性同步。
  9. **多空间渲染 (`PanelSettings`)**：Screen Overlay / Camera / **World Space (3D UI)**。
  10. **矢量图 (`VectorImage`) 与 USS Transitions**（含 Start/End/Cancel 生命周期事件）。
  11. **可视化设计器 (`UI Builder`)**。
  12. **实时检查器 (`UI Toolkit Debugger`)**：元素拾取、盒模型与生效 USS 规则追踪。

---

### 5. RmlUi 6.0（轻量嵌入式 C++ HTML/CSS 框架 · 12 大核心子系统）
- **官方文档基线**：https://mikke89.github.io/RmlUiDoc/ | https://github.com/mikke89/RmlUi
- **官方文档真实模块全集**：
  1. **`Context` / `Document` / `Element` DOM 树**：多视口隔离与 Z-Index 文档栈。
  2. **RML 解析与无默认样式内置控件库**。
  3. **RCSS 样式、Flexbox/Block 布局与 CSS 动画**。
  4. **Decorators & 6.0 Filters/Backdrop/ClipMask 离屏特效管线**。
  5. **MVC 数据绑定 (`DataModel` / `DirtyVariable`)**。
  6. **`RenderInterface`（渲染纯虚接口倒置）**。
  7. **`SystemInterface`（时钟/剪贴板/光标/翻译钩子倒置）**。
  8. **`FileInterface`（虚拟文件系统倒置，支持 ZIP/PAK）**。
  9. **`FontEngineInterface`（字体加载与光栅化倒置）**。
  10. **`TextInputHandler`（IME 与软键盘处理）**。
  11. **`Rml::Plugin` 扩展体系**：官方 SVG（LunaSVG）、Lottie、Lua 插件。
  12. **`RmlUi::Debugger`（F8 实时 DOM/RCSS/盒模型/事件日志检查器）**。

---

## 二、工业级 GUI 框架 16 大子系统完整地图 & NovaUI v0.5.0 诚实差距评估

> **核心发现**：原先讨论的“6 大引擎”只占工业级 GUI 框架真实能力的 **35%–40%**。下表将 **16 大完整子系统** 按「NovaUI 当前状态（1–2 岁）」、「与成熟竞品（博士级）的差距」、「战略定性（必补 / 差异化优势 / 主动裁剪）」逐项列出：

| # | 工业级子系统 | 所属层级 | NovaUI v0.5.0 真实水位 | 对比成熟竞品的核心差距 | 战略定性与规划版本 |
| :-: | :--- | :--- | :--- | :--- | :--- |
| 1 | **保留模式渲染与合成引擎** | 核心引擎 | 🟡 35%（8 原语 + D2D/DComp + 无头 PNG） | 缺 `L/P/U` 脏失效缓存、缺 GPU 阴影缓存、缺 D3D12 合批后端、缺渲染线程快照 | **核心必补**（`v0.7` 缓存 + `v0.9` D3D12） |
| 2 | **布局引擎** | 核心引擎 | 🟢 70%（Yoga 3.2.2 Flexbox + ScrollView + 10k 虚拟化） | 缺 `position: absolute`、缺 2D `Grid`（游戏背包/设置表刚需）、缺 `Z-Index` | **核心必补**（`v0.7`） |
| 3 | **事件路由与手势引擎** | 核心引擎 | 🟡 30%（仅叶子命中 + 基础鼠标/键盘） | 缺 Tunneling/Bubbling、缺 `FReply` 消费返回值、缺 `HitTestGrid`、缺手势状态机（HoverIntent/Drag/DblClick） | **核心必补**（`v0.6`） |
| 4 | **组件管理与生命周期引擎** | 核心引擎 | 🟡 40%（`<Component>`/`<Slot>`/`KeyField`） | 每次实例化重复解析 XML 字符串；缺 `CompiledTemplate` AST、缺 `ElementPool` 对象池、缺 `OnMount/Unmount` | **核心必补**（`v0.6`） |
| 5 | **样式与 MVVM 驱动引擎** | 核心引擎 | 🟢 65%（`.nss` Token + 父子级联 + `Observable`） | 缺 `Computed<T>` 自动依赖追踪、缺 `IValueConverter`、缺稀疏属性表、缺完整 LIS Diff | **持续加强**（`v0.6–v0.7`） |
| 6 | **动画与帧调度引擎** | 核心引擎 | 🟢 65%（亚步长弹簧 + 关键帧 + 0fps 休眠 + `UiDispatcher`） | 缺全局活跃 `Track` 管理（静止零遍历）、缺 `UiDispatcher` 3 级优先级、缺游戏 `ExternalFrameDriven` 模式与 `timeScale` | **核心必补**（`v0.6`） |
| 7 | **平台抽象层 (PAL)** | **基础必选** | 🔴 20%（仅 `PopupWindowHost` 强绑定 Win32） | 缺 `IPlatformServices`（剪贴板/光标形状/系统信息）与 `IWindowHost` 抽象 | **核心必补**（`v0.6–v0.7`） |
| 8 | **文本排版、整形与字形图集** | **基础必选** | 🔴 25%（单行 `IDWriteTextFormat` + 估算光标） | 缺精确 `HitTestPoint` 光标定位、缺多行自动折行、缺富文本 Span、缺游戏端 SDF 字形图集与 HarfBuzz 整形 | **核心必补**（`v0.7` 桌面 + `v0.9` 游戏 SDF） |
| 9 | **IME 与焦点/手柄空间导航** | **基础必选** | 🟡 45%（IMM32 候选框定位 + Tab 线形循环） | 缺 TSF 预编辑下划线绘制、缺 2D 空间最近邻方向键/手柄导航、缺多焦点作用域 `FocusScope` | **核心必补**（`v0.7`） |
| 10 | **资源、主题与 VFS 虚拟文件系统** | **基础必选** | 🟡 40%（`:root` 主题 + 本地文件读取） | 缺 `IResourceProvider`（无法从游戏 PAK/ZIP/内存流加载）、缺纹理/字体生命周期管理 | **核心必补**（`v0.7`） |
| 11 | **多窗口、弹出层与覆盖层合成** | **基础必选** | 🔴 20%（仅单 `PopupWindowHost`） | 缺标准可缩放 `WindowHost`、缺虚拟 `OverlayLayer`/`ModalStack`/`AdornerLayer`（导致 `ComboBox`/二级菜单难做） | **核心必补**（`v0.7`） |
| 12 | **视觉特效、滤镜与着色器管线** | **进阶必选** | 🟢 60%（1px 镜面高光 + 双层高斯阴影 + Win11 Acrylic/Mica） | 缺自定义 Shader 材质节点与离屏 `Retainer` 缓存（游戏特效/高斯模糊卡片复用） | **差异化强项，持续强化**（`v0.9`） |
| 13 | **数据交换协议（剪贴板/拖放）** | **桌面必选** | 🟡 35%（已通 `WM_DROPFILES` 文件拖入） | 缺系统剪贴板 `Ctrl+C/V/X`、缺应用内元素拖拽协议 `DragDropSession`（如游戏背包格拖拽换位） | **核心必补**（`v0.7`） |
| 14 | **国际化 (i18n) 与双向排版 (BiDi/RTL)** | **全球化** | 🔴 10%（原生全链路 UTF-8/CJK 无乱码） | 缺 `ITranslationProvider` 字符串表与 `FlowDirection` RTL 镜像 | **按需规划**（`v0.9` 提供翻译钩子，RTL 延后至 `v1.x`） |
| 15 | **无障碍 (A11y/UIA) 与无头测试桩** | **工业合规** | 🟡 40%（**无头 MockBackend + 离屏 PNG 视觉回归已落地！**） | 缺 Windows UIA `IRawElementProviderSimple` 屏幕阅读器桥接 | **测试桩已领先，UIA 延后至 `v1.x`** |
| 16 | **实时调试器与插件扩展体系** | **工程效率** | 🔴 15%（已有 `SlotRegistry` + `HotReloadWatcher`） | **缺 F12 实时 DOM/Layout/样式/帧耗时 Inspector 叠层** | **高 ROI 必补**（`v0.7`） |

---

## 三、NovaUI 的真实差异化优势 vs 主动裁剪边界（Non-Goals）

### 3.1 我们的 5 大真实差异化优势（绝不丢掉的基因）
1. **MIT 零授权风险 + 1MB 级零 DLL 部署**：相比 Qt 6（LGPLv3/商业付费 + 40–120MB DLL）和 WPF/Avalonia（.NET CLR 25–60MB），NovaUI 纯 C++20 静态链接，Release 单文件仅 ~1.2MB，适合桌面外壳常驻与游戏引擎内嵌。
2. **原生一核双端架构基因**：同时吸收了 **桌面端 0fps 休眠 + DirectComposition 真毛玻璃** 与 **游戏端纯内核零 `<Windows.h>` + 薄 `IRenderBackend`**，切中 Qt（难嵌游戏）与 RmlUi/ImGui（难做原生桌面外壳）之间的空白带。
3. **开箱即用的 Apple/macOS 物理与材质质感**：原生内置定向 1px 镜面内高光、双层高斯阴影、亚步长欠阻尼弹簧与 Win11 Acrylic/Mica，无需像 Qt/RmlUi 那样从零手写大量 Shader。
4. **原生全局微功能编排**：`CommandRegistry(ParamBag)` + `SlotRegistry` + `ServiceContainer` 从底座消灭业务胶水代码。
5. **内置无头 CTest + 1.5x HiDPI 离屏 PNG 视觉回归**：开箱即支持 AI / CI 自动化像素级 Visual QA。

### 3.2 主动裁剪边界（Non-Goals — 明确不做什么，防止死于过度设计）
- ❌ **不做完整 HTML5/CSS3 浏览器引擎**（不实现 Float/Table/JS VM）。
- ❌ **不追求大而全的 100+ 企业重型控件**（如内置 WebEngine、电子表格、富文本 Word 处理器）。
- ❌ **v1.0 前不做跨 OS 全平台桌面窗口**（先在 **Windows 桌面外壳 + D3D12/Vulkan 游戏引擎** 做到极致，通过 PAL 保留未来跨平台扩展接口）。
