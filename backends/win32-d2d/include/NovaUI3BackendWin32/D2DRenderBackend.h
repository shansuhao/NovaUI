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
#include <string>
#include <unordered_map>
#include "NovaUI3/RenderBackend.h"

namespace novaui3::win32 {

class D2DRenderBackend final : public IRenderBackend {
public:
    D2DRenderBackend();
    ~D2DRenderBackend() override;

    D2DRenderBackend(const D2DRenderBackend&) = delete;
    D2DRenderBackend& operator=(const D2DRenderBackend&) = delete;

    bool InitializeCore();
    bool AttachWindow(HWND hwnd, unsigned int widthPx, unsigned int heightPx);
    bool Resize(unsigned int widthPx, unsigned int heightPx);

    [[nodiscard]] Vec2 MeasureText(
        const std::wstring& text,
        const std::wstring& fontFamily,
        float fontSize,
        FontWeight weight,
        float maxWidth = 10000.0f) override;

    bool RenderFrame(
        const RenderCommandList& commands,
        float viewportWidthDip,
        float viewportHeightDip,
        float dpiScale) override;

    bool CaptureToPng(
        const RenderCommandList& commands,
        float viewportWidthDip,
        float viewportHeightDip,
        float dpiScale,
        const std::filesystem::path& outputPath,
        bool drawSyntheticWallpaperBackdrop = true,
        bool isDarkBackdrop = true);

private:
    bool CreateTargetBitmapFromSwapChain();
    void ExecuteCommandList(ID2D1DeviceContext* dc, const RenderCommandList& commands, float dpiScale);
    void DrawSyntheticWallpaper(ID2D1DeviceContext* dc, float w, float h, bool isDark);

    Microsoft::WRL::ComPtr<IDWriteTextFormat> GetOrCreateTextFormat(
        const std::wstring& family, float size, FontWeight weight, TextAlign align);
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> GetOrCreateSvgIcon(
        ID2D1DeviceContext* dc, const std::string& logicalName, Color tint, int pixelSize);
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> GetOrCreateNativeIcon(
        ID2D1DeviceContext* dc, const std::wstring& path, int iconIndex, int pixelSize);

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

    Microsoft::WRL::ComPtr<IDXGISwapChain1> m_swapChain;
    Microsoft::WRL::ComPtr<IDCompositionDevice> m_dcompDevice;
    Microsoft::WRL::ComPtr<IDCompositionTarget> m_dcompTarget;
    Microsoft::WRL::ComPtr<IDCompositionVisual> m_dcompVisual;
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> m_targetBitmap;

    std::unordered_map<std::string, Microsoft::WRL::ComPtr<IDWriteTextFormat>> m_textFormatCache;
    std::unordered_map<std::string, Microsoft::WRL::ComPtr<ID2D1Bitmap1>> m_iconBitmapCache;
};

} // namespace novaui3::win32
