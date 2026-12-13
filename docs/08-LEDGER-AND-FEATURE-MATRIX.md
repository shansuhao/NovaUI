# 08 — NovaUI 需求台账、研发任务台账与框架完整功能清单（v1.0.0）

> **可编辑 Excel 总台账**：[NovaUI_Master_Ledger_v1.0.0.xlsx](./NovaUI_Master_Ledger_v1.0.0.xlsx)（含动态 `COUNTIF`/`SUM` 汇总仪表板、状态下拉验证与筛选器）  
> **当前基线**：`v1.0.0`（Public · MIT License · 6 大 Target · 6 组 38/38 CTest PASS · 0 警告）

---

## 一、需求台账（Requirements Ledger · 共 17 项：14 已完成 / 2 规划中 / 1 延后）

| 编号 | 模块 | 需求名称 | 优先级 | 目标版本 | 状态 | 核心验收标准 (AC) |
| :--- | :--- | :--- | :---: | :---: | :---: | :--- |
| `REQ-01` | 声明式引擎 | 声明式模板与样式引擎（.nxml + .nss + 热重载） | P0 (Must) | `v0.6.0` | **已完成** | 保存 .nxml/.nss <150ms 热重载且保留 ViewModel 状态；语法错误拒绝覆盖并报错 |
| `REQ-02` | 响应式 MVVM | Observable<T> / Computed<T> 自动依赖追踪与重入安全集合 | P0 (Must) | `v0.6.0` | **已完成** | Computed<T> 自动追踪上游并去重；ObservableList<T> 支持回调内重入取消订阅零崩溃 |
| `REQ-03` | 动画引擎 | 四层八核 AnimationEngine（4子步弹簧/Retarget/3通道/0fps休眠） | P0 (Must) | `v0.6.0` | **已完成** | Retarget 中断继承实时速度零跳变；PaintOnly 动画 0 次 Yoga 重排；空闲 0fps 休眠 |
| `REQ-04` | 桌面内核与 PAL | 异构多屏 DPI、IPlatformServices PAL 与 No-Activate 浮层 | P0 (Must) | `v0.7.0` | **已完成** | WS_EX_NOACTIVATE 不抢前台焦点；4 边自动翻转；64KB 安全 UTF-8 剪贴板截断 |
| `REQ-05` | 输入与命中 | EventReply 路由、4px 拖拽防抖、160ms 防误触与 HitTestGrid 4 重修复 | P0 (Must) | `v0.7.0` | **已完成** | <4px=Click、>=4px=Drag；Esc/失焦取消；HitTestGrid 滚动/裁剪/大浮层/动态变换全覆盖 |
| `REQ-06` | 复合控件与焦点 | FocusScope 模态囚禁/手柄导航 + TextInput/ContextMenu/Toast 七态模型 | P0 (Must) | `v0.8.0` | **已完成** | 模态 Tab 囚禁与关闭回溯；TextInput Undo/Redo+64KB 截断；Toast 最多 3 条+悬停暂停+撤销 |
| `REQ-07` | 调试检查器 | F12 实时 DevTools 检查器（视觉树/盒模型热改/活跃动画轨道） | P0 (Must) | `v0.8.0` | **已完成** | 关闭态 0 命令 0ms 开销；开启后支持实时遍历树与内联 Padding 覆写 |
| `REQ-08` | 游戏渲染与图集 | D3D12BatchBuilder 动态合批 + 3 帧环快照 + ShelfRowAtlas 4MB 图集 | P0 (Must) | `v0.9.0` | **已完成** | 稳态 100 帧热路径 allocCount==0；200 节点 HUD <=15 DrawCalls；4000+ 汉字装箱+Epoch 重建 |
| `REQ-09` | 资源 VFS | VfsAssetManager 本地/PAK 挂载与损坏自动回退占位纹理 | P1 (Should) | `v0.9.0` | **已完成** | 损坏 PAK 返回 Err 零崩溃；缺失纹理自动回退内置 16×16 棋盘格纹理 |
| `REQ-10` | 示范工程与手册 | 桌面/菜单/游戏 HUD 示范工程与 7 大章节官方开发手册 | P0 (Must) | `v1.0.0` | **已完成** | 3 大示范工程 0 警告编译运行；studio_showcase_demo 实机截图核验通过 |
| `REQ-11` | 无障碍与动效降级 | ReducedMotion 自动降级、纯键盘/手柄闭环与 WCAG >=4.5:1 | P1 (Should) | `v1.0.0` | **已完成** | ReducedMotion <=80ms 完成；Dark/Light 双主题文字对比度 >=4.5:1；tabular-nums 防抖动 |
| `REQ-12` | 诊断与崩溃兜底 | DiagnosticsEngine 四档打包配置（Debug/Beta/Release/Production）与 SEH CrashGuard | P0 (Must) | `v0.6.1` | **已完成** | Debug 弹窗+全日志；Beta 滚动日志+MiniDump；Release 仅本地 Warn+；Production 编译期裁剪且仅 Error/Fatal |
| `REQ-13` | 独立输入输出引擎 | NovaUI::IO 外部输入/输出设备引擎（手柄/HID/串口/MIDI + 震动/灯效反馈） | P0 (Must) | `v1.0.0` | **已完成** | 零 <Windows.h> 独立 Target；摇杆死区过滤、热插拔、跨线程安全入队、录制回放与 XInput 双马达震动 |
| `REQ-14` | 开源治理与协作 | GitHub Public 开源仓库、main 分支保护规则（protect-main）与 dev 日常开发分支 | P1 (Should) | `v1.0.0` | **已完成** | Public 支持全分支 Fork；main 仅 Repository Admin 可绕过，其他必须走 PR |
| `REQ-15` | 真 GPU D3D12 渲染器 | 完整 D3D12 PSO / HLSL Instanced SDF Shader + FreeType/HarfBuzz 字形光栅化落地 | P1 (Should) | `v1.1.0` | **规划中** | 接入 D3D12Learn 真机 120Hz 渲染，单帧 GPU UI Pass <0.5ms |
| `REQ-16` | TSF 预编辑与离屏缓存 | Win32 TSF 中文输入法预编辑下划线 + RetainerBox 离屏 RenderTarget 缓存 | P2 (Could) | `v1.1.0` | **延后** | 支持中文候选窗跟随与复杂静态面板离屏纹理复用 |
| `REQ-17` | 跨平台与硬件驱动生态 | Linux/macOS IPlatformServices PAL 移植 + RawHID/MIDI/串口开箱驱动 | P2 (Could) | `v1.2.0` | **规划中** | 在 Linux/macOS 跑通 NovaUI::Core + NovaUI::IO 全量测试与外设驱动 |

