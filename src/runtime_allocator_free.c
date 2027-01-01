/* Supplied libc Thumb 0x55fad, ending before the wrapper at 0x56744.
 * Callers own synchronization and provide finite, readable chunk/bin/heap
 * graphs. The public free entry and allocator initialization are separate.
 */
#include "runtime_allocator_internal.h"

typedef runtime_allocator_word word;
extern volatile word runtime_allocator_page_size;
extern volatile word runtime_allocator_heap_hint;
extern int __libc_enable_secure;
extern word runtime_unsigned_divide(word, word);
extern void runtime_allocator_release_mapped(void *);
extern int runtime_allocator_trim(word, volatile word *, volatile word *);
extern void *memset(void *, int, word);
extern int munmap(void *, word);
extern int madvise(void *, word, int);
extern void *mmap(void *, word, int, int, int, word);

/* These stock BSS words are shared with the remaining allocator bodies.
 * The word at 0xf26d0 accounts heap bytes, not a number of arenas.
 */
volatile word runtime_allocator_trim_threshold;
volatile word runtime_allocator_top_padding;
volatile word runtime_allocator_heap_bytes;
volatile word runtime_allocator_perturb_byte;

static word load(word address, unsigned offset) {
    return *(const volatile word *)(address + offset);
}
static void store(word address, unsigned offset, word value) {
    *(volatile word *)(address + offset) = value;
}
static void report(const char *message, word chunk) {
    runtime_allocator_error(runtime_allocator_check_action, message,
                            (void *)(chunk + 8U));
}

/* The error callback can return: the caller then continues its coalescing.
 * Corrupt next-size links instead reach a nonreturning assertion boundary.
 */
static void unlink_chunk(word chunk, unsigned site) {
    word forward = load(chunk, 8), backward = load(chunk, 12);
    if (load(forward, 12) != chunk || load(backward, 8) != chunk) {
        runtime_allocator_error(runtime_allocator_check_action,
                                "corrupted double-linked list", (void *)chunk);
        return;
    }
    word header = load(chunk, 4);
    store(forward, 12, backward);
    store(backward, 8, forward);
    if (header < 0x200U || load(chunk, 16) == 0) return;
    word line = site == 0 ? 0x1354U : site == 1 ? 0x135dU : 0x369U;
    const char *file = site == 2 ? "arena.c" : "malloc.c";
    const char *function = site == 2 ? "heap_trim" : "_int_free";
    if (load(load(chunk, 16), 20) != chunk) {
        runtime_allocator_assert(site == 1 ?
            "nextchunk->fd_nextsize->bk_nextsize == nextchunk" :
            "p->fd_nextsize->bk_nextsize == p", file, line, function);
    }
    if (load(load(chunk, 20), 16) != chunk) {
        runtime_allocator_assert(site == 1 ?
            "nextchunk->bk_nextsize->fd_nextsize == nextchunk" :
            "p->bk_nextsize->fd_nextsize == p", file, line, function);
    }
    if (load(forward, 16) == 0) {
        word next = load(chunk, 16);
        if (next == chunk) {
            store(forward, 20, forward);
            store(forward, 16, forward);
        } else {
            store(forward, 16, next);
            word previous = load(chunk, 20);
            next = load(chunk, 16);
            store(forward, 20, previous);
            store(next, 20, forward);
            previous = load(chunk, 20);
            store(previous, 16, forward);
        }
    } else {
        word next = load(chunk, 16), previous = load(chunk, 20);
        store(next, 20, previous);
        previous = load(chunk, 20);
        store(previous, 16, next);
    }
}

static void trim_nonmain(word arena) {
    word heap = load(arena, 0x30) & 0xfff00000U;
    if (load(heap, 0) != arena) {
        runtime_allocator_assert("heap->ar_ptr == av", "malloc.c", 0x13a7,
                                 "_int_free");
    }
    word owner = load(heap, 0), top = load(owner, 0x30);
    word padding = runtime_allocator_top_padding;
    word page = runtime_allocator_page_size;
    while (top == heap + 16U) {
        word previous_heap = load(heap, 4);
        word fence = previous_heap + load(previous_heap, 8) - 8U;
        if (load(fence, 4) != 1U) {
            runtime_allocator_assert("p->size == (0|0x1)", "arena.c", 0x35a,
                                     "heap_trim");
        }
        word candidate = fence - load(fence, 0);
        word header = load(candidate, 4);
        word size = (header & ~7U) + 8U;
        if ((header & ~7U) + 7U > 0x1eU) {
            runtime_allocator_assert("new_size>0 && new_size<(long)(2*(unsigned long)((((__builtin_offsetof (struct malloc_chunk, fd_nextsize))+((2 * (sizeof(size_t))) - 1)) & ~((2 * (sizeof(size_t))) - 1))))",
                                     "arena.c", 0x35d, "heap_trim");
        }
        if (!(header & 1U)) size += load(candidate, 0);
        if (size - 1U > 0xffffeU) {
            runtime_allocator_assert("new_size>0 && new_size<(2 * (512 * 1024))",
                                     "arena.c", 0x360, "heap_trim");
        }
        if (0x100000U - load(previous_heap, 8) + size < padding + page + 16U)
            break;
        word removed = load(heap, 8);
        store(owner, 0x444, load(owner, 0x444) - removed);
        word hint = runtime_allocator_heap_hint;
        word heap_bytes = runtime_allocator_heap_bytes;
        runtime_allocator_heap_bytes = heap_bytes - removed;
        if (hint == heap + 0x100000U) runtime_allocator_heap_hint = 0;
        (void)munmap((void *)heap, 0x100000U);
        if (!(load(candidate, 4) & 1U)) {
            candidate -= load(candidate, 0);
            unlink_chunk(candidate, 2);
        }
        if ((candidate + size) & (page - 1U)) {
            runtime_allocator_assert("((unsigned long)((char*)p + new_size) & (pagesz-1)) == 0",
                                     "arena.c", 0x36b, "heap_trim");
        }
        if (candidate + size != previous_heap + load(previous_heap, 8)) {
            runtime_allocator_assert("((char*)p + new_size) == ((char*)heap + heap->size)",
                                     "arena.c", 0x36c, "heap_trim");
        }
        store(owner, 0x30, candidate);
        store(candidate, 4, size | 1U);
        heap = previous_heap;
        top = candidate;
    }
    word size = load(top, 4) & ~7U;
    word extra = (runtime_unsigned_divide(page - 17U - padding + size, page) - 1U) * page;
    if ((int)extra < (int)page) return;
    word remaining = load(heap, 8) - extra;
    if ((int)remaining <= 15) return;
    if (__libc_enable_secure == 0) {
        (void)madvise((void *)(heap + remaining), extra, 4);
    } else {
        if (mmap((void *)(heap + remaining), extra, 0, 0x32, -1, 0) == (void *)~0U)
            return;
        store(heap, 12, remaining);
    }
    store(heap, 8, remaining);
    store(owner, 0x444, load(owner, 0x444) - extra);
    word heap_bytes = runtime_allocator_heap_bytes;
    store(top, 4, (size - extra) | 1U);
    runtime_allocator_heap_bytes = heap_bytes - extra;
}

