#include "NovaUI3BackendWin32/D2DRenderBackend.h"
#include "NovaUI3BackendWin32/VectorIconLibrary.h"
#include <d2d1effects.h>
#include <d2d1helper.h>
#include <shellapi.h>
#include <lunasvg.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stack>

namespace novaui3::win32 {

namespace {

using Microsoft::WRL::ComPtr;

D2D1_COLOR_F ToD2DColor(Color c, float opacityMul = 1.0f) noexcept {
    return D2D1::ColorF(
        static_cast<float>(c.r) / 255.0f,
        static_cast<float>(c.g) / 255.0f,
        static_cast<float>(c.b) / 255.0f,
        std::clamp((static_cast<float>(c.a) / 255.0f) * opacityMul, 0.0f, 1.0f));
}

D2D1_RECT_F ToD2DRect(Rect r) noexcept {
    return D2D1::RectF(r.x, r.y, r.x + r.w, r.y + r.h);
}

// Clamps radius uniformly against min(w, h) * 0.5f so Direct2D NEVER stretches
// a rounded rectangle into a distorted ellipse when radius > height / 2.
float ClampUniformRadius(Rect r, float radius) noexcept {
    const float maxR = std::max(0.0f, std::min(r.w, r.h) * 0.5f);
    return std::clamp(radius, 0.0f, maxR);
}

D2D1_ROUNDED_RECT ToSafeRoundedRect(Rect r, float radius) noexcept {
    const float cr = ClampUniformRadius(r, radius);
    return D2D1::RoundedRect(ToD2DRect(r), cr, cr);
}

std::string ColorToHex(Color c) {
    char buf[16]{};
    std::snprintf(buf, sizeof(buf), "#%02X%02X%02X", c.r, c.g, c.b);
    return std::string(buf);
}

DWRITE_FONT_WEIGHT ToDWriteWeight(FontWeight w) noexcept {
    switch (w) {
    case FontWeight::Medium:   return DWRITE_FONT_WEIGHT_MEDIUM;
    case FontWeight::SemiBold: return DWRITE_FONT_WEIGHT_SEMI_BOLD;
    case FontWeight::Bold:     return DWRITE_FONT_WEIGHT_BOLD;
    default:                   return DWRITE_FONT_WEIGHT_NORMAL;
    }
}

DWRITE_TEXT_ALIGNMENT ToDWriteAlign(TextAlign a) noexcept {
    switch (a) {
    case TextAlign::Center: return DWRITE_TEXT_ALIGNMENT_CENTER;
    case TextAlign::Right:  return DWRITE_TEXT_ALIGNMENT_TRAILING;
    default:                return DWRITE_TEXT_ALIGNMENT_LEADING;
    }
}

struct TransformFrame {
    D2D1_MATRIX_3X2_F prevTransform{};
    float prevOpacity{1.0f};
};

} // namespace

D2DRenderBackend::D2DRenderBackend() = default;

D2DRenderBackend::~D2DRenderBackend() {
    m_iconBitmapCache.clear();
    m_textFormatCache.clear();
    m_targetBitmap.Reset();
    m_dcompVisual.Reset();
    m_dcompTarget.Reset();
    m_dcompDevice.Reset();
    m_swapChain.Reset();
    m_blurEffect.Reset();
    m_blurEffectDc = nullptr;
    m_solidBrush.Reset();
    m_solidBrushDc = nullptr;
    m_d2dContext.Reset();
    m_d2dDevice.Reset();
    m_d2dFactory.Reset();
    m_dwriteFactory.Reset();
    m_wicFactory.Reset();
    m_dxgiDevice.Reset();
    m_d3dDevice.Reset();
    if (m_comInitialized) {
        CoUninitialize();
        m_comInitialized = false;
    }
}

bool D2DRenderBackend::InitializeCore() {
    if (m_coreReady) return true;

    if (!m_comInitialized) {
        const HRESULT comHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (SUCCEEDED(comHr)) {
            m_comInitialized = true;
        }
    }

    // 1. Direct3D 11 device (BGRA support required for Direct2D & DirectComposition)
    const UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    const D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0
    };
    HRESULT hr = D3D11CreateDevice(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        levels, static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION,
        &m_d3dDevice, nullptr, nullptr);
    if (FAILED(hr)) {
        hr = D3D11CreateDevice(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags,
            levels, static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION,
            &m_d3dDevice, nullptr, nullptr);
        if (FAILED(hr)) return false;
    }

    if (FAILED(m_d3dDevice.As(&m_dxgiDevice))) return false;

    // 2. Direct2D 1.3 Factory, Device & DeviceContext
    D2D1_FACTORY_OPTIONS fopts{};
    if (FAILED(D2D1CreateFactory(
            D2D1_FACTORY_TYPE_SINGLE_THREADED,
            __uuidof(ID2D1Factory4),
            &fopts,
            reinterpret_cast<void**>(m_d2dFactory.GetAddressOf())))) {
        return false;
    }

    if (FAILED(m_d2dFactory->CreateDevice(m_dxgiDevice.Get(), &m_d2dDevice))) return false;
    if (FAILED(m_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &m_d2dContext))) return false;

    // Grayscale AA is optimal for Premultiplied-Alpha glass surfaces (crisp Apple-like stems, zero fringing!)
    m_d2dContext->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    m_d2dContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    // 3. DirectWrite Factory
    if (FAILED(DWriteCreateFactory(
            DWRITE_FACTORY_TYPE_SHARED,
            __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown**>(m_dwriteFactory.GetAddressOf())))) {
        return false;
    }

    // 4. WIC Imaging Factory (for PNG capture + native icon loading)
    if (FAILED(CoCreateInstance(
            CLSID_WICImagingFactory,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(&m_wicFactory)))) {
        return false;
    }

    m_coreReady = true;
    return true;
}

