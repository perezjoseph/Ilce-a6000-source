/* Supplied libc mapped resize at Thumb 0x55dc5. Callers provide the chunk
 * header, eight bytes before the user pointer. All word arithmetic wraps.
 * Existing mapped-state owners remain in runtime_allocator_mapped.c.
 */
typedef unsigned int resize_word;
_Static_assert(sizeof(resize_word) == 4 && sizeof(void *) == 4,
               "mapped resize requires the supplied ARM32 word ABI");
extern volatile resize_word runtime_allocator_page_size;
extern volatile resize_word runtime_allocator_mmap_bytes;
volatile resize_word runtime_allocator_max_mmap_bytes;

extern void *mremap(void *, resize_word, resize_word, int, void *);
extern void runtime_allocator_assert(const char *, const char *, resize_word,
                                     const char *) __attribute__((noreturn));

static resize_word load(resize_word address, unsigned offset) {
    return *(const volatile resize_word *)(address + offset);
}

__attribute__((visibility("hidden")))
void *runtime_allocator_resize_mapped_body(void *chunk, resize_word requested,
                                           resize_word incoming_r3) {
    resize_word address = (resize_word)chunk;
    resize_word header = load(address, 4);
    resize_word offset = load(address, 0);
    resize_word page_mask = runtime_allocator_page_size - 1U;
    if (!(header & 2U)) {
        runtime_allocator_assert("((p)->size & 0x2)", "malloc.c", 0xdf2,
                                 "mremap_chunk");
    }
    resize_word old_total = (header & ~7U) + offset;
    if (old_total & page_mask) {
        runtime_allocator_assert("((size + offset) & (mp_.pagesize-1)) == 0",
                                 "malloc.c", 0xdf7, "mremap_chunk");
    }
    resize_word new_total = (requested + offset + 4U + page_mask) & ~page_mask;
    if (old_total == new_total) return chunk;

    resize_word mapping = (resize_word)mremap((void *)(address - offset), old_total,
                                              new_total, 1, (void *)incoming_r3);
    if (mapping == ~0U) return (void *)0;
    address = mapping + offset;
    if (address & 7U) {
        runtime_allocator_assert("(((unsigned long)(((void*)((char*)(p) + 2*(sizeof(size_t))))) & ((2 * (sizeof(size_t))) - 1)) == 0)",
                                 "malloc.c", 0xe07, "mremap_chunk");
    }
    if (load(address, 0) != offset) {
        runtime_allocator_assert("(p->prev_size == offset)", "malloc.c", 0xe09,
                                 "mremap_chunk");
    }
    *(volatile resize_word *)(address + 4U) = (new_total - offset) | 2U;
    resize_word total = runtime_allocator_mmap_bytes - old_total + new_total;
    resize_word maximum = runtime_allocator_max_mmap_bytes;
    runtime_allocator_mmap_bytes = total;
    if (total > maximum) runtime_allocator_max_mmap_bytes = total;
    return (void *)address;
}