void runtime_allocator_free_core(struct runtime_allocator_arena *arena, void *pointer) {
    word address = (word)arena, chunk = (word)pointer;
    word header = load(chunk, 4), size = header & ~7U;
    if (chunk > 0U - size || (chunk & 7U)) {
        report("free(): invalid pointer", chunk);
        return;
    }
    if (size <= 15U) {
        report("free(): invalid size", chunk);
        return;
    }
    if (size <= runtime_allocator_max_fast) {
        word next_header = load(chunk + size, 4);
        if (next_header <= 8U || (next_header & ~7U) >= load(address, 0x444)) {
            report("free(): invalid next size (fast)", chunk);
            return;
        }
        word perturb = runtime_allocator_perturb_byte;
        if (perturb) (void)memset((void *)(chunk + 8U), perturb & 255U, size - 8U);
        unsigned offset = (size >> 3) * 4U;
        word flags = load(address, 4), first = load(address, offset);
        store(address, 4, flags & ~1U);
        if (first == chunk) {
            report("double free or corruption (fasttop)", chunk);
            return;
        }
        store(chunk, 8, first);
        store(address, offset, chunk);
        return;
    }
    if (header & 2U) {
        runtime_allocator_release_mapped(pointer);
        return;
    }
    word top = load(address, 0x30);
    if (top == chunk) {
        report("double free or corruption (top)", chunk);
        return;
    }
    word next = chunk + size;
    if (!(load(address, 4) & 2U) && next >= top + (load(top, 4) & ~7U)) {
        report("double free or corruption (out)", chunk);
        return;
    }
    word next_header = load(next, 4);
    if (!(next_header & 1U)) {
        report("double free or corruption (!prev)", chunk);
        return;
    }
    word next_size = next_header & ~7U;
    if (next_header <= 8U || next_size >= load(address, 0x444)) {
        report("free(): invalid next size (normal)", chunk);
        return;
    }
    word perturb = runtime_allocator_perturb_byte;
    if (perturb) {
        (void)memset((void *)(chunk + 8U), perturb & 255U, size - 8U);
        header = load(chunk, 4);
    }
    if (!(header & 1U)) {
        word previous = load(chunk, 0);
        chunk -= previous;
        size += previous;
        unlink_chunk(chunk, 0);
    }
    if (next == load(address, 0x30)) {
        size += next_size;
        store(chunk, 4, size | 1U);
        store(address, 0x30, chunk);
    } else {
        if (!(load(next + next_size, 4) & 1U)) {
            unlink_chunk(next, 1);
            size += next_size;
        } else {
            store(next, 4, load(next, 4) & ~1U);
        }
        word unsorted = address + 0x30U, first = load(unsorted, 8);
        if (load(first, 12) != unsorted) {
            report("free(): corrupted unsorted chunks", chunk);
            return;
        }
        store(chunk, 8, first);
        store(chunk, 12, unsorted);
        if (size >= 0x200U) { store(chunk, 16, 0); store(chunk, 20, 0); }
        store(unsorted, 8, chunk);
        store(first, 12, chunk);
        store(chunk, 4, size | 1U);
        store(chunk + size, 0, size);
    }
    if (size < 0x10000U) return;
    if (!(load(address, 4) & 1U)) runtime_allocator_consolidate(arena);
    if (arena == &runtime_allocator_main_arena) {
        top = load(address, 0x30);
        if ((load(top, 4) & ~7U) >= runtime_allocator_trim_threshold)
            (void)runtime_allocator_trim(runtime_allocator_top_padding,
                    &arena->top, &arena->system_bytes);
    } else {
        trim_nonmain(address);
    }
}