bool D2DRenderBackend::AttachWindow(HWND hwnd, unsigned int widthPx, unsigned int heightPx) {
    if (!InitializeCore() || !hwnd) return false;
    m_hwnd = hwnd;
    m_widthPx = std::max(1u, widthPx);
    m_heightPx = std::max(1u, heightPx);

    ComPtr<IDXGIFactory2> dxgiFactory;
    if (FAILED(CreateDXGIFactory2(0, IID_PPV_ARGS(&dxgiFactory)))) return false;

    DXGI_SWAP_CHAIN_DESC1 scDesc{};
    scDesc.Width = m_widthPx;
    scDesc.Height = m_heightPx;
    scDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    scDesc.BufferCount = 2;
    scDesc.SampleDesc.Count = 1;
    scDesc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;

    if (FAILED(dxgiFactory->CreateSwapChainForComposition(
            m_dxgiDevice.Get(), &scDesc, nullptr, &m_swapChain))) {
        return false;
    }

    if (FAILED(DCompositionCreateDevice(m_dxgiDevice.Get(), IID_PPV_ARGS(&m_dcompDevice)))) return false;
    if (FAILED(m_dcompDevice->CreateTargetForHwnd(hwnd, TRUE, &m_dcompTarget))) return false;
    if (FAILED(m_dcompDevice->CreateVisual(&m_dcompVisual))) return false;
    if (FAILED(m_dcompVisual->SetContent(m_swapChain.Get()))) return false;
    if (FAILED(m_dcompTarget->SetRoot(m_dcompVisual.Get()))) return false;
    if (FAILED(m_dcompDevice->Commit())) return false;

    return CreateTargetBitmapFromSwapChain();
}

bool D2DRenderBackend::CreateTargetBitmapFromSwapChain() {
    if (!m_swapChain || !m_d2dContext) return false;
    m_d2dContext->SetTarget(nullptr);
    m_targetBitmap.Reset();

    ComPtr<IDXGISurface> backBuffer;
    if (FAILED(m_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer)))) return false;

    const D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));

    return SUCCEEDED(m_d2dContext->CreateBitmapFromDxgiSurface(backBuffer.Get(), &props, &m_targetBitmap));
}

bool D2DRenderBackend::Resize(unsigned int widthPx, unsigned int heightPx) {
    widthPx = std::max(1u, widthPx);
    heightPx = std::max(1u, heightPx);
    if (widthPx == m_widthPx && heightPx == m_heightPx) return true;
    m_widthPx = widthPx;
    m_heightPx = heightPx;

    if (!m_swapChain || !m_d2dContext) return false;
    m_d2dContext->SetTarget(nullptr);
    m_targetBitmap.Reset();

    if (FAILED(m_swapChain->ResizeBuffers(0, m_widthPx, m_heightPx, DXGI_FORMAT_UNKNOWN, 0))) {
        return false;
    }
    if (!CreateTargetBitmapFromSwapChain()) return false;
    if (m_dcompDevice) (void)m_dcompDevice->Commit();
    return true;
}

ComPtr<IDWriteTextFormat> D2DRenderBackend::GetOrCreateTextFormat(
    const std::wstring& family, float size, FontWeight weight, TextAlign align) {
    const TextFormatKey key{
        family.empty() ? std::wstring(L"Segoe UI Variable") : family,
        static_cast<int>(size * 10.0f),
        weight,
        align
    };
    if (auto it = m_textFormatCache.find(key); it != m_textFormatCache.end()) {
        return it->second;
    }

    ComPtr<IDWriteTextFormat> fmt;
    if (FAILED(m_dwriteFactory->CreateTextFormat(
            key.family.c_str(), nullptr, ToDWriteWeight(weight), DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL, std::max(6.0f, size), L"zh-CN", &fmt))) {
        return nullptr;
    }
    fmt->SetTextAlignment(ToDWriteAlign(align));
    fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

    ComPtr<IDWriteInlineObject> ellipsisSign;
    if (SUCCEEDED(m_dwriteFactory->CreateEllipsisTrimmingSign(fmt.Get(), &ellipsisSign))) {
        DWRITE_TRIMMING trim{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
        (void)fmt->SetTrimming(&trim, ellipsisSign.Get());
    }

    constexpr std::size_t kMaxTextFormats = 256;
    if (m_textFormatCache.size() >= kMaxTextFormats) {
        m_textFormatCache.clear();
    }
    m_textFormatCache.emplace(key, fmt);
    return fmt;
}

Vec2 D2DRenderBackend::MeasureText(
    const std::wstring& text,
    const std::wstring& fontFamily,
    float fontSize,
    FontWeight weight,
    float maxWidth) {
    if (!m_coreReady && !InitializeCore()) {
        return Vec2{static_cast<float>(text.size()) * fontSize * 0.6f, fontSize * 1.35f};
    }
    auto fmt = GetOrCreateTextFormat(fontFamily, fontSize, weight, TextAlign::Left);
    if (!fmt) return Vec2{0.0f, fontSize * 1.35f};

    ComPtr<IDWriteTextLayout> layout;
    if (FAILED(m_dwriteFactory->CreateTextLayout(
            text.c_str(), static_cast<UINT32>(text.size()),
            fmt.Get(), std::max(1.0f, maxWidth), 1000.0f, &layout))) {
        return Vec2{0.0f, fontSize * 1.35f};
    }

    DWRITE_TEXT_METRICS m{};
    if (FAILED(layout->GetMetrics(&m))) return Vec2{0.0f, fontSize * 1.35f};
    return Vec2{std::ceil(m.widthIncludingTrailingWhitespace), std::ceil(std::max(m.height, fontSize * 1.35f))};
}

ComPtr<ID2D1Bitmap1> D2DRenderBackend::GetOrCreateSvgIcon(
    ID2D1DeviceContext* dc, const std::string& logicalName, Color tint, int pixelSize) {
    pixelSize = std::clamp(pixelSize, 12, 128);
    const std::string hex = ColorToHex(tint);
    const std::string key = "svg|" + logicalName + "|" + hex + "|" + std::to_string(pixelSize);
    if (auto it = m_iconBitmapCache.find(key); it != m_iconBitmapCache.end()) {
        return it->second;
    }

    const std::string svgData = GetVectorIconSvg(logicalName, hex);
    auto doc = lunasvg::Document::loadFromData(svgData);
    if (!doc) return nullptr;

    lunasvg::Bitmap bmp = doc->renderToBitmap(pixelSize, pixelSize, 0x00000000);
    if (bmp.isNull() || !bmp.data()) return nullptr;

    // LunaSVG Bitmap is premultiplied ARGB32 (BGRA8 on little-endian) -> native D2D format!
    D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_NONE,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));

    ComPtr<ID2D1Bitmap1> d2dBmp;
    if (FAILED(dc->CreateBitmap(
            D2D1::SizeU(static_cast<UINT32>(bmp.width()), static_cast<UINT32>(bmp.height())),
            bmp.data(),
            static_cast<UINT32>(bmp.stride()),
            &bp,
            &d2dBmp))) {
        return nullptr;
    }
    m_iconBitmapCache[key] = d2dBmp;
    return d2dBmp;
}

