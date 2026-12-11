# 05 · NovaUI 产品开发规范文档（Coding Constitution）

> **文档角色**：研发架构师 × C++20 质量委员会  
> **适用范围**：`E:\MyProject\NovaUI` 全仓所有核心引擎、后端、测试与示例。

---

## 一、不可违背的 6 条工程红线

1. **内核零平台污染红线**：`core/` 目录下的任何 `.h`/`.cpp` **绝对禁止** `#include <Windows.h>`、`<d2d1.h>`、`<d3d12.h>` 或任何 OS/图形库头文件；所有平台能力一律通过 `L2` 的 4 大纯虚接口倒置调用。
2. **零告警编译红线**：全仓开启 C++20，MSVC 强制 `/W4 /utf-8`，GCC/Clang 强制 `-Wall -Wextra`；**任何 PR 必须保证 0 Error、0 Warning**。
3. **零裸内存与资源泄漏红线**：
   - 严禁裸 `new`/`delete`；业务对象用 `std::unique_ptr` / `std::shared_ptr`；
   - Win32 COM 对象一律使用 `Microsoft::WRL::ComPtr<T>`；
   - Yoga 节点（`YGNodeRef`）、Win32 `HANDLE`/`HICON`/`HIMC` 必须封装进 RAII 析构器。
4. **游戏路径零每帧堆分配红线（Game Hot Path）**：`RenderEngine::BuildSnapshot` 与 `IRenderBackend::RenderFrame` 的热路径禁止触发每帧动态 `new`/`malloc`（统一复用 `FrameArena` 与预分配容器）。
5. **UTF-8 全链路编码红线**：所有源码文件必须保存为 **UTF-8 无 BOM**，内部逻辑字符串统一 UTF-8 `std::string`，仅在渲染文本/Win32 API 边界通过 `novaui3::Utf8ToWide` / `WideToUtf8` 转换，严禁依赖 `CP_ACP`。
6. **桌面静默节能红线**：桌面窗口宿主必须使用事件阻塞循环（`MsgWaitForMultipleObjects(INFINITE)`），严禁任何形式 `while(true)` 忙等轮询；静止无动画时 CPU 占用必须 `< 0.5%`。

---

## 二、目录结构、命名与 CMake 规范

| 维度 | 规范要求 | 示例 |
| :--- | :--- | :--- |
| **命名空间** | 核心 `novaui3`（v1.0 过渡别名 `novaui`），后端 `novaui3::win32` / `novaui3::d3d12` | `novaui3::EventEngine` |
| **文件命名** | 头文件 `.h` + `#pragma once`，类名与文件名 PascalCase 严格一致 | `HitTestGrid.h` / `HitTestGrid.cpp` |
| **成员变量** | 私有成员 `m_camelCase`，公开结构体字段 `camelCase`，常量 `kPascalCase` | `m_dirtyFlags`, `kMaxPoolSize` |
| **CMake 目标** | 统一导出带命名空间 Alias 目标 | `NovaUI::Core`, `NovaUI::Win32D2D`, `NovaUI::D3D12` |

---

## 三、质量门禁（PR / Release 合入强制标准）

1. **无头单元测试 100% 通过**：`ctest --test-dir build -C Debug --output-on-failure` 必须全绿；每新增一个引擎特性或修复一个 Bug，必须补充对应的无头单测用例。
2. **实机离屏视觉回归（Visual QA）**：凡改动渲染、布局、样式或内置控件的提交，必须运行示例 `--capture` 导出 Dark/Light PNG 并完成视觉检查，确认零截断、零错位、对比度达标。
3. **Commit 规范**：采用 Conventional Commits（`feat:` / `fix:` / `refactor:` / `docs:` / `test:` / `perf:`），重大架构变更必须先更新 `RFC` / `ADR`。
