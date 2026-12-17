#include "ScenarioHarness.h"
#include "NovaUI3/Widgets/Primitives/ProgressBar.h"
#include "NovaUI3/Widgets/Views/DataGrid.h"

int main(int argc, char** argv) {
    novaui3::UIDocument doc;
    doc.LoadStyleSheetFromString(R"NSS(
        .bi { background: var(--surface-0); padding: 14px; gap: 12px; }
        .kpi { background: var(--surface-1); border-radius: 8px; border-width: 1px; border-color: var(--border-subtle); padding: 12px; gap: 6px; }
        .num { font-size: 22px; font-weight: bold; color: var(--text-primary); }
        .lbl { font-size: 12px; color: var(--text-secondary); }
    )NSS");
    doc.LoadViewFromString(R"XML(
<VStack Class="bi">
    <HStack Height="32" Gap="10">
        <TextBlock Text="NovaMetrics — Real-Time Telemetry & BI Dashboard" FlexGrow="1" />
        <Badge Text="Live 60fps" Variant="success" />
        <Rating Value="4.5" MaxStars="5" Width="110" />
    </HStack>
    <Grid Columns="*, *, *, *" ColumnGap="10" Height="92">
        <VStack Grid.Column="0" Class="kpi"><TextBlock Text="Active Nodes" Class="lbl" /><TextBlock Text="1,284" Class="num" /><ProgressBar Progress="0.86" Height="6" /></VStack>
        <VStack Grid.Column="1" Class="kpi"><TextBlock Text="P99 Latency" Class="lbl" /><TextBlock Text="4.2 ms" Class="num" /><ProgressBar Progress="0.24" Height="6" /></VStack>
        <VStack Grid.Column="2" Class="kpi"><TextBlock Text="GPU Frame" Class="lbl" /><TextBlock Text="1.8 ms" Class="num" /><ProgressBar Progress="0.18" Height="6" /></VStack>
        <VStack Grid.Column="3" Class="kpi"><TextBlock Text="Throughput" Class="lbl" /><TextBlock Text="98.4k/s" Class="num" /><ProgressBar Progress="0.92" Height="6" /></VStack>
    </Grid>
    <DataGrid Id="metrics" Class="kpi" FlexGrow="1" RowHeight="30" HeaderHeight="34" />
</VStack>
)XML");

    if (auto dg = std::dynamic_pointer_cast<novaui3::DataGridWidget>(doc.Root()->FindById("metrics"))) {
        dg->SetColumns({{"svc", "Service", 220.0f, true}, {"qps", "QPS", 120.0f, true}, {"err", "Error Rate", 120.0f, true}, {"status", "Status", 120.0f, true}});
        dg->SetRows({
            {{"svc", "nova-render-d2d"}, {"qps", "42,100"}, {"err", "0.00%"}, {"status", "Healthy"}},
            {{"svc", "nova-layout-yoga"}, {"qps", "38,400"}, {"err", "0.00%"}, {"status", "Healthy"}},
            {{"svc", "nova-anim-director"}, {"qps", "17,900"}, {"err", "0.00%"}, {"status", "Idle 0fps"}}
        });
    }

    novaui3::WindowDesc desc;
    desc.title = "Scenario 09 — Real-Time BI Dashboard";
    desc.widthDip = 1040;
    desc.heightDip = 640;
    return novaui3::scenarios::RunScenarioApp(argc, argv, desc, doc);
}
