# NovaUI WPF-Grade 分级组件库全景规划与开发需求规格 (`WIDGET_LIBRARY_ROADMAP.md`)

> **建设目标**：不盲目追求堆数量，而是以 **WPF 的正交组合架构 + 商业级交互深度** 为基准，打造 **6 大层级、58 个完整实用组件/基石** 的原生 C++20 组件库，全面覆盖现代桌面应用、系统外壳（NovaShell）与游戏编辑器/HUD 98% 以上场景。
> **强制遵循**：所有组件 100% 执行 [COMPONENT_DESIGN_STANDARD.md](./COMPONENT_DESIGN_STANDARD.md)（单文件 <= 300 行、7 态完备、双主题语义 Token、零硬编码、WidgetRegistry 自注册、独立 Headless 单测）。

---

## 一、对标 WPF 的 4 大正交基石（T0 架构底座）

WPF 之所以能支撑无限生态，核心在于正交的基础抽象，而非硬编码控件：

| 基石 | 对应 WPF 概念 | 核心职责 |
| :--- | :--- | :--- |
| **`WidgetRegistry`** | XAML Type Registry | 全局 $O(1)$ 标签工厂注册表（`Register<T>("Grid")`），支持第三方插件扩展自定义标签 |
| **`ContentControl` / `ItemsControl`** | `ContentControl` / `ItemsControl` | 统一单内容投影（`<Slot />`）与数据集合模板化（`ItemsSource` + 虚拟化），避免每个容器重复写模板逻辑 |
| **`Panel` 抽象基类** | `System.Windows.Controls.Panel` | 统一布局测量/排列扩展点，支撑 `StackPanel`、`Grid`、`WrapPanel`、`DockPanel`、`Canvas` 自由组合 |
| **`OverlayHost`** | `AdornerLayer` + `PopupRoot` | 文档顶层 Z-Order 浮层宿主，统一托管 `Tooltip` / `Popover` / `ComboBox` 下拉 / `ContextMenu` / `ModalDialog` / `Toast`，彻底解决弹出层被父容器 `overflow: hidden` 裁切的问题 |

---

## 二、6 大层级 / 58 个商业级组件全景矩阵

### T1：原子与展示组件（10 个 — `widgets/primitives/`）
| 组件 | 核心能力与验收要点 | 波次 |
| :--- | :--- | :---: |
| **`TextBlock`** | 单行省略号 + 多行自动折行（`Wrap`）、行高/字距、对齐方式、语义文字色 | Wave 1 |
| **`RichText`** | 多 `<Span Color="..." Weight="..." Underline="..."/>` 富文本混排 | Wave 3 |
| **`Icon`** | 矢量单色线性图标（`VectorIconLibrary`）+ 原生系统图标，支持主题着色 | Wave 1 |
| **`Image`** | 本地/VFS 加载、填充模式（`Fill`/`Contain`/`Cover`/`Uniform`）、圆角裁剪、高斯模糊 | Wave 1 |
| **`Divider`** | 水平/垂直分割线，支持中间带文字标签 | Wave 1 |
| **`Badge`** | 计数角标/状态圆点/语义色（Accent/Success/Warning/Danger） | Wave 1 |
| **`Avatar`** | 圆形/圆角头像，无图时自动回退首字母底色 | Wave 3 |
| **`ProgressBar`** | 确定进度（0~100% 平滑弹簧动画）+ 不确定态（Indeterminate 流光循环） | Wave 1 |
| **`Spinner`** | 轻量矢量环形加载指示器（低功耗动画） | Wave 1 |
| **`Skeleton`** | 异步数据加载骨架屏占位（矩形/圆形流光） | Wave 4 |

### T2：表单与输入组件（14 个 — `widgets/primitives/` & `widgets/inputs/`）
| 组件 | 核心能力与验收要点 | 波次 |
| :--- | :--- | :---: |
| **`Button`** | 变体（`Primary`/`Secondary`/`Ghost`/`Danger`/`Icon`）、7 态完整、图标+文字、键盘 `Enter`/`Space` | Wave 1 |
| **`RepeatButton`** | 长按连续触发（用于数值步进、滚动条箭头） | Wave 2 |
| **`ToggleButton`** | 按下锁定/弹起双态按钮（用于工具栏加粗/对齐切换） | Wave 2 |
| **`CheckBox`** | 勾选/未勾选/三态（`Indeterminate`）、矢量勾号动画、键盘 `Space` 切换 | Wave 1 |
| **`RadioButton`** | 同 `GroupName` 自动互斥单选、方向键切换 | Wave 1 |
| **`ToggleSwitch`** | iOS/macOS 质感拨动开关、弹簧滑块、On/Off 标签 | Wave 2 |
| **`Slider`** | 水平/垂直滑块、刻度吸附（`Step`）、悬停数值提示、键盘左右键微调 | Wave 2 |
| **`RangeSlider`** | 双滑块区间选择器（最小值/最大值约束） | Wave 2 |
| **`TextBox`** | **商业级文本输入**：光标渲染与闪烁、鼠标点击定位、拖选与选区高亮、双击选词、水平/垂直滚动、多行模式、密码遮罩、64KB 粘贴保护、Undo/Redo、IME 预编辑跟随 | Wave 2 |
| **`NumberBox`** | 数值输入框 + 上下步进按钮 + `Min`/`Max`/`Step`/精度校验 + 滚轮微调 | Wave 2 |
| **`ComboBox`** | 下拉选择框（挂载至 `OverlayHost` 防裁切）、键盘上下选择、支持 `IsEditable` 搜索过滤 | Wave 2 |
| **`DatePicker`** | 日期选择弹出面板（月历网格、上下月切换、今日快捷、范围限制） | Wave 5 |
| **`ColorPicker`** | HSV 色盘 + Alpha 滑块 + HEX/RGB 输入（游戏编辑器/主题设置刚需） | Wave 5 |
| **`Rating`** | 星级评分/半星支持 | Wave 5 |