---

## 二、研发任务台账（Task / WBS Ledger · 共 15 项：10 Done / 3 Todo / 2 Backlog）

| 任务ID | 关联需求 | 版本 | 任务名称 | 模块/Target | 人日(d) | 状态 | 分支/Commit | 验收证据 |
| :--- | :--- | :---: | :--- | :--- | ---: | :---: | :--- | :--- |
| `T-001` | REQ-01 | `v0.5.0` | 搭建 .nxml/.nss + Yoga + Direct2D/DComp + 7 项基础单测 | Core / Win32D2D | 10 | **Done** | `main@5a554db` | NovaUITests (7/7) |
| `T-002` | REQ-01~11 | `v0.5.5` | 竞品 16 子系统官方文档拆解 + 8 套架构/PRD/WBS 文档 + 1:1 双模原型三方复审 PASS | Docs / Prototype | 4 | **Done** | `main@f2ae26d` | arch/pm/ux 3/3 PASS |
| `T-003` | REQ-02,03,08 | `v0.6.0` | 落地 L3.0 Primitives、3 帧环 ChunkedArena/RenderSnapshot、Computed<T>、四层八核 AnimationEngine 与 5-Target CMake | Core / Headless | 6 | **Done** | `main@e7ec22d` | NovaUIV06Tests (11/11) |
| `T-004` | REQ-12 | `v0.6.1` | 实现 DiagnosticsEngine（4 档 NOVAUI_BUILD_PROFILE 编译期裁剪 + Result<T>/NovaException + RollingFileSink + Win32 SEH CrashGuard） | Core / Win32D2D | 2 | **Done** | `main@6ac918b` | NovaUIDiagnosticsTests (4/4) |
| `T-005` | REQ-01~08 | `v0.6.5` | 内核双轨统一重构：UIElement 接入 ElementHandle/DirtyFlags/EmitSnapshot，UIDocument 接入 ExceptionBoundary/EventReply，D2D 实现 UTF-8 ITextEngine | Core / Win32D2D | 3 | **Done** | `main@6ac918b` | 22/22 CTest + 实机截图 |
| `T-006` | REQ-04,05 | `v0.7.0` | 实现 IPlatformServices PAL、PopupLayout 4 边翻转、GestureDrag/HoverIntent、HitTestGrid 4 重修复与 Win32 WS_EX_NOACTIVATE | Core / Win32D2D | 4 | **Done** | `main@471dc8a` | NovaUIV07Tests (7/7) |
| `T-007` | REQ-13 | `v1.0.0` | 实现独立 NovaUI::IO 引擎（IInputDevice/IOutputDevice/InputActionMap/热插拔/跨线程队列/录制回放）+ Win32XInputDevice | NovaUI::IO / Win32 | 3 | **Done** | `main@396589f` | NovaUIIOTests (2/2) |
| `T-008` | REQ-06,07 | `v1.0.0` | 实现 FocusScopeManager、TextInputController/ContextMenuModel/ToastManager 与 F12 InspectorOverlay | Core / DevTools | 3 | **Done** | `main@396589f` | NovaUIV10Tests (7/7) |
| `T-009` | REQ-08,09 | `v1.0.0` | 实现 ShelfRowAtlas (2048x2048 R8)、VfsAssetManager 损坏回退与 D3D12BatchBuilder 动态合批 | Core / D3D12 | 3 | **Done** | `main@396589f` | NovaUIV10Tests (7/7) |
| `T-010` | REQ-10,14 | `v1.0.0` | 新增 game_hud_io_demo、编写 7 章节官方开发手册、更新 README、打标 v1.0.0、切换 Public + protect-main + dev 分支 | Examples / Docs / Ops | 2 | **Done** | `main@67a97f9` | 38/38 CTest + 实机截图 |
| `T-011` | REQ-15 | `v1.1.0` | 在 D3D12Learn 中落地完整 HLSL Instanced SDF Shader + FreeType/HarfBuzz 真机 GPU 渲染器 | NovaUI::D3D12 | 8 | **Todo** | `dev (待切 feat/d3d12-gpu)` | D3D12 120Hz 实机压测 |
| `T-012` | REQ-01~06 | `v1.1.0` | 将 NovaShell 桌面壳（灵动岛 / Dock / 四分区右键菜单 / 设置中心）全面迁入 NovaUI v1.0.0 正式版 | NovaShell 业务 | 6 | **Todo** | `dev (待切 feat/novashell)` | 实机截图 + 0fps 验收 |
| `T-013` | REQ-13 | `v1.1.0` | 为 NovaUI::IO 补充 Win32 RawInput HID 旋钮/串口通用驱动与游戏内手柄提示图标自动切换示例 | NovaUI::IO | 3 | **Todo** | `dev (待切 feat/io-drivers)` | 外设集成单测 |
| `T-014` | REQ-16 | `v1.1.0` | 实现 Win32 TSF 中文输入法预编辑下划线与 RetainerBox 离屏纹理缓存 | Core / Win32D2D | 5 | **Backlog** | `dev` | IME 集成测试 |
| `T-015` | REQ-17 | `v1.2.0` | 补充 CMake install/export 包导出（支持 find_package / vcpkg）与 Linux/macOS PAL 移植 | Build / PAL | 6 | **Backlog** | `dev` | 跨平台 CI |

