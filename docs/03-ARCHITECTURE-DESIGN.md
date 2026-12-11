# 03 · NovaUI 产品架构设计文档与全套架构图谱（v2.0 架构评审硬化版）

> **文档角色**：首席系统架构师（Principal Systems Architect）  
> **架构标准**：C4 Model + arc42 + 微内核引擎装配架构  
> **人机隐喻**：基础引擎是**骨架**，算法库与标准控件是**血肉器官**，事件/调度/MVVM 驱动器是**神经元**。本文重点解决 Desktop Shell 与 Game UI 双端并发内存安全、接口依赖倒置、数据与算法硬伤及受控演进迁移。

---

## 一、框架模块划分与严格单向依赖（5 层架构 · 5 个 CMake Target）

为避免过早碎片化（抑制 9 Target 构建膨胀），`v0.6–v0.9` 将 **16 大工业级子系统** 逻辑分层收敛进 **5 个清晰 CMake Target**：
1. `NovaUI::Core`（纯 C++20 静态库，零 `<Windows.h>`，内部按命名空间/子目录严格分层）
2. `NovaUI::Win32D2D`（Win32 + D2D 1.3 + DirectWrite + DirectComposition + IMM32 桌面后端）
3. `NovaUI::D3D12`（`v0.9` D3D12 Instanced SDF + Shelf GlyphAtlas 游戏后端）
4. `NovaUI::Headless`（无头 MockBackend + WIC 离屏 PNG 视觉回归测试桩）
5. `NovaUI::DevTools`（可选编译的 F12 Live Inspector 叠层与帧耗时剖析器）

```mermaid
flowchart TB
    subgraph L5["L5 · 宿主应用与游戏场景"]
        A1["Desktop Shell: NovaMenu / NovaDock / NovaSettings / Studio"]
        A2["Game Engine: D3D12Learn / nature-force-rpg HUD & Inventory"]
    end

    subgraph L4["L4 · 外观门面与开发工具 (UIDocument Facade + NovaUI::DevTools)"]
        F1["UIDocument Facade (.nxml / .nss 统一入口)"]
        F2["NovaUI::DevTools (F12 LiveInspector 盒模型/样式/耗时)"]
        F3["Global Orchestration (CommandRegistry + SlotRegistry + ServiceContainer)"]
    end

    subgraph L3["L3 · NovaUI::Core 内核 (纯 C++20 零 Windows.h · 严格无环分层)"]
        subgraph L3_TOP["L3b · 驱动与调度引擎 (神经元)"]
            E7["SystemScheduler (ExecutionMode / 3级 Priority Dispatcher / VFS & i18n)"]
            E3["EventEngine (Tunnel-Bubble / EventReply / HitTestGrid / HoverIntent / FocusGraph)"]
            E5["AnimationEngine (4层8核: Clock / ActivePool / Spring+Decay / Timeline / Retarget)"]
            E2["ReactiveEngine (Observable / Computed / ValueConverter / Keyed LIS Diff)"]
        end
        subgraph L3_MID["L3a · 结构、布局与渲染引擎 (骨架)"]
            E1["ComponentEngine (CompiledTemplate AST / ElementPool / Lifecycle)"]
            E4["LayoutEngine (Yoga Flexbox + Grid + Absolute + VirtualizingList)"]
            E6["RenderEngine (Invalidation L-P-U / Chunked FrameArena / RenderSnapshot / Overlay)"]
        end
        subgraph L3_BASE["L3.0 · 共享基础原语层 (零反向依赖，彻底破环)"]
            B0["Types / ElementHandle / DirtyFlags / TreeNode / ViewportMetrics / EventReply"]
        end
    end

    subgraph L2["L2 · 4 大依赖倒置纯虚接口 (定义在 NovaUI::Core 内)"]
        I1["IRenderBackend (SubmitSnapshot / ShadowCache / TextureHandle)"]
        I2["ITextEngine (UTF-8 Measure / HitTestPoint / TextLayoutHandle)"]
        I3["IPlatformServices (IPopupPresenter / Clipboard / Cursor / IME / Clock)"]
        I4["IResourceProvider (FS / PAK / Memory Stream / HotReload)"]
    end

    subgraph L1["L1 · 可插拔平台与图形后端 (依赖并实现 L2 接口)"]
        B1["NovaUI::Win32D2D (D2D 1.3 + DWrite + DComp + Win11 Backdrop)"]
        B2["NovaUI::D3D12 (HLSL Instanced SDF + Shelf GlyphAtlas + NineSlice)"]
        B3["NovaUI::Headless (MockBackend + Offscreen PNG)"]
    end

    A1 --> F1
    A2 --> F1
    F1 --> L3_TOP
    F2 --> E6
    F3 --> E3
    L3_TOP --> L3_MID
    L3_MID --> L3_BASE
    L3_TOP --> L3_BASE
    E6 --> I1
    E6 --> I2
    E4 --> I2
    E7 --> I3
    E1 --> I4
    B1 -.->|implements| I1
    B1 -.->|implements| I2
    B1 -.->|implements| I3
    B1 -.->|implements| I4
    B2 -.->|implements| I1
    B2 -.->|implements| I2
    B2 -.->|implements| I4
    B3 -.->|implements| I1
    B3 -.->|implements| I2
```

