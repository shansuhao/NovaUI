#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include "NovaUI3/Diagnostics.h"

using namespace novaui3;

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(cond, msg)                                                 \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::cerr << "[FAIL] " << __func__ << ": " << (msg) << "\n"; \
            ++g_failed;                                                  \
            return;                                                      \
        }                                                                \
    } while (0)

#define PASS_TEST()                                                      \
    do {                                                                 \
        ++g_passed;                                                      \
        std::cout << "[PASS] " << __func__ << "\n";                      \
    } while (0)

namespace {
class MemorySink final : public ILogSink {
public:
    void Write(const LogRecord& record) override { records.push_back(record); }
    void Flush() override { ++flushCount; }
    std::vector<LogRecord> records;
    int flushCount{0};
};

class MockAlert final : public IAlertPresenter {
public:
    bool ShowAlert(const NovaError& err, bool fatal) override {
        ++alertCount;
        lastError = err;
        lastFatal = fatal;
        return false;
    }
    int alertCount{0};
    NovaError lastError{};
    bool lastFatal{false};
};

class MockCrashReporter final : public ICrashReporter {
public:
    void OnCrashSummary(std::string_view summaryUtf8, std::string_view dumpPathUtf8) override {
        ++crashCount;
        lastSummary = std::string(summaryUtf8);
        lastDump    = std::string(dumpPathUtf8);
    }
    int crashCount{0};
    std::string lastSummary;
    std::string lastDump;
};
} // namespace

// 1. Verify all 4 BuildProfile policies (Debug / Beta / Release / Production)
static void Test_BuildProfile_Policies_And_AlertGating() {
    auto& diag = DiagnosticsEngine::Instance();
    auto sink  = std::make_shared<MemorySink>();
    auto alert = std::make_shared<MockAlert>();
    diag.ClearSinks();
    diag.AddSink(sink);
    diag.SetAlertPresenter(alert);

    // Debug: Trace + Alert Dialog ON
    diag.Configure(DiagnosticsPolicy::ForProfile(BuildProfile::Debug));
    diag.Log(LogLevel::Trace, ErrorCategory::General, "trace-msg");
    diag.ReportError(NovaError::Make(ErrorCode::ParseSyntaxError, ErrorCategory::ParseXml, "xml err"), false);
    CHECK(sink->records.size() == 2, "Debug profile must capture Trace + Error");
    CHECK(alert->alertCount == 1, "Debug profile MUST invoke alert dialog");

    // Beta: Info+, Alert Dialog OFF, Dump ON
    sink->records.clear();
    alert->alertCount = 0;
    auto betaPol = DiagnosticsPolicy::ForProfile(BuildProfile::Beta);
    CHECK(betaPol.enableCrashDump && !betaPol.enableAlertDialog, "Beta policy flags");
    diag.Configure(betaPol);
    diag.Log(LogLevel::Debug, ErrorCategory::General, "filtered-debug");
    diag.Log(LogLevel::Info, ErrorCategory::General, "kept-info");
    diag.ReportError(NovaError::Make(ErrorCode::FileNotFound, ErrorCategory::Resource, "missing"), false);
    CHECK(sink->records.size() == 2, "Beta captures Info + Error, drops Debug");
    CHECK(alert->alertCount == 0, "Beta must NOT show alert dialog");

    // Release: Warn+, Alert Dialog OFF
    sink->records.clear();
    diag.Configure(DiagnosticsPolicy::ForProfile(BuildProfile::Release));
    diag.Log(LogLevel::Info, ErrorCategory::General, "filtered-info");
    diag.Log(LogLevel::Warn, ErrorCategory::General, "kept-warn");
    CHECK(sink->records.size() == 1 && sink->records[0].level == LogLevel::Warn, "Release keeps Warn+");

    // Production: Error/Fatal ONLY, Zero Dialog, CrashReporter active
    sink->records.clear();
    auto crash = std::make_shared<MockCrashReporter>();
    diag.SetCrashReporter(crash);
    diag.Configure(DiagnosticsPolicy::ForProfile(BuildProfile::Production));
    diag.Log(LogLevel::Warn, ErrorCategory::General, "filtered-warn");
    diag.Log(LogLevel::Error, ErrorCategory::Render, "prod-error");
    CHECK(sink->records.size() == 1 && sink->records[0].level == LogLevel::Error, "Production logs Error/Fatal ONLY");
    CHECK(alert->alertCount == 0, "Production must NEVER show alert dialog");

    diag.NotifyCrash("GPU Device Removed", "crash.dmp");
    CHECK(crash->crashCount == 1 && crash->lastSummary == "GPU Device Removed", "CrashReporter invoked");
    PASS_TEST();
}

