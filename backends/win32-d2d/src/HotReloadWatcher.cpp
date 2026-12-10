#include "NovaUI3BackendWin32/HotReloadWatcher.h"
#include <Windows.h>
#include <chrono>
#include <string>
#include <vector>

namespace novaui3::win32 {

namespace {

bool IsDeclarativeUiFile(const std::filesystem::path& p) {
    auto ext = p.extension().wstring();
    for (auto& ch : ext) ch = static_cast<wchar_t>(towlower(ch));
    return ext == L".nxml" || ext == L".nss";
}

} // namespace

HotReloadWatcher::~HotReloadWatcher() {
    Stop();
}

bool HotReloadWatcher::Start(
    const std::filesystem::path& watchDir,
    UiDispatcher& dispatcher,
    std::function<void(const std::filesystem::path&)> onUiThreadChanged) {
    Stop();
    std::error_code ec;
    if (!std::filesystem::exists(watchDir, ec)) return false;

    HANDLE dirHandle = CreateFileW(
        watchDir.c_str(),
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
        nullptr);
    if (dirHandle == INVALID_HANDLE_VALUE) return false;

    HANDLE stopEv = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!stopEv) {
        CloseHandle(dirHandle);
        return false;
    }

    m_dir = watchDir;
    m_dirHandle = dirHandle;
    m_stopEvent = stopEv;
    m_running.store(true);

    m_thread = std::thread([this, &dispatcher, cb = std::move(onUiThreadChanged)]() {
        std::vector<BYTE> buffer(16384);
        HANDLE ioEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!ioEvent) return;

        auto lastFire = std::chrono::steady_clock::now() - std::chrono::seconds(1);

        while (m_running.load()) {
            ResetEvent(ioEvent);
            OVERLAPPED ov{};
            ov.hEvent = ioEvent;
            DWORD bytesReturned = 0;

            const BOOL ok = ReadDirectoryChangesW(
                static_cast<HANDLE>(m_dirHandle),
                buffer.data(),
                static_cast<DWORD>(buffer.size()),
                TRUE,
                FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME,
                &bytesReturned,
                &ov,
                nullptr);
            if (!ok) break;

            HANDLE handles[2] = {ioEvent, static_cast<HANDLE>(m_stopEvent)};
            const DWORD wait = WaitForMultipleObjects(2, handles, FALSE, INFINITE);
            if (wait != WAIT_OBJECT_0 || !m_running.load()) {
                CancelIo(static_cast<HANDLE>(m_dirHandle));
                break;
            }

            if (!GetOverlappedResult(static_cast<HANDLE>(m_dirHandle), &ov, &bytesReturned, FALSE) || bytesReturned == 0) {
                continue;
            }

            const auto* fni = reinterpret_cast<const FILE_NOTIFY_INFORMATION*>(buffer.data());
            while (fni) {
                const std::wstring relName(fni->FileName, fni->FileNameLength / sizeof(wchar_t));
                const std::filesystem::path fullPath = m_dir / relName;
                if (IsDeclarativeUiFile(fullPath)) {
                    const auto now = std::chrono::steady_clock::now();
                    if (now - lastFire > std::chrono::milliseconds(120)) {
                        lastFire = now;
                        dispatcher.Post([cb, fullPath]() {
                            if (cb) cb(fullPath);
                        });
                    }
                }
                if (fni->NextEntryOffset == 0) break;
                fni = reinterpret_cast<const FILE_NOTIFY_INFORMATION*>(
                    reinterpret_cast<const BYTE*>(fni) + fni->NextEntryOffset);
            }
        }

        CloseHandle(ioEvent);
    });

    return true;
}

void HotReloadWatcher::Stop() {
    if (!m_running.exchange(false)) return;
    if (m_stopEvent) SetEvent(static_cast<HANDLE>(m_stopEvent));
    if (m_thread.joinable()) m_thread.join();
    if (m_dirHandle) {
        CloseHandle(static_cast<HANDLE>(m_dirHandle));
        m_dirHandle = nullptr;
    }
    if (m_stopEvent) {
        CloseHandle(static_cast<HANDLE>(m_stopEvent));
        m_stopEvent = nullptr;
    }
}

} // namespace novaui3::win32