> **依赖倒置铁律**：箭头方向严格为 `L1 Backends -.->|implements| L2 Interfaces`，`L2` 与 `L3` 永不引用任何具体后端头文件。`L3.0` 作为最底层纯值类型打破了 `Event/Animation/Layout/Render` 之间的循环依赖。

---

## 二、双模式运行、并发与内存安全模型（专章）

### 2.1 三种显式执行模式（`ExecutionMode`）
| 执行模式 | 适用场景 | 线程边界 | `FrameArena` 分片数 | 休眠策略 |
| :--- | :--- | :--- | :---: | :--- |
| **`DesktopSingleThread`** | Windows 桌面外壳 / 工具 | 单 Win32 STA 线程 | 1 片（每帧 Reset） | `MsgWaitForMultipleObjects(INFINITE)` 0fps 休眠 |
| **`GameSingleThread`** | 轻量游戏 / 编辑器 | 游戏主线程同步录帧 | 1 片（每帧 Reset） | 外部 `TickFrame(dt)` 驱动 |
| **`GameMultiThread`** | 高帧率 D3D12/Vulkan 游戏 | 主线程（UI 更新+生成快照）↔ 独立渲染线程（录制 GPU CommandList） | **`N = maxFramesInFlight`（默认 3 片环形槽位）** | 外部驱动，主/渲染线程通过 `frameIndex % N` 严格隔离 |

### 2.2 `FrameArena` 并发安全与溢出防线
1. **多帧在飞防 UAF（N-Frames-In-Flight Ring）**：`RenderEngine` 维护 `N` 个独立 `ChunkedArena`（D3D12 默认 `N = 3`），仅在对应 GPU Fence 确认完成后才 `Reset()` 该槽位，彻底杜绝“双缓冲覆盖第 3 帧在飞命令”的崩溃。
2. **链式分块扩容（Chunked Block）**：初始预分配 `256KB` 线性块；若复杂页面单帧命令超出容量，自动链式挂接新的 `256KB` 块（不移动旧块指针，不越界、不丢图），后续帧保持高水位复用，实现稳态 **0 次 `malloc`**。
3. **自包含不可变 `RenderSnapshot`（严禁悬空 `string_view`）**：
   - `CmdText` 存储的 UTF-8 `std::string_view` **必须指向拷贝进当前 `FrameArena` 内部的字节切片**，严禁指向 `UIElement::text`，保证渲染线程读取期间主线程随意改文本也 **100% 线程安全、零 UAF**。
