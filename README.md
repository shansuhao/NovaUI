# NovaUI

> **Modern C++20 Declarative UI Framework (`.nxml` + `.nss` + Yoga Flexbox + Pluggable GPU Backend)**  
> 为 **Windows 原生桌面外壳（Desktop Shell）** 与 **自研游戏 HUD / 编辑器 UI（D3D12 / Vulkan）** 打造的统一声明式界面底座。

[![Version](https://img.shields.io/badge/version-0.5.0-blue.svg)](#版本路线图-roadmap)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg)]()
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

---

## ✨ 核心特性 (v0.5.0 — 基础框架搭建完成)

- **彻底解耦的三层架构**：
  - `NovaUI::Core`（`core/`）：**零 `<Windows.h>`、零 D2D/D3D12 依赖**的纯 C++20 内核（XML 解析、级联样式表、弹簧动画、Yoga 布局、虚拟化列表、基础控件、FocusGraph、MVVM 响应式绑定、线程安全 `UiDispatcher`、命令/插槽编排），只输出平台无关的 `RenderCommandList`。
  - `NovaUI::Win32D2D`（`backends/win32-d2d/`）：Direct2D 1.3 + DirectWrite + DirectComposition 预乘 Alpha GPU 后端，支持 **Win11 真系统背板模糊（Acrylic / Mica）**、GPU 高斯模糊双层阴影、顶部 1px 玻璃高光边、LunaSVG 矢量图标、**Win32 IMM32 中文输入法候选框定位**、`WM_DROPFILES` 文件拖拽、`.nxml`/`.nss` **热重载监听（`HotReloadWatcher`）**与无头离屏 PNG 视觉回归抓图。
  - `backends/d3d12/`（v0.9 规划）：面向游戏引擎的 D3D12 Instanced SDF + 字形图集后端。
- **`.nxml` 声明式视图、组件与基础控件**：支持 `<Component>`/`<Props>`、`<Params>` 动态参数包、`<ItemsControl KeyField="Id">` 增量 Diff、`<ScrollView>` 裁剪滚动与 `<VirtualizingList>`（**10,000 行恒定 O(1) 节点渲染**）、`<ToggleSwitch>`、`<Slider>`、`<TextInput>`（光标/选区/Ctrl+A/IME）、原生悬停 `Tooltip` 与 `<Slot>` 插件插槽。
- **`.nss` 级联样式表与实时主题切换**：支持 `:root` / `:root[theme="light"]` Design Tokens、**父→子（`>`）与后代级联选择器**（如 `.row:hover > .label`）、`:hover` / `:pressed` / `:selected` / `:focused` / `:disabled` 伪状态、弹簧物理过渡 `spring(stiffness, damping)` 与 `@keyframes` 关键帧动画。
- **零空转节能事件循环**：Win32 宿主窗口采用 `MsgWaitForMultipleObjects(INFINITE)` 事件驱动循环，静止时 CPU 占用 `< 0.5%`，仅在动画激活或 `UiDispatcher` 唤醒时刷新。

---

## 🖼️ 实机渲染效果

### 1. NovaUI v0.5.0 Studio Showcase（控件库 + 父子级联 + 10,000 行虚拟化列表）
| Dark 深色毛玻璃模式 | Light 浅色模式 |
| :---: | :---: |
| ![Studio Dark](docs/images/studio_v05_dark.png) | ![Studio Light](docs/images/studio_v05_light.png) |

### 2. macOS 风格分组右键菜单（`macos_menu_demo`）
| Dark 深色毛玻璃模式 | Light 浅色模式 | 实时键入筛选（Type-to-Filter） |
| :---: | :---: | :---: |
| ![Dark Mode](docs/images/novamenu_dark.png) | ![Light Mode](docs/images/novamenu_light.png) | ![Filter Mode](docs/images/novamenu_filter_git.png) |

---

## 🏗️ 架构总览

```text
NovaUI/
├── core/                       # NovaUI::Core — 平台与图形 API 无关内核 (零 Windows.h)
│   ├── include/NovaUI3/        # Types, RenderBackend, Reactive, StyleSheet, Animator, Element, Document
│   └── src/
├── backends/
│   ├── win32-d2d/              # NovaUI::Win32D2D — D2D 1.3 + DirectWrite + DirectComposition + LunaSVG
│   └── d3d12/                  # D3D12 游戏渲染后端接入指南（v0.9 里程碑）
├── examples/
│   └── macos_menu_demo/        # 独立零依赖的 macOS 风格分组菜单示例（支持交互与 --capture 抓图）
├── tests/
│   └── NovaUITests.cpp         # 无头 CTest 单元测试套件
└── docs/
    ├── DEVELOPER_GUIDE.md      # 完整框架开发手册（.nxml / .nss / MVVM / Command / 后端移植）
    └── images/
```

---

## 🚀 快速构建（Windows / MSVC C++20）

### 方式 A：自动通过 CMake `FetchContent` 拉取 MIT 依赖（`pugixml`、`yoga`、`lunasvg`）
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug --parallel
ctest --test-dir build -C Debug --output-on-failure
```

### 方式 B：使用本地预编译 `cpp-sdk-repo` 加速构建
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCPP_SDK_REPO=D:/Tools/cpp-sdk-repo
cmake --build build --config Debug --parallel
ctest --test-dir build -C Debug --output-on-failure
```

### 运行独立示例（支持交互模式与离屏高清抓图）
```powershell
# 交互弹出窗口
.\build\Debug\macos_menu_demo.exe

# 无头离屏 1.5x HiDPI 视觉验证抓图
.\build\Debug\macos_menu_demo.exe --theme dark  --capture dark.png
.\build\Debug\macos_menu_demo.exe --theme light --capture light.png
```

---

## 🗺️ 版本路线图 (Roadmap)

| 版本 | 阶段定位 | 核心里程碑目标 |
| :--- | :--- | :--- |
| **v0.1** *(已完成)* | **MVP 内核与桌面验证** | `.nxml` + `.nss` + `pugixml` + `Yoga` + `LunaSVG` + `Win32 D2D/DComp` 后端 + `CommandRegistry` / `SlotRegistry` / `ParamBag` + 无头 CTest + `macos_menu_demo` 视觉闭环 |
| **v0.5** *(当前已完成)* | **基础框架搭建完成** | ① 父→子/后代级联选择器（`.row:hover > .label`）；② `ScrollView` 裁剪滚动 + `VirtualizingList` 10k 虚拟化 + `<ItemsControl KeyField>` 增量 Diff；③ 完整基础控件库（`ToggleSwitch` / `Slider` / `TextInput` 光标选区+Win32 IMM32 中文输入法 / `Tooltip`）；④ Win11 真系统背板模糊（Acrylic/Mica）；⑤ 键盘焦点导航（`FocusGraph`）与文件拖拽（`OnDrop`）；⑥ 线程安全 `UiDispatcher` 与 `.nxml`/`.nss` 热重载（`HotReloadWatcher`） |
| **v0.9** | **支持开源开发者开发** | ① 完善 CMake `install`/`find_package(NovaUI)` 与 `vcpkg`/FetchContent 集成；② `NovaUI::D3D12` 游戏引擎渲染后端（HLSL Instanced SDF + DirectWrite 字形图集 + `NineSlice`）；③ 阴影缓存与脏区域重绘优化；④ 完整中英文 API 文档、Contribution Guide 与 GitHub Actions CI |
| **v1.0** | **正式发布与示例生态** | 稳定 ABI / 声明式语法契约冻结，引入完整 `examples/` 套件（桌面 Dock、灵动岛胶囊、系统设置面板、文件管理器、游戏 HUD Demo），正式公开发布 |

---

## 📖 文档

- [NovaUI 框架开发手册（DEVELOPER_GUIDE.md）](docs/DEVELOPER_GUIDE.md)
- [D3D12 游戏渲染后端移植指南（backends/d3d12/README.md）](backends/d3d12/README.md)

---

## 📄 License

[MIT License](LICENSE) — 所有核心第三方依赖（`pugixml`、`facebook/yoga`、`lunasvg`）均为 MIT 协议，可自由用于商业桌面产品与自研游戏引擎。
