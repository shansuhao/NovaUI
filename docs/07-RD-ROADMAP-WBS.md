# 07 · NovaUI 研发规划、WBS 任务拆解与 RAID 风险台账

> **文档角色**：PMO / 技术交付经理 × 首席架构师  
> **版本周期**：`v0.5.0（已完成） → v0.6.0 → v0.7.0 → v0.9.0 → v1.0.0`

---

## 一、Stage-Gate 里程碑路线图

```mermaid
flowchart LR
    M1["v0.1.0 (已达成)<br/>MVP 内核 + 菜单"] --> M2["v0.5.0 (当前基线)<br/>级联 + 10k 虚拟化 + 控件 + 热重载"]
    M2 --> M3["v0.6.0 (Gate 2)<br/>7 大基础引擎微内核解耦"]
    M3 --> M4["v0.7.0 (Gate 3)<br/>桌面工业化 + F12 Inspector"]
    M4 --> M5["v0.9.0 (Gate 4)<br/>D3D12 游戏后端 + 开源打包 CI"]
    M5 --> M6["v1.0.0 (Gate 5)<br/>ABI 冻结 + 5 大官方示例发布"]
```

---

## 二、WBS 详细工作分解与关键路径（CPM）

| 阶段 | WBS 任务包 | 核心交付物 | 预估工作量 | 准出验收门禁（DoD） |
| :--- | :--- | :--- | :---: | :--- |
| **v0.6.0<br/>微内核引擎解耦** | **W1.1** `EventEngine`（Tunnel/Bubble + `FReply` + `HitTestGrid` + `HoverIntent`）<br>**W1.2** `AnimationEngine`（全局活跃轨道 + `timeScale`）<br>**W1.3** `ComponentEngine`（`CompiledTemplate` AST + `ElementPool` + 生命周期）<br>**W1.4** `SystemScheduler`（3 级优先级 `UiDispatcher` + 双模式 `ExecutionMode`） | 4 大引擎独立头文件/源码 + `UIDocument` Facade 兼容层 | 5–7 人日 | 7/7 现有单测零回归 + 新增引擎单测全绿；`VirtualizingList` 滚动 0 次 XML 重解析 |
| **v0.7.0<br/>桌面工业化** | **W2.1** 标准可缩放 `WindowHost` + 虚拟 `Overlay/Modal` 栈 + `Z-Index`<br>**W2.2** 布局补齐（`position: absolute` + 2D `Grid`）<br>**W2.3** `TextInput` 精确 `HitTestPoint` + `Ctrl+C/V/X` 剪贴板 + 多行折行 + `DragDropSession`<br>**W2.4** `Invalidation (L/P/U)` 脏缓存 + GPU 阴影 9-Slice 纹理缓存 + `IResourceProvider`<br>**W2.5** 复合控件（`TabView`/`ComboBox`/`CheckBox`/`ProgressBar`/`Toast`）+ **F12 Inspector** | `NovaUI::Win32D2D` 工业化升级 + Inspector 叠层 | 8–10 人日 | 迁移 `NovaShell` 的 `NovaSettings`/`NovaDock` 实机跑通 + 144Hz 拖拽帧耗时 `< 2ms` |
| **v0.9.0<br/>游戏后端与开源就绪** | **W3.1** `NovaUI::D3D12` 后端（HLSL Instanced SDF + Skyline 字形图集 + `NineSlice`）<br>**W3.2** 2D 空间手柄/方向键 `FocusGraph` + `GameViewportHost`（SafeArea + 防穿透）<br>**W3.3** `ITranslationProvider` i18n 钩子 + CMake `install`/`find_package` + GitHub Actions CI | `backends/d3d12/` + CI 流水线 + 完整中英文文档 | 7–9 人日 | 在 `D3D12Learn` / `nature-force-rpg` 中实机 120fps 跑通 HUD + 4×6 背包，每帧堆分配 = 0 |
| **v1.0.0<br/>正式发布** | **W4.1** 语法与 ABI 稳定性审计、性能压测基线报告<br>**W4.2** 5 大官方 `examples/` 套件（Dock、灵动岛、设置面板、文件管理器、游戏 HUD） | 1.0 Release Tag + 完整文档站 | 4–5 人日 | 全量 CI + 视觉回归通过，正式公开开源 |

---

## 三、RAID 风险与缓解台账

| 类型 | ID | 描述 | 严重度 | 缓解与应急预案 |
| :--- | :--- | :--- | :---: | :--- |
| **Risk** | **R-01** | 微内核重构（`v0.6`）破坏现有 `UIDocument` 调用方与测试 | 高 | 严格保持 `UIDocument` Facade 门面 API 不变，每拆一个引擎跑一次 `ctest` 回归 |
| **Risk** | **R-02** | D3D12 端中文字形图集显存暴涨（CJK 字符集大） | 中 | 采用 **按需动态光栅化 + Skyline-BL 2048×2048 R8 单通道图集 + 帧号 LRU 淘汰**，单张图集仅占 **4MB 显存**即可承载 4,000+ 常用汉字 |
| **Risk** | **R-03** | 多窗口与 Overlay 弹出层在多屏不同 DPI（100% + 150%）下坐标漂移 | 中 | 所有核心布局统一采用逻辑 DIP，仅在 `WindowHost` / `IRenderBackend` 边界乘以 `dpiScale`，响应 `WM_DPICHANGED` 自动重算 |
| **Dependency** | **D-01** | 游戏后端联调依赖 `D3D12Learn` / `nature-force-rpg` 渲染管线 | 低 | 先在 `NovaUI` 仓库内建最小独立 D3D12 窗口 Demo 验证渲染与单测，再零摩擦嵌入业务游戏工程 |