4. **GPU 资源延迟释放防线（Deferred Release Queue）**：
   - `IRenderBackend::ReleaseTextLayout(TextLayoutHandle)` 与 `ReleaseTexture(TextureHandle)` 仅代表逻辑层交出所有权。在 `GameMultiThread` 模式下，后端**严禁立即销毁底层 D3D12 纹理/SRV 或 DirectWrite 排版对象**，必须将其推入按 `frameIndex` 标记的 `DeferredReleaseQueue`，**仅在对应帧的 GPU Fence 确认完成后才真正执行物理销毁**，彻底杜绝渲染线程/GPU 在飞消费同一句柄引发的 `Device Removed` / GPU UAF 崩溃。

### 2.3 双端宿主差异收敛契约（核心 C++20 最小接口）

```cpp
namespace novaui3 {

// 1. 统一桌面 DPI 与游戏参考分辨率/安全区
struct ViewportMetrics {
    float logicalWidth{1280.0f};
    float logicalHeight{720.0f};
    float dpiScale{1.0f};        // Desktop Per-Monitor DPI (1.0 / 1.25 / 1.5 / 2.0)
    float uiScale{1.0f};         // Game 参考分辨率缩放 (如 currentH / 1080.0f)
    Edges safeAreaInsets{};      // 主机/异形屏安全区内边距
    [[nodiscard]] constexpr uint32_t PhysicalWidth()  const noexcept { return static_cast<uint32_t>(logicalWidth * dpiScale); }
    [[nodiscard]] constexpr uint32_t PhysicalHeight() const noexcept { return static_cast<uint32_t>(logicalHeight * dpiScale); }
};

// 2. 输入消费与重绘彻底解耦（解决游戏点击穿透与桌面节能两难）
struct EventReply {
    bool consumed{false};        // true = UI 吞噬输入，游戏相机/角色攻击不得响应
    bool needsRedraw{false};     // true = 视觉状态改变，需触发重绘
    bool capturePointer{false};  // 请求拖拽/滑动期间指针捕获
    static constexpr EventReply Unhandled() noexcept { return {}; }
    static constexpr EventReply Handled(bool redraw = true) noexcept { return {true, redraw, false}; }
};

// 3. 跨接口不透明资源句柄（桥接 ITextEngine 与 IRenderBackend，零后端耦合）
struct TextLayoutHandle { uint64_t id{0}; };
struct TextureHandle    { uint64_t id{0}; };

// 4. L2 文本引擎接口（全链路 UTF-8 string_view，Win32 后端内部栈缓冲转 UTF-16）
class ITextEngine {
public:
    virtual ~ITextEngine() = default;
    virtual Vec2 MeasureTextUtf8(std::string_view utf8, const TextStyle& style, float maxWidth) = 0;
    virtual TextLayoutHandle CreateOrCacheLayout(std::string_view utf8, const TextStyle& style, float maxWidth, float maxHeight) = 0;
    virtual uint32_t HitTestPoint(TextLayoutHandle handle, float localX, float localY) = 0;
    virtual Rect GetCaretRect(TextLayoutHandle handle, uint32_t utf8ByteOffset) = 0;
};

// 5. L2 渲染后端接口（接收自包含 RenderSnapshot，零 std::wstring 分配）
class IRenderBackend {
public:
    virtual ~IRenderBackend() = default;
    virtual bool SubmitSnapshot(const RenderSnapshot& snapshot, const ViewportMetrics& metrics) = 0;
    // 注意：GameMultiThread 模式下仅交出逻辑所有权，后端必须入队 DeferredReleaseQueue，待 GPU Fence 完成后销毁
    virtual void ReleaseTextLayout(TextLayoutHandle handle) = 0;
    virtual void ReleaseTexture(TextureHandle handle) = 0;
};

// 6. 弹窗呈现策略（Desktop -> 独立 OS Popup HWND；Game -> 根部虚拟 OverlayLayer）
class IPopupPresenter {
public:
    virtual ~IPopupPresenter() = default;
    virtual uint32_t ShowPopup(std::shared_ptr<UIElement> content, Rect anchorLogical, bool modal) = 0;
    virtual void DismissPopup(uint32_t popupId) = 0;
};

} // namespace novaui3
```

---

## 三、核心架构备选方案权衡矩阵