### T3：布局面板容器（9 个 — `widgets/panels/`）
| 组件 | 核心能力与验收要点 | 波次 |
| :--- | :--- | :---: |
| **`Box` / `Border`** | 基础盒模型与带边框/圆角/高光/双层阴影的装饰容器 | Wave 1 |
| **`StackPanel`** | `VStack` / `HStack` 线性堆叠（对齐、间距、伸展） | Wave 1 |
| **`Grid`** | **对标 WPF Grid**：`RowDefinitions` / `ColumnDefinitions` 支持 `Auto`、`px`、`*` 比例权重 + 附加属性 `Grid.Row` / `Grid.Column` / `Grid.RowSpan` / `Grid.ColumnSpan` + `RowGap`/`ColumnGap` | Wave 1 |
| **`WrapPanel`** | 水平/垂直流式自动换行排列（标签墙、图标网格、卡片瀑布流） | Wave 1 |
| **`DockPanel`** | `Dock="Left|Top|Right|Bottom"` 边缘停靠 + `LastChildFill` 自动填满剩余区（桌面软件主框架刚需） | Wave 1 |
| **`Canvas`** | 绝对定位画布（`Canvas.Left` / `Top` / `Right` / `Bottom` / `ZIndex`，游戏 HUD/节点编辑器刚需） | Wave 1 |
| **`SplitView`** | 水平/垂直可拖拽分栏面板（`MinPaneSize`/`MaxPaneSize`、双击复位、拖拽手柄高亮） | Wave 2 |
| **`ScrollView`** | 垂直/水平滚动、惯性衰减、边缘橡皮筋阻力、macOS 叠加自动隐现滚动条 | Wave 2 |

### T4：导航、数据与复合视图（11 个 — `widgets/views/`）
| 组件 | 核心能力与验收要点 | 波次 |
| :--- | :--- | :---: |
| **`Card`** | 标准化玻璃/实色内容卡片（Header/Body/Footer 具名 Slot、同心圆角、1px 高光） | Wave 3 |
| **`Expander`** | 可折叠/展开手风琴面板（平滑高度弹簧过渡 + 箭头旋转） | Wave 3 |
| **`TabView`** | 顶部/左侧标签页、滑动指示条、可关闭标签、溢出滚动、支持动态增删 | Wave 3 |
| **`NavigationView`** | 桌面端经典左侧可折叠导航栏（展开/紧凑图标模式、分组、底部设置项、选中指示条） | Wave 3 |
| **`Breadcrumb`** | 路径面包屑导航（文件管理器/多级设置页刚需，超宽自动折叠省略） | Wave 3 |
| **`MenuBar` / `ContextMenu`** | 顶栏菜单与右键上下文菜单（挂载 `OverlayHost`、多级子菜单悬停展开、快捷键右对齐、分区线、危险操作红字） | Wave 3 |
| **`ToolBar`** | 紧凑单色线性图标工具条（溢出收纳到 `...` 浮层） | Wave 3 |
| **`StatusBar`** | 底部状态栏（左/中/右分区，等宽数字 `tabular-nums` 防抖） | Wave 3 |
| **`ListView`** | 数据驱动列表（单选/多选 `Ctrl`/`Shift`、键盘上下导航、空态占位、10 万行虚拟化复用） | Wave 4 |
| **`TreeView`** | 层级树视图（展开/折叠、缩进引导线、虚拟化扁平投影、文件树/场景大纲刚需） | Wave 4 |
| **`DataGrid`** | 表格视图（固定表头、列宽拖拽调整、点击列头升/降序、行虚拟化、自定义单元格模板） | Wave 4 |

