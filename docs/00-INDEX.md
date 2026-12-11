# NovaUI 工业级架构与研发文档总导航（Master Index）

> **项目标识 (`slug`)**：`novaui`  
> **代码仓库**：`E:\MyProject\NovaUI` / https://github.com/shansuhao/NovaUI （`Private` · MIT License）  
> **当前版本**：`v0.5.0`（已构建通过，7/7 CTest PASS） → 下一里程碑 `v0.6.0`（微内核引擎解耦）

---

## 核心交付文档全集（按研发全生命周期排列）

| 序号 | 文档名称 | 牵头角色 | 核心内容 |
| :-: | :--- | :--- | :--- |
| **01** | [01-COMPETITOR-ANALYSIS.md](./01-COMPETITOR-ANALYSIS.md) | 架构师 × PM | **竞品官方文档全景分析**：完整拆解 Qt 6 (15模块) / WPF (14模块) + Avalonia / Unreal Slate (14模块) / Unity UI Toolkit (12模块) / RmlUi 6.0 (12模块) 官方文档，归纳 **16 大工业级子系统** 并诚实对标 NovaUI 缺口与差异化优势 |
| **02** | [02-PRD-REQUIREMENTS.md](./02-PRD-REQUIREMENTS.md) | PM × 需求经理 | **产品需求分析说明书 (PRD-001)**：Desktop Shell & Game UI 双场景 Personas/JTBD、Kano/MoSCoW 需求池、运行/输入消费状态机、边界异常矩阵与 Given-When-Then AC |
| **03** | [03-ARCHITECTURE-DESIGN.md](./03-ARCHITECTURE-DESIGN.md) | 首席架构师 | **产品架构设计文档与架构图谱**：5 层 9 模块收敛、技术栈选型权衡、核心数据结构（热冷分离/稀疏属性表/`FrameArena`/`HitTestGrid`/`CompiledTemplate`）、7 大核心算法、9 大设计模式与全引擎协作时序图 |
| **04** | [04-UX-UI-DESIGN-SPEC.md](./04-UX-UI-DESIGN-SPEC.md) | 体验官 × 设计师 | **产品设计分析、交互说明与 UI 规范**：双场景视觉语言、Design Tokens、160ms 防误触、弹簧物理参数表与七态完备性清单 |
| **05** | [05-DEV-STANDARDS.md](./05-DEV-STANDARDS.md) | 研发架构师 | **产品开发规范文档**：6 大 C++20 工程红线、目录/命名/CMake 规范与 PR 质量门禁 |
| **06** | [06-DEVELOPER-LLD-MANUAL.md](./06-DEVELOPER-LLD-MANUAL.md) | 核心研发 | **详细开发说明书 (LLD)**：CMake 接入、三分离开发流、自定义 D3D12 `IRenderBackend` 实现指南、跨线程与热重载接入、无头测试与视觉回归 |
| **07** | [07-RD-ROADMAP-WBS.md](./07-RD-ROADMAP-WBS.md) | PMO × 架构师 | **研发规划、WBS 与 RAID 风险台账**：`v0.5 → v0.6 → v0.7 → v0.9 → v1.0` Stage-Gate 排期、人日估算、准出门禁与风险缓解 |
| **原型** | [novaui_dualmode_prototype.html](./prototype/novaui_dualmode_prototype.html) | 交互原型设计师 | **1:1 可交互 H5 双场景高保真原型**：双击浏览器实操 Desktop Shell（灵动岛 160ms 防误触 + 文件拖放暂存架 + 鱼眼 Dock + 分组菜单）与 Game HUD（延迟扣血条 + 4×6 拖拽背包 + 技能 CD + FocusGraph + 实时导出 C++ 物理参数） |
