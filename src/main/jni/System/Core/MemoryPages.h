#pragma once

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/mman.h>
#include <unistd.h>

typedef struct NpcPageSpan {
    uintptr_t start;
    size_t length;
} NpcPageSpan;

static inline int npc_page_span(uintptr_t address, size_t length, size_t page_size, NpcPageSpan* span) {
    if (!span || !address || !length || !page_size || (page_size & (page_size - 1)) ||
        length - 1 > UINTPTR_MAX - address) return 0;
    const uintptr_t mask = (uintptr_t)page_size - 1;
    const uintptr_t first = address & ~mask;
    const uintptr_t last = (address + length - 1) & ~mask;
    if (last > UINTPTR_MAX - page_size || last - first > SIZE_MAX - page_size) return 0;
    span->start = first;
    span->length = (size_t)(last - first) + page_size;
    return 1;
}

static inline size_t npc_runtime_page_size(void) {
    const long value = sysconf(_SC_PAGESIZE);
    return value > 0 && !((size_t)value & ((size_t)value - 1)) ? (size_t)value : 0;
}

static inline int npc_protect_memory(void* address, size_t length, int protection) {
    NpcPageSpan span;
    if (!npc_page_span((uintptr_t)address, length, npc_runtime_page_size(), &span)) {
        errno = EINVAL;
        return -1;
    }
    return mprotect((void*)span.start, span.length, protection);
}
