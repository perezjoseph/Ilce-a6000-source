/* Independent reconstruction of the supplied libc's Thumb 0x555c9 helper.
 * Input is the chunk header, eight bytes before its user pointer. This helper
 * releases mapped chunks only; it does not implement the public free path.
 * These words are explicit initialization/state dependencies. Future arena
 * integration must share them with the mapped allocation and resize paths.
 */
typedef unsigned int allocator_word;

volatile allocator_word runtime_allocator_page_size;
volatile allocator_word runtime_allocator_mmap_count;
volatile allocator_word runtime_allocator_mmap_bytes;
volatile allocator_word runtime_allocator_check_action = 3;

extern int munmap(void *address, allocator_word length);
extern void runtime_allocator_assert(const char *expression, const char *file,
                                     allocator_word line, const char *function)
    __attribute__((noreturn));
extern void runtime_allocator_error(allocator_word action, const char *message,
                                    void *user_pointer);

void runtime_allocator_release_mapped(void *chunk) {
    allocator_word address = (allocator_word)chunk;
    allocator_word header = *(const allocator_word *)(address + 4U);
    allocator_word size = header & ~7U;
    if (!(header & 2U)) {
        runtime_allocator_assert("((p)->size & 0x2)", "malloc.c", 0xdc6,
                                 "munmap_chunk");
    }

    allocator_word previous = *(const allocator_word *)address;
    allocator_word base = address - previous;
    allocator_word length = size + previous;
    if ((base | length) & (runtime_allocator_page_size - 1U)) {
        runtime_allocator_error(runtime_allocator_check_action,
                                "munmap_chunk(): invalid pointer",
                                (void *)(address + 8U));
        return;
    }

    runtime_allocator_mmap_count -= 1U;
    runtime_allocator_mmap_bytes -= length;
    if (munmap((void *)base, length) != 0) {
        runtime_allocator_assert("ret == 0", "malloc.c", 0xde0,
                                 "munmap_chunk");
    }
}