ComPtr<ID2D1Bitmap1> D2DRenderBackend::GetOrCreateNativeIcon(
    ID2D1DeviceContext* dc, const std::wstring& path, int iconIndex, int pixelSize) {
    if (path.empty() || !m_wicFactory) return nullptr;
    const std::string key = "native|" + WideToUtf8(path) + "|" + std::to_string(iconIndex) + "|" + std::to_string(pixelSize);
    if (auto it = m_iconBitmapCache.find(key); it != m_iconBitmapCache.end()) {
        return it->second;
    }

    HICON hIcon = nullptr;
    if (ExtractIconExW(path.c_str(), iconIndex, &hIcon, nullptr, 1) == 0 || !hIcon) {
        SHFILEINFOW sfi{};
        if (SHGetFileInfoW(path.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON)) {
            hIcon = sfi.hIcon;
        }
    }
    if (!hIcon) return nullptr;

    ComPtr<IWICBitmap> wicBmp;
    const HRESULT hr = m_wicFactory->CreateBitmapFromHICON(hIcon, &wicBmp);
    DestroyIcon(hIcon);
    if (FAILED(hr) || !wicBmp) return nullptr;

    ComPtr<IWICFormatConverter> conv;
    if (FAILED(m_wicFactory->CreateFormatConverter(&conv))) return nullptr;
    if (FAILED(conv->Initialize(
            wicBmp.Get(), GUID_WICPixelFormat32bppPBGRA,
            WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
        return nullptr;
    }

    ComPtr<ID2D1Bitmap1> d2dBmp;
    if (FAILED(dc->CreateBitmapFromWicBitmap(conv.Get(), nullptr, &d2dBmp))) {
        return nullptr;
    }
    m_iconBitmapCache[key] = d2dBmp;
    return d2dBmp;
}

ID2D1SolidColorBrush* D2DRenderBackend::AcquireSolidBrush(ID2D1DeviceContext* dc, const D2D1_COLOR_F& color) {
    if (!dc) return nullptr;
    if (m_solidBrush && m_solidBrushDc == dc) {
        m_solidBrush->SetColor(color);
        return m_solidBrush.Get();
    }
    m_solidBrush.Reset();
    m_solidBrushDc = nullptr;
    if (FAILED(dc->CreateSolidColorBrush(color, &m_solidBrush))) {
        return nullptr;
    }
    m_solidBrushDc = dc;
    return m_solidBrush.Get();
}

ID2D1Effect* D2DRenderBackend::AcquireBlurEffect(ID2D1DeviceContext* dc) {
    if (!dc) return nullptr;
    if (m_blurEffect && m_blurEffectDc == dc) {
        return m_blurEffect.Get();
    }
    m_blurEffect.Reset();
    m_blurEffectDc = nullptr;
    if (FAILED(dc->CreateEffect(CLSID_D2D1GaussianBlur, &m_blurEffect))) {
        return nullptr;
    }
    m_blurEffectDc = dc;
    return m_blurEffect.Get();
}

struct D2DCommandVisitor {
    D2DRenderBackend& backend;
    ID2D1DeviceContext* dc{nullptr};
    float dpiScale{1.0f};
    std::stack<TransformFrame> transformStack;
    std::stack<bool> clipIsLayerStack;
    float currentOpacity{1.0f};

    void DrawShadowPass(const Rect& r, float radius, const ShadowSpec& sp) const {
        if (!sp.Active()) return;
        ComPtr<ID2D1CommandList> silList;
        if (FAILED(dc->CreateCommandList(&silList))) return;

        ComPtr<ID2D1Image> prevTarget;
        dc->GetTarget(&prevTarget);
        dc->SetTarget(silList.Get());

        if (auto* br = backend.AcquireSolidBrush(dc, ToD2DColor(sp.color, currentOpacity))) {
            D2D1_ROUNDED_RECT rr{ToD2DRect(r), radius, radius};
            dc->FillRoundedRectangle(rr, br);
        }
        (void)silList->Close();
        dc->SetTarget(prevTarget.Get());

        if (auto* blur = backend.AcquireBlurEffect(dc)) {
            blur->SetInput(0, silList.Get());
            const float sigma = std::max(1.0f, sp.blurRadius * 0.42f);
            (void)blur->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, sigma);
            (void)blur->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_SOFT);
            (void)blur->SetValue(D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION, D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED);
            dc->DrawImage(blur, D2D1::Point2F(sp.offsetX, sp.offsetY));
            blur->SetInput(0, nullptr);
        }
    }

    void operator()(const CmdShadow& c) const {
        DrawShadowPass(c.rect, c.radius, c.ambient);
        DrawShadowPass(c.rect, c.radius, c.contact);
    }

    void operator()(const CmdBackdropHint& c) const {
        D2D1_GRADIENT_STOP stops[2]{};
        stops[0].position = 0.0f;
        stops[0].color = c.isDark
            ? D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.055f * currentOpacity)
            : D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.30f * currentOpacity);
        stops[1].position = 1.0f;
        stops[1].color = c.isDark
            ? D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.04f * currentOpacity)
            : D2D1::ColorF(0.92f, 0.94f, 0.98f, 0.10f * currentOpacity);

        ComPtr<ID2D1GradientStopCollection> coll;
        if (SUCCEEDED(dc->CreateGradientStopCollection(stops, 2, &coll))) {
            ComPtr<ID2D1LinearGradientBrush> sheen;
            if (SUCCEEDED(dc->CreateLinearGradientBrush(
                    D2D1::LinearGradientBrushProperties(
                        D2D1::Point2F(c.rect.x, c.rect.y),
                        D2D1::Point2F(c.rect.x, c.rect.y + c.rect.h)),
                    coll.Get(), &sheen))) {
                dc->FillRoundedRectangle(ToSafeRoundedRect(c.rect, c.radius), sheen.Get());
            }
        }
    }

    void operator()(const CmdRoundedRect& c) const {
        const float safeR = ClampUniformRadius(c.rect, c.radius);
        const D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(ToD2DRect(c.rect), safeR, safeR);

        if (c.gradient.enabled) {
            D2D1_GRADIENT_STOP stops[2]{
                {0.0f, ToD2DColor(c.gradient.startColor, currentOpacity)},
                {1.0f, ToD2DColor(c.gradient.endColor, currentOpacity)}
            };
            ComPtr<ID2D1GradientStopCollection> coll;
            if (SUCCEEDED(dc->CreateGradientStopCollection(stops, 2, &coll))) {
                ComPtr<ID2D1LinearGradientBrush> grad;
                if (SUCCEEDED(dc->CreateLinearGradientBrush(
                        D2D1::LinearGradientBrushProperties(
                            D2D1::Point2F(c.rect.x, c.rect.y),
                            D2D1::Point2F(c.rect.x, c.rect.y + c.rect.h)),
                        coll.Get(), &grad))) {
                    dc->FillRoundedRectangle(rr, grad.Get());
                }
            }
        } else if (c.fill.a > 0) {
            if (auto* br = backend.AcquireSolidBrush(dc, ToD2DColor(c.fill, currentOpacity))) {
                dc->FillRoundedRectangle(rr, br);
            }
        }

        if (c.specularRimTop.a > 0 || c.specularRimBottom.a > 0) {
            const D2D1_RECT_F inset = D2D1::RectF(
                c.rect.x + 0.75f, c.rect.y + 0.75f,
                c.rect.x + c.rect.w - 0.75f, c.rect.y + c.rect.h - 0.75f);
            const float innerR = std::max(0.0f, safeR - 0.75f);
            D2D1_GRADIENT_STOP stops[3]{
                {0.0f,  ToD2DColor(c.specularRimTop, currentOpacity)},
                {0.35f, ToD2DColor(Color::Lerp(c.specularRimTop, c.specularRimBottom, 0.75f), currentOpacity)},
                {1.0f,  ToD2DColor(c.specularRimBottom, currentOpacity)}
            };
            ComPtr<ID2D1GradientStopCollection> coll;
            if (SUCCEEDED(dc->CreateGradientStopCollection(stops, 3, &coll))) {
                ComPtr<ID2D1LinearGradientBrush> rimBr;
                if (SUCCEEDED(dc->CreateLinearGradientBrush(
                        D2D1::LinearGradientBrushProperties(
                            D2D1::Point2F(inset.left, inset.top),
                            D2D1::Point2F(inset.left, inset.bottom)),
                        coll.Get(), &rimBr))) {
                    dc->DrawRoundedRectangle(D2D1::RoundedRect(inset, innerR, innerR), rimBr.Get(), 1.0f);
                }
            }
        }

        if (c.borderWidth > 0.0f && c.borderColor.a > 0) {
            if (auto* br = backend.AcquireSolidBrush(dc, ToD2DColor(c.borderColor, currentOpacity))) {
                const float half = c.borderWidth * 0.5f;
                const D2D1_RECT_F brRect = D2D1::RectF(
                    c.rect.x + half, c.rect.y + half,
                    c.rect.x + c.rect.w - half, c.rect.y + c.rect.h - half);
                const float brR = std::max(0.0f, safeR - half);
                dc->DrawRoundedRectangle(
                    D2D1::RoundedRect(brRect, brR, brR),
                    br, c.borderWidth);
            }
        }
    }

    void operator()(const CmdLine& c) const {
        if (auto* br = backend.AcquireSolidBrush(dc, ToD2DColor(c.color, currentOpacity))) {
            dc->DrawLine(D2D1::Point2F(c.p0.x, c.p0.y), D2D1::Point2F(c.p1.x, c.p1.y), br, c.thickness);
        }
    }

    void operator()(const CmdText& c) const {
        auto fmt = backend.GetOrCreateTextFormat(c.fontFamily, c.fontSize, c.weight, c.align);
        if (fmt) {
            if (auto* br = backend.AcquireSolidBrush(dc, ToD2DColor(c.color, currentOpacity))) {
                dc->DrawTextW(
                    c.text.c_str(),
                    static_cast<UINT32>(c.text.size()),
                    fmt.Get(),
                    ToD2DRect(c.rect),
                    br,
                    D2D1_DRAW_TEXT_OPTIONS_CLIP | D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
            }
        }
    }

    void operator()(const CmdIcon& c) const {
        const int px = static_cast<int>(std::ceil(std::max(c.rect.w, c.rect.h) * std::max(1.0f, dpiScale)));
        ComPtr<ID2D1Bitmap1> bmp;
        if (!c.nativeIconPath.empty()) {
            bmp = backend.GetOrCreateNativeIcon(dc, c.nativeIconPath, c.nativeIconIndex, px);
        }
        if (!bmp && !c.logicalName.empty()) {
            bmp = backend.GetOrCreateSvgIcon(dc, c.logicalName, c.tint, px);
        }
        if (bmp) {
            const float op = std::clamp(c.opacity * currentOpacity * (static_cast<float>(c.tint.a) / 255.0f), 0.0f, 1.0f);
            dc->DrawBitmap(bmp.Get(), ToD2DRect(c.rect), op, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        }
    }

    void operator()(const CmdPushClip& c) {
        ComPtr<ID2D1RoundedRectangleGeometry> geom;
        if (SUCCEEDED(backend.m_d2dFactory->CreateRoundedRectangleGeometry(
                ToSafeRoundedRect(c.rect, c.radius), &geom))) {
            dc->PushLayer(
                D2D1::LayerParameters1(
                    ToD2DRect(c.rect),
                    geom.Get(),
                    D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                    D2D1::IdentityMatrix(),
                    1.0f,
                    nullptr,
                    D2D1_LAYER_OPTIONS1_NONE),
                nullptr);
            clipIsLayerStack.push(true);
        } else {
            dc->PushAxisAlignedClip(ToD2DRect(c.rect), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            clipIsLayerStack.push(false);
        }
    }

    void operator()(const CmdPopClip&) {
        if (clipIsLayerStack.empty()) return;
        const bool isLayer = clipIsLayerStack.top();
        clipIsLayerStack.pop();
        if (isLayer) {
            dc->PopLayer();
        } else {
            dc->PopAxisAlignedClip();
        }
    }

    void operator()(const CmdPushTransform& c) {
        TransformFrame frame;
        dc->GetTransform(&frame.prevTransform);
        frame.prevOpacity = currentOpacity;
        transformStack.push(frame);

        const D2D1_MATRIX_3X2_F scaleM = D2D1::Matrix3x2F::Scale(
            c.scale, c.scale, D2D1::Point2F(c.origin.x, c.origin.y));
        const D2D1_MATRIX_3X2_F transM = D2D1::Matrix3x2F::Translation(c.translateX, c.translateY);
        dc->SetTransform(scaleM * transM * frame.prevTransform);
        currentOpacity = std::clamp(currentOpacity * c.opacity, 0.0f, 1.0f);
    }

    void operator()(const CmdPopTransform&) {
        if (!transformStack.empty()) {
            const auto f = transformStack.top();
            transformStack.pop();
            dc->SetTransform(f.prevTransform);
            currentOpacity = f.prevOpacity;
        }
    }

    void operator()(const CmdBitmap& c) {
        auto it = backend.m_dynamicTextures.find(c.textureId);
        if (it == backend.m_dynamicTextures.end() || !it->second.bitmap) return;
        const float op = std::clamp(c.opacity * currentOpacity, 0.0f, 1.0f);
        if (c.radius > 0.5f) {
            operator()(CmdPushClip{c.rect, c.radius});
            dc->DrawBitmap(it->second.bitmap.Get(), ToD2DRect(c.rect), op, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            operator()(CmdPopClip{});
        } else {
            dc->DrawBitmap(it->second.bitmap.Get(), ToD2DRect(c.rect), op, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        }
    }
};

TextHitInfo D2DRenderBackend::HitTestTextPoint(
    const std::wstring& text,
    const std::wstring& fontFamily,
    float fontSize,
    FontWeight weight,
    float maxWidth,
    float localX,
    float localY) {
    if (!m_dwriteFactory) {
        return IRenderBackend::HitTestTextPoint(text, fontFamily, fontSize, weight, maxWidth, localX, localY);
    }
    auto fmt = GetOrCreateTextFormat(fontFamily, fontSize, weight, TextAlign::Left);
    if (!fmt) return {};
    ComPtr<IDWriteTextLayout> layout;
    if (FAILED(m_dwriteFactory->CreateTextLayout(
            text.c_str(), static_cast<UINT32>(text.size()), fmt.Get(), maxWidth, 10000.0f, &layout))) {
        return {};
    }
    BOOL isTrailing = FALSE;
    BOOL isInside = FALSE;
    DWRITE_HIT_TEST_METRICS metrics{};
    if (FAILED(layout->HitTestPoint(localX, localY, &isTrailing, &isInside, &metrics))) return {};
    const std::size_t idx = std::min<std::size_t>(
        text.size(), static_cast<std::size_t>(metrics.textPosition) + (isTrailing ? 1u : 0u));
    const float caretX = isTrailing ? (metrics.left + metrics.width) : metrics.left;
    return TextHitInfo{idx, caretX, metrics.top, isTrailing != FALSE};
}

Vec2 D2DRenderBackend::GetTextCaretPosition(
    const std::wstring& text,
    const std::wstring& fontFamily,
    float fontSize,
    FontWeight weight,
    float maxWidth,
    std::size_t charIndex) {
    if (!m_dwriteFactory) {
        return IRenderBackend::GetTextCaretPosition(text, fontFamily, fontSize, weight, maxWidth, charIndex);
    }
    auto fmt = GetOrCreateTextFormat(fontFamily, fontSize, weight, TextAlign::Left);
    if (!fmt) return {};
    ComPtr<IDWriteTextLayout> layout;
    if (FAILED(m_dwriteFactory->CreateTextLayout(
            text.c_str(), static_cast<UINT32>(text.size()), fmt.Get(), maxWidth, 10000.0f, &layout))) {
        return {};
    }
    FLOAT x = 0.0f, y = 0.0f;
    DWRITE_HIT_TEST_METRICS metrics{};
    const UINT32 pos = static_cast<UINT32>(std::min(charIndex, text.size()));
    if (SUCCEEDED(layout->HitTestTextPosition(pos, FALSE, &x, &y, &metrics))) {
        return Vec2{x, y};
    }
    return {};
}

bool D2DRenderBackend::UploadTextureRgba(
    std::uint64_t& textureId,
    std::uint32_t width,
    std::uint32_t height,
    const std::uint8_t* rgbaPixels) {
    if (!m_d2dContext || !rgbaPixels || width == 0 || height == 0) return false;

    auto it = (textureId != 0) ? m_dynamicTextures.find(textureId) : m_dynamicTextures.end();
    if (it != m_dynamicTextures.end() && it->second.bitmap &&
        it->second.width == width && it->second.height == height) {
        // Fast zero-reallocation in-place GPU frame update (60fps+ video ready!)
        return SUCCEEDED(it->second.bitmap->CopyFromMemory(nullptr, rgbaPixels, width * 4u));
    }

    D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_NONE,
        D2D1::PixelFormat(DXGI_FORMAT_R8G8B8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    ComPtr<ID2D1Bitmap1> bmp;
    if (FAILED(m_d2dContext->CreateBitmap(D2D1::SizeU(width, height), rgbaPixels, width * 4u, &props, &bmp))) {
        return false;
    }
    if (textureId == 0) textureId = m_nextTextureId++;
    m_dynamicTextures[textureId] = DynamicTexture{std::move(bmp), width, height};
    return true;
}

void D2DRenderBackend::ReleaseTextureId(std::uint64_t textureId) {
    m_dynamicTextures.erase(textureId);
}

void D2DRenderBackend::ExecuteCommandList(
    ID2D1DeviceContext* dc, const RenderCommandList& commands, float dpiScale) {
    D2DCommandVisitor visitor{*this, dc, dpiScale, {}, {}, 1.0f};
    for (const auto& cmd : commands.Commands()) {
        std::visit(visitor, cmd);
    }
}

bool D2DRenderBackend::RenderFrame(
    const RenderCommandList& commands,
    float /*viewportWidthDip*/,
    float /*viewportHeightDip*/,
    float dpiScale) {
    if (!m_d2dContext || !m_targetBitmap || !m_swapChain) return false;

    const float dpi = 96.0f * std::max(1.0f, dpiScale);
    m_d2dContext->SetTarget(m_targetBitmap.Get());
    m_d2dContext->SetDpi(dpi, dpi);
    m_d2dContext->BeginDraw();
    m_d2dContext->SetTransform(D2D1::IdentityMatrix());
    const bool hasDirty = m_dirtyRect.has_value() && m_dirtyRect->w > 0.0f && m_dirtyRect->h > 0.0f;
    if (hasDirty) {
        m_d2dContext->PushAxisAlignedClip(ToD2DRect(*m_dirtyRect), D2D1_ANTIALIAS_MODE_ALIASED);
    }
    m_d2dContext->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));

    ExecuteCommandList(m_d2dContext.Get(), commands, dpiScale);
    if (hasDirty) {
        m_d2dContext->PopAxisAlignedClip();
        m_dirtyRect.reset();
    }

    const HRESULT endHr = m_d2dContext->EndDraw();
    if (FAILED(endHr)) return false;

    const HRESULT presentHr = m_swapChain->Present(1, 0);
    return SUCCEEDED(presentHr);
}

void D2DRenderBackend::DrawSyntheticWallpaper(ID2D1DeviceContext* dc, float w, float h, bool isDark) {
    // Rich macOS Sonoma/Sequoia abstract atmospheric wallpaper for visual QA capture
    D2D1_GRADIENT_STOP stops[3]{};
    if (isDark) {
        stops[0] = {0.0f,  D2D1::ColorF(0.05f, 0.09f, 0.18f, 1.0f)};
        stops[1] = {0.55f, D2D1::ColorF(0.09f, 0.18f, 0.28f, 1.0f)};
        stops[2] = {1.0f,  D2D1::ColorF(0.18f, 0.11f, 0.24f, 1.0f)};
    } else {
        stops[0] = {0.0f,  D2D1::ColorF(0.74f, 0.85f, 0.96f, 1.0f)};
        stops[1] = {0.55f, D2D1::ColorF(0.86f, 0.89f, 0.96f, 1.0f)};
        stops[2] = {1.0f,  D2D1::ColorF(0.95f, 0.84f, 0.86f, 1.0f)};
    }
    ComPtr<ID2D1GradientStopCollection> coll;
    if (SUCCEEDED(dc->CreateGradientStopCollection(stops, 3, &coll))) {
        ComPtr<ID2D1LinearGradientBrush> bg;
        if (SUCCEEDED(dc->CreateLinearGradientBrush(
                D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(w, h)),
                coll.Get(), &bg))) {
            dc->FillRectangle(D2D1::RectF(0, 0, w, h), bg.Get());
        }
    }

    // Soft glowing orb behind glass to verify translucency & depth
    D2D1_GRADIENT_STOP orbStops[2]{
        {0.0f, isDark ? D2D1::ColorF(0.18f, 0.56f, 0.96f, 0.42f) : D2D1::ColorF(0.25f, 0.62f, 0.98f, 0.35f)},
        {1.0f, D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f)}
    };
    ComPtr<ID2D1GradientStopCollection> ocoll;
    if (SUCCEEDED(dc->CreateGradientStopCollection(orbStops, 2, &ocoll))) {
        ComPtr<ID2D1RadialGradientBrush> orb;
        if (SUCCEEDED(dc->CreateRadialGradientBrush(
                D2D1::RadialGradientBrushProperties(D2D1::Point2F(w * 0.28f, h * 0.28f), D2D1::Point2F(0, 0), w * 0.52f, h * 0.48f),
                ocoll.Get(), &orb))) {
            dc->FillRectangle(D2D1::RectF(0, 0, w, h), orb.Get());
        }
    }
}

bool D2DRenderBackend::CaptureToPng(
    const RenderCommandList& commands,
    float viewportWidthDip,
    float viewportHeightDip,
    float dpiScale,
    const std::filesystem::path& outputPath,
    bool drawSyntheticWallpaperBackdrop,
    bool isDarkBackdrop) {
    if (!InitializeCore()) return false;

    const float scale = std::max(1.0f, dpiScale);
    const UINT32 pxW = std::max(1u, static_cast<UINT32>(std::ceil(viewportWidthDip * scale)));
    const UINT32 pxH = std::max(1u, static_cast<UINT32>(std::ceil(viewportHeightDip * scale)));

    ComPtr<ID2D1Bitmap1> gpuTarget;
    D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
        96.0f * scale,
        96.0f * scale);
    if (FAILED(m_d2dContext->CreateBitmap(D2D1::SizeU(pxW, pxH), nullptr, 0, &bp, &gpuTarget))) {
        return false;
    }

    ComPtr<ID2D1Image> prevTarget;
    m_d2dContext->GetTarget(&prevTarget);
    m_d2dContext->SetTarget(gpuTarget.Get());
    m_d2dContext->SetDpi(96.0f * scale, 96.0f * scale);

    m_d2dContext->BeginDraw();
    m_d2dContext->SetTransform(D2D1::IdentityMatrix());
    m_d2dContext->Clear(D2D1::ColorF(0, 0, 0, 0));

    if (drawSyntheticWallpaperBackdrop) {
        DrawSyntheticWallpaper(m_d2dContext.Get(), viewportWidthDip, viewportHeightDip, isDarkBackdrop);
    }

    ExecuteCommandList(m_d2dContext.Get(), commands, scale);
    const HRESULT endHr = m_d2dContext->EndDraw();
    m_d2dContext->SetTarget(prevTarget.Get());
    if (FAILED(endHr)) return false;

    // Copy GPU target to CPU-readable staging bitmap
    ComPtr<ID2D1Bitmap1> cpuBmp;
    D2D1_BITMAP_PROPERTIES1 cpuBp = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_CPU_READ | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    if (FAILED(m_d2dContext->CreateBitmap(D2D1::SizeU(pxW, pxH), nullptr, 0, &cpuBp, &cpuBmp))) {
        return false;
    }
    if (FAILED(cpuBmp->CopyFromBitmap(nullptr, gpuTarget.Get(), nullptr))) return false;

    D2D1_MAPPED_RECT mapped{};
    if (FAILED(cpuBmp->Map(D2D1_MAP_OPTIONS_READ, &mapped))) return false;

    std::error_code ec;
    if (outputPath.has_parent_path()) {
        std::filesystem::create_directories(outputPath.parent_path(), ec);
    }

    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    bool ok = false;
    if (SUCCEEDED(m_wicFactory->CreateStream(&stream))
        && SUCCEEDED(stream->InitializeFromFilename(outputPath.c_str(), GENERIC_WRITE))
        && SUCCEEDED(m_wicFactory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder))
        && SUCCEEDED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache))
        && SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr))
        && SUCCEEDED(frame->Initialize(nullptr))
        && SUCCEEDED(frame->SetSize(pxW, pxH))) {
        WICPixelFormatGUID pf = GUID_WICPixelFormat32bppPBGRA;
        if (SUCCEEDED(frame->SetPixelFormat(&pf))
            && SUCCEEDED(frame->WritePixels(pxH, mapped.pitch, mapped.pitch * pxH, mapped.bits))
            && SUCCEEDED(frame->Commit())
            && SUCCEEDED(encoder->Commit())) {
            ok = true;
        }
    }

    (void)cpuBmp->Unmap();
    return ok;
}

