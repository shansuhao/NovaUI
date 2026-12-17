# NovaUI 工业级架构与研发文档总导航（Master Index）

> **项目标识 (`slug`)**：`novaui`  
> **代码仓库**：`E:\MyProject\NovaUI` / https://github.com/shansuhao/NovaUI （`Public` · MIT License）  
> **当前版本**：**`v3.2.0`（Win32 DLL SDK 二进制隔离 · Spring Boot IoC/DI/AOP · WPF+Qt+Slate 融合事件引擎 · 16 种渲染模型策略 · 9 模块瘦身 CMake · 29/29 CTest PASS）**  
> **Gate 1 / Gate 2 三方独立复审状态**：**全部 `PASS`**（`arch-critic` **8.7/10** · `pm-critic` **9.0/10** · `ux-autopilot-auditor` **9.4/10** · 0 阻塞项）

---

## 核心交付文档全集（v2.0 复审定稿）

| 序号 | 文档名称 | 牵头角色 | 核心内容 |
| :-: | :--- | :--- | :--- |
| **00** | [00-context/glossary.md](./00-context/glossary.md) | 架构师 × PM | **统一领域术语与口径词典**：锁定 15 组权威术语与禁用别名（`EventReply`、`ViewportMetrics`、`IPopupPresenter`、`ExecutionMode`、`ChunkedArena`、`Shelf/Row Packing + Epoch Reset` 等），作为全套文档与源码单一真理源 |
| **01** | [01-COMPETITOR-ANALYSIS.md](./01-COMPETITOR-ANALYSIS.md) | 架构师 × PM | **竞品官方文档全景分析**：完整拆解 Qt 6 / WPF + Avalonia / Unreal Slate / Unity UI Toolkit / RmlUi 6.0 官方文档，归纳 **16 大工业级子系统** 并诚实对标 NovaUI 缺口与差异化优势 |
| **02** | [02-PRD-REQUIREMENTS.md](./02-PRD-REQUIREMENTS.md) | PM × 需求经理 | **产品需求规格说明书 (PRD-001 v2.0)**：Out of Scope & 主动减法清单、11 条工程化 REQ（含 `Computed<T>` / PAL / `FocusScope`）、双状态机、10 项边界异常矩阵、12 条 Given-When-Then AC 与 `design-rag` 提示词资产映射 |
| **03** | [03-ARCHITECTURE-DESIGN.md](./03-ARCHITECTURE-DESIGN.md) | 首席架构师 | **架构设计文档与图谱 (v2.0)**：5 层 5-Target 架构、双模并发与零 UAF 模型（`N`-Frames-In-Flight `ChunkedArena` + `DeferredReleaseQueue`）、最小 C++20 契约、4 层 8 核 `AnimationEngine`、`HitTestGrid` 4 重修复与 3 步 Strangler Fig 迁移路线 |
| **04** | [04-UX-UI-DESIGN-SPEC.md](./04-UX-UI-DESIGN-SPEC.md) | 体验官 × 设计师 | **产品交互与视觉设计规范 (v2.0)**：唯一视觉焦点与减法清单、WCAG >= 4.5:1 Dark/Light `.nss` Token、同心圆角、No-Activate 防误触、4 分区右键菜单、键鼠/手柄映射与七态完备性矩阵 |
| **05** | [05-DEV-STANDARDS.md](./05-DEV-STANDARDS.md) | 研发架构师 | **产品开发规范文档**：6 大 C++20 工程红线、目录/命名/CMake 规范与 PR 质量门禁 |
| **06** | [06-DEVELOPER-LLD-MANUAL.md](./06-DEVELOPER-LLD-MANUAL.md) | 核心研发 | **详细开发说明书 (LLD v2.0)**：与 `03` 1:1 对齐的 CMake `v0.6.0` 接入、UTF-8 `ITextEngine` / `IRenderBackend` 契约、Win32 栈缓冲零堆分配转换与无头回归测试指南 |
| **07** | [07-RD-ROADMAP-WBS.md](./07-RD-ROADMAP-WBS.md) | PMO × 架构师 | **研发路线图、WBS 与门禁治理 (v2.0)**：连续版本规划（`v0.6 → v0.7 → v0.8 → v0.9 → v1.0`，`69d + 20% = 83d`）、FS/SS 依赖与 CPM、解耦 Stage-Gate（G1–G6）、CI 性能门禁与 RAID 风险台账 |
| **08** | [08-LEDGER-AND-FEATURE-MATRIX.md](./08-LEDGER-AND-FEATURE-MATRIX.md)<br>[NovaUI_Master_Ledger_v1.0.0.xlsx](./NovaUI_Master_Ledger_v1.0.0.xlsx) | PMO × 架构师 | **需求台账、研发任务台账与框架完整功能清单**：4-Sheet 可编辑 Excel 总台账（动态公式仪表板 + 17 项需求 + 15 项任务 + 30 项框架功能清单）与 1:1 同步 Markdown 总表 |
| **手册** | [DEVELOPER_GUIDE.md](./DEVELOPER_GUIDE.md) | 架构师 × 研发 | **NovaUI `v1.0.0` 官方开发手册（7 大章节）**：用途与 5 分钟快速上手、内容大纲、6 大 Target 核心原理、API/SDK 实战（含 `Diagnostics` 四档配置与 `NovaUI::IO`）、6 大扩展路径、协同者规范与 MIT 开源声明 |
| **原型** | [novaui_dualmode_prototype.html](./prototype/novaui_dualmode_prototype.html) | 交互原型设计师 | **1:1 可交互双模原型 (v2.0)**：经 4 张实机浏览器截图（[桌面深色](./images/proto_desktop_dark_menu.png) / [桌面浅色](./images/proto_desktop_light.png) / [游戏深色](./images/proto_game_dark_tooltip.png) / [游戏浅色](./images/proto_game_light_empty.png)）像素级核验通过 |
| **规范 1** | [FRAMEWORK_ARCHITECTURE_STANDARD.md](./FRAMEWORK_ARCHITECTURE_STANDARD.md) | 架构师 × 研发 | **NovaUI v3.1 框架架构与研发宪法**：R1–R5 五大铁律、基础库全封装矩阵、Spring Boot 风格零侵入扩展（虚函数 `On_${EventName}` + 函数指针/Lambda 双轨绑定）、7 模块 CMake 瘦身与职责划分 |
| **规范 2** | [PLUGIN_AND_DEPENDENCY_STANDARD.md](./PLUGIN_AND_DEPENDENCY_STANDARD.md) | 架构师 × 研发 | **三方库隔离与插件化开发规范**：依赖防火墙（`PRIVATE` 链接隔离）、`INovaPlugin` SPI 骨架、自定义插件目录结构与准入评审清单 |
| **规范 3** | [RENDERING_MODELS_SPECIFICATION.md](./RENDERING_MODELS_SPECIFICATION.md) | 架构师 × 图形引擎 | **16 种跨平台商用渲染模型规范**：全面覆盖桌面（Win32/macOS/Linux）、嵌入式（LVGL/RTOS/HMI）、游戏（HUD/Deferred/ImGui）、移动端（Android/iOS/Impeller）与跨平台 16 种渲染模型设计、选型矩阵与 `RenderModelRegistry` API |
