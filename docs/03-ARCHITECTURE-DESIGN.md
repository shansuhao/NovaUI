# 03 · NovaUI 产品架构设计文档与全套架构图谱

> **文档角色**：首席系统架构师（Principal Systems Architect）  
> **架构标准**：C4 Model + arc42 + 微内核引擎装配架构  
> **覆盖范围**：模块划分、技术栈选型、核心数据结构、核心算法、设计模式、全引擎协作时序与双模式（Desktop Shell / Game UI）内存/线程边界。

---

## 一、框架模块划分（从 16 大工业子系统到 5 层 9 模块的理性收敛）

为了既不漏掉成熟框架的 16 大关键能力，又不陷入 Qt 式的过度膨胀，NovaUI 将 16 大子系统严格收敛为 **5 层 9 个高内聚 CMake 目标/模块**，严守单向依赖铁律（上层依赖下层，内核零平台污染）：

```mermaid
flowchart TB
    subgraph L5["L5 · 宿主与示例层 (Apps / Games)"]
        A1["Desktop Shell: NovaMenu / NovaDock / NovaFiles / Studio"]
        A2["Game Engine: D3D12Learn / nature-force-rpg HUD & Inventory"]
    end

    subgraph L4["L4 · 声明式编排与开发工具层 (NovaUI::DevTools & Facade)"]
        F1["UIDocument Facade (.nxml / .nss 统一入口)"]
        F2["LiveInspector (F12 盒模型/样式/耗时/Invalidation 热力图)"]
        F3["Global Orchestration (CommandRegistry + SlotRegistry + ServiceContainer)"]
    end

    subgraph L3["L3 · 核心基础引擎微内核 (NovaUI::Core · 纯 C++20 零 Windows.h)"]
        direction LR
        E1["1. ComponentEngine<br/>CompiledTemplate / ElementPool / Lifecycle"]
        E2["2. ReactiveEngine<br/>Observable / Computed / ValueConverter / LIS Diff"]
        E3["3. EventEngine<br/>Tunnel-Bubble / FReply / HitTestGrid / Gestures / FocusGraph"]
        E4["4. LayoutEngine<br/>Yoga Flexbox + Grid + Absolute + VirtualizingList"]
        E5["5. AnimationEngine<br/>Unified Clock / Active Tracks / Spring ODE / Timeline"]
        E6["6. RenderEngine<br/>Invalidation L-P-U / FrameArena / RenderSnapshot / OverlayStack"]
        E7["7. SystemScheduler<br/>ExecutionMode / 3-Tier Priority Dispatcher / VFS & i18n Hooks"]
    end

    subgraph L2["L2 · 4 大依赖倒置纯虚接口层 (借鉴 RmlUi + Qt QPA)"]
        I1["IRenderBackend (图形提交 + 阴影/图集)"]
        I2["ITextEngine (整形/度量/HitTestPoint/字形图集)"]
        I3["IPlatformServices (窗口/IME/剪贴板/光标/拖放/时钟)"]
        I4["IResourceProvider (FS/PAK/内存流/热重载)"]
    end

    subgraph L1["L1 · 可插拔平台与图形后端 (Backends)"]
        B1["NovaUI::Win32D2D (D2D 1.3 + DWrite + DComp + Win11 Backdrop + IMM32)"]
        B2["NovaUI::D3D12 (HLSL Instanced SDF + Skyline GlyphAtlas + NineSlice)"]
        B3["NovaUI::Headless (MockBackend + WIC PNG 自动化视觉回归)"]
    end

    A1 --> F1
    A2 --> F1
    F1 --> E1
    F1 --> E2
    F2 --> E6
    F3 --> E3
    E7 --> E3
    E7 --> E5
    E3 --> E2
    E2 --> E1
    E1 --> E4
    E4 --> E6
    E5 --> E6
    E6 --> I1
    E4 --> I2
    E7 --> I3
    E1 --> I4
    I1 --> B1
    I1 --> B2
    I1 --> B3
    I2 --> B1
    I2 --> B2
    I3 --> B1
    I4 --> B1
    I4 --> B2
```

---

## 二、技术栈选型与权衡矩阵

