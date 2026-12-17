#pragma once

#include <Windows.h>
#include <d2d1_3.h>
#include <d3d11.h>
#include <dcomp.h>
#include <dwrite_3.h>
#include <dxgi1_3.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include "NovaUI3/FrameArena.h"
#include "NovaUI3/Primitives.h"
#include "NovaUI3/RenderBackend.h"

namespace novaui3::win32 {

// ============================================================================
// D2DRenderBackend: Windows Native Hardware GPU Renderer for NovaUI 3.0
//   - Direct3D 11 + Direct2D 1.3 + DirectWrite + DirectComposition
//   - Premultiplied Alpha SwapChain (zero LWA_ALPHA text fade, zero CPU readback)
//   - Hardware Gaussian Drop Shadows + Directional 1px Specular Rim + Rounded Clip
//   - LunaSVG DPI-Aware Vector Icons + SHIL_JUMBO (256px) Native App Icon Cache
//   - Headless Offscreen WIC PNG Capture for Automated Visual QA
// ============================================================================
class D2DRenderBackend final : public IRenderBackend, public ITextEngine {
public:
    D2DRenderBackend();
    ~D2DRenderBackend() override;

    D2DRenderBackend(const D2DRenderBackend&) = delete;
    D2DRenderBackend& operator=(const D2DRenderBackend&) = delete;

    // Initialize D3D11 / D2D1 / DirectWrite / WIC factories (works headless too!)
    bool InitializeCore();

    // Attach to a Win32 HWND via DirectComposition premultiplied-alpha SwapChain
    bool AttachWindow(HWND hwnd, unsigned int widthPx, unsigned int heightPx);
    bool Resize(unsigned int widthPx, unsigned int heightPx);

    // IRenderBackend overrides
    [[nodiscard]] Vec2 MeasureText(
        const std::wstring& text,
        const std::wstring& fontFamily,
        float fontSize,
        FontWeight weight,
        float maxWidth = 10000.0f) override;

    [[nodiscard]] TextHitInfo HitTestTextPoint(
        const std::wstring& text,
        const std::wstring& fontFamily,
        float fontSize,
        FontWeight weight,
        float maxWidth,
        float localX,
        float localY) override;

    [[nodiscard]] Vec2 GetTextCaretPosition(
        const std::wstring& text,
        const std::wstring& fontFamily,
        float fontSize,
        FontWeight weight,
        float maxWidth,
        std::size_t charIndex) override;

    bool UploadTextureRgba(
        std::uint64_t& textureId,
        std::uint32_t width,
        std::uint32_t height,
        const std::uint8_t* rgbaPixels) override;

    void ReleaseTextureId(std::uint64_t textureId) override;
    void SetDirtyRect(std::optional<Rect> dirtyRect) override { m_dirtyRect = dirtyRect; }

    bool RenderFrame(
        const RenderCommandList& commands,
        float viewportWidthDip,
        float viewportHeightDip,
        float dpiScale) override;

    // ITextEngine UTF-8 overrides (v0.6.5 unified contract, stack-buffer zero-alloc conversion)
    [[nodiscard]] Vec2 MeasureTextUtf8(std::string_view utf8, const TextStyleDesc& style, float maxWidth) override;
    [[nodiscard]] TextLayoutHandle CreateOrCacheLayout(
        std::string_view utf8, const TextStyleDesc& style, float maxWidth, float maxHeight) override;
    [[nodiscard]] std::uint32_t HitTestPoint(TextLayoutHandle handle, float localX, float localY) override;
    [[nodiscard]] Rect GetCaretRect(TextLayoutHandle handle, std::uint32_t utf8ByteOffset) override;

    // Unified v0.6.5 RenderSnapshot submission & resource release
    bool SubmitSnapshot(const RenderSnapshot& snapshot, const ViewportMetrics& metrics);
    void ReleaseTextLayout(TextLayoutHandle handle);
    void ReleaseTexture(TextureHandle handle);

    // Renders the command list offscreen (optionally over a macOS gradient backdrop) and saves PNG
    bool CaptureToPng(
        const RenderCommandList& commands,
        float viewportWidthDip,
        float viewportHeightDip,
        float dpiScale,
        const std::filesystem::path& outputPath,
        bool drawSyntheticWallpaperBackdrop = true,
        bool isDarkBackdrop = true);

private:
    friend struct D2DCommandVisitor;

