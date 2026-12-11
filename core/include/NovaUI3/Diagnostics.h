#pragma once

#include <cstdint>
#include <exception>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <source_location>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// ============================================================================
// Build Profile Constants (Injected by CMake -DNOVAUI_BUILD_PROFILE=...)
//   0 = Debug      (Trace + Console + File + Alert Dialog)
//   1 = Beta       (Info  + Rolling File + MiniDump, no dialog by default)
//   2 = Release    (Warn  + Rolling File only, no dialog)
//   3 = Production (Compile-time strip < Warn; Runtime Error/Fatal only + CrashReporter)
// ============================================================================
#define NOVAUI_PROFILE_DEBUG      0
#define NOVAUI_PROFILE_BETA       1
#define NOVAUI_PROFILE_RELEASE    2
#define NOVAUI_PROFILE_PRODUCTION 3

#ifndef NOVAUI_ACTIVE_PROFILE
#if defined(_DEBUG) || !defined(NDEBUG)
#define NOVAUI_ACTIVE_PROFILE NOVAUI_PROFILE_DEBUG
#else
#define NOVAUI_ACTIVE_PROFILE NOVAUI_PROFILE_RELEASE
#endif
#endif

// Compile-time minimum log level (stripped out completely below this threshold)
#if NOVAUI_ACTIVE_PROFILE == NOVAUI_PROFILE_DEBUG
#define NOVAUI_COMPILE_MIN_LOG_LEVEL 0 // Trace
#elif NOVAUI_ACTIVE_PROFILE == NOVAUI_PROFILE_BETA
#define NOVAUI_COMPILE_MIN_LOG_LEVEL 1 // Debug
#elif NOVAUI_ACTIVE_PROFILE == NOVAUI_PROFILE_RELEASE
#define NOVAUI_COMPILE_MIN_LOG_LEVEL 2 // Info
#else
#define NOVAUI_COMPILE_MIN_LOG_LEVEL 3 // Warn (Trace/Debug/Info stripped from binary!)
#endif

namespace novaui3 {

enum class BuildProfile : std::uint8_t {
    Debug      = NOVAUI_PROFILE_DEBUG,
    Beta       = NOVAUI_PROFILE_BETA,
    Release    = NOVAUI_PROFILE_RELEASE,
    Production = NOVAUI_PROFILE_PRODUCTION
};

[[nodiscard]] constexpr BuildProfile ActiveBuildProfile() noexcept {
    return static_cast<BuildProfile>(NOVAUI_ACTIVE_PROFILE);
}

enum class LogLevel : std::uint8_t {
    Trace = 0,
    Debug = 1,
    Info  = 2,
    Warn  = 3,
    Error = 4,
    Fatal = 5,
    Off   = 6
};

[[nodiscard]] constexpr std::string_view LogLevelName(LogLevel lvl) noexcept {
    switch (lvl) {
        case LogLevel::Trace: return "TRACE";
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info:  return "INFO";
        case LogLevel::Warn:  return "WARN";
        case LogLevel::Error: return "ERROR";
        case LogLevel::Fatal: return "FATAL";
        default:              return "OFF";
    }
}

enum class ErrorCategory : std::uint8_t {
    General = 0,
    ParseXml,
    ParseStyle,
    Layout,
    Render,
    Animation,
    Binding,
    Platform,
    Resource
};

enum class ErrorCode : std::uint32_t {
    Ok = 0,
    InvalidArgument,
    NullHandle,
    ParseSyntaxError,
    FileNotFound,
    BindingTypeMismatch,
    LayoutCycle,
    DeviceLost,
    OutOfMemory,
    UnhandledException,
    HardwareCrash
};

struct NovaError {
    ErrorCode code{ErrorCode::Ok};
    ErrorCategory category{ErrorCategory::General};
    std::string message;
    const char* file{""};
    std::uint32_t line{0};
    const char* function{""};

    [[nodiscard]] bool IsOk() const noexcept { return code == ErrorCode::Ok; }

    [[nodiscard]] static NovaError Make(
        ErrorCode code,
        ErrorCategory category,
        std::string msg,
        const std::source_location& loc = std::source_location::current()) {
        return NovaError{code, category, std::move(msg), loc.file_name(), loc.line(), loc.function_name()};
    }
};

// ============================================================================
// Zero-Throw Hot-Path Result<T> (Used in Layout / Render / Animation paths)
// ============================================================================
template <typename T>
class Result {
public:
    static Result Ok(T val) { return Result(std::move(val)); }
    static Result Err(NovaError err) { return Result(std::move(err)); }

