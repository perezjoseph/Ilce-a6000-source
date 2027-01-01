/* Supplied libc Thumb 0x55209: complete arena initialization/consolidation.
 * Callers own synchronization. Diagnostic/abort rendering is an explicit
 * adapter. All traversed chunk/list storage must be valid and finite.
 */
#include "runtime_allocator_internal.h"

struct runtime_allocator_arena runtime_allocator_main_arena;
volatile runtime_allocator_word runtime_allocator_max_fast;

static runtime_allocator_word load(runtime_allocator_word address, unsigned offset) {
    return *(const volatile runtime_allocator_word *)(address + offset);
}

static void store(runtime_allocator_word address, unsigned offset, runtime_allocator_word value) {
    *(volatile runtime_allocator_word *)(address + offset) = value;
}

/* Both unlink sites use the same mutations, with distinct assertion text/line.
 * On a returning corruption report the supplied helper skips the unlink and
 * continues consolidation. Preserve that branch rather than repairing links.
 */
static void unlink_chunk(runtime_allocator_word chunk, int following) {
    runtime_allocator_word forward = load(chunk, 8);
    runtime_allocator_word backward = load(chunk, 12);
    if (load(forward, 12) != chunk || load(backward, 8) != chunk) {
        runtime_allocator_error(runtime_allocator_check_action,
                                "corrupted double-linked list", (void *)chunk);
        return;
    }
    runtime_allocator_word header = load(chunk, 4);
    store(forward, 12, backward);
    store(backward, 8, forward);
    if (header < 0x200U || load(chunk, 16) == 0) return;

    runtime_allocator_word line = following ? 0x1421U : 0x1419U;
    if (load(load(chunk, 16), 20) != chunk) {
        runtime_allocator_assert(following ?
            "nextchunk->fd_nextsize->bk_nextsize == nextchunk" :
            "p->fd_nextsize->bk_nextsize == p", "malloc.c", line, "malloc_consolidate");
    }
    if (load(load(chunk, 20), 16) != chunk) {
        runtime_allocator_assert(following ?
            "nextchunk->bk_nextsize->fd_nextsize == nextchunk" :
            "p->bk_nextsize->fd_nextsize == p", "malloc.c", line, "malloc_consolidate");
    }

    if (load(forward, 16) == 0) {
        runtime_allocator_word next_size = load(chunk, 16);
        if (next_size == chunk) {
            store(forward, 20, forward);
            store(forward, 16, forward);
        } else {
            store(forward, 16, next_size);
            runtime_allocator_word previous_size = load(chunk, 20);
            next_size = load(chunk, 16);
            store(forward, 20, previous_size);
            store(next_size, 20, forward);
            previous_size = load(chunk, 20);
            store(previous_size, 16, forward);
        }
    } else {
        runtime_allocator_word next_size = load(chunk, 16);
        runtime_allocator_word previous_size = load(chunk, 20);
        store(next_size, 20, previous_size);
        previous_size = load(chunk, 20);
        store(previous_size, 16, next_size);
    }
}

void runtime_allocator_consolidate(struct runtime_allocator_arena *arena) {
    runtime_allocator_word address = (runtime_allocator_word)arena;
    runtime_allocator_word unsorted = address + 0x30U;
    if (runtime_allocator_max_fast == 0) {
        for (unsigned index = 0; index < 127; ++index) {
            runtime_allocator_word bin = unsorted + index * 8U;
            store(bin, 12, bin);
            store(bin, 8, bin);
        }
        runtime_allocator_word flags = load(address, 4);
        if (arena == &runtime_allocator_main_arena) runtime_allocator_max_fast = 0x40;
        else flags |= 2U;
        store(address, 4, flags | 1U);
        store(address, 0x30, unsorted);
        return;
    }

    store(address, 4, load(address, 4) | 1U);
    for (unsigned index = 0; index < 10; ++index) {
        unsigned offset = 8U + index * 4U;
        runtime_allocator_word chunk = load(address, offset);
        if (chunk == 0) continue;
        store(address, offset, 0);
        do {
            runtime_allocator_word next_fast = load(chunk, 8);
            runtime_allocator_word header = load(chunk, 4);
            runtime_allocator_word size = header & ~5U;
            runtime_allocator_word next = chunk + size;
            runtime_allocator_word next_size = load(next, 4) & ~7U;
            if (!(header & 1U)) {
                runtime_allocator_word previous_size = load(chunk, 0);
                chunk -= previous_size;
                size += previous_size;
                unlink_chunk(chunk, 0);
            }
            if (load(address, 0x30) == next) {
                store(chunk, 4, (size + next_size) | 1U);
                store(address, 0x30, chunk);
            } else {
                if (!(load(next + next_size, 4) & 1U)) {
                    size += next_size;
                    unlink_chunk(next, 1);
                } else {
                    store(next, 4, load(next, 4) & ~1U);
                }
                runtime_allocator_word first = load(unsorted, 8);
                store(unsorted, 8, chunk);
                store(first, 12, chunk);
                if (size >= 0x200U) {
                    store(chunk, 16, 0);
                    store(chunk, 20, 0);
                }
                store(chunk, 12, unsorted);
                store(chunk, 4, size | 1U);
                store(chunk, 8, first);
                store(chunk + size, 0, size);
            }
            chunk = next_fast;
        } while (chunk != 0);
    }
}
