# 16 种跨端商用渲染模型规范与 NovaUI 封装手册 (`RENDERING_MODELS_SPECIFICATION.md`)

> **目标**：系统梳理商用 **桌面、嵌入式、游戏、安卓/移动、跨平台** 五大领域的 **16 种主流渲染模型**，并在 `core/include/NovaUI3/Rendering/RenderModel.h` 中提供统一抽象接口与一键式渲染策略配置（`RenderModelId` + `RenderModelProfile` + `IRenderModelStrategy` + `RenderModelRegistry`）。

---

## 一、16 种商用跨端渲染模型全景矩阵

| # | 模型 ID (`RenderModelId`) | 所属领域 | 代表商用框架/引擎 | 核心机制 | 适用场景与优势 |
| :-: | :--- | :---: | :--- | :--- | :--- |
| **01** | `RetainedDirtyRect` | 桌面 | WPF / WinUI 3 / AppKit / **NovaUI 默认** | 保留式节点树 + 脏矩形（Dirty Rect）局部裁剪重绘 | 办公软件、IDE、设置中心；空闲 **0fps 零功耗** |
| **02** | `LayerTreeCompositor` | 桌面外壳 | DirectComposition / CoreAnimation / GNOME | 分层视觉树 + DWM/合成器硬件毛玻璃（Mica/Acrylic） | 桌面外壳（NovaShell）、灵动岛、无边框透明浮窗 |
| **03** | `MultiWindowVirtualCompositor` | 桌面多窗 | Visual Studio / JetBrains / Wayland | 多原生窗口共享渲染上下文 + 离屏虚拟表面合成 | 多屏 IDE 浮动停靠窗、跨屏拖拽预览 |
| **04** | `RetainedSubtreeLayerCache` | 桌面高频 | Chromium cc / Electron / Skia Layer | 将复杂静态子树烘焙为离屏纹理，滚动/变换仅合成贴图 | 10 万行虚拟化列表、高频刷新 BI 仪表盘 |
| **05** | `ImmediateModeBatching` | 游戏/工具 | Dear ImGui / Nuklear | 每帧直接构建顶点/索引流并合并 DrawCall 批渲染 | 游戏引擎编辑器、Profiler、实时调试覆盖层 |
| **06** | `GpuSdfVectorAndMsdfText` | 游戏 HUD | Unreal Slate / Valve MSDF / Rive | GPU 片元着色器解析有向距离场（SDF）矢量与 MSDF 字体 | 4K/8K 任意无损缩放游戏 HUD、高对比度矢量仪表 |
| **07** | `DiegeticWorldSpace3D` | 游戏/XR | Unreal UMG 3D / Unity World Canvas / visionOS | UI 渲染到离屏 RenderTarget 后贴合至 3D 空间网格并支持射线拾取 | 3A 游戏沉浸式 UI、VR/AR 空间交互、智能座舱 3D 屏 |
| **08** | `HybridComputeShaderVfx` | 游戏/创意 | Unity UI Toolkit Shader / Shadertoy UI | UI 命令流与 Compute/Pixel Shader 粒子/频谱特效融合 | 音乐频谱、游戏主菜单动态背景、商业动效工坊 |
| **09** | `SoftwareDoubleBuffer` | 嵌入式 | LVGL / TouchGFX / Qt LinuxFB | 纯 CPU 整数/SIMD 双缓冲帧缓存光栅化（零 GPU 依赖） | 无 GPU 工业 HMI、医疗设备、MCU/RTOS 仪表 |
| **10** | `PartialScanlineBuffer` | 嵌入式低内存 | LVGL Partial Mode / Embedded Wizard | 分块/逐行小缓冲区（仅需 1/10 屏幕 RAM）流式刷屏 | STM32/ESP32、智能手表、SPI OLED 低内存终端 |
| **11** | `Hardware2DBlitterOverlay` | 嵌入式车机 | STM32 Chrom-ART (DMA2D) / NXP PXP / DRM Planes | 硬件 2D 位块搬运（Blit/Alpha Blend）+ 多显示硬件图层叠加 | 车机中控、工业控制屏（极低 CPU 占用） |
| **12** | `TileBasedDisplayList` | 移动端/跨平台 | Flutter Impeller / Skia / Metal TBDR | 录制不可变 DisplayList 并按 GPU Tile 分块光栅化，预编译 PSO 零着色器卡顿 | 120Hz 移动 App、复杂圆角裁剪与高帧率手势动画 |
| **13** | `AndroidRenderThreadHwui` | 安卓 | Android HWUI / Jetpack Compose / SkiaVK | 主线程录 RenderNode，独立 RenderThread 异步提交 Vulkan/GLES 合成 | Android 原生应用与跨平台移动壳 |
| **14** | `ZeroCopyVideoOverlay` | 多媒体/跨平台 | mpv / VLC / DXGI SwapChain / MediaCodec | 外部解码器 RGBA/NV12 帧零拷贝/原地纹理更新 + UI 控制条叠加 | 商业视频播放器、安防监控多路视频墙、直播推流端 |
| **15** | `HeadlessDeterministicSnapshot` | 跨平台 CI | NovaUI Headless / Flutter Golden | 无窗口无 GPU 确定性快照输出（或离屏 WIC/PNG 渲染） | CI 自动化测试、视觉回归比对、服务端报表/海报渲染 |
| **16** | `RemoteThinClientStream` | 跨平台云端 | WebAssembly Canvas / NoMachine / Scrcpy | 序列化紧凑 `RenderSnapshot` 增量帧通过网络推送至瘦客户端/浏览器 | 云桌面、工业远程运维终端、跨端 Web 投屏 |