| 能力域 | 选定方案 | 协议 | 备选方案对比 | 选型架构理由 |
| :--- | :--- | :---: | :--- | :--- |
| **核心语言** | **C++20** (`/W4 /utf-8`) | — | C++17 / Rust | `std::span`、`std::string_view`、`concepts` 零开销抽象；与 D3D12/Win32 游戏及桌面生态原生零桥接 |
| **XML 解析** | **`pugixml v1.16`** | MIT | TinyXML-2 / rapidxml | DOM 内存极省、解析速度极快（MB 级 XML 亚毫秒）、MIT 零传染 |
| **Flexbox 布局** | **`Facebook Yoga v3.2.2`** | MIT | 自研 / Taffy(Rust) | React Native & Unity UI Toolkit 同款工业级 Flexbox 引擎，零边界 Bug |
| **SVG 矢量图标** | **`LunaSVG v3.5.0`** | MIT | NanoSVG / Skia | 完整 SVG 1.1 支持、直接输出 Premultiplied ARGB32（零字节序转换直喂 D2D/D3D12） |
| **桌面图形后端** | **Direct2D 1.3 + DirectWrite + DirectComposition** | OS 内置 | Skia (30MB+) / OpenGL | **0 外部 DLL**、原生 ClearType/Grayscale 中文字体、原生 Win11 Acrylic/Mica 与 0fps 合成 |
| **游戏图形后端 (`v0.9`)** | **Direct3D 12 (Instanced SDF + Skyline GlyphAtlas)** | OS 内置 | bgfx / SDL_GPU | 零封装直录宿主 `ID3D12GraphicsCommandList`，单 UI Pass `< 10` DrawCalls |
| **复杂脚本整形 (`v0.9+`)** | **DirectWrite (桌面) / FreeType + HarfBuzz (游戏/跨端)** | MIT/OS | stb_truetype | `stb_truetype` 不支持连字/复杂脚本/精确回退；DirectWrite + FreeType/HarfBuzz 为工业标准 |

---

## 三、核心组件数据结构深度剖析

### 3.1 `UIElement` 冷热分离 + 稀疏属性表（借鉴 WPF `EffectiveValueEntry` + ECS）
当前 `v0.5.0` 的 `UIElement` 把布局、样式、滚动、输入框、滑块、事件全部平铺在一个大对象里（单节点 > 1.2 KB），在万级节点或高频遍历时 CPU Cache 命中率低。`v0.6+` 拆分为 **热数据头 + 按需扩展块**：

```cpp
// 1. 热数据核心（严格控制在 2-3 个 Cache Line = 128~192 Bytes，HitTest & Paint 高频访问）
struct ElementHotData {
    uint32_t elementId;
    ElementType type;
    uint8_t dirtyFlags;     // Bit0: Layout(L), Bit1: Paint(P), Bit2: Style(S), Bit3: Volatile(U)
    uint8_t stateBits;      // Bit0: Visible, Bit1: Enabled, Bit2: Hover, Bit3: Press, Bit4: Select, Bit5: Focus
    Rect layoutRect;        // 16B: 最终屏幕绝对坐标
    float opacity, scale, tx, ty; // 16B: 渲染变换热数据
    YGNodeRef ygNode;       // 8B
    UIElement* parent;      // 8B
};

// 2. 稀疏属性表（仅存储偏离默认值的属性，借鉴 WPF DependencyObject，省 75% 内存）
struct SparsePropertyEntry {
    uint16_t propertyId;    // 全局静态 PropertyKey 索引
    uint8_t  sourceLayer;   // 优先级层：Default(0) < Inherit(1) < Style(2) < Local(3) < Animation(4)
    Variant  value;
};

// 3. 按需挂载的状态块（普通 Box/Text 指针为 nullptr，零内存浪费！）
struct ScrollState;         // 仅 ScrollView / VirtualizingList 分配
struct TextInputState;      // 仅 TextInput 分配（caretPos / selectionAnchor / undoStack）
struct ControlValueState;   // 仅 ToggleSwitch / Slider 分配
```

