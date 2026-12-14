#include "../src/main/jni/System/Core/FrameCache.h"
#include <cassert>
#include <cstdio>

struct Patch {
    bool valid = false, fail = false;
    std::uintptr_t address = 0x1000;
    std::size_t size = 8;
    int modifies = 0, restores = 0;
    bool isValid() const { return valid; }
    auto get_TargetAddress() const { return address; }
    auto get_PatchSize() const { return size; }
    bool Modify() { ++modifies; return !fail; }
    bool Restore() { ++restores; return !fail; }
};

int main() {
    npc_perf::PatchSwitch state;
    Patch patch;
    assert(!state.Update(patch, true) && patch.modifies == 0);
    patch.valid = true;
    for (int i=0; i<100000; ++i) assert(state.Update(patch, false));
    assert(patch.modifies == 0 && patch.restores == 0);
    for (int i=0; i<100000; ++i) assert(state.Update(patch, true));
    assert(patch.modifies == 1 && patch.restores == 0);
    for (int i=0; i<100000; ++i) assert(state.Update(patch, false));
    assert(patch.modifies == 1 && patch.restores == 1);
    patch.fail = true;
    assert(!state.Update(patch, true));
    patch.fail = false;
    assert(state.Update(patch, true) && patch.modifies == 3);
    patch.fail = true;
    assert(!state.Update(patch, false));
    patch.fail = false;
    assert(state.Update(patch, false) && patch.restores == 3);
    assert(state.Update(patch, true) && patch.modifies == 4);
    patch.address = 0x2000;
    assert(state.Update(patch, true) && patch.modifies == 5);
    patch.size = 12;
    assert(state.Update(patch, true) && patch.modifies == 6);
    patch.valid = false;
    assert(!state.Update(patch, false) && patch.restores == 3);
    patch.valid = true;
    assert(state.Update(patch, false) && patch.restores == 4);
    std::puts("Patch switch: 300000 unchanged frames without writes, single transitions, late creation, changed targets/sizes, failed write/restore retries passed");
}