### T5：浮层、窗口与系统级组件（10 个 — `widgets/overlays/`、`widgets/windows/`、`widgets/system/`）
| 组件 | 核心能力与验收要点 | 波次 |
| :--- | :--- | :---: |
| **`Tooltip`** | 悬停 450ms 延迟弹出、自动边缘防裁切翻转（托管于 `OverlayHost`） | Wave 3 |
| **`Popover` / `Flyout`** | 锚点吸附弹出卡片（点击外部/Esc 自动收起、箭头/阴影） | Wave 3 |
| **`Toast`** | 全局通知队列（最多 3 条堆叠、3s 自动消失、悬停暂停倒计时、Undo 快捷操作） | Wave 4 |
| **`ModalDialog`** | 模态对话框（半透明背景遮罩、键盘焦点陷阱 Focus Trap、`Esc` 取消、主/次按钮规范） | Wave 4 |
| **`Drawer`** | 左/右/底部滑出式抽屉面板（弹簧过渡 + 遮罩点击关闭） | Wave 4 |
| **`Window`** | 标准 Win32 顶级窗口宿主（可缩放、最小化/最大化/关闭、DPI V2、0fps 空闲休眠） | Wave 5 |
| **`FramelessWindow`** | 无边框自定义标题栏窗口（DWM 拖拽区 `WM_NCHITTEST`、Win11 Mica/Acrylic 背景、保留原生 Aero Snap） | Wave 5 |
| **`PopupWindow`** | 顶层无激活/失焦自动关闭弹出窗口（右键菜单/灵动岛/托盘弹层） | 已有（升级） |
| **`TrayIcon` & `GlobalHotkey`** | 系统托盘图标/动态菜单 + 全局快捷键注册（接入 `EventBus`） | Wave 5 |
| **`AppBar` & `FileDropTarget`** | 桌面停靠栏工作区预留 + 系统文件拖放（带拖入高亮反馈） | Wave 5 |

---

## 三、5 个研发波次实施路线图

| 波次 | 目标主题 | 交付内容 | 验收标准 |
| :--- | :--- | :--- | :--- |
| **Wave 1** | **组件基石 + L1 展示/选择 + L2 全套布局面板** | `WidgetRegistry`、`theme/default.nss`（Dark/Light 语义母版）、`OverlayHost`、`TextBlock`、`Image`、`Badge`、`ProgressBar`、`Spinner`、`Button`、`CheckBox`、`RadioButton`、`Grid`、`WrapPanel`、`DockPanel`、`Canvas` | `Grid` 支持 `Auto/px/*` 与跨行列；所有新控件双主题 + 7 态 + NXML 声明；`NovaUIWave1Tests` 100% 通过 |
| **Wave 2** | **商业级表单输入与分栏滚动** | 商业级 `TextBox`（光标/选区/拖选/多行/密码/Undo）、`NumberBox`、`ComboBox`、`ToggleSwitch`、`Slider`、`RangeSlider`、`RepeatButton`、`ToggleButton`、`SplitView`、`ScrollView` | `TextBox` 拖选与键盘编辑闭环；`ComboBox` 浮层防裁切；`SplitView` 拖拽分栏平滑 |
| **Wave 3** | **桌面级导航、菜单与复合视图** | `Card`、`Expander`、`TabView`、`NavigationView`、`Breadcrumb`、`MenuBar`/`ContextMenu`、`ToolBar`、`StatusBar`、`RichText`、`Avatar`、`Tooltip`、`Popover` | 完整支撑典型桌面应用（如设置中心、IDE 壳、文件管理器）的主框架搭建 |
| **Wave 4** | **大数据虚拟化视图与模态浮层** | `ListView`（多选+虚拟化）、`TreeView`、`DataGrid`、`ModalDialog`（焦点陷阱）、`Drawer`、`Toast`、`Skeleton` | 10 万条数据滚动 60fps+ 不掉帧；模态框焦点不外泄 |
| **Wave 5** | **多形态窗口、系统集成与进阶拾取器** | `Window`、`FramelessWindow`（Aero Snap + Mica）、`TrayIcon`、`GlobalHotkey`、`AppBar`、`FileDropTarget`、`DatePicker`、`ColorPicker`、`Rating` | 端到端独立桌面 App 示例跑通（通过 `NovaApplication` 统一入口） |

---

## 四、统一架构约束回顾
- **单文件红线**：每个组件严格独立 `.h` + `.cpp`，单文件 `<= 300 行`。
- **渲染后端无关**：T0 ~ T4 全部在 `core/` 层实现（零 `<Windows.h>`、零 D2D），输出平台无关 `RenderCommandList`，同时服务于 `win32-d2d`、`d3d12` 与 `headless` 后端。
- **配置与事件驱动**：默认尺寸/间距/动效参数读 `ConfigHierarchy`，交互回调走 `Delegate<Args...>` / `EventBus`。
