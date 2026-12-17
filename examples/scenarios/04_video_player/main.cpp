#include "ScenarioHarness.h"
#include <cmath>
#include <vector>
#include "NovaUI3/Widgets/Inputs/Slider.h"
#include "NovaUI3/Widgets/Views/VideoSurface.h"

int main(int argc, char** argv) {
    novaui3::UIDocument doc;
    doc.LoadStyleSheetFromString(R"NSS(
        .vp { background: var(--surface-0); padding: 12px; gap: 10px; }
        .bar { background: var(--surface-1); border-radius: 8px; border-width: 1px; border-color: var(--border-subtle); padding: 10px; gap: 10px; }
    )NSS");
    doc.LoadViewFromString(R"XML(
<DockPanel Class="vp" LastChildFill="true">
    <HStack DockPanel.Dock="Top" Height="32" Gap="8">
        <TextBlock Text="NovaPlayer — 60fps RGBA Streaming Video Surface" FlexGrow="1" />
        <Badge Text="D2D1 GPU CopyFromMemory" Variant="accent" />
    </HStack>
    <HStack DockPanel.Dock="Bottom" Class="bar" Height="56" Gap="10">
        <Button Text="Play/Pause" Variant="primary" Width="96" />
        <Slider Id="timeline" Min="0" Max="100" Value="42" FlexGrow="1" Height="22" />
        <ComboBox Items="0.5x,1.0x,1.5x,2.0x" SelectedIndex="1" Width="82" Height="30" />
    </HStack>
    <VideoSurface Id="video" AspectMode="Contain" CornerRadius="8" />
</DockPanel>
)XML");

    constexpr std::uint32_t kW = 320, kH = 180;
    std::vector<std::uint8_t> rgba(kW * kH * 4u, 255);
    float timeSec = 0.0f;

    auto renderProceduralFrame = [&](float t, novaui3::IRenderBackend& backend) {
        for (std::uint32_t y = 0; y < kH; ++y) {
            for (std::uint32_t x = 0; x < kW; ++x) {
                const std::size_t idx = (static_cast<std::size_t>(y) * kW + x) * 4u;
                const float fx = static_cast<float>(x) / kW;
                const float fy = static_cast<float>(y) / kH;
                rgba[idx + 0] = static_cast<std::uint8_t>(40 + 170 * (0.5f + 0.5f * std::sin(fx * 6.0f + t * 2.0f)));
                rgba[idx + 1] = static_cast<std::uint8_t>(60 + 150 * (0.5f + 0.5f * std::cos(fy * 5.0f - t * 1.5f)));
                rgba[idx + 2] = static_cast<std::uint8_t>(110 + 130 * (0.5f + 0.5f * std::sin((fx + fy) * 4.0f + t)));
                rgba[idx + 3] = 255;
            }
        }
        if (auto vs = std::dynamic_pointer_cast<novaui3::VideoSurfaceWidget>(doc.Root()->FindById("video"))) {
            vs->UploadFrameRgba(backend, kW, kH, rgba.data());
        }
    };

    novaui3::win32::Win32WindowOptions opts;
    opts.title = L"Scenario 04 — 60fps Video Player";
    opts.widthDip = 960;
    opts.heightDip = 600;
    return novaui3::scenarios::RunScenarioApp(
        argc, argv, opts, doc,
        [&](novaui3::IRenderBackend& backend) { renderProceduralFrame(0.5f, backend); },
        [&](float dt, novaui3::IRenderBackend& backend) {
            timeSec += dt;
            renderProceduralFrame(timeSec, backend);
            return true;
        });
}