    [[nodiscard]] bool IsOk() const noexcept { return m_value.has_value(); }
    [[nodiscard]] bool IsErr() const noexcept { return !m_value.has_value(); }
    [[nodiscard]] const T& Value() const { return *m_value; }
    [[nodiscard]] T& Value() { return *m_value; }
    [[nodiscard]] const NovaError& Error() const noexcept { return m_error; }

private:
    explicit Result(T val) : m_value(std::move(val)) {}
    explicit Result(NovaError err) : m_error(std::move(err)) {}

    std::optional<T> m_value;
    NovaError m_error{};
};

// ============================================================================
// Boundary Exception (Used at Parse / Load / Plugin boundaries, never hot-path)
// ============================================================================
class NovaException final : public std::exception {
public:
    explicit NovaException(NovaError err) : m_error(std::move(err)) {
        m_what = "[" + std::string(m_error.file ? m_error.file : "") + ":"
               + std::to_string(m_error.line) + "] " + m_error.message;
    }

    NovaException(ErrorCode code,
                  ErrorCategory category,
                  std::string msg,
                  const std::source_location& loc = std::source_location::current())
        : NovaException(NovaError::Make(code, category, std::move(msg), loc)) {}

    [[nodiscard]] const char* what() const noexcept override { return m_what.c_str(); }
    [[nodiscard]] const NovaError& Error() const noexcept { return m_error; }

private:
    NovaError m_error;
    std::string m_what;
};

// ============================================================================
// Pluggable Diagnostics Interfaces (Zero <Windows.h> in NovaUI::Core!)
// ============================================================================
struct LogRecord {
    LogLevel level{LogLevel::Info};
    ErrorCategory category{ErrorCategory::General};
    std::string timestampUtc;
    std::string message;
    const char* file{""};
    std::uint32_t line{0};
    const char* function{""};
};

class ILogSink {
public:
    virtual ~ILogSink() = default;
    virtual void Write(const LogRecord& record) = 0;
    virtual void Flush() = 0;
};

class IAlertPresenter {
public:
    virtual ~IAlertPresenter() = default;
    // Returns true if user/debugger requested breakpoint/abort
    virtual bool ShowAlert(const NovaError& err, bool fatal) = 0;
};

class ICrashReporter {
public:
    virtual ~ICrashReporter() = default;
    virtual void OnCrashSummary(std::string_view summaryUtf8, std::string_view dumpPathUtf8) = 0;
};

// Pure C++20 Thread-Safe Rotating File Sink (UTF-8)
class RollingFileSink final : public ILogSink {
public:
    RollingFileSink(std::filesystem::path filePath,
                    std::size_t maxBytes = 5u * 1024u * 1024u,
                    std::size_t maxBackupFiles = 3u);
    ~RollingFileSink() override;

    void Write(const LogRecord& record) override;
    void Flush() override;

private:
    void RotateIfNeeded(std::size_t incomingBytes);

    std::mutex m_mutex;
    std::filesystem::path m_path;
    std::size_t m_maxBytes;
    std::size_t m_maxBackups;
    std::size_t m_currentBytes{0};
    std::unique_ptr<std::ofstream> m_stream;
};

// ============================================================================
// DiagnosticsEngine: Profile-Driven Log + Exception + Alert Dispatcher
// ============================================================================
struct DiagnosticsPolicy {
    BuildProfile profile{ActiveBuildProfile()};
    LogLevel minRuntimeLevel{LogLevel::Info};
    bool enableAlertDialog{false};
    bool enableCrashDump{false};

    [[nodiscard]] static DiagnosticsPolicy ForProfile(BuildProfile p) noexcept {
        DiagnosticsPolicy pol{};
        pol.profile = p;
        switch (p) {
            case BuildProfile::Debug:
                pol.minRuntimeLevel   = LogLevel::Trace;
                pol.enableAlertDialog = true;
                pol.enableCrashDump   = true;
                break;
            case BuildProfile::Beta:
                pol.minRuntimeLevel   = LogLevel::Info;
                pol.enableAlertDialog = false;
                pol.enableCrashDump   = true;
                break;
            case BuildProfile::Release:
                pol.minRuntimeLevel   = LogLevel::Warn;
                pol.enableAlertDialog = false;
                pol.enableCrashDump   = false;
                break;
            case BuildProfile::Production:
                pol.minRuntimeLevel   = LogLevel::Error;
                pol.enableAlertDialog = false;
                pol.enableCrashDump   = false;
                break;
        }
        return pol;
    }
};

class DiagnosticsEngine {
public:
    static DiagnosticsEngine& Instance();