| 架构决策点 | 备选方案 A | 备选方案 B | 选定方案与权衡理由 |
| :--- | :--- | :--- | :--- |
| **节点内存模型** | 全 ECS / SlotMap 扁平重构 | `UIElement` 紧凑核心 + 按需冷扩展块 (`unique_ptr<ScrollState>` 等) | **选 B（v0.6–v0.9）**：避免在 4 文件内核上做过度 ECS 重写，单节点体积从 >1.2KB 降至 ~240B，同时保留未来迁入 SlotMap 的 `ElementHandle` 句柄抽象 |
| **渲染命令产出** | 每帧全量遍历树重建 CommandList | 保留态 `Invalidation (L/P/U)` 脏子树 + `RenderSlice` 缓存 | **选 B（v0.7 落地）**：`RenderSlice` 缓存存放于持久池（带局部相对坐标），提交时按父偏移叠加拷入 `FrameArena`，静态界面省 70% CPU |
| **中文字形图集** | Skyline-BL + LRU（❌ 有空洞死锁缺陷） | **Shelf/Row 按字号分桶装箱 + Epoch Reset** | **选 B**：2048×2048 R8 单通道（4MB 显存）按字号行高分桶，容纳 4,000+ 汉字；图集满时触发 1 帧 Epoch Reset 重建当前屏幕活跃字形，零空洞碎片 |
| **SDF 阴影渲染** | 单 Instance Quad 同画主体+阴影（❌ Overdraw 爆炸） | **独立 Shadow Instance（按 `3*sigma` 扩张 Bounds）+ 桌面 9-Slice 纹理缓存** | **选 B**：桌面端复用 D2D 阴影 9-Slice 纹理（144Hz 拖拽 `<1ms`），游戏端仅对带阴影节点发射独立 Shadow Instance，无透明像素浪费 |

---

## 四、核心数据结构与算法硬化剖析

### 4.1 诚实的 `UIElement` 内存布局与稀疏属性表
- **冷热分离务实版**：不搞 `shared_ptr` 伪 DOD。`UIElement` 仅保留高频基础字段（`ElementHandle`, `ElementType`, `dirtyFlags`, `stateBits`, `layoutRect`, `ygNode`, `parent`），将 `ScrollState`、`TextInputState`（含 `undoStack`）、`ControlValueState` 拆为按需 `std::unique_ptr` 冷扩展块，普通 `Box`/`Text` 指针为空，零内存浪费。
- **小值内联 `SparsePropertyEntry`**：内联存储严格限定 `<= 16 Bytes`（`bool`/`int`/`float`/`Color`/`Vec2`/`Handle`），大对象（字符串、`LinearGradientSpec`）存进 `Document` 的只读对象池并用 `uint32_t poolIndex` 引用，彻底消除 `std::variant` 膨胀。

### 4.2 `HitTestGrid` 4 重工程盲区修复
1. **绑定滚动偏移**：每个注册项存储 `(ElementHandle, uint16_t scrollContainerId, Rect clippedScreenBounds)`；`ScrollView` 滚动时只更新该容器的 `scrollOffsetY` 偏移表，命中查询先对鼠标坐标叠加滚动偏移，避免滚动期全网格重建。
2. **强制裁剪区校验（ClipRect）**：命中查询在叠加滚动偏移后严格校验 `clippedScreenBounds`，**彻底杜绝误点滚动容器视口外被裁切的不可见元素**。
3. **超大节点剥离**：面积 `> 25%` 视口的节点（如全屏模态遮罩、背景画布）**不写入 2040 格网格**，单独存入 `m_largeOverlayElements` 线性表（通常仅 1–3 个），开关弹窗零网格风暴。
4. **动态变换节点**：正在执行 `translate`/`scale` 动画的元素标记为 `DynamicHit`，命中查询时先做逆变换再测局部矩形，保证运动中的按钮点击零错位。

