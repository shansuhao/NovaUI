# 06 · NovaUI 详细开发说明书（LLD & 框架扩展指南）

> **文档角色**：核心研发工程师  
> **读者对象**：① 使用 NovaUI 开发桌面外壳或游戏 HUD 的业务开发者；② 扩展新控件、新平台或新图形后端（如 D3D12/Vulkan）的框架贡献者。

---

## 一、快速集成（CMake）

```cmake
# 方式 1：FetchContent 远程一键拉取（推荐）
include(FetchContent)
FetchContent_Declare(
    NovaUI
    GIT_REPOSITORY https://github.com/shansuhao/NovaUI.git
    GIT_TAG        v0.5.0
)
FetchContent_MakeAvailable(NovaUI)

# 游戏引擎接入（仅内核 + 自实现 IRenderBackend）
target_link_libraries(MyGame PRIVATE NovaUI::Core)

# Windows 桌面应用接入（内核 + Direct2D/DirectComposition 后端）
target_link_libraries(MyDesktopApp PRIVATE NovaUI::Win32D2D NovaUI::Core)
```

---

## 二、业务层标准开发流程（三分离范式）

1. **编写样式表（`.nss`）**：声明 `:root` / `:root[theme="light"]` Design Tokens、父→子级联规则（`.row:hover > .title`）与弹簧过渡（`transition: scale 140ms spring(380, 26)`）。
2. **编写组件库与视图（`.nxml`）**：沉淀可复用 `<Component>`，用 `<Params>` 承载自定义业务变量（如 `shellCmd` / `itemId`），用 `<VirtualizingList>` 或 `<ItemsControl KeyField="Id">` 绑定大数据集合。
3. **编写纯 C++20 ViewModel**：继承 `novaui3::ViewModel`，用 `Observable<T>`、`ObservableCollection`、`CommandRegistry` 与 `UiDispatcher` 驱动业务逻辑（零像素坐标、零颜色常量）。

---

## 三、框架扩展指南 1：实现自定义 `IRenderBackend`（接入 D3D12 游戏引擎）

在游戏主循环中接入 NovaUI 仅需 4 步：

```cpp
class D3D12GameBackend final : public novaui3::IRenderBackend {
public:
    // 1. 返回精确文本宽高（对接 DirectWrite / FreeType Skyline 字形图集）
    novaui3::Vec2 MeasureText(
        const std::wstring& text, const std::wstring& fontFamily,
        float fontSize, novaui3::FontWeight weight, float maxWidth) override;

    // 2. 将 RenderCommandList 录制为 Instanced SDF + Textured Quad 批处理写入 D3D12 CommandList
    bool RenderFrame(
        const novaui3::RenderCommandList& commands,
        float viewportW, float viewportH, float dpiScale) override;
};

// 游戏每帧调用（GameEmbedded 零阻塞模式）：
void OnGameFrame(float dt, ID3D12GraphicsCommandList* cmdList) {
    uiDispatcher.Drain();                    // 1. 消费后台线程事件
    uiDoc.Update(dt);                        // 2. 推进活跃弹簧动画与延迟血条
    uiDoc.Layout(viewportW, viewportH, &d3d12Backend);
    uiDoc.Paint(frameCmdList);               // 3. 写入预分配 FrameArena
    d3d12Backend.SetCommandList(cmdList);
    d3d12Backend.RenderFrame(frameCmdList, viewportW, viewportH, dpiScale);
}
```

**D3D12 HLSL Instanced SDF 着色器要点**：
- 每个 `CmdRoundedRect` / `CmdShadow` 打包为 64-byte `UiRectInstance` 写入 `StructuredBuffer`；
- 片元着色器用 `sdRoundedBox(p, halfSize, radius)` 一遍计算抗锯齿主体、1px 顶部高光渐变边与解析柔阴影，整个 HUD + 背包仅需 **2–4 个 DrawCall**。

---

## 四、框架扩展指南 2：跨线程安全更新与热重载接入

```cpp
novaui3::UiDispatcher dispatcher;
host.SetDispatcher(&dispatcher); // 后台 Post 自动 PostMessageW 唤醒 0fps 休眠主循环

// 任意工作线程安全更新 UI
std::thread([&] {
    auto data = FetchAsyncData();
    dispatcher.Post([&, data = std::move(data)] {
        vm->StatusText.Set(L"加载完成");
        vm->Rows.SetItems(data);
    });
}).detach();

// 开发期开启 .nxml / .nss 实时热重载（120ms 防抖）
novaui3::win32::HotReloadWatcher watcher;
watcher.Start(L"assets/", dispatcher, [&](const std::filesystem::path&) {
    doc.Styles().Clear();
    doc.LoadStyleSheetFromFile(stylePath);
    doc.Reload();
});
```

---

## 五、无头自动化测试与离屏视觉回归

```powershell
# 1. 运行无头 CTest 单元测试（零窗口、CI 可跑）
ctest --test-dir build -C Debug --output-on-failure

# 2. 运行 1.5x HiDPI 离屏视觉回归抓图
.\build\Debug\studio_showcase_demo.exe --theme dark  --capture qa_dark.png
.\build\Debug\studio_showcase_demo.exe --theme light --capture qa_light.png
```
