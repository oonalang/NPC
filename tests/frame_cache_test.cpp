#include "../src/main/jni/System/Core/FrameCache.h"

#include <cassert>
#include <cstdio>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>

int main() {
    npc_perf::FrameValue<int*> camera;
    int first = 1, second = 2, calls = 0;
    int* current = &first;
    auto load = [&] { ++calls; return current; };
    assert(camera.Get(load) == &first);
    {
        npc_perf::FrameScope scope(camera);
        for (int i = 0; i < 10000; ++i) assert(camera.Get(load) == &first);
        current = &second;
        { npc_perf::FrameScope nested(camera); assert(camera.Get(load) == &first); }
        assert(calls == 2);
    }
    { npc_perf::FrameScope scope(camera); assert(camera.Get(load) == &second); }
    current = nullptr;
    { npc_perf::FrameScope scope(camera); assert(camera.Get(load) == nullptr); assert(camera.Get(load) == nullptr); }
    assert(calls == 4);
    assert(camera.Get(load) == nullptr && calls == 5);

    const auto pageSize = static_cast<std::uintptr_t>(sysconf(_SC_PAGESIZE));
    auto* memory = static_cast<char*>(mmap(nullptr, pageSize * 2, PROT_READ | PROT_WRITE,
                                         MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
    assert(memory != MAP_FAILED);
    int probes = 0;
    const int descriptor = open("/dev/random", O_WRONLY | O_CLOEXEC);
    assert(descriptor >= 0);
    auto probe = [&](const void* pointer) {
        ++probes;
        return write(descriptor, pointer, 4) == 4;
    };
    npc_perf::ReadablePages pages;
    {
        npc_perf::FrameScope scope(pages);
        for (int i = 0; i < 10000; ++i)
            assert(pages.Contains(memory + i % (pageSize - 4), pageSize, probe));
        assert(probes == 1);
        { npc_perf::FrameScope nested(pages); assert(pages.Contains(memory, pageSize, probe)); }
        assert(probes == 1);
        assert(pages.Contains(memory + pageSize - 2, pageSize, probe));
        assert(probes == 2);
        assert(!pages.Contains(nullptr, pageSize, probe));
        assert(!pages.Contains(reinterpret_cast<void*>(UINTPTR_MAX), pageSize, probe));
    }
    assert(mprotect(memory, pageSize, PROT_NONE) == 0);
    { npc_perf::FrameScope scope(pages); assert(!pages.Contains(memory, pageSize, probe)); }
    assert(mprotect(memory, pageSize, PROT_READ) == 0);
    { npc_perf::FrameScope scope(pages); assert(pages.Contains(memory, pageSize, probe)); }
    assert(munmap(memory, pageSize * 2) == 0);
    { npc_perf::FrameScope scope(pages); assert(!pages.Contains(memory, pageSize, probe)); }
    const int before = probes;
    assert(!pages.Contains(memory, pageSize, probe));
    assert(!pages.Contains(memory, pageSize, probe));
    assert(probes == before + 2);
    close(descriptor);
    std::puts("Frame caches: 10000 reads -> 1 probe; camera refreshed on every frame; unmapped/protected pages rejected");
}