// ============================================================================
// v0.6.5 Unified UTF-8 ITextEngine & RenderSnapshot Implementation
// ============================================================================
Vec2 D2DRenderBackend::MeasureTextUtf8(std::string_view utf8, const TextStyleDesc& style, float maxWidth) {
    if (!m_dwriteFactory || utf8.empty()) return Vec2{0.0f, style.fontSize * 1.35f};

    wchar_t stackBuf[256];
    const int needed = ::MultiByteToWideChar(
        CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (needed <= 0) return Vec2{0.0f, style.fontSize * 1.35f};

    std::wstring heapBuf;
    const wchar_t* widePtr = stackBuf;
    if (needed < 256) {
        ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), stackBuf, 256);
    } else {
        heapBuf.resize(static_cast<std::size_t>(needed));
        ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), heapBuf.data(), needed);
        widePtr = heapBuf.c_str();
    }

    auto fmt = GetOrCreateTextFormat(Utf8ToWide(style.fontFamily), style.fontSize, style.weight, style.align);
    if (!fmt) return Vec2{0.0f, style.fontSize * 1.35f};

    ComPtr<IDWriteTextLayout> layout;
    if (FAILED(m_dwriteFactory->CreateTextLayout(
            widePtr, static_cast<UINT32>(needed), fmt.Get(), maxWidth, 10000.0f, &layout))) {
        return Vec2{0.0f, style.fontSize * 1.35f};
    }
    DWRITE_TEXT_METRICS tm{};
    if (FAILED(layout->GetMetrics(&tm))) return Vec2{0.0f, style.fontSize * 1.35f};
    return Vec2{tm.widthIncludingTrailingWhitespace, tm.height};
}

