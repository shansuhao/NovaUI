# NovaUI `v1.0.0` 官方开发手册（Developer Manual）

> **适用版本**：`NovaUI v1.0.0`（C++20 · 6 大解耦 Target · 6 组 38/38 CTest PASS）  
> **代码仓库**：https://github.com/shansuhao/NovaUI  
> **开源协议**：MIT License（Copyright © 2026 `shansuhao`）  
> **权威术语基准**：[00-context/glossary.md](./00-context/glossary.md)

---

## 一、用途说明与快速上手（如何使用）

### 1.1 框架定位与核心用途
**NovaUI** 是一套面向 **现代 C++20** 的**声明式双模 GUI 框架**，核心解决“桌面端美观易用”与“游戏端极致性能”难以兼得的行业割裂问题：
- **Windows 原生桌面外壳与效率工具（Desktop Shell）**：适用于灵动岛、Dock、状态栏、四分区毛玻璃右键菜单、悬浮工具箱、设置中心等。提供事件驱动 **0fps 静默休眠**（静止 CPU `< 0.5%`）、`WS_EX_NOACTIVATE` **无焦点浮层**（不抢占前台 IDE/浏览器光标）、Win11 Acrylic/Mica 系统背板模糊、异构多屏 Per-Monitor DPI 自适应与 `.nxml`/`.nss` 保存即生效热重载。
- **3D 游戏 HUD 与跨平台游戏界面（Game UI）**：适用于 D3D12 / Vulkan / 自研引擎的背包、技能冷却栏、属性面板、对话框等。提供 **稳态热路径零堆分配（`allocCount == 0`）**、3 帧环自包含 UTF-8 `RenderSnapshot`、`D3D12BatchBuilder` 动态合批（200 节点 HUD `<= 15` DrawCalls）、`2048×2048 R8`（4MB）按行分桶字形图集与手柄四向焦点导航。
- **外部硬件与外设交互（`NovaUI::IO`）**：独立输入输出设备引擎，开箱支持 Xbox/XInput 手柄双向输入+双马达震动，并可零侵入对接 HID 旋钮、StreamDeck、串口扫码枪、MIDI 控制器、脚踏开关等自定义外设。

### 1.2 明确非目标（何时不该用 NovaUI）
- 不适合需要完整 HTML5/DOM/CSS3 网页渲染能力的浏览器内嵌场景（此类请用 CEF / WebView2）；
- `v1.0.0` 暂不包含所见即所得可视化拖拽 IDE（采用声明式 `.nxml`/`.nss` + 热重载 + F12 实时检查器工作流）。

### 1.3 5 分钟编译构建与运行示范工程
**环境要求**：Windows 10/11、MSVC 2022（C++20）、CMake `>= 3.24`（依赖项 `pugixml`、`Yoga`、`LunaSVG` 自动通过 CMake `FetchContent` 拉取，或通过 `-DCPP_SDK_REPO=...` 使用本地预编译仓库离线构建）。

```powershell
# 1. 克隆仓库并配置（支持四档诊断配置：Auto | Debug | Beta | Release | Production）
git clone https://github.com/shansuhao/NovaUI.git
cd NovaUI
cmake -B build -DNOVAUI_BUILD_PROFILE=Release

# 2. 并行编译全量 6 大 Target、6 组测试与 3 个示范工程（/W4 /utf-8 零警告）
cmake --build build --config Release --parallel

# 3. 运行全套 38 项自动化单元测试
ctest --test-dir build -C Release --output-on-failure

# 4. 运行示范工程
.\build\Release\studio_showcase_demo.exe        # 桌面双主题 + 10,000 行虚拟列表展厅
.\build\Release\macos_menu_demo.exe             # macOS 风格无焦点四分区右键菜单
.\build\Release\game_hud_io_demo.exe            # 3A ARPG 游戏 HUD + NovaUI::IO 手柄/外设端到端示范
```

---

## 二、手册内容大纲（目录导航）

本手册按“**先会用 → 懂原理 → 查接口 → 会扩展 → 守规范 → 明合规**”组织，共 7 章：

