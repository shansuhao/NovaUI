# 07 — NovaUI 研发路线图、WBS 排期与门禁治理（Roadmap & WBS）

> **文档编号**：`WBS-001-NovaUI-v0.6-to-v1.0`  
> **版本**：v2.0（复审整改版 — 修复版本号断层、重估现实人日、解耦版本与 Stage-Gate、对齐 `03` 架构规格）  
> **估算基线**：1 名资深 C++20 工程师全职投入（单位：有效工程人日 `d`，含单测与自检；全局额外预留 **20% 风险缓冲**）。  
> **术语基准**：严格对齐 [glossary.md](file:///E:/MyProject/NovaUI/docs/00-context/glossary.md) 与 [03-ARCHITECTURE-DESIGN.md](file:///E:/MyProject/NovaUI/docs/03-ARCHITECTURE-DESIGN.md)。

---

## 1. 连续版本里程碑全景（`v0.6.0` → `v1.0.0`）

将原超载的 `v0.7.0` 拆分为 **`v0.7.0`（桌面内核工业化）** 与 **`v0.8.0`（复合控件库 + F12 检查器 + FocusScope）**，实现连续平滑演进：

| 版本里程碑 | 核心主题 | 关键交付物 | 净工期（1人） | 含 20% 缓冲 |
|---|---|---|---:|---:|
| **`v0.6.0`** | **核心内核底座与动画引擎（受控 Breaking Change）** | `ElementHandle`、3档 `DirtyFlags`、双模 `ChunkedArena` + `RenderSnapshot`、`Computed<T>`、4层8核 `AnimationEngine`、5-Target CMake 重组 | `14 d` | `17 d` |
| **`v0.7.0`** | **桌面内核工业化（Win32/D2D + PAL + 浮层）** | `ViewportMetrics` 多屏异构 DPI、`IPlatformServices` PAL、`IPopupPresenter`（`No-Activate` + 4边翻转）、`EventReply` + 拖拽手势、`HitTestGrid` 修复版、阴影九宫格缓存 | `16 d` | `19 d` |
| **`v0.8.0`** | **复合控件库、`FocusScope` 与 F12 实时检查器** | `TextInput`（UTF-8/IME/Undo）、4分区 `ContextMenu`、`ComboBox`/`Dialog`/`Tooltip`/`Toast`、`VirtualizingList`、`FocusScope`、F12 `DevTools` 浮层 | `12 d` | `15 d` |
| **`v0.9.0`** | **D3D12 游戏后端、并发渲染与开源就绪** | `D3D12` `IRenderBackend`、SDF 圆角合批、`Shelf/Row Packing + Epoch Reset` 图集、`GameMultiThread` 3帧快照、FreeType+HarfBuzz `ITextEngine`、VFS/PAK | `20 d` | `24 d` |
| **`v1.0.0`** | **正式发布、5 大示范工程与性能认证** | 5 大可编译运行 Example（含桌面外壳与 3A ARPG HUD）、完整开发者手册、CI 零回归性能红线认证 | `7 d` | `8 d` |
| **合计** | **从 v0.5.0 到 v1.0.0 全链路交付** | **完整桌面 + 游戏双模 C++20 UI 框架** | **`69 d`** | **`83 d`** |

---

## 2. WBS 任务拆解、依赖关系（FS/SS）与关键路径（CPM）

### 2.1 `v0.6.0`：核心内核底座与动画引擎（14 d）
| WBS ID | 任务名称 | 工期 | 前置依赖 | 关键路径 | 验收产出 |
|---|---|---:|---|:---:|---|
| `W6.1` | 5-Target CMake 重组（`Core/Win32D2D/D3D12/Headless/DevTools`）与 `L3.0` 基础原语抽离 | `2 d` | — | **★** | 零循环依赖编译通过 |
| `W6.2` | `ElementHandle` 代际句柄 + `UIElement` 紧凑热核与按需冷块重构 | `3 d` | `W6.1 (FS)` | **★** | 单测验证零 UAF |
| `W6.3` | 3 档 `DirtyFlags` + `ChunkedArena`（3 帧环）+ 自包含 `RenderSnapshot` | `3 d` | `W6.2 (FS)` | **★** | `Headless` 热路径 `allocCount == 0` |
| `W6.4` | MVVM `Computed<T>` 自动依赖追踪 + `ObservableList` 增量重入安全 | `2 d` | `W6.2 (FS)` | | 重入单测 100% PASS |
| `W6.5` | 四层八核 `AnimationEngine`（4子步弹簧/`Retarget`/3通道/`PaintOnly`分流） | `4 d` | `W6.3 (SS+1d)` | **★** | 弹簧重定向 & 0fps 休眠单测 PASS |

### 2.2 `v0.7.0`：桌面内核工业化（16 d）
| WBS ID | 任务名称 | 工期 | 前置依赖 | 关键路径 | 验收产出 |
|---|---|---:|---|:---:|---|
| `W7.1` | `ViewportMetrics` 异构多屏 DPI + `IPlatformServices` PAL（剪贴板/光标/拖拽/偏好） | `3 d` | `W6.3 (FS)` | **★** | 100%↔150% 跨屏自测 PASS |
| `W7.2` | `EventReply` 隧道/冒泡路由 + 手势拖拽状态机（4px 阈值/`Esc`/失焦取消） | `3 d` | `W6.2 (FS)` | | 手势取消单测 PASS |
| `W7.3` | `HitTestGrid` 修复版（含 `ScrollContainerId`+`ClipRect`、大浮层线性表、`DynamicHit`） | `3 d` | `W7.2 (FS)` | **★** | 裁剪/动画命中率 100% |
| `W7.4` | `IPopupPresenter` Win32 无焦点窗口（`WS_EX_NOACTIVATE` + 4 边翻转） | `4 d` | `W7.1 (FS)` | **★** | 前台编辑器光标零丢失验证 |
| `W7.5` | 阴影九宫格缓存 + 脏区域裁剪重绘 + 静默 0fps 休眠验证 | `3 d` | `W7.4 (SS+1d)` | **★** | 桌面静默 CPU `< 0.5%` |

### 2.3 `v0.8.0`：复合控件库、`FocusScope` 与 F12 检查器（12 d）
| WBS ID | 任务名称 | 工期 | 前置依赖 | 关键路径 | 验收产出 |
|---|---|---:|---|:---:|---|
| `W8.1` | `FocusScope`（Tab/Trap/Restore/手柄四向导航）与键盘全闭环 | `2 d` | `W7.2 (FS)` | **★** | 模态囚禁与回溯单测 PASS |
| `W8.2` | `TextInput`（UTF-8 光标/选区/Undo-Redo/100KB 截断/Win32 IME 提交） | `3 d` | `W7.1, W8.1 (FS)` | **★** | 中文输入与边界单测 PASS |
| `W8.3` | 4 分区 `ContextMenu` / `ComboBox` / `Dialog` / `Tooltip` / `Toast`（全 7 态） | `3 d` | `W7.4, W8.1 (FS)` | | Dark/Light 7 态视觉走查 PASS |
| `W8.4` | `VirtualizingList`（10k 项虚拟化 + 焦点边界自动滚动） | `2 d` | `W6.4, W8.1 (FS)` | | 10k 项 `< 1.0ms` 基准 PASS |
| `W8.5` | F12 实时 `DevTools` 浮层（视觉树/盒模型 Live Preview/动画轨道，`0ms` 关闭态） | `2 d` | `W8.3 (FS)` | **★** | 开启 `< 0.5ms`，关闭 `0ms` |

### 2.4 `v0.9.0`：D3D12 游戏后端与并发渲染（20 d）
| WBS ID | 任务名称 | 工期 | 前置依赖 | 关键路径 | 验收产出 |
|---|---|---:|---|:---:|---|
| `W9.1` | D3D12 `IRenderBackend` 管线（PSO/RootSig/动态合批/SDF 圆角 Shader） | `6 d` | `W6.3 (FS)` | **★** | D3D12 基础图元渲染 PASS |
| `W9.2` | `ITextEngine` 游戏实现（FreeType + HarfBuzz + MSDF/Gray8） | `5 d` | `W9.1 (SS+2d)` | **★** | 中英混排清晰度验收 PASS |
| `W9.3` | `Shelf/Row Packing + Epoch Reset` 动态字形/图标图集 | `3 d` | `W9.2 (FS)` | **★** | 高压图集满载重建零花屏 |
| `W9.4` | `GameMultiThread` 3 帧环 `RenderSnapshot` 跨线程提交 + `ViewportOverlayStack` | `4 d` | `W9.1, W9.3, W7.4 (FS)` | **★** | TSAN/压力测试零数据竞争 |
| `W9.5` | VFS / PAK 资源挂载与损坏回退兜底 + 3D 场景 HUD 可读性衬底 | `2 d` | `W9.1 (FS)` | | 损坏 PAK 零崩溃单测 PASS |

### 2.5 `v1.0.0`：正式发布与示范工程（7 d）
| WBS ID | 任务名称 | 工期 | 前置依赖 | 关键路径 | 验收产出 |
|---|---|---:|---|:---:|---|
| `W10.1` | 5 大官方可运行 Examples（含桌面外壳与 3A ARPG 背包/技能 HUD） | `4 d` | `W8.5, W9.4 (FS)` | **★** | 5 示例全量实机截图 PASS |
| `W10.2` | 开发者手册定稿、API 冻结检查与 CI 性能门禁最终认证 | `3 d` | `W10.1 (FS)` | **★** | Release `v1.0.0` Tag 签发 |

### 2.6 关键路径（Critical Path — CPM）
```
W6.1(2d) → W6.2(3d) → W6.3(3d) → W9.1(6d) → W9.2(5d, SS+2d) → W9.3(3d) → W9.4(4d) → W10.1(4d) → W10.2(3d)
```
> **关键路径说明**：桌面侧（`W7.1 → W7.4 → W8.1 → W8.2 → W8.5`）与游戏 D3D12 侧（`W9.1 → W9.4`）在 `W6.3` 完成后即可**解耦并行或交替推进**；单一工程师串行总工期为 `69 d`（含 20% 缓冲 `83 d`），若 D3D12 管线与桌面控件由 2 人并行则可压缩至约 `46 d`。

---

## 3. Stage-Gate 门禁与版本里程碑解耦治理

**重要原则**：Stage-Gate（`G1–G6`）是**治理审批节点**，而非版本别名；每个大版本内部均需过门禁，禁止用版本号混同 Gate。

| Gate | 门禁名称 | 触发时机 | 必备放行条件（Exit Criteria） | 签字角色 |
|---|---|---|---|---|
| **G1** | 需求与原型冻结 | `v0.6.0` 编码前 | `02-PRD` 经 `pm-critic` PASS；1:1 `prototype.html` 实机截图经 `ux-autopilot-auditor` PASS | PM + UX |
| **G2** | 架构与契约冻结 | `v0.6.0` 编码前 | `03-ARCHITECTURE` 与 `06-LLD` 经 `arch-critic` PASS；术语对齐 `glossary.md` | Architect |
| **G3** | 内核底座验收 | `v0.6.0` 封板 | CTest 100% PASS；`Headless` 热路径 `allocCount == 0`；`AnimationEngine` 单测通过 | Dev + QA |
| **G4** | 桌面与控件提测 | `v0.8.0` 封板 | 7 态控件库实机截图过 `chief-experience-officer` 一票否决；F12 开 `< 0.5ms` / 关 `0ms` | Dev + UX + QA |
| **G5** | 双模准出审计 | `v0.9.0` 封板 | D3D12 200 节点 `< 0.8ms`；桌面静默 CPU `< 0.5%`；异构 DPI 与多线程压测 0 缺陷 | QA + Ops |
| **G6** | 正式发版放行 | `v1.0.0` 发布 | 5 大 Example 实机验收 PASS；开源文档/MIT 协议齐套；GitHub Release 归档 | PMO + All |

---

## 4. `.nxml` / `.nss` 兼容性与迁移策略（Strangler Fig）

- **`v0.5.0 → v0.6.0`（受控 Breaking Change）**：仅允许 C++ 内部接口（`IRenderBackend` / `ITextEngine` / `EventReply`）破坏性演进；**`.nxml` 与 `.nss` 声明式语法保持向后兼容**，旧属性名保留 1 个小版本兼容期并输出 `[DEPRECATED]` 警告。
- **`v0.6.0 → v1.0.0`**：严格遵守 SemVer，新增属性提供默认值；在 `v1.0.0` 发布前完成 3 步绞杀者迁移（新接口并行引入 → `Win32D2D` 适配 → 移除旧直调路径）。

---

## 5. 自动化 CI 质量与性能门禁红线

每次 PR / 里程碑合并必须自动运行以下 CI 检查（任一失败自动阻断合入）：
1. **零警告编译**：MSVC `/W4 /WX /utf-8`，Clang/GCC `-Wall -Wextra -Werror`。
2. **零堆分配断言**：`Headless` 基准场景连续跑 300 帧，重写全局 `operator new` 计数器断言热路径 `frameAllocCount == 0`。
3. **内存安全与竞态**：启用 ASan（AddressSanitizer）跑完 `ElementHandle` 销毁重入测试与 `GameMultiThread` 并发快照压力测试。
4. **桌面静默休眠门禁**：`DesktopSingleThread` 空闲态 3 秒内 `RenderFrameCount` 增量必须为 `0`。

---

## 6. RAID 风险台账（对齐 `03-ARCHITECTURE-DESIGN.md`）

| ID | 类别 | 风险描述 | 概率/影响 | 缓解与兜底方案（Mitigation） |
|---|---|---|---|---|
| `R-01` | 风险 | D3D12 渲染状态与游戏宿主引擎（`D3D12Learn`）DescriptorHeap 冲突 | 中 / 高 | `D3D12Backend` 仅消费外部注入的 SRV Heap 切片，不独占 Device/SwapChain，提供状态保存/恢复契约。 |
| `R-02` | 风险 | 中日韩（CJK）海量字形导致游戏字形图集（2048×2048）溢出花屏 | 中 / 高 | 采用 **`Shelf/Row Packing + Epoch Reset`** 策略（对齐 `03-ARCHITECTURE-DESIGN.md`）：按行高分桶装箱，图集满时在安全帧边界按 Epoch 整体清理重建，拒绝碎片化单字形 LRU 抖动。 |
| `R-03` | 风险 | 桌面 `WS_EX_NOACTIVATE` 浮层在部分全屏/管理员窗口之上被遮挡或误抢焦点 | 中 / 中 | `Win32PopupPresenter` 统一处理 `WM_MOUSEACTIVATE -> MA_NOACTIVATE` 与 `HWND_TOPMOST` Z-Order 维护，并提供键盘回落通道。 |
| `R-04` | 风险 | 动画高频修改布局属性引发每帧 Yoga 全树重排掉帧 | 低 / 高 | `AnimationEngine` 强制将 `PropertyBinder` 划分为 `PaintOnly` 与 `LayoutAffecting` 两条脏路径，transform/opacity 绝不触发 Yoga Layout。 |
| `R-05` | 依赖 | 单人研发跨桌面与 D3D12 两端，上下文切换导致延期 | 中 / 中 | 严格按 `v0.6 → v0.7 → v0.8 → v0.9` 里程碑隔离推进，每版独立封板验收，预留 20% 缓冲人日。 |