TextLayoutHandle D2DRenderBackend::CreateOrCacheLayout(
    std::string_view utf8, const TextStyleDesc& style, float maxWidth, float maxHeight) {
    if (!m_dwriteFactory) return {};
    const std::wstring wide = Utf8ToWide(utf8);
    auto fmt = GetOrCreateTextFormat(Utf8ToWide(style.fontFamily), style.fontSize, style.weight, style.align);
    if (!fmt) return {};
    ComPtr<IDWriteTextLayout> layout;
    if (FAILED(m_dwriteFactory->CreateTextLayout(
            wide.c_str(), static_cast<UINT32>(wide.size()), fmt.Get(), maxWidth, maxHeight, &layout))) {
        return {};
    }
    const std::uint64_t id = m_nextLayoutId++;
    m_textLayoutCache.emplace(id, std::move(layout));
    return TextLayoutHandle{id};
}

std::uint32_t D2DRenderBackend::HitTestPoint(TextLayoutHandle handle, float localX, float localY) {
    auto it = m_textLayoutCache.find(handle.id);
    if (it == m_textLayoutCache.end() || !it->second) return 0u;
    BOOL isTrailing = FALSE, isInside = FALSE;
    DWRITE_HIT_TEST_METRICS htm{};
    if (FAILED(it->second->HitTestPoint(localX, localY, &isTrailing, &isInside, &htm))) return 0u;
    return htm.textPosition + (isTrailing ? 1u : 0u);
}