| 章节 | 核心主题 | 建议阅读角色 |
| :--- | :--- | :--- |
| **[一、用途说明与快速上手](#一用途说明与快速上手如何使用)** | 双模定位、适用边界与 5 分钟构建运行 | 所有人（必读） |
| **[二、手册内容大纲](#二手册内容大纲目录导航)** | 全文结构导览与按角色推荐阅读路径 | 所有人 |
| **[三、核心实现原理与关键操作](#三核心实现原理与关键操作)** | 6 大 Target 架构图、三分离范式与 8 大核心引擎原理解析 | 业务开发 / 架构师 |
| **[四、API 与 SDK 使用指南](#四api-与-sdk-使用指南)** | CMake 集成、`.nxml`/`.nss` 语法、MVVM、动画、诊断与 `IOEngine` 实战代码 | 桌面 / 游戏 / 外设开发者 |
| **[五、框架扩展指南](#五框架扩展指南如何进行二次开发与扩展)** | 自定义组件/插槽、D3D12/Vulkan 渲染后端、外设驱动、日志/弹窗与 PAL 移植 | 引擎集成者 / 高级开发者 |
| **[六、开发协同者规范声明](#六开发协同者规范声明)** | 分层红线、C++20 零警告与零堆分配门禁、Git 提交规范、PR 准入清单 | 团队协作者 / 开源贡献者 |
| **[七、开源声明与第三方依赖许可](#七开源声明与第三方依赖许可)** | MIT License 权利与义务、第三方开源依赖清单与免责条款 | 法务 / 商业集成方 / 社区 |

---

## 三、核心实现原理与关键操作

### 3.1 六大解耦 Target 分层架构
NovaUI 通过严格的依赖倒置（DIP）将框架拆分为 **6 个正交 CMake Target**，彻底杜绝平台污染与循环依赖：

```mermaid
flowchart TB
    App["宿主应用（NovaShell 桌面外壳 / D3D12 3D 游戏 / 工业外设控制端）"]

    subgraph PlatformAgnostic["平台与图形无关层（严格零 <Windows.h>）"]
        Core["NovaUI::Core\n.nxml/.nss · Yoga · ElementHandle · ChunkedArena\nAnimationEngine · HitTestGrid · FocusScope · Controls\nShelfRowAtlas · VfsAssetManager · DiagnosticsEngine"]
        IO["NovaUI::IO\nIInputDevice · IOutputDevice · InputActionMap\n热插拔 · 跨线程队列 · 录制回放"]
        Headless["NovaUI::Headless\n无头快照消费 · UTF-8 TextEngine"]
        DevTools["NovaUI::DevTools\nF12 InspectorOverlay (关闭态 0ms)"]
    end

    subgraph Backends["可插拔后端与平台驱动层"]
        Win32["NovaUI::Win32D2D\nD2D 1.3 · DirectWrite · DirectComposition\nWS_EX_NOACTIVATE · Win32PlatformServices\nWin32XInputDevice · Win32CrashGuard"]
        D3D12["NovaUI::D3D12\nD3D12BatchBuilder · 独立 Shadow Pass\n无独占 Device 契约"]
    end

    App --> Core
    App --> IO
    App --> Win32
    App --> D3D12
    App --> DevTools
    Win32 -.->|implements| Core
    Win32 -.->|implements| IO
    D3D12 -.->|consumes RenderSnapshot| Core
    Headless -.->|implements| Core
    DevTools -.->|inspects| Core
```

### 3.2 核心引擎实现原理解析

1. **声明式三分离范式（`.nxml` + `.nss` + MVVM）**：
   - `.nxml` 负责结构、`<Component>` 复用、`<Params>` 扩展参数与 `{Binding}`/`{Command}` 声明；
   - `.nss` 负责 `:root` / `:root[theme="light"]` 主题变量、父→子级联选择器（`.row:hover > .label`）与物理动效；
   - C++20 `ViewModel` 仅维护纯数据（`Observable<T>`、`Computed<T>`、`ObservableList<T>`）与命令回调，彻底零样式硬编码。
2. **内存安全与零 UAF 防线（`ElementHandle` + `ChunkedArena` + `DeferredReleaseQueue`）**：
   - 每个 `UIElement` 挂载时在 `UIDocument::HandleRegistry()` 注册弱代际句柄 `ElementHandle { index, generation }`，析构时自动反注册，动画回调与异步任务永不访问悬空指针；
   - 渲染快照采用 `FrameRingBuffer`（默认 `N = 3` 帧环）+ 256KB 链式 `ChunkedArena`，所有 UTF-8 文本切片均拷贝进当前帧 Arena，稳态每帧 **0 次 `malloc`**；
   - `GameMultiThread` 下 `ReleaseTextLayout`/`ReleaseTexture` 推入 `DeferredReleaseQueue`，仅在对应 `frameIndex` 的 GPU Fence 完成后物理销毁。
3. **四层八核 `AnimationEngine`**：
   - **L1 数学求解**：`Lerp`、`CubicBezier`、预乘 Alpha 颜色插值、4 子步半隐式欧拉 `Spring`、`Decay`、`RubberBand`；
   - **L2 轨迹与脏分流**：`PaintOnly`（`Opacity`/`Scale`/`Translate` → 0 次 Yoga 重排）与 `LayoutAffecting`（`Width`/`Height`）严格隔离；
   - **L3 仲裁编排**：`Retarget` 中断时继承实时位置与速度（零跳变）、`Replace`、`Additive`、`Seek` 手势跟手；
   - **L4 时钟与节能**：`dt <= 0.05s` 防断点飞出钳制、3 `TimeChannel`（`UI_Unscaled`/`Game_Scaled`/`RealTime`）、`ReducedMotion` 自动降级，池空时返回空闲信号驱动桌面 **0fps 休眠**。
4. **交互与命中闭环（`HitTestGrid` + `InputPipeline` + `FocusScopeManager`）**：
   - `HitTestGrid` 修复 4 大工程盲区：O(1) 滚动容器偏移表、严格 `clippedScreenBounds` 裁剪防误点、`>25%` 大浮层剥离至线性表、`DynamicHit` 逆变换精确命中运动中按钮；
   - `GestureDragController` 内置 `4px` 防抖阈值 + `Esc`/失焦无条件取消；`HoverIntentTracker` 内置 `160ms` 悬停防误触 + `380ms` 移出防抖；
   - `FocusScopeManager` 支持模态弹窗 `PushModalTrap` 焦点囚禁、`PopModalAndRestore` 精准回溯，以及手柄四向几何导航。
5. **游戏资源与合批（`ShelfRowAtlas` + `VfsAssetManager` + `D3D12BatchBuilder`）**：
   - `ShelfRowAtlas` 按行高分桶在 `2048×2048 R8`（4MB）内轻松容纳 4,000+ 中文字形，满载时执行原子 `ResetEpoch()` 杜绝碎片死锁；
   - `VfsAssetManager` 遇到缺失文件或损坏 PAK 时自动记录错误并回退内置 16×16 棋盘格纹理，永不崩溃；
   - `D3D12BatchBuilder` 将连续同 Pass 同裁剪区的 `Shadow`/`RoundedRect`/`TextUtf8` 合并为极少 DrawCalls（200 节点典型 HUD `<= 15`）。
6. **四档诊断与崩溃兜底（`DiagnosticsEngine` + `Win32CrashGuard`）**：
   - 通过 `-DNOVAUI_BUILD_PROFILE=Debug|Beta|Release|Production` 驱动编译期日志裁剪与运行期策略；热路径强制使用零抛异常 `Result<T>`，边界使用 `ExceptionBoundary::Guard` 拦截 `NovaException`/`std::exception`；Win32 平台层挂接 SEH 与 `std::set_terminate` 强刷日志并按策略生成 `.dmp`。

---

## 四、API 与 SDK 使用指南

### 4.1 CMake 接入（推荐 `FetchContent`）
```cmake
include(FetchContent)
FetchContent_Declare(
    NovaUI
    GIT_REPOSITORY https://github.com/shansuhao/NovaUI.git
    GIT_TAG        v1.0.0
)
FetchContent_MakeAvailable(NovaUI)

# 场景 1：Windows 桌面应用（内核 + D2D/DComp + 独立 IO 引擎）
target_link_libraries(MyDesktopApp PRIVATE NovaUI::Win32D2D NovaUI::Core NovaUI::IO)

# 场景 2：3D 游戏引擎（纯内核 + D3D12 合批器 + 独立 IO + F12 检查器，零 Win32 耦合）
target_link_libraries(MyGameApp PRIVATE NovaUI::Core NovaUI::IO NovaUI::D3D12 NovaUI::DevTools)
```

### 4.2 声明式视图（`.nxml`）与样式（`.nss`）速查
- **内置标签**：`<Box>`、`<Border>`、`<VStack>`、`<HStack>`、`<Text>`、`<Icon>`、`<Button>`、`<TextInput>`、`<ToggleSwitch>`、`<Slider>`、`<Divider>`、`<ScrollView>`、`<VirtualizingList>`、`<ItemsControl>`、`<Slot>`。
- **表达式语法**：`{Binding PropName}`（ViewModel 绑定）、`{Prop Name}`（组件参数）、`{Item.Field}`（集合项字段）、`{Command cmd.id}`（命令路由，自动携带 `<Params>`）、`MethodName`（直接调用 ViewModel 方法）、`Anim.Play('name')`（触发 `@keyframes`）。
- **`.nss` 五大伪类与级联**：支持 `:hover`、`:pressed`、`:selected`、`:focused`、`:disabled`，以及 `:root[theme="light"]` 换肤变量和 `.row:hover > .label` 父→子级联。

### 4.3 MVVM 响应式与 `Computed<T>` / `ObservableList<T>`
```cpp
#include "NovaUI3/Reactive.h"
using namespace novaui3;

Observable<int> baseAtk(120);
Observable<int> buffAtk(30);

// 自动追踪所有被读取的 Observable，上游任一变化时懒重算并自动去重
Computed<int> totalAtk([&]() { return baseAtk.Get() + buffAtk.Get(); });
auto sub = totalAtk.Subscribe([](int v) { /* 刷新 UI */ });

// 增量且支持回调内重入取消订阅的安全列表
ObservableList<std::string> inventory;
auto listSub = inventory.Subscribe([](const ListChange& ch) {
    // ch.kind: Insert / Remove / Move / Reset
});
inventory.PushBack("霜陨圣剑");
```

### 4.4 四档 `DiagnosticsEngine` 与 `ExceptionBoundary`
```cpp
#include "NovaUI3/Diagnostics.h"
#include "NovaUI3BackendWin32/Win32Diagnostics.h"

// 1. 桌面程序一行初始化（自动匹配 CMake NOVAUI_BUILD_PROFILE）：
//    Debug: Trace + 控制台 + 文件 + 弹窗 | Beta: Info + Dump | Release: Warn | Production: 仅 Error/Fatal
novaui3::win32::InitializeDefaultWin32Diagnostics("logs/app.log", "dumps/");

// 2. 分级日志宏（Production 下 Trace/Debug/Info 在编译期彻底从二进制剔除！）
NOVAUI_LOG_INFO(novaui3::ErrorCategory::General, "Application initialized");
NOVAUI_LOG_ERROR(novaui3::ErrorCategory::Render, "SwapChain resize failed");

// 3. 边界异常安全拦截（按当前 BuildProfile 自动决定是否弹窗与刷盘）
bool ok = novaui3::ExceptionBoundary::Guard([&]() {
    return doc.LoadViewFromFile("views/main.nxml");
}, false, novaui3::ErrorCategory::ParseXml);
```

### 4.5 独立输入输出引擎（`NovaUI::IO`）
```cpp
#include "NovaUI3IO/IOEngine.h"
#include "NovaUI3BackendWin32/Win32XInputDevice.h"
using namespace novaui3;

io::IOEngine ioEngine;
auto gamepad = std::make_shared<win32::Win32XInputDevice>(0, 100);
ioEngine.RegisterInputDevice(gamepad);
ioEngine.RegisterOutputDevice(gamepad);

// 逻辑动作映射 + 摇杆死区（0.20 过滤漂移）
ioEngine.ActionMap().Bind(io::DeviceKind::Gamepad, win32::XInputCodes::kBtnA, "UI.Confirm");
ioEngine.ActionMap().Bind(io::DeviceKind::Gamepad, win32::XInputCodes::kAxisLX, "UI.StickX", true, 0.20f);

// 每帧消费逻辑动作，并在释放技能/点击时下发双马达震动反馈
std::vector<io::LogicalActionEvent> actions;
ioEngine.PollAndDrain(actions);
for (const auto& act : actions) {
    if (act.actionId == "UI.Confirm") {
        ioEngine.DispatchOutput(io::OutputCommand{io::DeviceKind::Gamepad, 100, "haptic.click", 0.4f, 0.2f, 60, {}});
    }
}
```

### 4.6 桌面无焦点浮层与热重载（`PopupWindowHost` + `HotReloadWatcher`）
```cpp
novaui3::win32::PopupWindowOptions opts;
opts.title       = L"NovaIsland";
opts.noActivate  = true; // 启用 WS_EX_NOACTIVATE + MA_NOACTIVATE，绝不抢占前台焦点！
opts.backdrop    = novaui3::win32::BackdropMode::Acrylic;
opts.darkMode    = true;

host.SetDispatcher(&dispatcher);
host.Create(doc, backend, opts);

novaui3::win32::HotReloadWatcher watcher;
watcher.Start("assets", dispatcher, [&](const std::filesystem::path&) {
    doc.Styles().Clear();
    (void)doc.LoadStyleSheetFromFile("assets/styles/app.nss");
    (void)doc.Reload();
});
host.ShowAndRunModal();
```

---

## 五、框架扩展指南（如何进行二次开发与扩展）

NovaUI 的全部核心模块均为接口驱动，支持以下 **6 种标准零侵入扩展方式**：

| 扩展目标 | 需实现的接口 / 机制 | 扩展要点 |
| :--- | :--- | :--- |
| **1. 自定义业务组件与插件挂载区** | `.nxml` `<Component>` + `<Params>` + `<Slot>` / `SlotRegistry` | 业务控件沉淀为声明式 `<Component>`；插件模块通过 `SlotRegistry::Contribute("SlotName", ...)` 动态注入，宿主窗口零改动。 |
| **2. 接入自定义图形后端（D3D12 / Vulkan / Metal）** | 继承 `IRenderBackend` + `ITextEngine`，消费 `UIDocument::BuildSnapshot(...)` | 使用 `FrameRingBuffer`（`N = maxFramesInFlight`）消费自包含 UTF-8 `RenderSnapshot`，配合 `D3D12BatchBuilder` 与 `ShelfRowAtlas` 录制 GPU 命令；资源释放必须经由 `DeferredReleaseQueue` 等待 GPU Fence。 |
| **3. 接入自定义外部硬件设备（串口 / HID / MIDI / StreamDeck）** | 继承 `io::IInputDevice` 与/或 `io::IOutputDevice` | 同步轮询设备实现 `Poll(...)`；独立线程读取的串口/USB 设备直接调用 `ioEngine.PushExternalEvent(...)` 线程安全入队；通过 `IOutputDevice::SendOutput(...)` 回写 LED、屏幕图标或串口指令。 |
| **4. 接入自定义日志、告警弹窗或远程崩溃上报** | 继承 `ILogSink`、`IAlertPresenter`、`ICrashReporter` | 游戏全屏态可注入游戏内红色 Toast 替代 Win32 `MessageBoxW`；生产环境通过 `ICrashReporter` 将崩溃摘要与日志上报至 Sentry / 自建平台。 |
| **5. 移植至 Linux / macOS 桌面平台** | 继承 `IPlatformServices`（PAL）与 `IPopupPresenter` | `NovaUI::Core` 与 `NovaUI::IO` 已做到 100% 平台无关，仅需在目标平台实现剪贴板、光标、多屏 DPI 与无焦点弹窗宿主的适配层。 |
| **6. 扩展 VFS 资源包格式与 F12 检查器面板** | 扩展 `VfsAssetManager` 与 `InspectorOverlay` | 按 `VfsAssetManager::MountPakBytes` 规范接入加密/压缩资源包，务必保留缺失/损坏回退至 `BuiltinCheckerboard16x16()` 的防崩溃兜底。 |

---

## 六、开发协同者规范声明（Contributor Guidelines）

所有参与 NovaUI 开发、维护或提交 PR 的协作者，必须共同遵守以下工程宪法：

### 6.1 架构与代码红线
1. **内核零平台污染**：`core/`（`NovaUI::Core`）与 `io/`（`NovaUI::IO`）中**严禁**出现 `<Windows.h>`、`<d2d1.h>`、`<d3d12.h>` 或任何特定 OS API。
2. **零警告编译门禁**：全量 Target 在 MSVC `/W4 /utf-8`（Clang/GCC `-Wall -Wextra`）下必须 **0 警告**；禁止裸 `new/delete`（资源一律 RAII / 智能指针 / `ComPtr` 托管）。
3. **热路径性能红线**：`Layout` / `Paint` / `BuildSnapshot` / `AnimationEngine::Tick` 热路径**严禁 `throw` C++ 异常**，稳态帧堆分配必须通过 `NovaUIV06Tests` 中的 **`allocCount == 0`** 全局 `operator new` 断言。
4. **跨文档术语统一**：新增接口与文档必须严格遵循 [00-context/glossary.md](./00-context/glossary.md) 权威术语（如统一使用 `EventReply`、`ViewportMetrics`、`ChunkedArena`、`Shelf/Row Packing + Epoch Reset`），禁止引入冲突别名。
5. **UI/UX 变更实机审查**：凡修改渲染、样式或交互代码，必须运行示例生成实机截图并肉眼/多模态核验零截断、Dark/Light 对比度 `>= 4.5:1`、同心圆角与七态完备。

### 6.2 Git 分支与提交规范
- **分支模型**：`main` 为受保护发布主干；开发统一从 `main` 切出 `feat/<topic>`、`fix/<topic>`、`refactor/<topic>` 或 `docs/<topic>`。
- **Conventional Commits**：提交信息严格采用 `<type>(<scope>): <summary>` 格式（如 `feat(io): add MIDI rotary encoder adapter`、`fix(core): clamp animation dt on wake`）。
- **PR 合入必过清单**：
  - [ ] MSVC `/W4 /utf-8` Release 全目标 **0 警告**通过；
  - [ ] `ctest --test-dir build -C Release --output-on-failure` 全部套件 **100% PASS**；
  - [ ] 新增公共 API 已补充对应单元测试与手册说明；
  - [ ] 涉及 UI 改动已附实机截图验证无视觉回归。

---

## 七、开源声明与第三方依赖许可（Open Source License）

### 7.1 NovaUI 开源协议（MIT License）
本项目以 **MIT License** 开源发布（完整原文见根目录 [LICENSE](../LICENSE)）：

```text
MIT License

Copyright (c) 2026 shansuhao

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

**权利与义务摘要**：
- ✅ **允许**：商业使用、修改源码、私有闭源集成、二次分发与再许可；
- 📌 **义务**：在分发源码或二进制产物时保留上述版权声明与 MIT 许可声明；
- ⚠️ **免责**：本软件按“现状（AS IS）”提供，不附带任何明示或暗示的担保，作者不对使用本软件造成的任何直接或间接损失承担责任。

### 7.2 第三方开源依赖与许可致谢
NovaUI 全部底层依赖均采用商业友好的 **MIT License**，无任何 GPL/LGPL 传染性风险：

| 依赖库 | 版本 | 开源协议 | 用途 | 官方仓库 |
| :--- | :--- | :---: | :--- | :--- |
| **`pugixml`** | `v1.16` | MIT | 高性能 `.nxml` 视图与组件模板解析 | https://github.com/zeux/pugixml |
| **`Facebook Yoga`** | `v3.2.2` | MIT | 工业级跨平台 Flexbox 布局引擎 | https://github.com/facebook/yoga |
| **`LunaSVG`** | `v3.5.0` | MIT | 高清 DPI 自适应 SVG 矢量图标光栅化（Win32 后端） | https://github.com/sammycage/lunasvg |
