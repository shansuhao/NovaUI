#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_set>
#include "NovaUI3/ConfigHierarchy.h"
#include "NovaUI3/Document.h"
#include "NovaUI3/Template/ExprEngine.h"

namespace {

void TestExprEngineOperatorsPathsAndDeps() {
    auto vm = std::make_shared<novaui3::ViewModel>();
    novaui3::Observable<int> count{3};
    novaui3::Observable<bool> ready{true};
    novaui3::Observable<std::string> user{"Alice"};
    novaui3::ObservableCollection apps;
    novaui3::DataRecord r0; r0["name"] = std::string("Files");
    novaui3::DataRecord r1; r1["name"] = std::string("Settings");
    apps.PushBack(r0);
    apps.PushBack(r1);

    vm->BindProp("count", count);
    vm->BindProp("ready", ready);
    vm->BindProp("user", user);
    vm->BindCollection("apps", apps);

    novaui3::EvalContext ctx;
    ctx.viewModel = vm.get();

    std::unordered_set<std::string> deps;
    const auto v1 = novaui3::ExprEngine::Evaluate("count * 2 + 1 == 7 && ready", ctx, &deps);
    assert(novaui3::VariantToBool(v1));
    assert(deps.count("count") == 1 && deps.count("ready") == 1);

    deps.clear();
    const std::string text = novaui3::ExprEngine::EvaluateTemplate(
        "Hi {user}, {apps.length} apps, 2nd={apps[1].name}, state={ready ? 'OK' : 'WAIT'}",
        ctx, &deps);
    assert(text == "Hi Alice, 2 apps, 2nd=Settings, state=OK");
    assert(deps.count("user") == 1 && deps.count("apps") == 1 && deps.count("ready") == 1);

    const auto clamped = novaui3::ExprEngine::Evaluate("clamp(150, 0, 100)", ctx);
    assert(std::fabs(novaui3::VariantToFloat(clamped) - 100.0f) < 0.01f);
    assert(!novaui3::VariantToBool(novaui3::ExprEngine::Evaluate("empty(user)", ctx)));

    std::cout << "[PASS] TestExprEngineOperatorsPathsAndDeps\n";
}

void TestControlFlowIfElseSwitch() {
    auto vm = std::make_shared<novaui3::ViewModel>();
    novaui3::Observable<int> score{92};
    novaui3::Observable<std::string> tab{"theme"};
    vm->BindProp("score", score);
    vm->BindProp("tab", tab);

    novaui3::UIDocument doc;
    doc.SetViewModel(vm);
    assert(doc.LoadViewFromString(R"(
        <VStack>
            <If Cond="{score >= 90}">
                <Text Id="grade" Text="A" />
            </If>
            <ElseIf Cond="{score >= 60}">
                <Text Id="grade" Text="B" />
            </ElseIf>
            <Else>
                <Text Id="grade" Text="F" />
            </Else>

            <Switch Value="{tab}">
                <Case Match="general"><Text Id="tabTxt" Text="GeneralPage" /></Case>
                <Case Match="theme"><Text Id="tabTxt" Text="ThemePage" /></Case>
                <Default><Text Id="tabTxt" Text="FallbackPage" /></Default>
            </Switch>
        </VStack>
    )"));

    assert(doc.Root()->FindById("grade")->text == L"A");
    assert(doc.Root()->FindById("tabTxt")->text == L"ThemePage");

    // Mutate ViewModel -> reactive local control-flow rebuild
    score.Set(75);
    assert(doc.Root()->FindById("grade")->text == L"B");
    score.Set(40);
    assert(doc.Root()->FindById("grade")->text == L"F");

    tab.Set("unknown");
    assert(doc.Root()->FindById("tabTxt")->text == L"FallbackPage");
    tab.Set("general");
    assert(doc.Root()->FindById("tabTxt")->text == L"GeneralPage");

    std::cout << "[PASS] TestControlFlowIfElseSwitch\n";
}

void TestControlFlowForEachAndWhile() {
    auto vm = std::make_shared<novaui3::ViewModel>();
    novaui3::ObservableCollection apps;
    novaui3::DataRecord a; a["name"] = std::string("Terminal");
    novaui3::DataRecord b; b["name"] = std::string("Browser");
    apps.PushBack(a);
    apps.PushBack(b);
    novaui3::Observable<int> limit{10};
    vm->BindCollection("apps", apps);
    vm->BindProp("limit", limit);

    novaui3::ConfigHierarchy cfg;
    cfg.Set(novaui3::ConfigLayer::Local, "template", "max_loop_iterations", "4");

    novaui3::UIDocument doc;
    doc.SetViewModel(vm);
    doc.SetConfig(&cfg);
    assert(doc.LoadViewFromString(R"(
        <VStack>
            <ForEach Items="{apps}" Var="app" Index="idx">
                <Text Id="row_{idx}" Text="{idx}: {app.name}" />
            </ForEach>
            <While Cond="{i < limit}" Var="i" Init="0" MaxIterations="10">
                <Text Id="loop_{i}" Text="step-{i}" />
            </While>
        </VStack>
    )"));

    assert(doc.Root()->FindById("row_0")->text == L"0: Terminal");
    assert(doc.Root()->FindById("row_1")->text == L"1: Browser");

    // While capped by framework config max_loop_iterations=4 (0..3)
    assert(doc.Root()->FindById("loop_3") != nullptr);
    assert(doc.Root()->FindById("loop_4") == nullptr);

    // Dynamic collection push triggers ForEach local rebuild
    novaui3::DataRecord c; c["name"] = std::string("Editor");
    apps.PushBack(c);
    assert(doc.Root()->FindById("row_2") != nullptr);
    assert(doc.Root()->FindById("row_2")->text == L"2: Editor");

    std::cout << "[PASS] TestControlFlowForEachAndWhile\n";
}

void TestIncludeAndCustomComponentSlots() {
    const auto tmpFile = std::filesystem::temp_directory_path() / L"novaui_phase2_inc.nxml";
    {
        std::ofstream ofs(tmpFile, std::ios::binary | std::ios::trunc);
        ofs << R"(<Text Id="incLabel" Text="Included: {Prop Caption}" />)";
    }

    novaui3::UIDocument doc;
    assert(doc.LoadComponentLibraryFromString(R"(
        <ComponentLibrary>
            <Component Name="PanelCard">
                <Props>
                    <Prop Name="Title" Default="Untitled" />
                </Props>
                <VStack>
                    <Text Id="cardTitle" Text="{Prop Title}" />
                    <HStack Id="headerHost"><Slot Name="header" /></HStack>
                    <VStack Id="bodyHost"><Slot /></VStack>
                </VStack>
            </Component>
        </ComponentLibrary>
    )"));

    const std::string viewXml =
        "<VStack>"
        "  <Include Src=\"" + novaui3::WideToUtf8(tmpFile.wstring()) + "\" Caption=\"HelloVFS\" />"
        "  <PanelCard Title=\"Settings\">"
        "    <SlotContent Name=\"header\"><Text Id=\"hdrBadge\" Text=\"BETA\" /></SlotContent>"
        "    <Text Id=\"bodyText\" Text=\"Projected Body\" />"
        "  </PanelCard>"
        "</VStack>";

    assert(doc.LoadViewFromString(viewXml));
    std::error_code ec;
    std::filesystem::remove(tmpFile, ec);

    assert(doc.Root()->FindById("incLabel") != nullptr);
    assert(doc.Root()->FindById("incLabel")->text == L"Included: HelloVFS");
    assert(doc.Root()->FindById("cardTitle")->text == L"Settings");
    assert(doc.Root()->FindById("hdrBadge") != nullptr);
    assert(doc.Root()->FindById("hdrBadge")->text == L"BETA");
    assert(doc.Root()->FindById("bodyText") != nullptr);
    assert(doc.Root()->FindById("bodyText")->text == L"Projected Body");

    std::cout << "[PASS] TestIncludeAndCustomComponentSlots\n";
}

} // namespace

int main() {
    TestExprEngineOperatorsPathsAndDeps();
    TestControlFlowIfElseSwitch();
    TestControlFlowForEachAndWhile();
    TestIncludeAndCustomComponentSlots();
    std::cout << "ALL NovaUIPhase2Tests PASSED!\n";
    return 0;
}
