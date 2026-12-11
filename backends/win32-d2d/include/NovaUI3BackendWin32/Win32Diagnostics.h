#pragma once

#include <filesystem>
#include "NovaUI3/Diagnostics.h"

namespace novaui3::win32 {

// Writes formatted UTF-16 logs to Visual Studio OutputDebugStringW & stderr
class Win32DebugConsoleSink final : public ILogSink {
public:
    void Write(const LogRecord& record) override;
    void Flush() override;
};

// Shows a native Win32 MessageBoxW in Debug profile (never invoked in Release/Production)
class Win32MessageBoxAlert final : public IAlertPresenter {
public:
    bool ShowAlert(const NovaError& err, bool fatal) override;
};

// Installs Win32 SEH UnhandledExceptionFilter + std::set_terminate
// Automatically flushes logs and writes a MiniDump (.dmp) when policy.enableCrashDump is true.
class Win32CrashGuard {
public:
    static void Install(std::filesystem::path dumpDirectory);
    static void Uninstall();
};

// One-call bootstrap for Win32 desktop apps according to active NOVAUI_BUILD_PROFILE
void InitializeDefaultWin32Diagnostics(const std::filesystem::path& logFilePath,
                                       const std::filesystem::path& dumpDirectory = {});

} // namespace novaui3::win32
