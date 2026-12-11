# 02 · NovaUI 产品需求分析说明书（PRD-001）

> **文档角色**：产品经理 × 需求分析师 × 首席架构师拉通产出  
> **产品版本**：`NovaUI v0.5.0 → v1.0.0`  
> **关联调研**：[01-COMPETITOR-ANALYSIS.md](./01-COMPETITOR-ANALYSIS.md)

---

## 一、产品愿景与目标定位

打造一款 **MIT 开源、极简轻量（Release ~1.2MB 零外部 DLL）、原生 C++20 声明式 UI 框架**，用**同一套 `.nxml` + `.nss` + MVVM 研发范式**，同时满足 **Windows 原生桌面外壳/效率工具** 与 **自研 D3D12/Vulkan 游戏 HUD/编辑器** 两大高要求场景。

---

## 二、目标用户画像与核心场景（Personas & JTBD）

| 用户画像 | 核心任务（JTBD） | 核心痛点 | 成功标准 |
| :--- | :--- | :--- | :--- |
| **P1 · C++ 桌面外壳/工具开发者**（如 `NovaShell` 开发者） | 开发常驻桌面的 Dock、灵动岛、右键菜单、文件管理器与设置面板 | Qt 包体大且 LGPL 受限；ImGui 颜值低且常驻费电；TGUI/SFML 无法做真毛玻璃、IME 中文输入法与流畅动画 | 静止 CPU `< 0.5%`，100% 复刻 macOS 级毛玻璃/物理弹簧质感，支持热重载与自定义组件 |
| **P2 · 自研游戏引擎/独立游戏开发者**（如 `D3D12Learn` / `nature-force-rpg`） | 在 D3D12/Vulkan 渲染管线内叠加 120–240Hz HUD、背包、技能栏、对话与 3D 面板 | ImGui 偏调试风难给玩家看；Qt/WPF 无法嵌入游戏 RenderPass；RmlUi 缺少物理动效与现代 MVVM 工具链 | 每帧零堆分配、点击 UI 自动拦截不穿透角色攻击、支持手柄/方向键导航与背包拖拽、DrawCall `< 10` |
| **P3 · 开源框架贡献者 / 业务接入方**（`v0.9` 阶段） | 5 分钟 CMake 接入框架，自定义新控件或新渲染后端，并用调试器快速排障 | 缺乏文档、缺少标准 `find_package` 打包、界面节点多了之后无法可视化排查布局与样式 | `FetchContent` 3 行接入、F12 实时 Inspector、完整中文/英文 LLD 开发说明书与 5 大官方 Example |

---

## 三、功能需求池与优先级分级（Kano + MoSCoW）

基于 [01-COMPETITOR-ANALYSIS.md](./01-COMPETITOR-ANALYSIS.md) 盘点出的 **16 大工业级子系统**，收敛为 `v0.6 → v1.0` 结构化需求池：

| 需求编号 | 所属子系统 | 需求点描述 | Kano 分类 | 优先级 | 目标版本 |
| :--- | :--- | :--- | :---: | :---: | :---: |
| **REQ-01** | 事件委托引擎 | Tunneling → Target → Bubbling 三阶段事件路由 + `EventReply::Handled/Unhandled` 输入消费语义 | 基本型 | **P0** | `v0.6` |
| **REQ-02** | 事件与手势 | 内置 `HoverIntent(160ms/380ms)`、`DoubleClick`、拖拽阈值(4px) 手势状态机 + 2D 空间 `HitTestGrid` | 期望型 | **P0** | `v0.6` |
| **REQ-03** | 组件管理引擎 | `.nxml` 预编译模板 AST (`CompiledTemplate`) + `ElementPool` 对象池 + `OnMount/OnUpdate/OnUnmount` 生命周期 | 基本型 | **P0** | `v0.6` |
| **REQ-04** | 动画与调度引擎 | 全局活跃 `AnimationEngine`（静止 O(0)）+ `timeScale` + 3 级优先级 `UiDispatcher` + 双模式 `ExecutionMode` | 基本型 | **P0** | `v0.6` |
| **REQ-05** | 布局与多窗口 | `position: absolute`、`Grid` 2D 网格、`Z-Index` + 标准可缩放 `WindowHost` + 虚拟 `Overlay/Modal` 栈 | 基本型 | **P0** | `v0.7` |
| **REQ-06** | 文本与数据交换 | `TextInput` 精确 `HitTestPoint` 光标定位 + `Ctrl+C/V/X` 剪贴板 + 多行折行 + 应用内 `DragDropSession`（背包拖拽） | 基本型 | **P0** | `v0.7` |
| **REQ-07** | 渲染与性能缓存 | `Invalidation (L/P/U)` 脏子树缓存 + GPU 阴影 9-Slice 纹理缓存 + `IResourceProvider` (FS/PAK) | 期望型 | **P0** | `v0.7` |
| **REQ-08** | 控件库与调试器 | `TabView` / `ComboBox` / `CheckBox` / `ProgressBar` / `Toast` + **F12 实时 DOM/盒模型/帧耗时 Inspector** | 兴奋型 | **P1** | `v0.7` |
| **REQ-09** | 游戏渲染后端 | **`NovaUI::D3D12` 后端**（HLSL Instanced SDF + DirectWrite/FreeType 字形图集 + `NineSlice` + 动态图集） | 兴奋型 | **P0** | `v0.9` |
| **REQ-10** | 手柄与全球化 | 2D 空间方向键/手柄 D-Pad `FocusGraph` + `ITranslationProvider` i18n 钩子 + CMake `install`/CI | 期望型 | **P1** | `v0.9` |
| **REQ-11** | 生态与示例 | 冻结 1.0 ABI/语法契约，交付 5 大官方 Example（Dock、灵动岛、设置面板、文件管理器、游戏 HUD+背包） | 基本型 | **P1** | `v1.0` |