    bool CreateTargetBitmapFromSwapChain();
    void ExecuteCommandList(ID2D1DeviceContext* dc, const RenderCommandList& commands, float dpiScale);
    void DrawSyntheticWallpaper(ID2D1DeviceContext* dc, float w, float h, bool isDark);

    Microsoft::WRL::ComPtr<IDWriteTextFormat> GetOrCreateTextFormat(
        const std::wstring& family, float size, FontWeight weight, TextAlign align);
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> GetOrCreateSvgIcon(
        ID2D1DeviceContext* dc, const std::string& logicalName, Color tint, int pixelSize);
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> GetOrCreateNativeIcon(
        ID2D1DeviceContext* dc, const std::wstring& path, int iconIndex, int pixelSize);
    ID2D1SolidColorBrush* AcquireSolidBrush(ID2D1DeviceContext* dc, const D2D1_COLOR_F& color);
    ID2D1Effect* AcquireBlurEffect(ID2D1DeviceContext* dc);

    struct TextFormatKey {
        std::wstring family;
        int sizeDeciPt{130};
        FontWeight weight{FontWeight::Regular};
        TextAlign align{TextAlign::Left};
        bool operator==(const TextFormatKey&) const noexcept = default;
    };
    struct TextFormatKeyHash {
        std::size_t operator()(const TextFormatKey& k) const noexcept {
            std::size_t h = std::hash<std::wstring>{}(k.family);
            h ^= std::hash<int>{}(k.sizeDeciPt) + 0x9e3779b9u + (h << 6) + (h >> 2);
            h ^= std::hash<int>{}(static_cast<int>(k.weight)) + 0x9e3779b9u + (h << 6) + (h >> 2);
            h ^= std::hash<int>{}(static_cast<int>(k.align)) + 0x9e3779b9u + (h << 6) + (h >> 2);
            return h;
        }
    };

    bool m_comInitialized{false};
    bool m_coreReady{false};
    HWND m_hwnd{nullptr};
    unsigned int m_widthPx{0};
    unsigned int m_heightPx{0};

    Microsoft::WRL::ComPtr<ID3D11Device> m_d3dDevice;
    Microsoft::WRL::ComPtr<IDXGIDevice> m_dxgiDevice;
    Microsoft::WRL::ComPtr<ID2D1Factory4> m_d2dFactory;
    Microsoft::WRL::ComPtr<ID2D1Device3> m_d2dDevice;
    Microsoft::WRL::ComPtr<ID2D1DeviceContext3> m_d2dContext;
    Microsoft::WRL::ComPtr<IDWriteFactory> m_dwriteFactory;
    Microsoft::WRL::ComPtr<IWICImagingFactory> m_wicFactory;

    // DirectComposition + SwapChain for live transparent window presentation
    Microsoft::WRL::ComPtr<IDXGISwapChain1> m_swapChain;
    Microsoft::WRL::ComPtr<IDCompositionDevice> m_dcompDevice;
    Microsoft::WRL::ComPtr<IDCompositionTarget> m_dcompTarget;
    Microsoft::WRL::ComPtr<IDCompositionVisual> m_dcompVisual;
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> m_targetBitmap;

    // Reusable hot-path D2D resources
    ID2D1DeviceContext* m_solidBrushDc{nullptr};
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> m_solidBrush;
    ID2D1DeviceContext* m_blurEffectDc{nullptr};
    Microsoft::WRL::ComPtr<ID2D1Effect> m_blurEffect;

    // Bounded caches
    std::unordered_map<TextFormatKey, Microsoft::WRL::ComPtr<IDWriteTextFormat>, TextFormatKeyHash> m_textFormatCache;
    std::unordered_map<std::string, Microsoft::WRL::ComPtr<ID2D1Bitmap1>> m_iconBitmapCache;
    std::uint64_t m_nextLayoutId{1};
    std::unordered_map<std::uint64_t, Microsoft::WRL::ComPtr<IDWriteTextLayout>> m_textLayoutCache;
    struct DynamicTexture {
        Microsoft::WRL::ComPtr<ID2D1Bitmap1> bitmap;
        std::uint32_t width{0};
        std::uint32_t height{0};
    };
    std::uint64_t m_nextTextureId{1};
    std::unordered_map<std::uint64_t, DynamicTexture> m_dynamicTextures;
    std::optional<Rect> m_dirtyRect;
};

} // namespace novaui3::win32
