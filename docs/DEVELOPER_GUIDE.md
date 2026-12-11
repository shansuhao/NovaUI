# NovaUI 3.0 开发者手册（Developer Guide）

> **适用版本**：`NovaUI v0.5.0`  
> **目标定位**：现代 C++20 跨场景声明式 UI 框架（兼顾 **Windows 原生桌面外壳** 与 **D3D12 / 游戏引擎 HUD**）  
> **核心理念**：`.nxml`（结构与组件复用）+ `.nss`（级联样式与动效）+ C++20 `ViewModel`（纯业务逻辑）+ 可插拔 `IRenderBackend`

---

## 1. 架构总览与分层铁律

1. **内核零平台污染**：`core/`（`NovaUI::Core`）严禁 `#include <Windows.h>`、`<d2d1.h>`、`<d3d12.h>`，确保一套内核 100% 跨桌面与游戏通用。
2. **业务层零硬编码样式**：所有外观、主题配色、悬停/按下态、父→子级联与动效曲线必须写在 `.nss` 中。
3. **跨模块能力走统一编排**：动作走 `CommandRegistry(ParamBag)`，扩展区走 `<Slot>` / `SlotRegistry`，横切服务走 `ServiceContainer`，跨线程回调走 `UiDispatcher`。

---

## 2. 内置声明式标签（v0.5.0）

| 标签名 | 说明 | 关键属性 |
| :--- | :--- | :--- |
| `<VStack>` / `<HStack>` / `<Box>` / `<Border>` | Yoga Flexbox 容器与圆角玻璃表面 | `Class`, `Gap`, `Width`, `Height`, `Visible`, `OnDrop` |
| `<Text>` / `<Label>` / `<Icon>` / `<Divider>` | DirectWrite 文本、LunaSVG/原生图标、1px 分割线 | `Text`, `Icon`, `NativeIconPath`, `FontSize`, `Color` |
| `<Button>` | 可交互、可聚焦按钮容器 | `OnClick`, `OnRightClick`, `Tooltip` |
| `<ToggleSwitch>` | macOS 弹簧开关控件（双向绑定 `Observable<bool>`） | `Checked="{Binding ...}"`, `OnChange`, `Tooltip` |
| `<Slider>` | 滑块控件（拖拽 + 键盘 `←`/`→`，双向绑定 `Observable<float>`） | `Value="{Binding ...}"`, `Min`, `Max`, `OnChange` |
| `<TextInput>` | 单行输入框（光标/选区/`Ctrl+A`/Win32 IMM32 中文输入法） | `Text`, `Placeholder`, `OnChange`, `OnSubmit` |
| `<ScrollView>` | 裁剪滚动容器（滚轮平滑滚动 + macOS 淡入淡出细滚动条） | `Class`, `Height` |
| `<VirtualizingList>` | 万级数据 O(1) 虚拟化列表 | `ItemHeight="32"`, `ItemsSource="{Binding ...}"` |
| `<ItemsControl>` | 支持 `KeyField` 增量 Diff 复用动画状态的数据列表 | `KeyField="Id"`, `ItemsSource="{Binding ...}"` |
| `<Slot>` | 全局微功能插件插槽 | `Name="TopBar.RightTray"` |

---

## 3. 演进路线图（v0.1 → v1.0）

| 版本里程碑 | 阶段定位 | 核心里程碑 |
| :--- | :--- | :--- |
| **v0.1（已完成）** | **MVP 内核与桌面验证** | `.nxml` + `.nss` + `pugixml` + `Yoga` + `LunaSVG` + `Win32 D2D/DComp` + `CommandRegistry` / `SlotRegistry` / `ParamBag` |
| **v0.5（当前已完成）** | **基础框架搭建完成** | ① 父→子/后代级联选择器；② `ScrollView` + `VirtualizingList` 10k 虚拟化 + `<ItemsControl KeyField>` 增量 Diff；③ 完整基础控件库（`ToggleSwitch` / `Slider` / `TextInput`+IME / `Tooltip`）；④ Win11 真系统背板模糊（Acrylic/Mica）；⑤ `FocusGraph` 焦点导航与 `OnDrop` 文件拖拽；⑥ `UiDispatcher` 与 `HotReloadWatcher` |
| **v0.9（开源开发者就绪）** | **支持开源开发者开发** | ① CMake `install`/`find_package(NovaUI)` 与 `vcpkg`；② `NovaUI::D3D12` 游戏引擎后端（HLSL Instanced SDF + 字形图集 + `NineSlice`）；③ 阴影缓存与脏区域重绘；④ 完整中英文 API 文档与 CI |
| **v1.0（正式发布）** | **发布使用与 Example 生态** | 稳定 ABI / 声明式契约冻结，引入完整 `examples/` 套件（Dock、灵动岛、设置面板、文件浏览器、游戏 HUD） |
