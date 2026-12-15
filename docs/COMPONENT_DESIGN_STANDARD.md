# NovaUI 分级组件库设计标准与工程宪法 (`COMPONENT_DESIGN_STANDARD.md`)

> 本标准是 `NovaUI` 全系列 L1 ~ L5 组件设计与实现的**强制准绳**。所有新增或重构组件在进入主干前，必须 100% 满足以下工程、视觉、交互与测试红线。

---

## 一、工程架构铁律（单一职责与零耦合）

1. **一组件一对文件，严控体量**：
   - 每个组件独立成类：`widgets/<tier>/<ComponentName>.h` + `.cpp`。
   - **单文件硬上限 <= 300 行**（极限 400 行）；严禁再向 `UIElement` 基类堆砌具体控件专属状态字段。
2. **严格 5 层单向依赖（禁止逆向引用）**：
   ```
   L5 System  ->  L4 Window  ->  L3 View  ->  L2 Panel  ->  L1 Primitive  ->  Core Kernel
   ```
   - 下层组件严禁 `#include` 上层组件或平台相关头文件（`<Windows.h>` / Direct2D 仅允许出现在 `backends/` 与 `L4/L5` 平台适配层）。
3. **插件化自注册（零 `if/else if` 分发）**：
   - 所有组件统一通过 `WidgetRegistry::Register<MyWidget>("TagName")` 注册，NXML 解析器与工厂均走 $O(1)$ 查表创建。
4. **配置、事件与样式彻底解耦**：
   - **默认参数**一律读 `ConfigHierarchy`（`config/framework.ini`），禁止在组件内硬编码弹簧系数、悬停延迟、缓存上限。
   - **事件通知**一律用强类型 `Delegate<Args...>` / `EventBus`，禁止暴露裸函数指针数组或 `switch-case` 分发平台消息。
   - **视觉色值/字号/间距/圆角**一律通过 `.nss` 语义变量（`var(--...)`）驱动，禁止在 C++ 绘制代码里写死 RGB 常量。

---

## 二、视觉与排版标准（对齐 `E:\Design` 审美红线）

1. **4px / 8px 严格栅格**：
   - 基础间距序列：`4 / 8 / 12 / 16 / 24 / 32px`；容器内边距 `>= 12px`，控件间距 `>= 8px`。
   - 交互控件最小命中高度 `>= 28px`（常规控件 `32px / 36px`）。
2. **同心圆角法则（Concentric Radius）**：
   - 嵌套圆角必须满足 `innerRadius = max(4.0f, outerRadius - padding)`，杜绝双重圆角黑边套娃。
3. **双主题语义 Token 体系（WCAG AA >= 4.5:1）**：
   - 框架内置 `theme/default.nss`（同时提供 Dark & Light 两套 `:root` 语义变量）：
     - **Surface**：`--surface-0`（底板）、`--surface-1`（卡片）、`--surface-2`（浮层）、`--surface-hover`、`--surface-pressed`
     - **Text**：`--text-primary`、`--text-secondary`、`--text-disabled`、`--text-on-accent`
     - **Semantic**：`--accent`、`--accent-hover`、`--danger`、`--success`、`--warning`
     - **Material**：`--border-subtle`、`--rim-top`（1px 顶部高光）、`--rim-bottom`、`--shadow-ambient`、`--shadow-contact`
4. **克制美学红线**：
   - 工具与控制按钮一律采用**单色线性矢量图标**（`VectorIconLibrary`），禁止彩色廉价贴纸风。
   - 禁止“灰框套灰框”的机械堆砌，优先用留白、字重、1px 顶部高光与双层柔光阴影建立层级。
   - 严禁文字截断溢出、省略号异常或缺字方块（`□`）。

---

## 三、交互与状态完备性标准（7 态背面栅栏铁律）

1. **7 态完备**：所有交互组件必须显式定义并支持以下 7 种状态：
   - `Default`（默认态）
   - `Hover`（悬停态）
   - `Pressed / Active`（按下/激活态）
   - `Focused`（键盘焦点态，具备清晰焦点环）
   - `Disabled`（禁用态，阻断输入事件并降低视觉对比）
   - `Empty`（空态/占位提示，适用于输入框、列表、树视图）
   - `Loading / Error`（加载态/校验错误态，适用于异步容器、表单控件）
2. **键盘与无障碍闭环**：
   - 所有可交互控件必须支持 `Tab` / `Shift+Tab` 焦点切换、`Enter` / `Space` 激活、`Esc` 取消/关闭弹出层、列表/菜单支持方向键导航。
3. **真实物理触感与防误触**：
   - 悬停意图延迟 `160ms`、移出防抖 `380ms`、拖拽死区 `4px`（均由 `framework.ini` 驱动）。
   - 状态过渡使用欠阻尼弹簧/缓动曲线，严禁生硬跳变；支持 `reduced_motion = true` 无障碍瞬间切换。

---

## 四、声明式 NXML 与组合契约

1. **双模式一致**：每个组件必须同时支持 C++ 构造和 NXML 标签声明，属性支持 `{Expr}` 表达式与 `{Command}` 事件绑定。
2. **原生支持控制流与插槽**：容器组件必须无缝兼容 `<If>/<ElseIf>/<Else>`、`<Switch>`、`<ForEach>`、`<While>`、`<Include>` 及默认/具名 `<Slot>` 投影。

---

## 五、L1 ~ L5 分级组件目录与矩阵

| 层级 | 目录 | 职责定位 | 组件清单 |
| :--- | :--- | :--- | :--- |
| **L1 原子组件** | `widgets/primitives/` | 最小不可再分 UI 原子 | `Text`, `Icon`, `Image`, `Divider`, `Badge`, `Button`, `CheckBox`, `RadioButton`, `ToggleSwitch`, `Slider`, `ProgressBar`, `TextInput` |
| **L2 布局面板** | `widgets/panels/` | 纯布局排版容器（无业务语义） | `Box`, `Border`, `StackPanel` (`VStack`/`HStack`), `Grid`, `WrapPanel`, `DockPanel`, `Canvas`, `SplitView`, `ScrollView` |
| **L3 复合视图** | `widgets/views/` | 由 L1+L2 组合的高阶交互控件 | `ListView` / `VirtualizingList`, `TabView`, `TreeView`, `ComboBox`, `ContextMenu`, `Popover`, `Tooltip`, `Toast`, `ModalDialog`, `Card` |
| **L4 窗口级** | `widgets/windows/` | 顶层窗口宿主与形态封装 | `Window`, `FramelessWindow`, `PopupWindow`, `DialogWindow`, `OverlayWindow` |
| **L5 系统级** | `widgets/system/` | OS 壳层能力封装 | `TrayIcon`, `GlobalHotkey`, `AppBar`, `SystemNotification`, `ClipboardService`, `FileDropTarget` |

---

## 六、单组件准出检查清单（Definition of Done）

每个组件开发完成必须逐项打钩：
- [ ] 单文件 `<= 300 行`，仅依赖同层或更低层模块
- [ ] 通过 `WidgetRegistry` 注册，零硬编码 `if/else if` 分发
- [ ] 零硬编码 RGB 色值与魔法数，完全适配 Dark / Light 语义 Token
- [ ] 交互组件完整实现 7 态与键盘焦点交互
- [ ] 支持 NXML 声明、表达式属性与 `Delegate` 事件绑定
- [ ] 具备独立 Headless 单元测试并纳入 `CTest` 全绿通过
