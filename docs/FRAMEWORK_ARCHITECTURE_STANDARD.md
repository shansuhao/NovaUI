# NovaUI 框架架构宪法与开发标准 (`FRAMEWORK_ARCHITECTURE_STANDARD.md`)

> **定位**：框架本身即规范、即标准。本文档是 NovaUI 及其所有上层业务应用、插件与工具的最高工程宪法，所有研发人员与 AI 助手必须无条件遵守。

---

## 一、总纲：五大不可违背的架构铁律

| 编号 | 铁律名称 | 强制标准 | 违规红线 |
| :---: | :--- | :--- | :--- |
| **R1** | **基础库全包装与零裸用** | 框架不仅封装 UI 控件，必须统一包装所有基础能力（OS 窗口/托盘/热键、XML/INI、布局、图形、音频/视频、文件/VFS、日志/诊断）。业务代码**只能 `#include <NovaUI3/...>` 或 `<NovaPlugin/...>`**。 | 业务工程中出现 `#include <Windows.h>`、`#include <d2d1.h>`、`#include <pugixml.hpp>`、`#include <yoga/Yoga.h>` 等裸基础库或三方库头文件。 |
| **R2** | **三方库强制插件化** | 任何业务必需的新三方库（如 FFmpeg、SQLite、OpenCV、Curl、Lua），**禁止直接引入业务代码**；必须先抽象接口并封装为独立插件（`plugins/<name>/`）或升级为框架标准能力。 | 业务 `CMakeLists.txt` 直接 `target_link_libraries(app PRIVATE third_party_lib)`。 |
| **R3** | **无侵入与开闭原则（OCP）** | 像 Spring Boot 一样：**业务开发绝不修改框架源码**。新增组件通过 `NOVAUI_REGISTER_WIDGET` 自注册，新增插件通过 `NOVAUI_REGISTER_PLUGIN` 自注册，新增渲染模型通过 `RenderModelRegistry` 注册。 | 为加一个业务功能而去修改 `WidgetRegistry.cpp`、`Document.cpp` 的 `if-else` 或集中式 `switch-case`。 |
| **R4** | **双轨事件引擎（OOP + 函数式）** | 框架内部由统一事件引擎（`EventBus` + `Delegate<Args...>` + `EventLifecycleHost`）管理与派发事件，支持开发者二选一或混合使用：<br>1. **继承重写**：重写抽象基类的 `On_${EventName}(...)` 虚函数；<br>2. **委托/函数指针绑定**：通过 `Bind_${EventName}(fn)` 绑定自由函数、静态函数、成员函数指针或 Lambda。 | 在业务窗口中手写巨型 `switch(msg)` 或把业务逻辑硬编码进框架核心。 |
| **R5** | **零耦合与单文件洁净度** | 单文件推荐 `<= 300` 行（硬上限 `400` 行）；根目录 `CMakeLists.txt <= 80` 行，构建职责拆分为 `cmake/*.cmake`；模块间严格单向依赖，内部实现一律 `PRIVATE` 隔离，禁止传递泄露头文件。 | 出现 > 500 行上帝类、循环依赖、或公共头文件中泄露三方类型。 |

---

## 二、基础库全包装映射矩阵（严禁业务裸调）

