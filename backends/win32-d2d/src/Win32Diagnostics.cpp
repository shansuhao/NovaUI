#include "NovaUI3BackendWin32/Win32Diagnostics.h"
#include "NovaUI3/Types.h"
#include <Windows.h>
#include <cstdio>
#include <exception>
#include <sstream>

namespace novaui3::win32 {

namespace {
std::filesystem::path g_dumpDir;
LPTOP_LEVEL_EXCEPTION_FILTER g_prevFilter = nullptr;
std::terminate_handler g_prevTerminate = nullptr;

using MiniDumpWriteDumpFn = BOOL(WINAPI*)(
    HANDLE, DWORD, HANDLE, DWORD, void*, void*, void*);

std::string WriteMiniDumpIfEnabled(EXCEPTION_POINTERS* ep) {
    if (!DiagnosticsEngine::Instance().Policy().enableCrashDump || g_dumpDir.empty()) {
        return {};
    }
    std::error_code ec;
    std::filesystem::create_directories(g_dumpDir, ec);
    const auto dumpPath = g_dumpDir / "novaui_crash.dmp";

    HMODULE dbgHelp = ::LoadLibraryW(L"DbgHelp.dll");
    if (!dbgHelp) return {};
    auto writeFn = reinterpret_cast<MiniDumpWriteDumpFn>(::GetProcAddress(dbgHelp, "MiniDumpWriteDump"));
    if (!writeFn) {
        ::FreeLibrary(dbgHelp);
        return {};
    }

    HANDLE file = ::CreateFileW(dumpPath.c_str(), GENERIC_WRITE, 0, nullptr,
                                CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        struct MiniDumpExcInfo {
            DWORD threadId;
            EXCEPTION_POINTERS* pointers;
            BOOL clientPointers;
        } mei{::GetCurrentThreadId(), ep, FALSE};

        // MiniDumpNormal = 0x00000000
        writeFn(::GetCurrentProcess(), ::GetCurrentProcessId(), file, 0, ep ? &mei : nullptr, nullptr, nullptr);
        ::CloseHandle(file);
    }
    ::FreeLibrary(dbgHelp);
    return dumpPath.u8string().empty() ? dumpPath.string() : dumpPath.string();
}

LONG WINAPI NovaUnhandledExceptionFilter(EXCEPTION_POINTERS* ep) {
    const DWORD code = (ep && ep->ExceptionRecord) ? ep->ExceptionRecord->ExceptionCode : 0u;
    char buf[128];
    std::snprintf(buf, sizeof(buf), "Unhandled Win32 SEH Hardware Exception (0x%08lX)", static_cast<unsigned long>(code));
    const std::string dumpPath = WriteMiniDumpIfEnabled(ep);
    DiagnosticsEngine::Instance().ReportError(
        NovaError{ErrorCode::HardwareCrash, ErrorCategory::Platform, buf, __FILE__, static_cast<std::uint32_t>(__LINE__), "SEH"},
        true);
    DiagnosticsEngine::Instance().NotifyCrash(buf, dumpPath);
    return g_prevFilter ? g_prevFilter(ep) : EXCEPTION_EXECUTE_HANDLER;
}

void NovaTerminateHandler() {
    DiagnosticsEngine::Instance().ReportError(
        NovaError{ErrorCode::UnhandledException, ErrorCategory::Platform,
                  "std::terminate invoked due to uncaught C++ exception", __FILE__, static_cast<std::uint32_t>(__LINE__), "std::terminate"},
        true);
    DiagnosticsEngine::Instance().NotifyCrash("std::terminate", {});
    if (g_prevTerminate) g_prevTerminate();
    std::abort();
}
} // namespace

void Win32DebugConsoleSink::Write(const LogRecord& record) {
    std::ostringstream oss;
    oss << "[NovaUI][" << LogLevelName(record.level) << "] " << record.message << "\n";
    const std::string utf8 = oss.str();
    const std::wstring wide = Utf8ToWide(utf8);
    ::OutputDebugStringW(wide.c_str());
    std::fwrite(utf8.data(), 1, utf8.size(), stderr);
}

void Win32DebugConsoleSink::Flush() {
    std::fflush(stderr);
}

bool Win32MessageBoxAlert::ShowAlert(const NovaError& err, bool fatal) {
    std::ostringstream oss;
    oss << "NovaUI " << (fatal ? "Fatal Error" : "Exception Caught") << "\n\n"
        << "Message: " << err.message << "\n"
        << "Location: " << (err.file ? err.file : "<unknown>") << ":" << err.line << "\n"
        << "Function: " << (err.function ? err.function : "<unknown>");
    const std::wstring body  = Utf8ToWide(oss.str());
    const std::wstring title = fatal ? L"NovaUI Fatal Diagnostic" : L"NovaUI Debug Exception";
    const int res = ::MessageBoxW(nullptr, body.c_str(), title.c_str(),
                                  (fatal ? MB_ICONERROR : MB_ICONWARNING) | MB_ABORTRETRYIGNORE | MB_TOPMOST);
    if (res == IDRETRY && ::IsDebuggerPresent()) {
        __debugbreak();
        return true;
    }
    return res == IDABORT;
}

void Win32CrashGuard::Install(std::filesystem::path dumpDirectory) {
    g_dumpDir = std::move(dumpDirectory);
    g_prevFilter = ::SetUnhandledExceptionFilter(NovaUnhandledExceptionFilter);
    g_prevTerminate = std::set_terminate(NovaTerminateHandler);
}

void Win32CrashGuard::Uninstall() {
    if (g_prevFilter) {
        ::SetUnhandledExceptionFilter(g_prevFilter);
        g_prevFilter = nullptr;
    }
    if (g_prevTerminate) {
        std::set_terminate(g_prevTerminate);
        g_prevTerminate = nullptr;
    }
}

void InitializeDefaultWin32Diagnostics(const std::filesystem::path& logFilePath,
                                       const std::filesystem::path& dumpDirectory) {
    auto& diag = DiagnosticsEngine::Instance();
    const auto policy = DiagnosticsPolicy::ForProfile(ActiveBuildProfile());
    diag.Configure(policy);
    diag.ClearSinks();

    if (policy.profile == BuildProfile::Debug) {
        diag.AddSink(std::make_shared<Win32DebugConsoleSink>());
        diag.SetAlertPresenter(std::make_shared<Win32MessageBoxAlert>());
    }
    if (!logFilePath.empty()) {
        diag.AddSink(std::make_shared<RollingFileSink>(logFilePath));
    }
    if (!dumpDirectory.empty() || policy.enableCrashDump) {
        Win32CrashGuard::Install(dumpDirectory.empty() ? logFilePath.parent_path() : dumpDirectory);
    }
}

} // namespace novaui3::win32