### 3.2 零每帧分配渲染缓冲：`FrameArena` + `RenderCommandList`
- **痛点**：游戏 120–240Hz 下每帧 `std::vector` 扩容或 `std::wstring` 拷贝会产生严重堆碎片。
- **方案**：`RenderEngine` 持有双缓冲 `FrameArena`（每帧 512KB 预分配线性内存池，帧末 `Reset()` O(1) 归零），所有 `CmdRoundedRect`、`CmdText`（引用 `std::wstring_view` 或帧内拷贝）均在 Arena 上连续排布，**每帧堆分配次数严格 = 0**。

### 3.3 2D 空间命中网格：`HitTestGrid`（借鉴 Unreal Slate）
- 将视口划分为 `32×32 px` 固定格子（1920×1080 仅 `60×34 = 2040` 个 cell）。
- 仅在 `Layout` 变更时将可交互元素注册进其 `layoutRect` 覆盖的格子中。
- 鼠标移动/点击时，按 `(int(x/32), int(y/32))` 直接定位单个格子内的 1–3 个候选节点并按 Z-Order 倒序命中，将复杂度从 **$O(N)$ 树遍历降至近 $O(1)$**。

### 3.4 预编译模板 AST：`CompiledTemplate` & 对象池 `ElementPool`
- `.nxml` 中 `<Component>` 和 `<ItemTemplate>` 加载时一次性编译为紧凑的 `CompiledNode` 扁平数组（含预解析的 `ElementType`、预拆分的 `classes`、预编译的 `{Prop}`/`{Item.*}` 绑定槽位），**实例化时不再调用 `pugixml::load_string`**，创建速度提升 **10×**。
- `VirtualizingList` 滚出视口的行节点不 `delete`，而是调用 `OnUnmount()` 后归还 `ElementPool`（按模板 ID 分桶），新进入视口的行直接从池中取出复用，彻底消除滚动 GC/Malloc 抖动。

---

## 四、核心算法深度剖析

| 算法模块 | 选用算法 | 时间/空间复杂度 | 工程关键细节 |
| :--- | :--- | :---: | :--- |
| **1. Flexbox 布局求解** | **Facebook Yoga 3.2.2**（两阶段约束测量 + 弹性分配） | $O(N)$ 均摊 | 结合 `DirtyFlags::Layout` 仅对脏子树调用 `YGNodeMarkDirty` |
| **2. 增量脏失效传播** | **Unreal Slate L/P/U Invalidation 拓扑传播** | $O(K)$（$K$ 为脏节点数） | `P`（仅改色/透明度）不触发 Yoga 重排；未失效子树直接复用缓存 `RenderSlice` |
| **3. 集合增量 Diff** | **Keyed LIS（最长递增子序列）Diff**（Vue 3 同款） | $O(N \log N)$ | 先双端头尾同步裁剪，再对乱序中段求 LIS 最小化 Yoga 节点移动次数，完整保留动画与焦点状态 |
| **4. 物理弹簧动效** | **亚步长半隐式欧拉（4-Substep Semi-Implicit Euler ODE）** | $O(A)$（$A$ 为活跃轨道数） | $a = -k(x - x_{target}) - c \cdot v$；4 次亚步长确保高刚度 $k=600$ 或低帧率 30fps 下绝不发散爆炸 |
| **5. 2D 空间焦点导航** | **几何锥形权重最近邻算法（Cone-Weighted Spatial Nav）** | $O(F)$（$F$ 为可聚焦节点数） | 按手柄/方向键方向筛选半平面候选者，综合主轴距离与副轴偏移 $score = d_{\parallel} + 2.5 \cdot d_{\perp}$ 选出最符合直觉的下一个焦点（支持 4×6 背包格子） |
| **6. 动态图集装箱 (`v0.9`)** | **Skyline-Bottom-Left 2D Bin Packing + LRU 淘汰** | $O(S)$（$S$ 为天际线段数） | 用于 D3D12 端中文字形图集与图标图集；2048×2048 R8 单通道字形图集可容纳 **~4,000 个 32px 常用汉字**，满时按帧号 LRU 回收 |
| **7. GPU 圆角与阴影 SDF** | **Inigo Quilez 解析圆角矩形 SDF + 解析高斯误差函数近似** | 片元着色器 $O(1)$ | $d = \text{length}(\max(|p| - b + r, 0)) - r$；单次 Instanced DrawCall 同时渲染任意圆角、1px 镜面高光边、渐变与零锯齿软阴影 |

---

## 五、核心设计模式全景分析（9 大模式落地映射）