---

## 二、NovaUI 统一封装与项目接入方式

框架在 `core/include/NovaUI3/Rendering/RenderModel.h` 中将上述 16 种模型统一封装为标准契约：

```cpp
// 1. 按项目类型自动获取推荐渲染模型
const auto& profile = novaui3::rendering::RenderModelRegistry::Instance()
    .RecommendFor(novaui3::rendering::RenderDomain::Desktop);

// 2. 按场景显式选择特定渲染模型（如 60fps 视频播放器 / 低内存嵌入式 / 游戏 HUD）
const auto* videoProfile = novaui3::rendering::RenderModelRegistry::Instance()
    .Find(novaui3::rendering::RenderModelId::ZeroCopyVideoOverlay);

// 3. 自定义/插件扩展专属渲染模型策略（零侵入注册）
novaui3::rendering::RenderModelRegistry::Instance().RegisterStrategy(
    novaui3::rendering::RenderModelId::GpuSdfVectorAndMsdfText,
    std::make_shared<MyD3D12SdfStrategy>());
```

### 渲染模型选型速查指南
- **通用商业桌面应用**（编辑器/设置/文件管理）→ `RetainedDirtyRect` + `RetainedSubtreeLayerCache`
- **系统外壳 / 灵动岛 / 悬浮工具** → `LayerTreeCompositor`
- **视频播放器 / 监控 / 直播端** → `ZeroCopyVideoOverlay`
- **音乐频谱 / 动效工具 / 游戏主界面** → `HybridComputeShaderVfx` / `GpuSdfVectorAndMsdfText`
- **3A 游戏调试器 / 引擎编辑器** → `ImmediateModeBatching` / `DiegeticWorldSpace3D`
- **工业 HMI / 嵌入式 MCU / 车机** → `SoftwareDoubleBuffer` / `PartialScanlineBuffer` / `Hardware2DBlitterOverlay`
- **Android / 高刷移动端** → `AndroidRenderThreadHwui` / `TileBasedDisplayList`
- **CI 视觉回归 / 云渲染** → `HeadlessDeterministicSnapshot` / `RemoteThinClientStream`