---

## 三、NovaUI 框架完整功能清单表（6 大 Target · 30 项核心能力）

| CMake Target | 子系统 | 核心类 / 模块 | 功能与技术规格说明 | 适用平台/模式 | 状态 | 验证测试/示例 |
| :--- | :--- | :--- | :--- | :--- | :---: | :--- |
| `NovaUI::Core` | L3.0 基础原语 | `ElementHandle / ElementHandleRegistry` | 弱代际句柄注册表，节点析构自动反注册，跨帧回调零 UAF | 全平台 / 双模 | **已落地** | NovaUIV06Tests |
| `NovaUI::Core` | L3.0 基础原语 | `DirtyFlags / ExecutionMode / ViewportMetrics / EventReply` | 3 档脏标记、三态线程执行模型、多屏异构 DPI 派生计算、输入消费解耦 | 全平台 / 双模 | **已落地** | NovaUIV06Tests |
| `NovaUI::Core` | 声明式引擎 | `UIDocument / .nxml 解析器` | pugixml 驱动的声明式视图、可复用 <Component>、<Params> 与 <Slot> 插槽 | 全平台 / 双模 | **已落地** | NovaUITests |
| `NovaUI::Core` | 样式与主题 | `StyleSheet (.nss)` | :root 主题 Token 动态换肤、5 大伪类、父→子/后代级联选择器、双层阴影与 1px 高光 | 全平台 / 双模 | **已落地** | NovaUITests |
| `NovaUI::Core` | 布局引擎 | `Yoga 3.2.2 Flexbox` | 工业级 Flexbox 布局、文本自动测宽与省略号截断 | 全平台 / 双模 | **已落地** | NovaUITests |
| `NovaUI::Core` | 响应式 MVVM | `Observable<T> / Computed<T> / ObservableList<T>` | 自动依赖追踪派生属性、增量重入安全集合、CommandRegistry 与 ServiceContainer | 全平台 / 双模 | **已落地** | NovaUIV06Tests |
| `NovaUI::Core` | 跨线程调度 | `UiDispatcher` | 工作线程向 UI 主线程安全投递任务队列 + 唤醒回调 | 全平台 / 双模 | **已落地** | NovaUITests |
| `NovaUI::Core` | 动画引擎 | `AnimationEngine（四层八核）` | 4 子步弹簧/CubicBezier/预乘色彩、Retarget 速度继承、PaintOnly/Layout 脏分流、3 通道时钟、ReducedMotion、0fps 休眠 | 全平台 / 双模 | **已落地** | NovaUIV06Tests |
| `NovaUI::Core` | 帧内存与快照 | `ChunkedArena / RenderSnapshot / FrameRingBuffer` | 256KB 链式分块复用（稳态 0 malloc）、自包含 UTF-8 快照、N 帧环隔离 | 全平台 / 双模 | **已落地** | NovaUIV06Tests (alloc=0) |
| `NovaUI::Core` | GPU 安全释放 | `DeferredReleaseQueue` | 按 frameIndex 等待 GPU Fence 完成后再物理销毁纹理与文本排版句柄 | 全平台 / 游戏多线程 | **已落地** | NovaUIV06Tests |
| `NovaUI::Core` | 空间命中 | `HitTestGrid（4 重修复）` | 48×32 网格 + O(1) 滚动偏移表 + 严格 ClipRect 校验 + >25% 大浮层线性表 + DynamicHit 逆变换 | 全平台 / 双模 | **已落地** | NovaUIV07Tests |
| `NovaUI::Core` | 输入手势 | `GestureDragController / HoverIntentTracker` | 4px 拖拽防抖+Esc/失焦取消；160ms 悬停防误触 + 380ms 移出防抖 | 全平台 / 双模 | **已落地** | NovaUIV07Tests |
| `NovaUI::Core` | 浮层布局 | `ComputeFlippedPopupRect (PopupLayout.h)` | 4 边视口自动翻转与工作区安全钳制，杜绝菜单/Tooltip 溢出屏幕 | 全平台 / 双模 | **已落地** | NovaUIV07Tests |
| `NovaUI::Core` | 焦点域 | `FocusScopeManager` | Tab/Shift+Tab 循环、模态弹窗焦点囚禁/关闭回溯、手柄四向几何导航 | 全平台 / 双模 | **已落地** | NovaUIV10Tests |
| `NovaUI::Core` | 复合控件内核 | `TextInputController / ContextMenuModel / ToastManager` | UTF-8 原子退格+64KB 粘贴截断+Undo/Redo；多分区数据驱动菜单；最多 3 条 Toast+悬停暂停+Undo | 全平台 / 双模 | **已落地** | NovaUIV10Tests |
| `NovaUI::Core` | 虚拟列表 | `VirtualizingList / ItemsControl (KeyField)` | 万级数据 O(visible) 渲染（10,000 项仅实例化 14 项）与增量 KeyDiff | 全平台 / 双模 | **已落地** | NovaUITests |
| `NovaUI::Core` | 图集装箱 | `ShelfRowAtlas` | 2048×2048 R8（4MB）按行高分桶装箱，支持 4,000+ 汉字与满载原子 Epoch Reset | 全平台 / 游戏 | **已落地** | NovaUIV10Tests |
| `NovaUI::Core` | 虚拟文件系统 | `VfsAssetManager` | 本地目录 + PAK 透明挂载；损坏 PAK 零崩溃返回 Err，缺失纹理自动回退 16×16 棋盘格 | 全平台 / 游戏 | **已落地** | NovaUIV10Tests |
| `NovaUI::Core` | 诊断与日志 | `DiagnosticsEngine / RollingFileSink / ExceptionBoundary` | 4 档 NOVAUI_BUILD_PROFILE 编译期裁剪、热路径零抛异常 Result<T>、边界 NovaException、线程安全滚动日志 | 全平台 / 双模 | **已落地** | NovaUIDiagnosticsTests |
| `NovaUI::Core` | 平台抽象 PAL | `IPlatformServices / TruncateUtf8Safe` | 平台无关剪贴板、光标、系统深浅/ReducedMotion 偏好与异构多屏 DPI 查询契约 | 全平台 / 双模 | **已落地** | NovaUIV07Tests |
| `NovaUI::IO` | 输入设备抽象 | `IOEngine / IInputDevice / InputActionMap` | 可插拔外部输入（键鼠/手柄/数位板/HID/串口/MIDI）、逻辑动作绑定与摇杆死区过滤 | 全平台 / 外设 | **已落地** | NovaUIIOTests |
| `NovaUI::IO` | 输出反馈与回放 | `IOutputDevice / InputSessionRecorder` | 震动/音效/灯效/串口回写路由、热插拔与 InputHint 自动切换、跨线程安全入队与确定性录制回放 | 全平台 / 外设 | **已落地** | NovaUIIOTests |
| `NovaUI::Win32D2D` | 桌面 GPU 渲染 | `D2DRenderBackend / VectorIconLibrary` | D2D 1.3 + DirectWrite UTF-8 栈缓冲 ITextEngine + DirectComposition 透明合成 + LunaSVG/SHIL_JUMBO + 离屏 WIC PNG | Windows 桌面 | **已落地** | studio_showcase_demo |
| `NovaUI::Win32D2D` | 桌面窗口宿主 | `PopupWindowHost / HotReloadWatcher` | WS_EX_NOACTIVATE 无焦点激活、Win11 Acrylic/Mica、WM_DPICHANGED 异构多屏、0fps 休眠与文件热重载 | Windows 桌面 | **已落地** | studio_showcase_demo |
| `NovaUI::Win32D2D` | Win32 平台服务 | `Win32PlatformServices / Win32Diagnostics / Win32CrashGuard` | Win32 剪贴板/光标/DPI/系统偏好、Debug MessageBox 弹窗、SEH + std::set_terminate 强刷日志与 MiniDump | Windows 桌面 | **已落地** | NovaUIDiagnosticsTests |
| `NovaUI::Win32D2D` | Win32 手柄驱动 | `Win32XInputDevice` | 动态加载 xinput1_4.dll（零静态链接依赖），支持 XInput 按键/摇杆输入与双马达震动输出 | Windows 桌面/游戏 | **已落地** | NovaUIIOTests / Demo |
| `NovaUI::D3D12` | 游戏合批管线 | `D3D12BatchBuilder / ID3D12SnapshotRenderer` | 消费自包含 RenderSnapshot 自动合并 Shadow/SDF/Glyph 批次（200 节点 <=15 DrawCalls） | D3D12 游戏 | **已落地** | NovaUIV10Tests |
| `NovaUI::Headless` | 无头 CI 引擎 | `HeadlessTextEngine / HeadlessSnapshotConsumer` | 无窗口无 GPU 确定性 UTF-8 测量与快照消费，用于 CI 回归与零堆分配基准 | 全平台 / CI | **已落地** | NovaUIV06Tests |
| `NovaUI::DevTools` | 实时检查器 | `InspectorOverlay (F12)` | 视觉树遍历、盒模型 Padding 热修改、活跃动画轨道查看，关闭态 0 命令零开销 | 全平台 / 双模 | **已落地** | NovaUIV10Tests |
| `Examples` | 官方示范工程 | `studio_showcase_demo / macos_menu_demo / game_hud_io_demo` | 覆盖桌面双主题 10k 列表、macOS 四分区右键菜单与 3A 游戏 HUD + IOEngine 端到端示范 | Windows / 跨平台 | **已落地** | 实机运行 + PNG 审查 |
