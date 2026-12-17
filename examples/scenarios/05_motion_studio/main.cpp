#include "ScenarioHarness.h"
#include "NovaUI3/Animation/AnimationDirector.h"
#include "NovaUI3/Widgets/Primitives/ProgressBar.h"
#include "NovaUI3/Widgets/Primitives/Spinner.h"

int main(int argc, char** argv) {
    novaui3::UIDocument doc;
    doc.LoadStyleSheetFromString(R"NSS(
        .studio { background: var(--surface-0); padding: 14px; gap: 12px; }
        .panel { background: var(--surface-1); border-radius: 8px; border-width: 1px; border-color: var(--border-subtle); padding: 14px; gap: 10px; }
    )NSS");
    doc.LoadViewFromString(R"XML(
<VStack Class="studio">
    <HStack Height="32" Gap="10">
        <TextBlock Text="NovaMotion Studio — Unified 6-Module Animation Engine" FlexGrow="1" />
        <Badge Id="stateBadge" Text="FSM: Active" Variant="success" />
        <Spinner Active="true" Width="22" Height="22" />
    </HStack>
    <Grid Columns="*, *" ColumnGap="12" FlexGrow="1">
        <VStack Grid.Column="0" Class="panel" Gap="12">
            <TextBlock Text="Multi-Track Timeline (EaseOutCubic + EaseOutBack + EaseOutBounce)" />
            <ProgressBar Id="t1" Progress="0.2" Height="10" />
            <ProgressBar Id="t2" Progress="0.5" Height="10" />
            <ProgressBar Id="t3" Progress="0.8" Height="10" />
        </VStack>
        <VStack Grid.Column="1" Class="panel" Gap="12">
            <TextBlock Text="AnimationStateMachine + Deterministic TimelineEventTrack" />
            <Card Title="4-Substep Spring Solver" Subtitle="stiffness=380, damping=26, 0fps idle sleep" Height="74" />
            <Skeleton Shape="Rect" Animated="true" Height="28" />
        </VStack>
    </Grid>
</VStack>
)XML");

    novaui3::anim::AnimationDirector director;
    auto tl = std::make_shared<novaui3::anim::Timeline>("showcase");
    tl->SetLoopMode(novaui3::anim::LoopMode::PingPong);

    auto makeTrack = [&](novaui3::anim::EasingType e) {
        novaui3::anim::TypedKeyframeTrack<float> tr;
        tr.AddKeyframe(0.0f, 0.1f, e);
        tr.AddKeyframe(1.5f, 0.95f, e);
        return tr;
    };
    tl->AddFloatTrack(makeTrack(novaui3::anim::EasingType::EaseOutCubic), [&](float v) {
        if (auto p = std::dynamic_pointer_cast<novaui3::ProgressBarWidget>(doc.Root()->FindById("t1"))) p->SetProgress(v);
    });
    tl->AddFloatTrack(makeTrack(novaui3::anim::EasingType::EaseOutBack), [&](float v) {
        if (auto p = std::dynamic_pointer_cast<novaui3::ProgressBarWidget>(doc.Root()->FindById("t2"))) p->SetProgress(v);
    });
    tl->AddFloatTrack(makeTrack(novaui3::anim::EasingType::EaseOutBounce), [&](float v) {
        if (auto p = std::dynamic_pointer_cast<novaui3::ProgressBarWidget>(doc.Root()->FindById("t3"))) p->SetProgress(v);
    });
    tl->Play();
    director.AddTimeline(tl);

    novaui3::win32::Win32WindowOptions opts;
    opts.title = L"Scenario 05 — Motion Studio";
    opts.widthDip = 960;
    opts.heightDip = 540;
    return novaui3::scenarios::RunScenarioApp(argc, argv, opts, doc, nullptr, [&](float dt, novaui3::IRenderBackend&) {
        return director.Tick(dt);
    });
}
