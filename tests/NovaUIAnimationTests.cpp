#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "NovaUI3/Animation/AnimationDirector.h"
#include "NovaUI3/Animation/AnimationStateMachine.h"
#include "NovaUI3/Animation/AnimEasing.h"
#include "NovaUI3/Animation/Timeline.h"
#include "NovaUI3/Animation/TypedKeyframeTrack.h"

namespace {

bool Approx(float a, float b, float eps = 0.02f) {
    return std::fabs(a - b) <= eps;
}

void TestEasingAndTypedKeyframes() {
    using namespace novaui3::anim;
    assert(Approx(EvaluateEasing(EasingType::Linear, 0.5f), 0.5f));
    assert(EvaluateEasing(EasingType::EaseOutCubic, 0.5f) > 0.5f);
    assert(EvaluateEasing(EasingType::EaseInCubic, 0.5f) < 0.5f);
    assert(EvaluateEasing(EasingType::EaseOutBack, 0.7f) > 1.0f); // overshoot
    assert(Approx(EvaluateEasing(EasingType::EaseOutBounce, 1.0f), 1.0f));
    assert(Approx(EvaluateEasing(EasingType::EaseOutElastic, 1.0f), 1.0f));

    TypedKeyframeTrack<float> track;
    track.AddKeyframe(0.0f, 0.0f, EasingType::Linear);
    track.AddKeyframe(1.0f, 100.0f, EasingType::Linear);
    assert(Approx(track.Evaluate(0.5f, LoopMode::Once), 50.0f));
    assert(Approx(track.Evaluate(1.25f, LoopMode::Loop), 25.0f));
    assert(Approx(track.Evaluate(1.25f, LoopMode::PingPong), 75.0f));

    TypedKeyframeTrack<novaui3::Color> colTrack;
    colTrack.AddKeyframe(0.0f, novaui3::Color(0, 0, 0, 255), EasingType::Linear);
    colTrack.AddKeyframe(1.0f, novaui3::Color(200, 100, 50, 255), EasingType::Linear);
    const auto mid = colTrack.Evaluate(0.5f);
    assert(mid.r >= 95 && mid.r <= 105 && mid.g >= 45 && mid.g <= 55);

    std::cout << "[PASS] TestEasingAndTypedKeyframes\n";
}

void TestTimelineAndEventTrack() {
    using namespace novaui3::anim;
    Timeline tl("intro");
    float latestX = 0.0f;
    TypedKeyframeTrack<float> xTrack;
    xTrack.AddKeyframe(0.0f, 0.0f, EasingType::Linear);
    xTrack.AddKeyframe(1.0f, 200.0f, EasingType::Linear);
    tl.AddFloatTrack(xTrack, [&](float v) { latestX = v; });

    std::vector<std::string> fired;
    tl.Events().AddEvent(0.0f, "start");
    tl.Events().AddEvent(0.5f, "halfway", novaui3::Variant{42});
    tl.Events().AddEvent(1.0f, "end");
    auto cEv = tl.Events().OnEvent().Connect([&](const std::string& name, const novaui3::Variant&) {
        fired.push_back(name);
    });

    bool completed = false;
    auto cDone = tl.OnCompleted().Connect([&]() { completed = true; });

    tl.Play();
    assert(tl.Tick(0.25f));
    assert(Approx(latestX, 50.0f));
    assert(fired.size() == 1 && fired[0] == "start");

    assert(tl.Tick(0.35f)); // reaches 0.60s -> fires "halfway" once
    assert(fired.size() == 2 && fired[1] == "halfway");

    assert(!tl.Tick(0.50f)); // reaches 1.0s -> fires "end" & completes
    assert(completed && Approx(latestX, 200.0f));
    assert(fired.size() == 3 && fired[2] == "end");

    std::cout << "[PASS] TestTimelineAndEventTrack\n";
}

void TestAnimationStateMachineAndDirector() {
    using namespace novaui3::anim;
    auto fsm = std::make_shared<AnimationStateMachine>();
    fsm->AddState("Idle");
    fsm->AddState("Hover");
    fsm->AddState("Pressed");
    fsm->SetInitialState("Idle");

    fsm->AddTransition(AnimTransition{"Idle", "Hover", {}, [&]() { return fsm->GetBool("hovered"); }, 0.10f});
    fsm->AddTransition(AnimTransition{"*", "Pressed", "press", {}, 0.05f});
    fsm->AddTransition(AnimTransition{"Pressed", "Idle", "release", {}, 0.10f});

    std::vector<std::string> entered;
    auto cEnter = fsm->OnStateEntered().Connect([&](const std::string& st) { entered.push_back(st); });

    AnimationDirector director;
    director.AddStateMachine(fsm);
    assert(!director.HasActiveAnimations()); // 0fps idle sleep when nothing blending/playing

    fsm->SetBool("hovered", true);
    assert(director.Tick(0.04f));
    assert(fsm->CurrentState() == "Hover" && fsm->IsBlending());
    assert(director.HasActiveAnimations());

    director.Tick(0.04f);
    director.Tick(0.04f);
    assert(!fsm->IsBlending() && Approx(fsm->BlendWeight(), 1.0f));

    fsm->SetTrigger("press");
    director.Tick(0.02f);
    assert(fsm->CurrentState() == "Pressed");
    assert(entered.size() == 2 && entered[0] == "Hover" && entered[1] == "Pressed");

    // Global pause freezes all ticking
    director.SetPaused(true);
    assert(!director.Tick(0.05f));

    std::cout << "[PASS] TestAnimationStateMachineAndDirector\n";
}

} // namespace

int main() {
    TestEasingAndTypedKeyframes();
    TestTimelineAndEventTrack();
    TestAnimationStateMachineAndDirector();
    std::cout << "ALL NovaUIAnimationTests PASSED!\n";
    return 0;
}
