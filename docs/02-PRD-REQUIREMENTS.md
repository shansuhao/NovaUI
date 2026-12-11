# 02 — NovaUI 产品需求规格说明书（PRD）

> **文档编号**：`PRD-001-NovaUI-DualMode-Framework`  
> **版本**：v2.0（复审整改版 — 对齐 `00-context/glossary.md`、`03-ARCHITECTURE-DESIGN.md` v2.0 与 `design-rag` 提示词资产）  
> **状态**：Review Ready（待 `pm-critic` 复审放行）  
> **产品定位**：C++20 声明式双模 GUI 框架——一套 `.nxml + .nss + MVVM` 源码同时驱动 **Windows 原生桌面外壳（NovaShell）** 与 **D3D12/Vulkan 3D 游戏 UI（D3D12Learn / nature-force-rpg）**。

---

## 0. 术语一致性声明（Glossary Alignment）

本文档所有工程与交互术语严格遵守 [glossary.md](file:///E:/MyProject/NovaUI/docs/00-context/glossary.md) 权威口径：
- 统一使用 `EventReply`（禁用 ~~`FReply`~~）、`ViewportMetrics`、`IPopupPresenter`、`ExecutionMode`、`RenderSnapshot`、`ChunkedArena`、`DirtyFlags`、`ElementHandle`、`ITextEngine`、`IRenderBackend`、`AnimationEngine`、`IPlatformServices`、`FocusScope`、`Shelf/Row Packing + Epoch Reset`、`No-Activate`。

---

## 1. 背景、目标与核心痛点（5 Whys 根因收口）

### 1.1 痛点根因
1. **业务代码与视觉样式强耦合**：传统自研 UI（如早期 TGUI/SFML 方案）在 `.cpp` 中手写 `setColor`/`setPosition`，改一处视觉需重新编译 C++。
2. **桌面与游戏两套割裂生态**：Qt/WPF 无法以 `<1.5ms` 零拷贝嵌入 D3D12 3D 渲染管线；ImGui/RmlUi 缺乏 macOS 级毛玻璃、原生无焦点浮层（`No-Activate`）与桌面级复合控件。
3. **竞品借鉴与反面红线（已沉淀至 `E:\Design` 提示词记忆库）**：
   - `comp-gui-devtools-inspectors-benchmark`（[gui-devtools-inspectors-benchmark.md](file:///E:/Design/references/competitors/gui-devtools-inspectors-benchmark.md)）：吸收 Avalonia DevTools / Unreal Widget Reflector 的实时视觉树 + 盒模型编辑，禁止未开启 F12 时产生任何性能开销或遮挡主视口。
   - `comp-macos-sonoma-and-arpg-hud-benchmark`（[macos-sonoma-and-arpg-hud-benchmark.md](file:///E:/Design/references/competitors/macos-sonoma-and-arpg-hud-benchmark.md)）：吸收 macOS Sonoma 四分区语义右键菜单与 3A ARPG 径向冷却/属性对比 Tooltip，禁止 Windows 11 式“二级折叠菜单”、禁止在游戏 HUD 中暴露开发者源码术语。

### 1.2 量化成功指标（North Star Metrics）
| 维度 | 目标指标（验收红线） | 验证方式 |
|---|---|---|
| **桌面静默能耗** | 桌面无动画静默态 CPU `< 0.5%`，渲染 0fps 休眠 | Win32 `MsgWaitForMultipleObjects` + 性能探针 |
| **游戏渲染预算** | 200 节点典型 HUD 单帧 CPU 构建 `< 0.8ms`，热路径堆分配 `allocCount == 0` | `Headless` 基准 + `ChunkedArena` 计数断言 |
| **动画流畅度** | 60/120Hz 阻尼弹簧中断重定向（`Retarget`）零跳变；`PaintOnly` 动画 0 次 Yoga 重排 | `AnimationEngine` 单测 + 性能计数 |
| **视觉与可读性** | Dark/Light 双主题文字对比度 `>= 4.5:1`（WCAG AA），动态 3D 场景 HUD 强制衬底/描边 | 实机截图 `chief-experience-officer` 审查 |
| **开发效率** | 修改 `.nxml`/`.nss` 保存后 `< 150ms` 热重载，无需重编 C++ | 热重载集成测试 |

---

## 2. 范围边界、主动减法清单与唯一视觉焦点（Steve Jobs Perfectionist）

### 2.1 明确不做的事（Out of Scope — 延后至 `v1.x+`）
为避免范围蔓延导致 `v0.6–v1.0` 延期，以下能力**明确不纳入 v1.0 范围**，并给出架构预留说明：
1. **复杂富文本排版引擎与双向文字（BiDi / RTL / 竖排）**：v1.0 仅支持单/多行纯文本、省略号截断与选区高亮；富文本留待 `v1.2`。
2. **完整 TSF（Text Services Framework）组合串下划线与候选窗内联定位**：`v0.8.0` 的 `TextInput` 先支持 Win32 `WM_IME_CHAR` / `WM_CHAR` 完整中文提交与光标定位，TSF 预编辑下划线（Composition Underline）明确延后至 `v1.1`（避免 15+ 人日 COM 复杂性阻塞主线）。
3. **离屏纹理缓存渲染节点（`Retainer` / Offscreen RenderTarget Cache）**：v1.0 通过 `DirtyFlags::Paint` + 阴影九宫格缓存满足 95% 性能需求，完整 `RetainerBox` 离屏缓存留待 `v1.1` 游戏高负载场景按需开启。
4. **3D 世界空间曲面 UI（World-Space Diegetic UI）**：v1.0 聚焦 2D 屏幕空间（Desktop + Game HUD），仅通过投影矩阵变换预留 2D 锚点跟随 3D 坐标能力。
5. **所见即所得可视化拖拽 IDE（类似 Qt Designer）**：v1.0 以「代码声明 `.nxml`/`.nss` + 热重载 + F12 实时检查器」为核心工作流，避免陷入低效可视化编辑器维护泥潭。

### 2.2 主动减法清单（Explicit Subtraction List）
- **平时态零污染**：桌面灵动岛折叠态严禁塞入设置/主题/截图等低频按钮，仅保留「一瞥即知」核心状态。
- **零说明书直觉**：严禁在主舞台放置大段操作提示文字墙或常驻静态装饰标签；交互提示统一收拢至 `450ms` 延迟 Tooltip 或空态轻量引导。
- **游戏态零源码术语**：游戏 HUD 示例中严禁出现 `.nxml`、`// Slot`、`HP:` 等程序员内部字段，全部使用玩家沉浸式文案（如「行囊 · 4 / 24」「生命值」）。
- **F12 检查器零常驻开销**：未按下 `F12` 时检查器完全休眠（`0ms` CPU/GPU），不显示任何常驻浮动调试面板。

### 2.3 核心界面唯一视觉焦点与 `design-rag` 提示词资产映射
| 核心界面 / 示例 | 唯一视觉焦点（Single Visual Focal Point） | 关联 `design-rag` 合成资产 ID |
|---|---|---|
| **F12 实时检查器浮层** | 选中元素的实时 1px 高亮框与右侧盒模型/计算样式面板 | `novaui-f12-live-inspector-overlay`（`E:\Design\prompts\composed\novaui-f12-live-inspector-overlay.md`） |
| **双主题控件库展示页** | 居中对齐的 Dark/Light 双主题七态交互卡片矩阵 | `novaui-control-library-theme-showcase`（`E:\Design\prompts\composed\novaui-control-library-theme-showcase.md`） |
| **Example 1: NovaShell 桌面外壳** | 顶部流体灵动岛 + 右键四分区毛玻璃菜单 | `comp-macos-sonoma-and-arpg-hud-benchmark` |
| **Example 2: 3A ARPG 游戏 HUD** | 居中 4×6 稀有度背包网格与底部径向冷却技能栏 | `comp-macos-sonoma-and-arpg-hud-benchmark` |
| **Example 3–5: 设置台 / 虚拟列表 / 动效演练场** | 单一主操作画布（设置实时预览 / 万级列表平滑滚动 / 弹簧曲线实时交互） | `novaui-control-library-theme-showcase` |

---

## 3. 竞品差距回溯与全量需求落地映射（覆盖 `01` 中 4 项高优能力）

| 来源（`01-COMPETITOR-ANALYSIS.md`） | 能力项 | 本 PRD 处置结论 | 目标版本 |
|---|---|---|---|
| MVVM 派生属性 | `Computed<T>` 自动依赖追踪 | **纳入 P0**（`REQ-02`） | `v0.6.0` |
| 平台抽象层 PAL | `IPlatformServices`（剪贴板/光标/拖拽/系统偏好） | **纳入 P0**（`REQ-04`） | `v0.7.0` |
| 输入法与焦点域 | `FocusScope`（模态囚禁/回溯/手柄导航）纳入 P0；TSF 预编辑下划线延后 | `FocusScope` 纳入 **`REQ-06`**；TSF 预编辑延后 `v1.1`（见 2.1） | `v0.8.0` / `v1.1` |
| 离屏渲染缓存 | `Retainer` 离屏纹理缓存 | **显式延后至 `v1.1`**（见 2.1，由阴影缓存+脏重绘覆盖 v1.0） | `v1.1` |

---

## 4. 功能需求详细规格（`REQ-01` ~ `REQ-11`）

### `REQ-01` [P0 / v0.6.0] 声明式模板与样式引擎（`.nxml` + `.nss` + 热重载）
- **入口与前置条件**：应用初始化加载 `.nxml` 视图与 `.nss` 主题样式表；开发期开启 `FileWatcher`。
- **规格细则**：
  1. `.nxml` 支持声明式嵌套、`id`、`class`、`data-*` 扩展属性（如 `data-shell-cmd`、`data-app-url`）、`{Binding Path}` 单/双向绑定与 `@Event="CommandName"` 事件委托。
  2. `.nss` 支持 `:hover`、`:active`、`:focus`、`:disabled` 伪类，支持 CSS 变量（`--accent-primary`、`--surface-glass`）一键切换 Dark/Light 主题。
  3. 热重载在文件保存后 `< 150ms` 内增量应用样式或重建受影响子树，**保留当前窗口尺寸与 ViewModel 状态**；若 `.nxml`/`.nss` 存在语法错误，**拒绝覆盖当前有效画面**并在 Toast/日志中报告精确行号。

### `REQ-02` [P0 / v0.6.0] MVVM 数据绑定与 `Computed<T>` 派生依赖
- **规格细则**：
  1. 提供 `Observable<T>`、`Computed<T>`（自动采集读取过的 `Observable` 依赖，任一上游变更触发懒重算并自动去重）、`ObservableList<T>`（增量 `Insert/Remove/Move/Reset` 通知，禁止全量重建）与 `Command`。
  2. 所有订阅内部持有 `ElementHandle` 弱代际句柄；节点销毁时自动解绑，**允许在 `OnUnmount` 或回调内部重入修改集合而不崩溃**。

### `REQ-03` [P0 / v0.6.0] 四层八核 `AnimationEngine` 动画驱动引擎
- **规格细则**：
  1. **L1 数学求解**：`Lerp`、`CubicBezier`、预乘 Alpha 颜色插值、`Spring`（4 子步 RK2/Semi-Implicit Euler 阻尼弹簧）、`Decay`、`RubberBand`。
  2. **L2 轨迹与绑定**：`KeyframeTrack` + `PropertyBinder`（基于 `ElementHandle` 零 UAF，写入非破坏性动画覆盖层，区分 `PaintOnly` 与 `LayoutAffecting` 脏路径）。
  3. **L3 编排与状态机**：`Timeline`（`Parallel/Sequence/Stagger/Loop/Seek`）+ `AnimStateMachine`（冲突仲裁：`Retarget` 继承当前速度零跳变 / `Replace` / `Additive`）。
  4. **L4 调度与兜底**：`AnimationClock`（`dt <= 0.05s` 钳制、3 通道 `UI_Unscaled / Game_Scaled / RealTime`、`ReducedMotion` 全局降级为 `<= 80ms` 淡入淡出）+ `ActiveTrackScheduler`（空闲池为空时自动停止 Tick 实现 0fps 休眠）。

### `REQ-04` [P0 / v0.7.0] 双模视口、PAL 服务与 `IPopupPresenter` 跨模式浮层
- **规格细则**：
  1. **`ViewportMetrics` 多屏异构 DPI**：响应 `WM_DPICHANGED`，在 100% / 125% / 150% / 200% 屏幕间拖拽窗口时自动重算逻辑坐标与字体缩放，无模糊、无错位。
  2. **`IPlatformServices`（PAL）**：统一提供剪贴板（UTF-8 文本读写，超 `1MB` 截断并提示）、系统光标切换、OS 文件拖拽接入（`WM_DROPFILES`）与系统 `ReducedMotion` / Dark-Light 主题探测。
  3. **`IPopupPresenter` 与 `No-Activate`**：
     - 桌面模式浮层（灵动岛展开面板、ContextMenu、Tooltip、ComboBox 下拉）默认启用 `No-Activate`，呼出/点击不抢占后台 IDE 或浏览器焦点。
     - 4 边视口自动翻转防溢出（右/底边缘空间不足时自动向左/上翻转）。

### `REQ-05` [P0 / v0.7.0] 统一输入事件管道、手势与拖拽（`EventReply`）
- **规格细则**：
  1. 完整支持 `Tunnel (Preview)` -> `Target` -> `Bubble` 三阶段路由，处理函数返回 `EventReply { consumed, needsRedraw, capturePointer }`。
  2. **拖拽（Drag & Drop）**：按下后移动距离 `>= 4px` 触发 `DragStart`（低于 4px 视为 Click，防手抖误拖）；渲染半透明 Ghost 预览层；支持 `Esc` 或窗口失焦（`Alt+Tab`）**无条件取消拖拽并复位**。
  3. **悬停防误触**：支持配置 `HoverIntentDelayMs`（屏幕顶部边缘默认 `160ms`）与 `LeaveDebounceMs`（默认 `380ms`）。

### `REQ-06` [P0 / v0.8.0] 复合控件库与 `FocusScope` 焦点域
- **规格细则（全部控件必须完整实现 7 态：Default / Hover / Active / Focus / Disabled / Loading / Empty-Error）**：
  1. **`TextInput`**：支持 UTF-8 光标移动、Shift 选区、Ctrl+A/C/V/X/Z/Y、单次粘贴 `> 100KB` 自动安全截断至 `64KB` 保护、Win32 中文 IME 提交、`Disabled` 不可编辑与 `Error` 红框校验提示。
  2. **`ContextMenu`**：支持数据驱动多分区（如：文件操作 / 开发扩展 / 视图与快捷 / 危险操作），禁止硬编码菜单项；支持 `↑/↓/Enter/Esc` 键盘导航、右侧快捷键对齐、`Disabled` 置灰跳过与 4 边防溢出。
  3. **`ComboBox` / `Slider` / `Dialog` / `Tooltip` / `Toast`**：
     - `Tooltip`：默认 `450ms` 悬停延迟、4 边自动翻转，支持富卡片（如游戏装备属性对比绿 `+` / 红 `-`）。
     - `Toast`：最多同屏堆叠 `3` 条（超出自动淘汰最早一条），默认 `3.0s` 自动消失，鼠标悬停暂停倒计时，支持「撤销（Undo）」操作按钮。
  4. **`VirtualizingList`**：视口外仅维持上下各 `2` 项缓冲池，10,000 项列表内存 `O(visible)`，滚动时同步更新 `FocusScope` 边界自动滚入视野。
  5. **`FocusScope`**：支持 `Tab / Shift+Tab`、`Trap`（模态弹窗内循环不漏出）、`Restore`（弹窗关闭后焦点精准回归触发按钮）与游戏手柄 `D-Pad / Left Stick` 四向几何导航。

### `REQ-07` [P0 / v0.8.0] F12 实时调试检查器（DevTools Overlay）
- **规格细则**：
  1. 未开启时 `0ms` CPU/GPU 额外开销；按下 `F12` 呼出半透明停靠面板（符合 `novaui-f12-live-inspector-overlay` 规格）。
  2. 支持「拾取元素（Pick）」、实时视觉树浏览、盒模型（Margin/Border/Padding/Content）数值内联微调（`Live Preview`）、计算后 `.nss` 规则溯源与活跃 `AnimationEngine` 轨道查看。
  3. 开启状态下每帧自身开销 `< 0.5ms`。

### `REQ-08` [P0 / v0.9.0] D3D12 游戏渲染后端与双模并发提交
- **规格细则**：
  1. 实现 `IRenderBackend` 的 `D3D12` 后端：支持动态合批（典型 200 节点 HUD 单帧 DrawCall `<= 15`）、裁剪矩形栈、圆角抗锯齿 SDF Shader、阴影九宫格渲染与 **Shelf/Row Packing + Epoch Reset** 动态字形/图标图集。
  2. 支持 `GameSingleThread` 与 `GameMultiThread`（`N = maxFramesInFlight` 环形 `ChunkedArena` 承载自包含 `RenderSnapshot`，渲染线程消费快照零锁竞争、零 UAF）。
  3. 动态 3D 场景可读性保护：游戏 HUD 文本容器强制提供半透明暗色衬底（`rgba(14,16,22,0.86)`）或 `1px` 轮廓描边，确保在任意明亮 3D 画面上对比度 `>= 4.5:1`。

### `REQ-09` [P1 / v0.9.0] 资源虚拟文件系统（VFS）与热切换
- **规格细则**：支持本地目录与打包归档（`.pak`/ZIP）透明挂载；资源缺失或 PAK 校验损坏时，自动回退至内置占位纹理/默认字体并上报 `Error` 日志，**严禁崩溃**。

### `REQ-10` [P0 / v1.0.0] 5 大官方示范工程（Examples）与开发者文档
- **规格细则**：随 `v1.0.0` 提供 5 个可直接编译运行的官方示例（桌面灵动岛+右键菜单、3A ARPG 背包与技能 HUD、实时预览设置中心、万级数据虚拟列表、弹簧动效与七态控件展厅），以及完整的开发者手册与迁移指南。

### `REQ-11` [P1 / v0.7.0–v1.0.0] 无障碍与可访问性基础（ReducedMotion & 键盘全闭环）
- **规格细则**：所有核心交互支持纯键盘闭环操作；响应系统 `ReducedMotion` 偏好自动将弹簧动效切换为轻量淡入淡出；全套内置主题保证前景/背景对比度 `>= 4.5:1`，数字读数强制 `tabular-nums`。

---

## 5. 核心交互状态机（Mermaid）

### 5.1 手势与拖拽状态机（Drag & Drop State Machine）
```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> PointerDown : MouseDown / PrimaryBtn
    PointerDown --> ClickTriggered : MouseUp (dist < 4px)
    ClickTriggered --> Idle : Emit OnClick
    PointerDown --> Dragging : MouseMove (dist >= 4px) / CapturePointer
    Dragging --> Dragging : MouseMove (Update Ghost & HitTarget)
    Dragging --> DropCommitted : MouseUp on Valid DropTarget
    Dragging --> DragCancelled : KeyDown(Esc) / Alt+Tab / WindowBlur / MouseUp(Invalid)
    DropCommitted --> Idle : Emit OnDrop & ReleaseCapture
    DragCancelled --> Idle : Spring Return / ReleaseCapture
```

### 5.2 浮层与模态焦点栈状态机（Overlay & FocusScope Stack）
```mermaid
stateDiagram-v2
    [*] --> BaseViewport : Focus in App / Background
    BaseViewport --> NonModalOverlay : Open ContextMenu / Tooltip / ComboBox (No-Activate)
    NonModalOverlay --> BaseViewport : ClickOutside / Esc / ItemSelected (Restore Focus)
    BaseViewport --> ModalTrapped : Open Dialog (FocusScope=Trap, Save PrevFocus)
    ModalTrapped --> ModalTrapped : Tab / Shift+Tab (Cycle Inside Modal Only)
    ModalTrapped --> BaseViewport : Confirm / Cancel / Esc (Restore PrevFocus)
```

---

## 6. 边界与异常防御矩阵（Boundary & Exception Matrix）

| # | 异常 / 边界场景 | 预期防御行为（强制要求） | 关联需求 |
|---|---|---|---|
| 1 | **`OnUnmount` 或回调中重入修改 `ObservableList`** | 使用延迟快照队列安全迭代，严禁迭代器失效崩溃；`ElementHandle` 失效后静默跳过回调。 | `REQ-02` |
| 2 | **`TextInput` 单次粘贴 `> 100KB` 或含非法 UTF-8 字节** | 截断至 `64KB` 上限并替换非法 UTF-8 序列为 `U+FFFD`，弹出轻量 Toast 提示，不卡死主线程。 | `REQ-06` |
| 3 | **中文 IME 组合输入中途失焦（Blur / 切窗）** | 自动终止当前组合态并清理临时缓冲区，防止下次聚焦残留幽灵字符。 | `REQ-06` |
| 4 | **拖拽中途按下 `Esc` 或 `Alt+Tab` 切换窗口** | `WM_CAPTURECHANGED` / `WM_KILLFOCUS` 立即触发 `DragCancelled`，释放指针捕获、销毁 Ghost、原位复原。 | `REQ-05` |
| 5 | **异构多屏（100% ↔ 150% DPI）跨屏拖拽与浮层弹出** | 动态读取目标屏 `ViewportMetrics`，重新计算浮层 4 边翻转坐标，禁止跨屏裁切或字体发虚。 | `REQ-04` |
| 6 | **`.nxml`/`.nss` 热重载语法错误** | 事务性解析失败时保留上一帧有效 UI 树，Toast 提示文件名+行号，修正后自动恢复。 | `REQ-01` |
| 7 | **资源 PAK 损坏或图标路径缺失** | 回退至内置 16×16 棋盘格占位纹理与系统默认字体，上报错误事件，严禁 `nullptr` 解引用崩溃。 | `REQ-09` |
| 8 | **系统挂起/断点恢复导致超大 `dt`（如 `dt = 12.0s`）** | `AnimationClock` 强制将单帧 `dt` 钳制在 `<= 0.05s`，防止弹簧 ODE 数值爆炸飞出屏幕。 | `REQ-03` |
| 9 | **危险操作误触（如菜单点击「移到回收站」或清空灵动岛）** | 弹出带「撤销（Undo）」按钮的 `3.0s` Toast，点击撤销立即无损恢复原状态。 | `REQ-06` |
| 10 | **窗口缩小至极小尺寸（如 `< 120×80px`）或零尺寸最小化** | 最小化时挂起布局与渲染（0 DrawCall）；极小尺寸下文本自动省略号截断，禁止文字互相重叠或越界溢出。 | `REQ-04` |

---

## 7. 验收标准（12 条可测 Given-When-Then AC）

- **AC-01（热重载无损性）**：`Given` 应用正处于运行态且 ViewModel 已有用户数据，`When` 修改 `.nss` 圆角或主题色并保存，`Then` `< 150ms` 内画面生效且 ViewModel 状态不丢失；若注入非法语法，画面保持原状并给出精确行号报错。
- **AC-02（`Computed<T>` 自动追踪与零泄漏）**：`Given` `Computed<int>` 依赖两个 `Observable<int>`，`When` 任一源变更，`Then` 派生值自动更新且仅通知一次；`When` 绑定该值的 `UIElement` 销毁后源再次变更，`Then` 无 UAF 崩溃且订阅计数归零。
- **AC-03（动画中断重定向与零重排）**：`Given` 灵动岛正在从展开态收起（速度 `v < 0`），`When` 中途鼠标重新悬停触发重新展开，`Then` `AnimationEngine` 按 `Retarget` 继承当前速度平滑折返无位置跳变；`When` 仅执行 `opacity/scale` 动画，`Then` Yoga `LayoutCount == 0`。
- **AC-04（桌面静默 0fps 与 `No-Activate`）**：`Given` 前台焦点位于记事本/IDE 编辑器且光标闪烁，`When` 悬停/点击灵动岛或呼出右键菜单，`Then` 前台编辑器光标保持闪烁不丢失焦点；`When` 所有动画结束进入静默态 5 秒，`Then` 进程 CPU 占用 `< 0.5%` 且 `RenderFrameCount` 增量为 `0`。
- **AC-05（防误触悬停延迟）**：`Given` 灵动岛处于折叠态，`When` 鼠标快速掠过顶部区域（停留 `< 160ms`），`Then` 灵动岛保持折叠不误展开；`When` 稳定悬停 `>= 160ms`，`Then` 弹簧平滑展开并按内容动态调整总高度。
- **AC-06（拖拽取消与撤销闭环）**：`Given` 用户在游戏背包或桌面拖起某物品移动 `>= 4px`，`When` 按下 `Esc` 或 `Alt+Tab` 切窗，`Then` 拖拽立即取消、Ghost 销毁、物品归位；`When` 在右键菜单执行「移到回收站」，`Then` 弹出 `3.0s` 可撤销 Toast，点击撤销后原项恢复。
- **AC-07（复合控件 7 态完备性）**：`Given` 打开控件库展示页（Dark 与 Light 双主题），`When` 逐一检验 Button / TextInput / ContextMenu / ComboBox / InventorySlot，`Then` 全部完整呈现 **Default、Hover、Active（按压反馈）、Focus（清晰焦点环）、Disabled（不可交互置灰）、Loading（骨架/加载态）、Empty/Error（空态引导与报错态）** 七态，零截断、零双重边框。
- **AC-08（`VirtualizingList` 万级性能）**：`Given` 绑定 10,000 条数据的 `VirtualizingList`，`When` 拖拽滚动条快速滚动，`Then` 内存中活跃子元素数始终 `<= visibleCount + 4`，帧时间稳定 `< 1.0ms`，且键盘 `↑/↓` 导航到视口边界时自动滚入视野。
- **AC-09（F12 检查器预算红线）**：`Given` 启用 DevTools 编译选项的运行中应用，`When` 未按 `F12` 时，`Then` DevTools 额外帧耗时 `== 0ms`；`When` 按下 `F12` 拾取元素并修改 `padding`，`Then` 实时预览生效且检查器自身帧耗时 `< 0.5ms`。
- **AC-10（D3D12 零热路径分配与图集回收）**：`Given` D3D12 游戏 HUD 场景包含 200 个动态节点与每帧变化的冷却倒计时，`When` 连续运行 1000 帧，`Then` 帧热路径堆分配 `allocCount == 0`、`CPU 构建 < 0.8ms`；当字形图集写满时触发 `Shelf/Row Packing + Epoch Reset` 自动清理重建，无花屏无泄漏。
- **AC-11（动态 3D 背景对比度与可读性）**：`Given` 游戏 HUD 叠加在纯白/高亮 3D 场景之上，`When` 切换 Dark 与 Light 主题并检测所有 HUD 文本与冷却数字，`Then` 所有文字均具备衬底或描边，前景/背景对比度 `>= 4.5:1`，且所有数字使用 `tabular-nums` 零左右抖动。
- **AC-12（1:1 原型与实机视觉 QA 放行门禁）**：`Given` [novaui_dualmode_prototype.html](file:///E:/MyProject/NovaUI/docs/prototype/novaui_dualmode_prototype.html) 与实机程序构建完成，`When` 截取 Desktop Dark/Light 与 Game Dark/Light 至少 4 张真实运行画面并交由 `chief-experience-officer` 与 `ux-autopilot-auditor` 使用 `read_file` 审查，`Then` 零像素级瑕疵、零截断、零未闭环交互，双方明确给出 `PASS` 裁决后方可放行。
