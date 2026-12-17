# NovaUI 三方库强制插件化与零直连规范 (`PLUGIN_AND_DEPENDENCY_STANDARD.md`)

> **核心原则**：业务软件开发工程中**绝对禁止直接依赖、包含或调用任何裸三方库**。所有必需的三方库必须提炼为独立自定义插件（`plugins/<plugin-name>/`），经由 NovaUI 标准插件契约（`INovaPlugin` + `PluginRegistry`）注入使用。

---

## 一、依赖隔离铁律（Dependency Firewall）

```text
[ 业务应用 App ] ──ONLY──> [ NovaUI::Runtime / Core ] + [ 项目插件 plugins/* (仅抽象接口) ]
                                                                   │
                                                            (PRIVATE 隐藏实现)
                                                                   ▼
                                                     [ 第三方库: FFmpeg / SQLite / ... ]
```

1. **头文件防火墙**：插件对外暴露的 `include/` 中，**严禁 `#include` 任何三方库头文件**，严禁在公开接口签名中暴露三方结构体/指针（必须使用 Pimpl 或 NovaUI 基础类型 `Variant`/`Rect`/`Color`/`std::span`）。
2. **CMake 链接防火墙**：插件的 `CMakeLists.txt` 链接三方库时，**必须使用 `PRIVATE`**（严禁 `PUBLIC` 传递依赖）：
   ```cmake
   add_library(NovaPlugin_MediaDecoder STATIC src/FfmpegDecoderPlugin.cpp)
   target_include_directories(NovaPlugin_MediaDecoder PUBLIC include)
   target_link_libraries(NovaPlugin_MediaDecoder
       PUBLIC  NovaUI::Core
       PRIVATE FFmpeg::avcodec FFmpeg::avformat FFmpeg::swscale  # 严格 PRIVATE！
   )
   ```
3. **升级判定标准**：
   - 若该能力属于 **80% 以上项目通用基础能力**（如配置、日志、JSON/XML、布局、基础渲染、文本排版）→ **升级为 `NovaUI::Core` 内置抽象包装**；
   - 若该能力属于 **垂直领域或可选重型三方能力**（如 FFmpeg 视频解码、SQLite 本地库、OpenCV 视觉、MQTT/HTTP 客户端、音频引擎）→ **封装为独立插件 `plugins/<domain>-<name>/`**。

---

## 二、标准插件骨架与生命周期（`NovaUI3/Plugin.h`）

每个自定义插件必须遵循以下目录结构与接口契约：

```text
plugins/<plugin-name>/
├── CMakeLists.txt                 # 独立构建，三方库严格 PRIVATE
├── plugin.ini                     # 插件元信息（id, version, author, license, capabilities）
├── include/NovaPlugins/<Name>.h   # 纯抽象业务接口（零三方头文件）
└── src/<Name>Plugin.cpp           # 实现 INovaPlugin，末尾使用 NOVAUI_REGISTER_PLUGIN 自注册
```

### 插件实现模板
```cpp
#include "NovaUI3/Plugin.h"

class MediaDecoderPlugin final : public novaui3::INovaPlugin {
public:
    novaui3::PluginMetadata Metadata() const noexcept override {
        return {"novaui.media.decoder", "1.0.0", "FFmpeg Video/Audio Decoder Adapter", "media"};
    }
    bool OnLoad(novaui3::PluginContext& ctx) override {
        // 读取 ConfigHierarchy 配置、注册服务或自定义 Widget/RenderModel
        return true;
    }
    void OnUnload() override { /* RAII 释放三方资源 */ }
    void* QueryInterface(std::string_view ifaceName) noexcept override {
        if (ifaceName == "IMediaDecoder") return static_cast<IMediaDecoder*>(this);
        return nullptr;
    }
};

NOVAUI_REGISTER_PLUGIN(MediaDecoderPlugin)
```

---

## 三、三方库准入审查清单（Code Review 必查）
- [ ] **许可证合规**：仅允许 MIT / BSD / Apache-2.0 / Zlib / LGPL（动态链接），严禁污染闭源项目的 GPL 强传染库；
- [ ] **头文件零泄露**：扫描插件 `include/`，确认无任何三方头或 `<Windows.h>`；
- [ ] **异常与崩溃隔离**：三方库异常/错误码必须在插件边界转换为 `novaui3::Result<T>` 或 `EventBus` 错误事件，禁止裸异常穿透到 UI 主循环；
- [ ] **可替换性**：更换底层实现（例如把 FFmpeg 替换为 MediaFoundation）时，业务代码改动行数必须为 **0**。
