// SPDX-License-Identifier: Apache-2.0

#include <aidl/android/hardware/power/Mode.h>
#include <mutex>
#include <utils.h>

extern "C" void power_enforce_node_ceilings(void);

namespace aidl::android::hardware::power::impl {
namespace {

// Qualcomm perf resource for a CPU minimum frequency request in MHz.
// These are short starting values for testing on SM7475.
constexpr int kCpuMinFreq = 0x40800000;
struct Hint {
    Mode mode;
    int minMHz;
    int durationMs;
    int handle = 0;
};

std::mutex lock;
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

}  // namespace

bool isDeviceSpecificModeSupported(Mode mode, bool* supported) {
    if (!findHint(mode)) return false;
    *supported = true;
    return true;
}

bool setDeviceSpecificMode(Mode mode, bool enabled) {
    auto* hint = findHint(mode);
    if (!hint) return false;

    {
        std::lock_guard<std::mutex> guard(lock);
        // Each mode owns its lock. The vendor timeout also bounds a missed disable.
        if (hint->handle > 0) {
            release_request(hint->handle);
            hint->handle = 0;
        }
        if (enabled) {
            int resources[] = {kCpuMinFreq, hint->minMHz};
            const int handle = interaction_with_handle(0, hint->durationMs, 2, resources);
            if (handle > 0) hint->handle = handle;
        }
    }
    // QTI returns early for extension modes, before its usual ceiling check.
    power_enforce_node_ceilings();
    return true;
}

}  // namespace aidl::android::hardware::power::impl