| 基础能力域 | 底层实现（完全隐藏在 `PRIVATE` 实现层） | NovaUI 对外唯一标准抽象 |
| :--- | :--- | :--- |
| **操作系统窗口与消息** | Win32 `HWND`/`WndProc`/DWM/IMM32/Shell32 | `NovaUI3/PlatformWindow.h`（`IPlatformWindow` + `WindowDesc`） |
| **应用统一入口与配置** | `WinMain`/`main`、原始文件解析 | `NovaUI3/Application.h`（`INovaApp` + `NOVA_APPLICATION_MAIN`）、`ConfigHierarchy`（6 层级联 INI） |
| **声明式模板与样式** | `pugixml`、`Yoga` | `UIDocument`、`NovaUIC --batch`（`.ui/.nxml/.nss -> .gen.hpp/.gen.cpp`） |
| **图形渲染与文本测量** | Direct2D 1.3 / DirectWrite / D3D12 / Vulkan / SW | `IRenderBackend`、`RenderCommandList`、`RenderModelRegistry` |
| **动画与物理动效** | 数学公式与帧计时器 | `NovaUI3/Animation/`（6 模块：`AnimEasing`、`TypedKeyframeTrack`、`TimelineEventTrack`、`Timeline`、`AnimationStateMachine`、`AnimationDirector`） |
| **事件与消息解耦** | 裸回调指针 / `WM_*` switch | `Delegate<Args...>`、`EventBus`、`EventLifecycleHost`（`On_${EventName}`） |
| **扩展三方能力** | FFmpeg / SQLite / OpenCV / 音频 / 网络等 | `NovaUI3/Plugin.h`（`INovaPlugin` + `PluginRegistry` 自定义插件） |

---

## 三、Spring Boot 式扩展与 `On_${EventName}` 事件规范

框架通过 `NovaUI3/EventLifecycle.h` 提供统一的抽象基类 `EventLifecycleHost`，覆盖完整生命周期与交互事件：

```cpp
class MyBusinessPanel : public novaui3::EventLifecycleHost {
protected:
    // 方式 A：OOP 继承重写默认事件钩子（On_${EventName}）
    void On_Init() override { /* 初始化业务状态 */ }
    void On_Click(const novaui3::EventArgs& e) override { /* 处理点击 */ }
    void On_ValueChanged(const novaui3::Variant& nextVal) override { /* 响应数值变更 */ }
    void On_CustomEvent(std::string_view name, const novaui3::Variant& payload) override { /* 自定义事件 */ }
};

// 方式 B：函数指针 / Lambda 绑定委托（零继承侵入）
panel.Bind_Click(&OnStaticButtonClick);
auto conn = panel.Bind_ValueChanged([](const novaui3::Variant& v) { /* ... */ });
```

### 事件执行顺序约定（确定性）
1. 外部调用 `Emit_${EventName}(...)`（或由框架内部事件引擎触发）；
2. 首先执行虚函数钩子 **`On_${EventName}(...)`**（支持子类重写与调用父类默认实现）；
3. 随后通过 **`Delegate<...>`** 按优先级广播给所有绑定的函数指针 / Lambda；
4. 若绑定了 `EventBus`，同步发布至全局类型安全事件总线，实现跨模块零耦合通信。

---

## 四、目录与 CMake 模块化标准

```text
NovaUI/
├── CMakeLists.txt                # <= 80 行：仅声明选项并 include cmake/*.cmake
├── cmake/
│   ├── NovaUIDeps.cmake          # 第三方基础库解析（全 PRIVATE 隔离）
│   ├── NovaUIWidgets.cmake       # NovaUIC 编译器与全量 .ui 清单 --batch 管线
│   ├── NovaUICore.cmake          # NovaUI::Core 与 NovaUI::IO 核心库
│   ├── NovaUIBackends.cmake      # Win32D2D / Runtime / Headless / D3D12 / DevTools
│   ├── NovaUITests.cmake         # CTest 全量单元测试注册
│   ├── NovaUIExamples.cmake      # Demo 与 10 大商用场景实测实例
│   └── NovaUIInstall.cmake       # SDK install / find_package(NovaUI CONFIG) 导出
├── core/                         # 严格零 <Windows.h>，平台无关内核与 56+ 自注册组件
├── backends/                     # 平台/GPU 后端（仅通过 PlatformWindow/IRenderBackend 暴露）
├── plugins/                      # 所有第三方扩展库的唯一合法封装目录
├── tools/NovaUIC/                # 编译期 .ui/.nxml/.nss 代码生成器
└── docs/                         # 架构宪法、插件规范、组件规范、渲染模型手册
```