### 4.3 七大核心算法与 4 层 8 核 `AnimationEngine` 深度融合
| 算法 / 引擎 | 工业级实现规格 | 复杂度与防线 |
| :--- | :--- | :--- |
| **1. Flexbox + Grid + Absolute** | Yoga 3.2.2（Flexbox）+ 轻量自研 2D Grid（仅支持固定/比例 `fr`/Auto 轨道，不实现完整 CSS Subgrid） | $O(N)$；仅对 `DirtyFlags::Layout` 子树标脏 |
| **2. L/P/U 脏失效传播** | 借鉴 Unreal Slate：`L`（Layout）、`P`（Paint）、`U`（Volatile 每帧易变） | $O(K)$；`P` 不触发 Yoga 重排 |
| **3. Keyed LIS 列表 Diff** | 双端头尾同步裁剪 + 最长递增子序列（LIS）最小化节点移动 | $O(N \log N)$；完整保留动画与焦点 |
| **4. 4 层 8 核 `AnimationEngine`** | ① `AnimMath & Solvers`（4-Substep Spring ODE / Decay / RubberBand / PremulColor）；② `KeyframeTrack`；③ `PropertyBinder`（`ElementHandle` 防 UAF + **`PaintOnly` vs `LayoutAffecting` 脏分流** + 非破坏性覆盖层）；④ `Timeline`（Parallel/Sequence/Stagger/手势 `Seek`）；⑤ `AnimStateMachine`（`Retarget` 速度继承 / `Replace` / `Additive` 仲裁）；⑥ `AnimationClock`（`dt<=0.05s` 钳位 / 3 时间通道 / `ReducedMotion`）；⑦ `EventTriggerBridge`；⑧ `ActiveTrackScheduler`（扁平活跃池，空池 0fps 休眠） | $O(A)$（$A$ 为活跃轨道数，静止 $O(0)$）；宽高弹簧正确标 `DirtyFlags::Layout` |
| **5. 2D 空间焦点导航 + 虚拟列表联动** | 锥形权重 $score = d_{\parallel} + 2.5 d_{\perp}$；**当焦点触达 `VirtualizingList` 可视边界时，先回调 `ScrollToIndex(nextIdx)` 物化下一行，再把焦点移入新行** | 解决万行列表手柄/方向键底边卡死问题 |
| **6. Shelf/Row 字形图集 + Epoch Reset** | 按字号分桶定高行装箱（2048×2048 R8 = 4MB 显存）；满时 Epoch Reset 重建当前活跃字形 | 零碎片空洞死锁，稳态 $O(1)$ 查询 |
| **7. 独立 Shadow Pass + 解析 SDF** | `sdRoundedBox` 单 Pass 绘主体+1px 高光边；带阴影节点独立发射扩边 Shadow Instance | 杜绝全屏 Overdraw 爆炸 |

---

## 五、从 `v0.5.0` 到 `v0.6.0` 受控迁移路线（Strangler Fig 三步绞杀）

> **诚实声明**：由于 `v0.5.0` 的 `UIElement` 暴露了 40+ 个 `public` 裸成员变量，**`v0.6.0` 属于受控 Breaking Change**（面向框架内部与示例同步升级，通过 `UIDocument` Facade 保持业务层 `.nxml`/`.nss` 100% 兼容）。

1. **Step 1（剥离 `EventEngine` + `EventReply`）**：将输入命中、冒泡/捕获与 `HoverIntent` 从 `UIDocument.cpp` 拆出，`OnMouseDown/Up/KeyDown` 返回 `EventReply`；`NovaUITests` 7/7 绿灯为检查点。
2. **Step 2（落地 4 层 8 核 `AnimationEngine` + `ComponentEngine`）**：用全局 `ActiveTrackScheduler` 替代节点递归 `TickAnimations`，用 `CompiledTemplate` + `ElementPool` 替代热解析 XML；新增 0 次热解析与防 UAF 单测。
3. **Step 3（收拢 `UIElement` 访问器 + 拆分 `ITextEngine` + Chunked `FrameArena`）**：全链路收拢为 UTF-8 `std::string_view`，`UIElement` 拆出冷扩展块，为 `v0.7` 桌面工业化与 `v0.9` D3D12 后端铺平地基。