// 2. Verify ExceptionBoundary::Guard catches NovaException & std::exception cleanly
static void Test_ExceptionBoundary_Catches_And_ReturnsFallback() {
    auto& diag = DiagnosticsEngine::Instance();
    auto sink  = std::make_shared<MemorySink>();
    auto alert = std::make_shared<MockAlert>();
    diag.ClearSinks();
    diag.AddSink(sink);
    diag.SetAlertPresenter(alert);
    diag.Configure(DiagnosticsPolicy::ForProfile(BuildProfile::Debug));

    const int r1 = ExceptionBoundary::Guard([]() -> int {
        throw NovaException(ErrorCode::ParseSyntaxError, ErrorCategory::ParseXml, "Invalid <Box> tag");
    }, -1, ErrorCategory::ParseXml);
    CHECK(r1 == -1, "Guard must return fallback on NovaException");
    CHECK(sink->records.size() == 1 && sink->records[0].message == "Invalid <Box> tag", "NovaException logged");
    CHECK(alert->alertCount == 1, "Debug alert fired for NovaException");

    diag.Configure(DiagnosticsPolicy::ForProfile(BuildProfile::Production));
    const bool r2 = ExceptionBoundary::Guard([]() -> bool {
        throw std::runtime_error("unexpected std error");
    }, false, ErrorCategory::Binding);
    CHECK(r2 == false, "Guard must return fallback on std::exception");
    CHECK(sink->records.size() == 2, "std::exception logged in Production");
    CHECK(alert->alertCount == 1, "Production must NOT fire alert dialog");
    PASS_TEST();
}

// 3. Verify zero-throw hot-path Result<T>
static void Test_Result_ZeroThrow_HotPath() {
    auto ok = Result<int>::Ok(42);
    CHECK(ok.IsOk() && !ok.IsErr() && ok.Value() == 42, "Result::Ok");

    auto err = Result<int>::Err(NovaError::Make(ErrorCode::NullHandle, ErrorCategory::Animation, "stale handle"));
    CHECK(err.IsErr() && err.Error().code == ErrorCode::NullHandle && err.Error().line > 0, "Result::Err with source_location");
    PASS_TEST();
}

// 4. Verify RollingFileSink creates & rotates log files cleanly
static void Test_RollingFileSink_Rotation() {
    const auto tmpDir = std::filesystem::temp_directory_path() / "novaui_diag_test";
    std::error_code ec;
    std::filesystem::remove_all(tmpDir, ec);
    const auto logPath = tmpDir / "novaui.log";

    {
        auto fileSink = std::make_shared<RollingFileSink>(logPath, 1024u, 2u);
        auto& diag = DiagnosticsEngine::Instance();
        diag.ClearSinks();
        diag.AddSink(fileSink);
        diag.Configure(DiagnosticsPolicy::ForProfile(BuildProfile::Debug));

        for (int i = 0; i < 40; ++i) {
            diag.Log(LogLevel::Error, ErrorCategory::Render,
                     "Rolling log verification payload line #" + std::to_string(i));
        }
        diag.Flush();
    }

    auto backup1 = logPath;
    backup1 += ".1";
    CHECK(std::filesystem::exists(logPath), "active log file must exist");
    CHECK(std::filesystem::exists(backup1), "rotated backup .1 must exist");

    DiagnosticsEngine::Instance().ClearSinks();
    std::filesystem::remove_all(tmpDir, ec);
    PASS_TEST();
}

int main() {
    Test_BuildProfile_Policies_And_AlertGating();
    Test_ExceptionBoundary_Catches_And_ReturnsFallback();
    Test_Result_ZeroThrow_HotPath();
    Test_RollingFileSink_Rotation();

    std::cout << "\nNovaUI Diagnostics Tests: " << g_passed << " passed, " << g_failed << " failed.\n";
    return g_failed == 0 ? 0 : 1;
}