    void Configure(const DiagnosticsPolicy& policy);
    [[nodiscard]] DiagnosticsPolicy Policy() const;

    // Allows emergency runtime override (e.g. Production temporarily lowered to Warn for triage)
    void SetMinLevel(LogLevel level);
    void SetAlertDialogEnabled(bool enabled);

    void AddSink(std::shared_ptr<ILogSink> sink);
    void ClearSinks();
    void SetAlertPresenter(std::shared_ptr<IAlertPresenter> presenter);
    void SetCrashReporter(std::shared_ptr<ICrashReporter> reporter);

    void Log(LogLevel level,
             ErrorCategory category,
             std::string_view message,
             const std::source_location& loc = std::source_location::current());

    // Reports an exception/error through Log + (Profile-gated) AlertPresenter
    void ReportError(const NovaError& err, bool fatal = false);
    void NotifyCrash(std::string_view summaryUtf8, std::string_view dumpPathUtf8);
    void Flush();

private:
    DiagnosticsEngine();

    mutable std::mutex m_mutex;
    DiagnosticsPolicy m_policy;
    std::vector<std::shared_ptr<ILogSink>> m_sinks;
    std::shared_ptr<IAlertPresenter> m_alertPresenter;
    std::shared_ptr<ICrashReporter> m_crashReporter;
};

// ============================================================================
// ExceptionBoundary: Catches NovaException / std::exception / unknown at API edges
// ============================================================================
class ExceptionBoundary {
public:
    template <typename Fn, typename FallbackT>
    static auto Guard(Fn&& fn,
                      FallbackT&& fallback,
                      ErrorCategory category = ErrorCategory::General,
                      const std::source_location& loc = std::source_location::current()) {
        try {
            return fn();
        } catch (const NovaException& ex) {
            DiagnosticsEngine::Instance().ReportError(ex.Error(), false);
            return std::forward<FallbackT>(fallback);
        } catch (const std::exception& ex) {
            DiagnosticsEngine::Instance().ReportError(
                NovaError::Make(ErrorCode::UnhandledException, category, ex.what(), loc), false);
            return std::forward<FallbackT>(fallback);
        } catch (...) {
            DiagnosticsEngine::Instance().ReportError(
                NovaError::Make(ErrorCode::UnhandledException, category, "Unknown non-std exception caught", loc), false);
            return std::forward<FallbackT>(fallback);
        }
    }
};

} // namespace novaui3

// ============================================================================
// Compile-Time Stripped Logging Macros (0 binary bloat in Production!)
// ============================================================================
#if NOVAUI_COMPILE_MIN_LOG_LEVEL <= 0
#define NOVAUI_LOG_TRACE(cat, msg) ::novaui3::DiagnosticsEngine::Instance().Log(::novaui3::LogLevel::Trace, (cat), (msg))
#else
#define NOVAUI_LOG_TRACE(cat, msg) ((void)0)
#endif

#if NOVAUI_COMPILE_MIN_LOG_LEVEL <= 1
#define NOVAUI_LOG_DEBUG(cat, msg) ::novaui3::DiagnosticsEngine::Instance().Log(::novaui3::LogLevel::Debug, (cat), (msg))
#else
#define NOVAUI_LOG_DEBUG(cat, msg) ((void)0)
#endif

#if NOVAUI_COMPILE_MIN_LOG_LEVEL <= 2
#define NOVAUI_LOG_INFO(cat, msg)  ::novaui3::DiagnosticsEngine::Instance().Log(::novaui3::LogLevel::Info, (cat), (msg))
#else
#define NOVAUI_LOG_INFO(cat, msg)  ((void)0)
#endif

#if NOVAUI_COMPILE_MIN_LOG_LEVEL <= 3
#define NOVAUI_LOG_WARN(cat, msg)  ::novaui3::DiagnosticsEngine::Instance().Log(::novaui3::LogLevel::Warn, (cat), (msg))
#else
#define NOVAUI_LOG_WARN(cat, msg)  ((void)0)
#endif

#define NOVAUI_LOG_ERROR(cat, msg) ::novaui3::DiagnosticsEngine::Instance().Log(::novaui3::LogLevel::Error, (cat), (msg))
#define NOVAUI_LOG_FATAL(cat, msg) ::novaui3::DiagnosticsEngine::Instance().Log(::novaui3::LogLevel::Fatal, (cat), (msg))
