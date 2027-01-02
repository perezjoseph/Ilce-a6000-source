/* Supplied ARM libc: heap mapping helper 0x55675, getpagesize 0x966d1.
 * Mapping syscalls use the independent runtime_vm.S implementation. The
 * loader page-size word represents _rtld_global_ro+0x10; filling it remains a
 * loader initialization prerequisite. It is distinct from the allocator's
 * cached runtime_allocator_page_size used by mapped-chunk release.
 */
typedef unsigned int heap_word;

volatile heap_word runtime_allocator_loader_page_size;
volatile heap_word runtime_allocator_heap_hint;

__attribute__((noinline)) int __getpagesize(void) {
    heap_word size = runtime_allocator_loader_page_size;
    return (int)(size ? size : 4096U);
}
extern int getpagesize(void) __attribute__((weak, alias("__getpagesize")));

extern void *mmap(void *address, heap_word length, int protection, int flags,
                  int descriptor, heap_word offset);
extern int munmap(void *address, heap_word length);
extern int mprotect(void *address, heap_word length, int protection);

void *runtime_allocator_create_heap(heap_word size, heap_word padding) {
    heap_word requested = size + padding;
    heap_word page_size = (heap_word)getpagesize();
    if (requested < 0x8000U) {
        requested = 0x8000U;
    } else if (requested > 0x100000U) {
        if (size > 0x100000U) return (void *)0;
        requested = 0x100000U;
    }

    heap_word address = runtime_allocator_heap_hint;
    if (address != 0) {
        address = (heap_word)mmap((void *)address, 0x100000U, 0, 0x4022, -1, 0);
        runtime_allocator_heap_hint = 0;
        if (address != ~0U) {
            if ((address & 0xfffffU) == 0) goto protect;
            (void)munmap((void *)address, 0x100000U);
        }
    }

    address = (heap_word)mmap((void *)0, 0x200000U, 0, 0x4022, -1, 0);
    if (address != ~0U) {
        heap_word aligned = (address + 0xfffffU) & ~0xfffffU;
        heap_word prefix = aligned - address;
        if (prefix == 0) {
            runtime_allocator_heap_hint = aligned + 0x100000U;
        } else {
            (void)munmap((void *)address, prefix);
        }
        (void)munmap((void *)(aligned + 0x100000U), 0x100000U - prefix);
        address = aligned;
    } else {
        address = (heap_word)mmap((void *)0, 0x100000U, 0, 0x4022, -1, 0);
        if (address == ~0U) return (void *)0;
        if (address & 0xfffffU) {
            (void)munmap((void *)address, 0x100000U);
            return (void *)0;
        }
    }

protect:
    requested = (requested + (page_size - 1U)) & ~(page_size - 1U);
    if (mprotect((void *)address, requested, 3) != 0) {
        (void)munmap((void *)address, 0x100000U);
        return (void *)0;
    }
    *(heap_word *)(address + 8U) = requested;
    *(heap_word *)(address + 12U) = requested;
    return (void *)address;
}
