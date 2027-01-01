/* Supplied ARM libc-2.11.2.so, malloc_usable_size at Thumb 0x5a03d.
 * This is a complete metadata query, not an allocation backend. The caller
 * must supply NULL or readable chunk metadata in the supplied allocator's
 * layout. All address/size arithmetic uses the observed ARM32 wrap semantics.
 * No allocator initialization, hooks, locks, TLS or errno are involved.
 */
typedef unsigned int allocator_word;

allocator_word malloc_usable_size(void *memory) {
    allocator_word address = (allocator_word)memory;
    if (address == 0) return 0;

    allocator_word header = *(const volatile allocator_word *)(address - 4U);
    allocator_word size = header & ~7U;
    if (header & 2U) return size - 8U;

    allocator_word next_header =
        *(const volatile allocator_word *)(address + size - 4U);
    return (next_header & 1U) ? size - 4U : 0;
}

/* Thumb 0x5a34d: the supplied initial __morecore target. The existing VM
 * reconstruction owns sbrk, break state, TLS errno and the kernel boundary.
 */
extern void *sbrk(int increment);

void *__default_morecore(int increment) {
    void *memory = sbrk(increment);
    return (allocator_word)memory == ~0U ? (void *)0 : memory;
}
