# NovaUI 统一领域术语与口径词典（Glossary）

> **状态**：权威生效（v2.0）  
> **适用范围**：`01-COMPETITOR-ANALYSIS.md` ~ `07-RD-ROADMAP-WBS.md`、`E:\MyProject\NovaUI` 源码及所有跨插件知识库（PM / Architect / Design / Dev / QA / PMO）。  
> **铁律**：全套文档与代码必须严格使用本词典「权威术语」列，**严禁**混用禁用别名。

| 权威术语（Canonical） | 禁用别名（Banned） | 精确定义与工程口径 |
|---|---|---|
| `EventReply` | ~~`FReply`~~ | 事件冒泡/隧道处理返回值结构 `{ bool consumed; bool needsRedraw; bool capturePointer; }`，用于表达事件消费、按需重绘与指针捕获。 |
| `ViewportMetrics` | ~~`DisplayInfo` / `ScreenScale`~~ | 跨模式多屏异构 DPI 与安全区视口度量契约 `{ float logicalWidth; float logicalHeight; float dpiScale; float uiScale; Edges safeAreaInsets; }`（物理尺寸通过只读派生方法 `PhysicalWidth()/PhysicalHeight()` 计算，杜绝字段漂移）。 |
| `IPopupPresenter` | ~~`PopupManager`~~ | 跨模式弹出层（ContextMenu / Tooltip / ComboBox / Modal）抽象呈现接口：桌面模式桥接 Win32 无焦点顶层窗口，游戏模式挂载至 `ViewportOverlayStack`。 |
| `ExecutionMode` | ~~`RuntimeProfile`~~ | 框架运行线程与提交模型枚举：`DesktopSingleThread`（事件驱动按需重绘）、`GameSingleThread`（主线程直写命令流）、`GameMultiThread`（UI 逻辑线程提交不可变 `RenderSnapshot` 至渲染线程）。 |
| `RenderSnapshot` | ~~`DrawListView`~~ | 双缓冲/三缓冲自包含渲染快照，所有顶点、命令与 UTF-8 文本拷贝均分配在帧环形 `ChunkedArena` 内，零外部悬垂指针。 |
| `ChunkedArena` | ~~`LinearScratchBuffer`~~ | 帧环形块分配器（`N = maxFramesInFlight`，默认 3 帧），支持零碎片 `Reset()` 与整块归还，确保单帧热路径 `allocCount == 0`。 |
| `DirtyFlags` | ~~`bNeedsUpdate`~~ | 三档脏标记位掩码：`DirtyFlags::Layout`（触发 Yoga 重排）、`DirtyFlags::Paint`（仅重绘不重排）、`DirtyFlags::Volatile`（高频动态属性直通更新）。 |
| `ElementHandle` | ~~`UIElement*`（跨帧回调中）~~ | 弱代际句柄 `{ uint32_t index; uint32_t generation; }`，彻底杜绝动画回调、异步任务或延迟事件访问已销毁节点引发的 UAF。 |
| `ITextEngine` | ~~`FontRenderer`~~ | 平台无关文本排版与字形测量抽象接口，统一接收 UTF-8 `std::string_view`，返回 `TextLayoutHandle` 与 `TextMetrics`；桌面实现对接 DirectWrite，游戏实现对接 FreeType/HarfBuzz + R8 单通道字形光栅化/SDF（`2048×2048 R8 = 4MB`）。 |
| `IRenderBackend` | ~~`GfxDevice`~~ | 平台无关 2D/UI 渲染后端接口，消费 `RenderSnapshot` 执行合批绘制、裁剪栈与纹理绑定；实现包括 `Win32D2D`、`D3D12`、`Headless`。 |
| `AnimationEngine` | ~~`TweenManager`~~ | 四层八核动画驱动引擎（`AnimMath & Solvers`、`KeyframeTrack`、`PropertyBinder`、`Timeline`、`AnimStateMachine`、`AnimationClock`、`EventTriggerBridge`、`ActiveTrackScheduler`），支持 `PaintOnly` / `LayoutAffecting` 脏路径分流与 `Retarget` 速度继承仲裁。 |
| `IPlatformServices` | ~~`Win32Util`~~ | 平台抽象层（PAL）服务接口：统一封装剪贴板、系统光标、拖拽源/目标、系统偏好（`ReducedMotion` / 主题色）与原生文件对话框。 |
| `FocusScope` | ~~`TabGroup`~~ | 焦点域容器（`Trap` 模态囚禁、`Restore` 关闭回溯、`GamepadDirectional` 手柄四向导航），保障桌面键盘流与游戏手柄/键鼠双模无缝导航。 |
| `Shelf/Row Packing + Epoch Reset` | ~~`Skyline-BL + LRU`~~ | 动态字体与图标图集（Atlas）打包与回收策略：按行高分桶装箱，图集满时按帧代际（Epoch）整体清理重建，避免碎片化与单字形 LRU 抖动。 |
| `No-Activate`（无焦点激活） | ~~`BackgroundWindow`~~ | 桌面灵动岛/悬浮浮层/右键菜单呼出时不抢占当前前台应用（IDE/浏览器/游戏）键盘输入焦点的原生窗口属性（Win32 `WS_EX_NOACTIVATE` + `WM_MOUSEACTIVATE -> MA_NOACTIVATE`）。 |
| `DiagnosticsEngine` / `BuildProfile` | ~~`DebugPrintf` / `CrashHandler`~~ | 分级日志与异常捕获诊断底座：通过 `NOVAUI_BUILD_PROFILE` 支持 `Debug`（Trace + 弹窗）/ `Beta`（Info + Dump）/ `Release`（Warn + 本地日志）/ `Production`（编译期裁剪 + 仅落盘 `Error/Fatal` + 零弹窗）四档策略；热路径强制零抛异常 `Result<T>`，边界使用 `NovaException` + `ExceptionBoundary::Guard`，平台层通过 `Win32CrashGuard`（SEH + `std::set_terminate`）强刷日志与生成 MiniDump。 |
| `IOEngine`（`NovaUI::IO`） | ~~`GamepadUtil` / `HidHelper`~~ | 独立于 UI 内核的外部输入输出设备引擎（零 `<Windows.h>`）：支持可插拔 `IInputDevice`（键鼠/手柄/数位板/HID/串口/MIDI）与 `IOutputDevice`（双马达震动/音效/灯效/外设回写）、`InputActionMap` 死区过滤、设备热插拔与 `InputHintMode` 自动切换、跨线程安全入队与确定性录制回放。 |
