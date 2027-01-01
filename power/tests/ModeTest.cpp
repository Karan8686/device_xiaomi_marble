// SPDX-License-Identifier: Apache-2.0
#include <cassert>
#include <set>

#include "../Mode.cpp"

using namespace aidl::android::hardware::power;
using namespace aidl::android::hardware::power::impl;

static int result = 1;
static int ceilings;
static std::set<int> live;
static int releases;

int interaction_with_handle(int previous, int duration, int count, int* resources) {
    assert(previous == 0 && duration > 0 && duration <= 350 && count == 2);
    assert(resources[0] == 0x40800000 && resources[1] <= 1651);
    if (result > 0) assert(live.insert(result).second);
    return result;
}
void release_request(int handle) {
    assert(live.erase(handle) == 1);
    ++releases;
}
void power_enforce_node_ceilings() { ++ceilings; }

int main() {
    bool supported = false;
    for (auto mode : {Mode::APP_START, Mode::SYSTEM_UI, Mode::FLING, Mode::UI_ANIMATION}) {
        assert(isDeviceSpecificModeSupported(mode, &supported) && !supported);
        assert(!setDeviceSpecificMode(mode, true));
    }
    for (auto mode : {Mode::LAUNCH, Mode::CPU_BENCHMARK, Mode::GPU_BENCHMARK}) {
        assert(!isDeviceSpecificModeSupported(mode, &supported));
        assert(!setDeviceSpecificMode(mode, true));
    }
    assert(live.empty());
    assert(ceilings == 0);
    auto& fling = *findHint(Mode::FLING);
    for (int error : {0, -1}) {
        result = error;
        assert(!updateLock(fling, true, 0));
        assert(fling.handle == 0);
    }
    result = 1;
    assert(updateLock(fling, true, 0));
    assert(updateLock(fling, true, 100));
    assert(fling.deadline == 120);
    // The vendor has expired 1 and assigned that number to a different owner.
    assert(updateLock(fling, false, 120));
    assert(live.count(1) == 1 && releases == 0);
    result = 2;
    assert(updateLock(fling, true, 121));
    result = 3;
    auto& launch = *findHint(Mode::APP_START);
    assert(updateLock(launch, true, 125));
    assert(updateLock(fling, false, 130));
    assert(updateLock(fling, false, 131));
    assert(live.count(3) == 1 && releases == 1);
    assert(updateLock(launch, false, 140));
    assert(live.size() == 1 && live.count(1) == 1);
}
