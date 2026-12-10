#pragma once

#include <atomic>
#include <filesystem>
#include <functional>
#include <thread>
#include "NovaUI3/Reactive.h"

namespace novaui3::win32 {

// ============================================================================
// HotReloadWatcher: Watches a directory for .nxml / .nss edits on a background
// thread (ReadDirectoryChangesW) and marshals debounced reload callbacks onto
// the UI thread via UiDispatcher!
// ============================================================================
class HotReloadWatcher {
public:
    HotReloadWatcher() = default;
    ~HotReloadWatcher();

    HotReloadWatcher(const HotReloadWatcher&) = delete;
    HotReloadWatcher& operator=(const HotReloadWatcher&) = delete;

    bool Start(
        const std::filesystem::path& watchDir,
        UiDispatcher& dispatcher,
        std::function<void(const std::filesystem::path&)> onUiThreadChanged);

    void Stop();
    [[nodiscard]] bool IsRunning() const noexcept { return m_running.load(); }

private:
    std::filesystem::path m_dir;
    std::atomic<bool> m_running{false};
    void* m_dirHandle{nullptr};
    void* m_stopEvent{nullptr};
    std::thread m_thread;
};

} // namespace novaui3::win32
