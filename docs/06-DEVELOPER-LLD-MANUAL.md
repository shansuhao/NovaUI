# 06 · NovaUI 详细开发说明书（LLD & 框架扩展指南 · v2.0 统一契约版）

> **文档角色**：核心研发工程师  
> **契约一致性声明**：本文所有接口签名与 [03-ARCHITECTURE-DESIGN.md](./03-ARCHITECTURE-DESIGN.md) 严格 1:1 对齐，全链路统一 **UTF-8 `std::string_view`**，热路径 **零 `std::wstring` 堆分配**。

---

## 一、快速集成（CMake）

```cmake
include(FetchContent)
FetchContent_Declare(
    NovaUI
    GIT_REPOSITORY https://github.com/shansuhao/NovaUI.git
    GIT_TAG        v0.6.0
)
FetchContent_MakeAvailable(NovaUI)

# 游戏引擎接入（仅内核 + 自实现 IRenderBackend / ITextEngine）
target_link_libraries(MyGame PRIVATE NovaUI::Core)

# Windows 桌面应用接入（内核 + Direct2D/DirectWrite/DirectComposition 后端）
target_link_libraries(MyDesktopApp PRIVATE NovaUI::Win32D2D NovaUI::Core)
```

---

## 二、业务层标准开发流程（三分离范式）

1. **样式表（`.nss`）**：声明 `:root` / `:root[theme="light"]` Design Tokens、父→子级联（`.row:hover > .title`）与物理弹簧（`transition: scale 140ms spring(380, 26)`）。
2. **组件与视图（`.nxml`）**：沉淀 `<Component>`，用 `<Params>` 承载自定义业务变量（如 `shellCmd`/`itemId`），用 `<VirtualizingList>` 或 `<ItemsControl KeyField="Id">` 绑定集合。
3. **纯 C++20 ViewModel**：继承 `novaui3::ViewModel`，用 `Observable<T>`、`CommandRegistry` 与 `UiDispatcher` 驱动业务逻辑（零坐标、零颜色硬编码）。

---

## 三、框架扩展指南 1：实现 `ITextEngine` + `IRenderBackend`（接入 D3D12 游戏引擎）

按 [03-ARCHITECTURE-DESIGN.md](./03-ARCHITECTURE-DESIGN.md) §2.3 契约，文本整形与图形提交严格分离，通过 `TextLayoutHandle` 与 `TextureHandle` 零拷贝桥接：

```cpp
// 1. 实现 ITextEngine（UTF-8 输入，内部按 Shelf/Row 2048x2048 R8 字形图集缓存）
class D3D12TextEngine final : public novaui3::ITextEngine {
public:
    novaui3::Vec2 MeasureTextUtf8(std::string_view utf8, const novaui3::TextStyle& style, float maxWidth) override;
    novaui3::TextLayoutHandle CreateOrCacheLayout(std::string_view utf8, const novaui3::TextStyle& style, float maxWidth, float maxHeight) override;
    uint32_t HitTestPoint(novaui3::TextLayoutHandle handle, float localX, float localY) override;
    novaui3::Rect GetCaretRect(novaui3::TextLayoutHandle handle, uint32_t utf8ByteOffset) override;
};

// 2. 实现 IRenderBackend（消费自包含 RenderSnapshot，支持 N-Frames-In-Flight 独立渲染线程）
class D3D12GameBackend final : public novaui3::IRenderBackend {
public:
    bool SubmitSnapshot(const novaui3::RenderSnapshot& snapshot, const novaui3::ViewportMetrics& metrics) override;
    void ReleaseTextLayout(novaui3::TextLayoutHandle handle) override;
    void ReleaseTexture(novaui3::TextureHandle handle) override;
};

// 3. 游戏主循环集成（支持输入防穿透 + 多帧飞行零 UAF）
void OnGameInput(float x, float y, bool pressed) {
    const novaui3::EventReply reply = uiDoc.OnPointerEvent(x, y, pressed);
    if (reply.consumed) {
        return; // UI 吞噬点击，绝不穿透触发角色攻击或相机旋转！
    }
    gameCamera.HandleInput(x, y, pressed);
}

void OnGameTickAndRender(float dt, uint32_t frameIndex, ID3D12GraphicsCommandList* cmdList) {
    uiScheduler.DrainPriorityQueue();                 // 1. 消费后台线程事件
    uiAnimEngine.Update(dt, novaui3::TimeChannel::GameScaled);
    uiDoc.Layout(viewportMetrics, &d3d12TextEngine);  // 2. 仅重排 DirtyFlags::Layout 子树
    const auto& snapshot = uiRenderEngine.BuildSnapshot(frameIndex % 3); // 3. 写入对应在飞槽位 ChunkedArena
    d3d12Backend.SetCommandList(cmdList);
    d3d12Backend.SubmitSnapshot(snapshot, viewportMetrics);
}
```

> **Win32 桌面后端 UTF-8 零堆分配技巧**：`Win32TextEngine` 在调用 DirectWrite 宽字符 API 时，对 `<= 256` 字符的短文本统一使用栈上 `wchar_t stackBuf[256]` 转换，仅超长文本才回退至 Arena 临时缓冲，彻底守住零每帧 `malloc` 红线。

---

## 四、框架扩展指南 2：无头自动化测试与性能基线门禁

```powershell
# 1. 运行无头 CTest 单元测试（零窗口、CI 可跑）
ctest --test-dir build -C Debug --output-on-failure

# 2. 运行 1.5x HiDPI 离屏视觉回归抓图
.\build\Debug\studio_showcase_demo.exe --theme dark  --capture qa_dark.png
.\build\Debug\studio_showcase_demo.exe --theme light --capture qa_light.png
```
