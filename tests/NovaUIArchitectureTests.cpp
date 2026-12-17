#include <cassert>
#include <iostream>
#include <string>
#include "NovaUI3/EventLifecycle.h"
#include "NovaUI3/Plugin.h"
#include "NovaUI3/Rendering/RenderModel.h"

namespace {

// 1. Third-Party Plugin Isolation Test
struct IMockCodec {
    virtual ~IMockCodec() = default;
    virtual std::string DecodeTag() const = 0;
};

class MockCodecPlugin final : public novaui3::INovaPlugin, public IMockCodec {
public:
    novaui3::PluginMetadata Metadata() const noexcept override {
        return {"novaui.test.codec", "1.0.0", "Isolated Third-Party Codec Adapter", "media"};
    }
    bool OnLoad(novaui3::PluginContext&) override { m_loaded = true; return true; }
    void OnUnload() override { m_loaded = false; }
    void* QueryInterface(std::string_view name) noexcept override {
        return (name == "IMockCodec") ? static_cast<IMockCodec*>(this) : nullptr;
    }
    std::string DecodeTag() const override { return m_loaded ? "H265_OK" : "UNLOADED"; }

private:
    bool m_loaded{false};
};

void TestPluginIsolationAndQuery() {
    auto& reg = novaui3::PluginRegistry::Instance();
    assert(reg.Register(std::make_shared<MockCodecPlugin>()));
    novaui3::PluginContext ctx{};
    assert(reg.LoadAll(ctx));
    auto* codec = reg.QueryService<IMockCodec>("novaui.test.codec", "IMockCodec");
    assert(codec != nullptr && codec->DecodeTag() == "H265_OK");
    reg.UnloadAll();
    std::cout << "[PASS] TestPluginIsolationAndQuery\n";
}

// 2. Dual-Track EventLifecycleHost (Virtual On_${EventName} + Function Pointer / Lambda)
int g_staticClickCount = 0;
void FreeClickHandler(novaui3::EventArgs& e) {
    ++g_staticClickCount;
    e.handled = true;
}

class CustomBusinessView final : public novaui3::EventLifecycleHost {
public:
    int virtualClicks{0};
    std::string lastCustom;

protected:
    void On_Click(novaui3::EventArgs&) override { ++virtualClicks; }
    void On_CustomEvent(std::string_view name, const novaui3::Variant&) override {
        lastCustom = std::string(name);
    }
};

void TestDualTrackEventLifecycle() {
    CustomBusinessView view;
    g_staticClickCount = 0;
    auto c1 = view.Bind_Click(&FreeClickHandler); // raw function pointer binding
    int lambdaCalls = 0;
    auto c2 = view.Bind_ValueChanged([&](const novaui3::Variant&) { ++lambdaCalls; });

    novaui3::EventArgs args{"btn_save", 10.0f, 20.0f, 0, false};
    view.Emit_Click(args);
    assert(view.virtualClicks == 1 && g_staticClickCount == 1 && args.handled);

    view.Emit_ValueChanged(novaui3::Variant{42});
    assert(lambdaCalls == 1);

    view.Emit_CustomEvent("OrderSubmitted");
    assert(view.lastCustom == "OrderSubmitted");
    std::cout << "[PASS] TestDualTrackEventLifecycle\n";
}

// 3. 16 Commercial Cross-Platform Rendering Models Registry
void TestSixteenCommercialRenderModels() {
    using namespace novaui3::rendering;
    const auto& reg = RenderModelRegistry::Instance();
    assert(reg.ModelCount() >= 16);

    // Verify all 5 domains have dedicated models & recommendations
    assert(reg.ListByDomain(RenderDomain::Desktop).size() >= 4);
    assert(reg.ListByDomain(RenderDomain::Game).size() >= 4);
    assert(reg.ListByDomain(RenderDomain::Embedded).size() >= 3);
    assert(reg.ListByDomain(RenderDomain::MobileAndroid).size() >= 2);
    assert(reg.ListByDomain(RenderDomain::CrossPlatform).size() >= 3);

    assert(reg.RecommendFor(RenderDomain::Desktop).id == RenderModelId::RetainedDirtyRect);
    assert(reg.RecommendFor(RenderDomain::Embedded).requiresGpu == false);
    assert(reg.RecommendFor(RenderDomain::Game).targetFps >= 120);
    assert(reg.Find(RenderModelId::ZeroCopyVideoOverlay)->supportsExternalVideoTexture);
    assert(reg.Find(RenderModelId::PartialScanlineBuffer)->estimatedRamKb <= 256);

    std::cout << "[PASS] TestSixteenCommercialRenderModels (Count=" << reg.ModelCount() << ")\n";
}

} // namespace

int main() {
    TestPluginIsolationAndQuery();
    TestDualTrackEventLifecycle();
    TestSixteenCommercialRenderModels();
    std::cout << "ALL NovaUIArchitectureTests PASSED!\n";
    return 0;
}
