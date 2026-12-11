#include "NovaUI3/Diagnostics.h"
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace novaui3 {

namespace {
[[nodiscard]] std::string FormatTimestampUtc() {
    using namespace std::chrono;
    const auto now = system_clock::now();
    const auto ms  = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;
    const std::time_t tt = system_clock::to_time_t(now);
    std::tm utc{};
#if defined(_WIN32)
    gmtime_s(&utc, &tt);
#else
    gmtime_r(&tt, &utc);
#endif
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02d.%03dZ",
                  utc.tm_year + 1900, utc.tm_mon + 1, utc.tm_mday,
                  utc.tm_hour, utc.tm_min, utc.tm_sec, static_cast<int>(ms.count()));
    return std::string(buf);
}

[[nodiscard]] std::string FormatRecordLine(const LogRecord& r) {
    std::ostringstream oss;
    oss << '[' << r.timestampUtc << "] [" << LogLevelName(r.level) << "] ";
    if (r.file && r.file[0] != '\0') {
        std::string_view f(r.file);
        const std::size_t slash = f.find_last_of("/\\");
        if (slash != std::string_view::npos) f = f.substr(slash + 1);
        oss << '(' << f << ':' << r.line << ") ";
    }
    oss << r.message << '\n';
    return oss.str();
}
} // namespace

// ============================================================================
// RollingFileSink
// ============================================================================
RollingFileSink::RollingFileSink(std::filesystem::path filePath,
                                 std::size_t maxBytes,
                                 std::size_t maxBackupFiles)
    : m_path(std::move(filePath))
    , m_maxBytes(std::max<std::size_t>(maxBytes, 1024u))
    , m_maxBackups(maxBackupFiles) {
    std::error_code ec;
    if (m_path.has_parent_path()) {
        std::filesystem::create_directories(m_path.parent_path(), ec);
    }
    if (std::filesystem::exists(m_path, ec)) {
        m_currentBytes = static_cast<std::size_t>(std::filesystem::file_size(m_path, ec));
    }
    m_stream = std::make_unique<std::ofstream>(m_path, std::ios::binary | std::ios::app);
}

RollingFileSink::~RollingFileSink() {
    Flush();
}

void RollingFileSink::RotateIfNeeded(std::size_t incomingBytes) {
    if (m_currentBytes + incomingBytes <= m_maxBytes) return;
    if (m_stream && m_stream->is_open()) {
        m_stream->flush();
        m_stream->close();
    }

    std::error_code ec;
    if (m_maxBackups > 0) {
        for (std::size_t i = m_maxBackups; i >= 1; --i) {
            auto dst = m_path;
            dst += "." + std::to_string(i);
            if (i == m_maxBackups) {
                std::filesystem::remove(dst, ec);
            }
            auto src = m_path;
            if (i > 1) src += "." + std::to_string(i - 1);
            if (std::filesystem::exists(src, ec)) {
                std::filesystem::rename(src, dst, ec);
            }
            if (i == 1) break;
        }
    } else {
        std::filesystem::remove(m_path, ec);
    }

    m_currentBytes = 0;
    m_stream = std::make_unique<std::ofstream>(m_path, std::ios::binary | std::ios::trunc);
}

void RollingFileSink::Write(const LogRecord& record) {
    const std::string line = FormatRecordLine(record);
    std::lock_guard<std::mutex> lock(m_mutex);
    RotateIfNeeded(line.size());
    if (m_stream && m_stream->is_open()) {
        m_stream->write(line.data(), static_cast<std::streamsize>(line.size()));
        m_currentBytes += line.size();
        if (record.level >= LogLevel::Error) {
            m_stream->flush();
        }
    }
}

void RollingFileSink::Flush() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_stream && m_stream->is_open()) {
        m_stream->flush();
    }
}

// ============================================================================
// DiagnosticsEngine
// ============================================================================
DiagnosticsEngine& DiagnosticsEngine::Instance() {
    static DiagnosticsEngine s_instance;
    return s_instance;
}

