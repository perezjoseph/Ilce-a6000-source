/* Complete supplied Thumb 0x55ef9..0x55f9a main-heap trim helper.
 * The arguments are padding, the address of the arena's top word, and the
 * address of its system-byte counter. Synchronization belongs to its caller.
 * Every calculation uses the observed wrapping ARM32 arithmetic. In
 * particular, a positive signed release amount is required after rounding.
 */
#include "runtime_allocator_internal.h"

extern volatile runtime_allocator_word runtime_allocator_page_size;
extern runtime_allocator_word runtime_unsigned_divide(runtime_allocator_word,
                                                       runtime_allocator_word);
extern void *__default_morecore(int);

/* These exported words are shared with future allocator users. The supplied
 * ELF initializes __morecore to __default_morecore; its after-hook is weak
 * and initially NULL. Read each indirect target at the original call site.
 */
void *(* volatile __morecore)(int) = __default_morecore;
void (* volatile __after_morecore_hook)(void) __attribute__((weak));

int runtime_allocator_trim(runtime_allocator_word padding,
                           volatile runtime_allocator_word *top_slot,
                           volatile runtime_allocator_word *system_bytes) {
    runtime_allocator_word page = runtime_allocator_page_size;
    runtime_allocator_word top = *top_slot;
    runtime_allocator_word size =
        *(const volatile runtime_allocator_word *)(top + 4U) & ~7U;
    runtime_allocator_word rounded =
        runtime_unsigned_divide(page - 17U + size - padding, page);
    runtime_allocator_word extra = (rounded - 1U) * page;
    if ((int)extra <= 0) return 0;

    runtime_allocator_word before = (runtime_allocator_word)__morecore(0);
    if (before != *top_slot + size) return 0;

    (void)__morecore((int)(0U - extra));
    void (*after)(void) = __after_morecore_hook;
    if (after) after();

    runtime_allocator_word now = (runtime_allocator_word)__morecore(0);
    if (now == 0) return 0;
    runtime_allocator_word released = before - now;
    if (released == 0) return 0;

    top = *top_slot;
    *system_bytes -= released;
    *(volatile runtime_allocator_word *)(top + 4U) = (size - released) | 1U;
    return 1;
}