Rect D2DRenderBackend::GetCaretRect(TextLayoutHandle handle, std::uint32_t utf8ByteOffset) {
    auto it = m_textLayoutCache.find(handle.id);
    if (it == m_textLayoutCache.end() || !it->second) return {};
    FLOAT x = 0.0f, y = 0.0f;
    DWRITE_HIT_TEST_METRICS htm{};
    if (FAILED(it->second->HitTestTextPosition(utf8ByteOffset, FALSE, &x, &y, &htm))) return {};
    return Rect{x, y, 1.5f, htm.height};
}

void D2DRenderBackend::ReleaseTextLayout(TextLayoutHandle handle) {
    m_textLayoutCache.erase(handle.id);
}

void D2DRenderBackend::ReleaseTexture(TextureHandle /*handle*/) {
    // D2D bitmap cache uses string keys; texture handles reserved for v0.9 D3D12 SRV heap
}

bool D2DRenderBackend::SubmitSnapshot(const RenderSnapshot& snapshot, const ViewportMetrics& metrics) {
    if (!m_d2dContext || !m_swapChain || !m_targetBitmap) return false;
    m_d2dContext->SetTarget(m_targetBitmap.Get());
    m_d2dContext->SetDpi(96.0f * metrics.dpiScale, 96.0f * metrics.dpiScale);
    m_d2dContext->BeginDraw();
    m_d2dContext->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));

    auto toD2D = [](const Color& col) {
        return D2D1::ColorF(col.r / 255.0f, col.g / 255.0f, col.b / 255.0f, col.a / 255.0f);
    };

    snapshot.ForEach([&](const SnapshotCmd& c) {
        if (c.kind == SnapshotCmdKind::RoundedRect) {
            const D2D1_ROUNDED_RECT rr = ToSafeRoundedRect(c.rect, c.radius);
            if (c.fill.a > 0) {
                if (auto* br = AcquireSolidBrush(m_d2dContext.Get(), toD2D(c.fill))) {
                    m_d2dContext->FillRoundedRectangle(rr, br);
                }
            }
            if (c.borderWidth > 0.0f && c.borderColor.a > 0) {
                if (auto* br = AcquireSolidBrush(m_d2dContext.Get(), toD2D(c.borderColor))) {
                    m_d2dContext->DrawRoundedRectangle(rr, br, c.borderWidth);
                }
            }
        } else if (c.kind == SnapshotCmdKind::TextUtf8 && !c.utf8Text.empty()) {
            const std::wstring wide = Utf8ToWide(c.utf8Text);
            if (auto fmt = GetOrCreateTextFormat(L"Segoe UI Variable", c.fontSize, FontWeight::Regular, TextAlign::Left)) {
                if (auto* br = AcquireSolidBrush(m_d2dContext.Get(), toD2D(c.textColor))) {
                    m_d2dContext->DrawTextW(
                        wide.c_str(), static_cast<UINT32>(wide.size()), fmt.Get(),
                        D2D1::RectF(c.rect.x, c.rect.y, c.rect.x + c.rect.w, c.rect.y + c.rect.h), br);
                }
            }
        }
    });

    if (FAILED(m_d2dContext->EndDraw())) return false;
    return SUCCEEDED(m_swapChain->Present(1, 0));
}

} // namespace novaui3::win32
