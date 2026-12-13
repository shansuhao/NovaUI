# NovaUI `v1.0.0`

**NovaUI** 是一个面向 **Windows 原生桌面外壳（Desktop Shell）** 与 **D3D12 / Vulkan 3D 游戏 UI（Game HUD）** 的现代 **C++20 声明式双模 GUI 框架**（MIT License）。

一套 `.nxml` + `.nss` + MVVM 响应式源码，同时驱动桌面端 **0fps 静默休眠 / 无焦点毛玻璃浮层** 与游戏端 **零热路径堆分配 / 动态合批渲染快照**。

---

## 核心特性（`v1.0.0` 正式版）

### 1. 六大解耦 CMake Target（零循环依赖）
- **`NovaUI::Core`**（严格零 `<Windows.h>`）：声明式 `.nxml`/`.nss` 引擎、Yoga 3.2.2 布局、`ElementHandle` 代际句柄（零 UAF）、3 档 `DirtyFlags`、3 帧环 `ChunkedArena` + 自包含 UTF-8 `RenderSnapshot`、`DeferredReleaseQueue`、MVVM `Observable<T>` / `Computed<T>` / `ObservableList<T>`、四层八核 `AnimationEngine`、`HitTestGrid`（4 重盲区修复）、`FocusScopeManager`、复合控件状态机（`TextInputController` / `ContextMenuModel` / `ToastManager`）、`ShelfRowAtlas`（2048×2048 R8 4MB + Epoch Reset）、`VfsAssetManager`（缺失/损坏自动回退 16×16 棋盘格）与 `DiagnosticsEngine`。
- **`NovaUI::IO`**（独立外部输入输出设备引擎，严格零 `<Windows.h>`）：可插拔 `IInputDevice`（键鼠/手柄/数位板/HID/串口/MIDI）与 `IOutputDevice`（双马达震动/音效/灯效/外设回写）、`InputActionMap` 摇杆死区过滤、热插拔与 `InputHintMode` 自动切换、跨线程安全入队与确定性录制回放。
- **`NovaUI::Win32D2D`**：Direct2D 1.3 + DirectWrite + DirectComposition 无焦点透明窗口（`WS_EX_NOACTIVATE` + `WM_DPICHANGED` 异构多屏 DPI）、`Win32PlatformServices` PAL、`Win32XInputDevice`（动态加载 XInput 双向手柄驱动）与 `Win32CrashGuard`（SEH + `std::set_terminate` + MiniDump）。
- **`NovaUI::D3D12`**：面向游戏宿主引擎的 `D3D12BatchBuilder`（200 节点 HUD 自动合批 `<= 15` DrawCalls + 独立 Shadow Pass）与无独占设备契约。
- **`NovaUI::Headless`**：CI 无头快照消费与 UTF-8 文本引擎，支持热路径 `allocCount == 0` 基准验证。
- **`NovaUI::DevTools`**：F12 `InspectorOverlay`（视觉树遍历、盒模型热修改、活跃动画轨道查看，关闭态 `0ms` 零开销）。

### 2. 四档打包诊断配置（`-DNOVAUI_BUILD_PROFILE`）
| Profile | 编译期保留 | 运行期默认落盘 | 异常弹窗 | 崩溃转储 |
| :--- | :--- | :--- | :---: | :---: |
| **`Debug`** | `Trace` | `Trace` + 控制台 + 文件 | ✅ 弹窗 + 调试断点 | ✅ |
| **`Beta`** | `Debug+` | `Info+` + 滚动文件 | ❌ | ✅ MiniDump |
| **`Release`** | `Info+` | `Warn+` + 仅本地滚动日志 | ❌ | ❌ |
| **`Production`** | `Warn+`（`Trace/Debug/Info` 从二进制剔除） | **仅 `Error / Fatal`** | ❌ 零弹窗 | `ICrashReporter` 回调 |

---

## 快速构建与测试（Windows / MSVC C++20）

```powershell
cmake -B build -DNOVAUI_BUILD_PROFILE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

- **6 组 38 项自动化单元测试**全部通过（`NovaUITests` 7 + `NovaUIV06Tests` 11 + `NovaUIDiagnosticsTests` 4 + `NovaUIV07Tests` 7 + `NovaUIIOTests` 2 + `NovaUIV10Tests` 7），MSVC `/W4 /utf-8` **0 警告**。

### 运行示范工程
- **桌面双主题 + 10,000 行虚拟列表展厅**：`.\build\Release\studio_showcase_demo.exe`
- **macOS 风格无焦点右键菜单**：`.\build\Release\macos_menu_demo.exe`
- **3A ARPG 游戏 HUD + `NovaUI::IO` 外设/手柄 + `D3D12BatchBuilder`**：`.\build\Release\game_hud_io_demo.exe`

---

## 官方开发手册与完整架构文档

- **官方开发手册（推荐首选）**：[docs/DEVELOPER_GUIDE.md](docs/DEVELOPER_GUIDE.md)（含用途与快速上手、内容大纲、核心实现原理、API/SDK 使用、6 大扩展路径、协同者规范与 MIT 开源声明）
- **需求台账 / 任务台账 / 框架完整功能清单**：[docs/08-LEDGER-AND-FEATURE-MATRIX.md](docs/08-LEDGER-AND-FEATURE-MATRIX.md) · 可编辑 Excel：[docs/NovaUI_Master_Ledger_v1.0.0.xlsx](docs/NovaUI_Master_Ledger_v1.0.0.xlsx)
- **完整三方复审 `PASS` 架构文档总索引**：[docs/00-INDEX.md](docs/00-INDEX.md)
- **1:1 双模可交互浏览器原型**：[docs/prototype/novaui_dualmode_prototype.html](docs/prototype/novaui_dualmode_prototype.html)
