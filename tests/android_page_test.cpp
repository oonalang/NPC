#include "System/Core/MemoryPages.h"
#include "Substrate/And64InlineHook.hpp"
#include "SDK/Xhook/xh_util.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

extern "C" long __real_sysconf(int);
static uintptr_t protectedStart = 0;
static size_t protectedLength = 0;
extern "C" long __wrap_sysconf(int name) {
    if (name == _SC_PAGESIZE) return std::strtol(std::getenv("NPC_TEST_PAGE_SIZE"), nullptr, 10);
    return __real_sysconf(name);
}
extern "C" int __wrap_mprotect(void* pointer, size_t length, int) {
    protectedStart = reinterpret_cast<uintptr_t>(pointer);
    protectedLength = length;
    const auto page = static_cast<size_t>(__wrap_sysconf(_SC_PAGESIZE));
    if (protectedStart % page || length == 0 || length % page) { errno = EINVAL; return -1; }
    if (std::strcmp(std::getenv("NPC_TEST_DENY_PROTECT"), "1") == 0) { errno = EACCES; return -1; }
    return 0;
}
extern "C" int __android_log_print(int, const char*, const char*, ...) { return 0; }
extern "C" { int xh_log_priority = 6; }

int main() {
    const bool poolDenied = std::strcmp(std::getenv("NPC_TEST_DENY_PROTECT"), "1") == 0;
    const size_t page = npc_runtime_page_size();
    NpcPageSpan span{};
    for (size_t size : {size_t{4096}, size_t{16384}}) {
        assert(npc_page_span(0x10003, 4, size, &span));
        assert(span.start == 0x10000 && span.length == size);
        assert(npc_page_span(0x10000 + size - 2, 8, size, &span));
        assert(span.start == 0x10000 && span.length == size * 2);
        assert(npc_page_span(0x10000, size, size, &span) && span.length == size);
    }
    assert(!npc_page_span(0, 1, page, &span));
    assert(!npc_page_span(1, 0, page, &span));
    assert(!npc_page_span(1, 4, 12288, &span));
    assert(!npc_page_span(UINTPTR_MAX - 2, 4, page, &span));
    alignas(8) uint32_t instructions[8];
    for (auto& instruction : instructions) instruction = 0xd503201f;
    void* backup = reinterpret_cast<void*>(1);
    A64HookFunction(nullptr, instructions + 6, &backup);
    assert(backup == nullptr);
    assert(A64HookFunctionV(nullptr, instructions + 6, nullptr, 0) == nullptr);
    A64HookFunction(instructions, instructions + 6, &backup);
    assert((backup == nullptr) == poolDenied);
    assert((instructions[0] == 0xd503201f) == poolDenied);
    if (!poolDenied) {
        setenv("NPC_TEST_DENY_PROTECT", "1", 1);
        alignas(8) uint32_t deniedTarget[8];
        for (auto& instruction : deniedTarget) instruction = 0xd503201f;
        A64HookFunction(deniedTarget, deniedTarget + 6, &backup);
        assert(backup == nullptr && deniedTarget[0] == 0xd503201f);
    }
    setenv("NPC_TEST_DENY_PROTECT", "0", 1);
    assert(xh_util_set_addr_protect(0x10003, PROT_READ | PROT_WRITE) == 0);
    assert(protectedStart == 0x10000 && protectedLength == page);
    assert(xh_util_set_addr_protect(0x10000 + page - 4, PROT_READ) == 0);
    assert(protectedStart == 0x10000 && protectedLength == page * 2);
    setenv("NPC_TEST_DENY_PROTECT", "1", 1);
    assert(xh_util_set_addr_protect(0x10003, PROT_READ) == EACCES);
    assert(xh_util_set_addr_protect(0, PROT_READ) == EINVAL);
    std::printf("Native page paths: %zu-byte pages, crossing spans, PLT protection, null targets and %s trampoline pool passed\n",
        page, poolDenied ? "denied" : "executable");
}
