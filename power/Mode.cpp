// SPDX-License-Identifier: Apache-2.0

#include <aidl/android/hardware/power/Mode.h>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <utils.h>

extern "C" void power_enforce_node_ceilings(void);

namespace aidl::android::hardware::power::impl {
namespace {

// Experimental onset windows. The caller owns scene generations and must
// supply a monotonic time in ms. Never use a timed-out vendor handle again.
struct Hint {
    Mode mode;
    int minMHz;
    int durationMs;
    int handle = 0;
    int64_t deadline = 0;
};

Hint hints[] = {
    {Mode::APP_START, 1651, 350},
    {Mode::UI_ANIMATION, 1324, 150},
    {Mode::SYSTEM_UI, 1440, 180},
    {Mode::FLING, 1209, 120},
};

Hint* findHint(Mode mode) {
    for (auto& hint : hints) {
        if (hint.mode == mode) return &hint;
    }
    return nullptr;
}

// QTI setMode is one-way. Symbol availability alone cannot guarantee a
// substitute after failed acquisition or bound a delayed enable. Keep the
// standalone lock experiment out of the service until both are resolved.
bool eligible(const Hint&) {
    return false;
}

[[maybe_unused]] bool updateLock(Hint& hint, bool enabled, int64_t nowMs) {
    if (nowMs >= hint.deadline) hint.handle = 0;
    if (!enabled) {
        if (hint.handle > 0) release_request(hint.handle);
        hint.handle = 0;
        return true;
    }
    if (hint.handle > 0) return true;
    constexpr int kBigCoreMinFreq = 0x40800000;
    int resources[] = {kBigCoreMinFreq, hint.minMHz};
    const int handle = interaction_with_handle(0, hint.durationMs, 2, resources);
    if (handle <= 0) return false;
    hint.handle = handle;
    hint.deadline = nowMs + hint.durationMs;
    return true;
}

}  // namespace

bool isDeviceSpecificModeSupported(Mode mode, bool* supported) {
    const auto* hint = findHint(mode);
    if (!hint) return false;
    *supported = eligible(*hint);
    return true;
}

bool setDeviceSpecificMode(Mode mode, bool enabled) {
    auto* hint = findHint(mode);
    if (!hint || !eligible(*hint)) return false;
    static std::mutex mutex;
    bool handled;
    {
        std::lock_guard<std::mutex> guard(mutex);
        const auto now = std::chrono::steady_clock::now().time_since_epoch();
        handled = updateLock(*hint, enabled,
                             std::chrono::duration_cast<std::chrono::milliseconds>(now).count());
    }
    if (handled) power_enforce_node_ceilings();
    return handled;
}

}  // namespace aidl::android::hardware::power::impl