DiagnosticsEngine::DiagnosticsEngine()
    : m_policy(DiagnosticsPolicy::ForProfile(ActiveBuildProfile())) {}

void DiagnosticsEngine::Configure(const DiagnosticsPolicy& policy) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_policy = policy;
}

DiagnosticsPolicy DiagnosticsEngine::Policy() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_policy;
}

void DiagnosticsEngine::SetMinLevel(LogLevel level) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_policy.minRuntimeLevel = level;
}

void DiagnosticsEngine::SetAlertDialogEnabled(bool enabled) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_policy.enableAlertDialog = enabled;
}

void DiagnosticsEngine::AddSink(std::shared_ptr<ILogSink> sink) {
    if (!sink) return;
    std::lock_guard<std::mutex> lock(m_mutex);
    m_sinks.push_back(std::move(sink));
}

void DiagnosticsEngine::ClearSinks() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_sinks.clear();
}

void DiagnosticsEngine::SetAlertPresenter(std::shared_ptr<IAlertPresenter> presenter) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_alertPresenter = std::move(presenter);
}

void DiagnosticsEngine::SetCrashReporter(std::shared_ptr<ICrashReporter> reporter) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_crashReporter = std::move(reporter);
}

void DiagnosticsEngine::Log(LogLevel level,
                            ErrorCategory category,
                            std::string_view message,
                            const std::source_location& loc) {
    std::vector<std::shared_ptr<ILogSink>> sinksCopy;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (static_cast<std::uint8_t>(level) < static_cast<std::uint8_t>(m_policy.minRuntimeLevel)) {
            return;
        }
        sinksCopy = m_sinks;
    }

    LogRecord rec{};
    rec.level        = level;
    rec.category     = category;
    rec.timestampUtc = FormatTimestampUtc();
    rec.message      = std::string(message);
    rec.file         = loc.file_name();
    rec.line         = loc.line();
    rec.function     = loc.function_name();

    for (const auto& sink : sinksCopy) {
        if (sink) sink->Write(rec);
    }
}

void DiagnosticsEngine::ReportError(const NovaError& err, bool fatal) {
    const LogLevel lvl = fatal ? LogLevel::Fatal : LogLevel::Error;
    std::vector<std::shared_ptr<ILogSink>> sinksCopy;
    std::shared_ptr<IAlertPresenter> alertCopy;
    bool shouldAlert = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (static_cast<std::uint8_t>(lvl) >= static_cast<std::uint8_t>(m_policy.minRuntimeLevel)) {
            sinksCopy = m_sinks;
        }
        shouldAlert = m_policy.enableAlertDialog;
        alertCopy   = m_alertPresenter;
    }

    if (!sinksCopy.empty()) {
        LogRecord rec{};
        rec.level        = lvl;
        rec.category     = err.category;
        rec.timestampUtc = FormatTimestampUtc();
        rec.message      = err.message;
        rec.file         = err.file;
        rec.line         = err.line;
        rec.function     = err.function;
        for (const auto& sink : sinksCopy) {
            if (sink) {
                sink->Write(rec);
                sink->Flush();
            }
        }
    }

    if (shouldAlert && alertCopy) {
        (void)alertCopy->ShowAlert(err, fatal);
    }
}

void DiagnosticsEngine::NotifyCrash(std::string_view summaryUtf8, std::string_view dumpPathUtf8) {
    Flush();
    std::shared_ptr<ICrashReporter> reporterCopy;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        reporterCopy = m_crashReporter;
    }
    if (reporterCopy) {
        reporterCopy->OnCrashSummary(summaryUtf8, dumpPathUtf8);
    }
}

void DiagnosticsEngine::Flush() {
    std::vector<std::shared_ptr<ILogSink>> sinksCopy;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        sinksCopy = m_sinks;
    }
    for (const auto& sink : sinksCopy) {
        if (sink) sink->Flush();
    }
}

} // namespace novaui3