| 设计模式 | 在 NovaUI 中的具体落点 | 解决的架构痛点 |
| :--- | :--- | :--- |
| **1. 依赖倒置 + 抽象工厂** | `IRenderBackend` / `ITextEngine` / `IPlatformServices` / `IResourceProvider` | 彻底解耦 `NovaUI::Core` 与 Win32/D2D/D3D12，一套内核双端运行 |
| **2. 职责链模式 (Chain of Responsibility)** | `EventEngine` 的 `Tunneling → Target → Bubbling` + `EventReply` | 解决模态遮罩拦截、父容器统一监听、游戏输入防穿透 |
| **3. 命令模式 (Command)** | `CommandRegistry(ParamBag)` + `CanExecute` | 消灭按钮回调胶水，同一命令可被右键菜单、快捷键、手柄同时触发 |
| **4. 观察者 / 细粒度信号模式 (Observer / Signals)** | `Observable<T>`、`Computed<T>`、`SubscriptionScope` RAII | 零反射 C++20 响应式数据驱动，节点销毁自动退订防悬空回调 |
| **5. 享元模式 (Flyweight)** | `StyleSheet` 共享规则、纹理/字形图集缓存、`CompiledTemplate` | 大规模重复节点（如万行列表）共享只读样式与模板资产 |
| **6. 对象池模式 (Object Pool)** | `ElementPool` + `FrameArena` | 保证 `VirtualizingList` 滚动与游戏 120Hz 渲染零频繁 `new/delete` |
| **7. 策略模式 (Strategy)** | `ExecutionMode::DesktopShell` vs `GameEmbedded`、`IScheduler` | 同一引擎动态切换“0fps 休眠节能”与“120Hz 外部帧驱动” |
| **8. 组合 + 访问者模式 (Composite + Visitor)** | `UIElement` 树 + `PaintVisitor` / `InspectorVisitor` / `A11yVisitor` | 将渲染、F12 调试绘制、无障碍树导出与节点数据结构解耦 |
| **9. 外观模式 (Facade)** | `UIDocument` 对外保持简洁统一 API | 内部拆分为 7 大正交微内核引擎，但对外保持 v0.5.0 调用零破坏升级 |

---

## 六、多引擎单帧协作时序图（Desktop Shell vs Game Embedded）

```mermaid
sequenceDiagram
    participant Host as "Host (Desktop Win32 / Game Engine)"
    participant Sched as "7. SystemScheduler"
    participant Evt as "3. EventEngine"
    participant MVVM as "2. ReactiveEngine"
    participant Comp as "1. ComponentEngine"
    participant Anim as "5. AnimationEngine"
    participant Lay as "4. LayoutEngine (Yoga)"
    participant Ren as "6. RenderEngine"
    participant GPU as "IRenderBackend (D2D / D3D12)"

    Host->>Sched: "TickFrame(dt) 或 OS 消息唤醒"
    Sched->>Sched: "Drain Priority Dispatcher (Immediate -> Normal -> Idle)"
    Host->>Evt: "InjectInput(mouse/key/gamepad)"
    Evt->>Evt: "HitTestGrid O(1) -> Tunnel -> Target -> Bubble"
    Evt-->>Host: "返回 EventReply::Handled / Unhandled (游戏防穿透!)"
    Evt->>MVVM: "触发 Command / Observable 变更"
    MVVM->>Comp: "LIS Diff / VirtualizingList 从 ElementPool 复用节点"
    Comp->>Lay: "标记最小子树 DirtyFlags::Layout"
    Sched->>Anim: "UpdateActiveTracks(dt * timeScale)"
    Anim->>Ren: "仅标 DirtyFlags::Paint (不触发 Yoga 重排)"
    Lay->>Lay: "仅重算脏子树 Yoga Flexbox + Grid + Absolute"
    Ren->>Ren: "遍历 L/P/U 脏节点 -> FrameArena 写入 RenderSnapshot"
    Ren->>GPU: "Submit(RenderSnapshot) -> D2D Present / D3D12 CommandList"
    alt "DesktopShell 且无活跃动画/脏标记"
        Sched->>Host: "进入 MsgWaitForMultipleObjects(INFINITE) 0fps 休眠"
    end
```