---

## 四、核心领域状态机与边界异常矩阵

### 4.1 宿主运行与焦点/输入消费状态机

```mermaid
stateDiagram-v2
    [*] --> IdleSleep : "DesktopShell 无动画/无输入 (0fps)"
    IdleSleep --> ActivePump : "OS 输入 / UiDispatcher 唤醒 / 热重载"
    ActivePump --> IdleSleep : "所有动画结束且无脏标记"

    [*] --> ExternalFrame : "GameEmbedded 外部引擎 120-240Hz 驱动"
    ExternalFrame --> InputTunnel : "引擎注入输入事件"
    InputTunnel --> ConsumedByUI : "FReply::Handled (拦截，不穿透游戏场景)"
    InputTunnel --> PassToGame : "FReply::Unhandled (透传给角色控制/相机)"
    ConsumedByUI --> ExternalFrame
    PassToGame --> ExternalFrame
```

### 4.2 边界异常矩阵

| 异常场景 | 预期框架防线（兜底行为） |
| :--- | :--- |
| `.nxml` / `.nss` 热重载保存瞬间文件被编辑器锁定或语法写坏 | 保留上一版有效 DOM 与样式树，输出结构化行号告警日志，**绝不崩溃或白屏** |
| `VirtualizingList` 绑定 0 条数据（Empty）或 100,000 条数据 | 0 条时自动渲染 `<EmptyTemplate>`；100,000 条时仅实例化可视区 `~24` 个节点，内存恒定 `< 2MB` |
| 后台线程并发调用 `UiDispatcher::Post` 时窗口已关闭销毁 | `Post` 安全静默丢弃任务，无悬空 `HWND` 访问或 UAF 崩溃 |
| 游戏内高 DPI / 窗口化 ↔ 全屏切换 / 3D 背景极亮或极暗 | `ViewportMetrics` 触发自动重排；文字与控件通过语义 Token 保证对比度 `>= 4.5:1` |
| 快速划过屏幕边缘组件（`<160ms`） | `HoverIntent` 状态机判定为误触，直接忽略不展开，不抢占当前前台窗口焦点 |

---

## 五、核心验收标准（Given-When-Then AC）

- **AC-01（双模式调度隔离）**：`Given` 同一份 `.nxml`/`.nss` 视图，`When` 分别运行在 `DesktopShell` 静止态与 `GameEmbedded` 120Hz 循环中，`Then` 桌面静止 CPU `< 0.5%`，游戏模式每帧 `RenderFrame` 零堆分配（`allocCount == 0`）。
- **AC-02（输入穿透拦截）**：`Given` 游戏模式下打开模态背包 Overlay，`When` 玩家点击背包内格子或背景遮罩，`Then` `EventEngine` 返回 `EventReply::Handled()`，底层游戏相机/攻击逻辑不收到该次点击。
- **AC-03（万级虚拟化与对象池复用）**：`Given` `VirtualizingList` 绑定 50,000 条记录，`When` 快速滚轮翻页 500 行，`Then` 活跃 `UIElement` 数量始终 `<= 32`，且通过 `ElementPool` 复用零新建节点。
- **AC-04（F12 实时调试）**：`Given` 任意运行中的 NovaUI 窗口，`When` 按下 `F12` 并悬停任意按钮，`Then` 实时高亮其 Margin/Padding/Content 盒模型、生效 `.nss` 规则与单帧 Layout/Paint 毫秒耗时。
