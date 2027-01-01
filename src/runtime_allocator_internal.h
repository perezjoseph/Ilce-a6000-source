#ifndef RUNTIME_ALLOCATOR_INTERNAL_H
#define RUNTIME_ALLOCATOR_INTERNAL_H

/* ARM32 data ABI recovered from the supplied libc. Pointer fields contain
 * target word addresses. Keeping them as words makes every offset explicit.
 */
typedef unsigned int runtime_allocator_word;

struct runtime_allocator_chunk {
    runtime_allocator_word previous_size;
    runtime_allocator_word size;
    runtime_allocator_word forward;
    runtime_allocator_word backward;
    runtime_allocator_word forward_size;
    runtime_allocator_word backward_size;
};

struct runtime_allocator_arena {
    runtime_allocator_word mutex;
    runtime_allocator_word flags;
    runtime_allocator_word fast[10];
    runtime_allocator_word top;
    runtime_allocator_word last_remainder;
    runtime_allocator_word bins[254];
    runtime_allocator_word bin_map[4];
    runtime_allocator_word next;
    runtime_allocator_word system_bytes;
    runtime_allocator_word maximum_system_bytes;
};

#define ALLOCATOR_OFFSET(type, field) __builtin_offsetof(type, field)
_Static_assert(sizeof(runtime_allocator_word) == 4, "allocator word ABI");
_Static_assert(sizeof(void *) == 4, "allocator pointer ABI");
_Static_assert(sizeof(struct runtime_allocator_chunk) == 24, "chunk ABI");
_Static_assert(ALLOCATOR_OFFSET(struct runtime_allocator_chunk, size) == 4, "chunk size ABI");
_Static_assert(ALLOCATOR_OFFSET(struct runtime_allocator_chunk, forward) == 8, "chunk forward ABI");
_Static_assert(ALLOCATOR_OFFSET(struct runtime_allocator_chunk, backward_size) == 20, "chunk size-list ABI");
_Static_assert(sizeof(struct runtime_allocator_arena) == 0x44c, "arena ABI");
_Static_assert(ALLOCATOR_OFFSET(struct runtime_allocator_arena, fast) == 8, "arena fast-list ABI");
_Static_assert(ALLOCATOR_OFFSET(struct runtime_allocator_arena, top) == 0x30, "arena top ABI");
_Static_assert(ALLOCATOR_OFFSET(struct runtime_allocator_arena, last_remainder) == 0x34, "arena remainder ABI");
_Static_assert(ALLOCATOR_OFFSET(struct runtime_allocator_arena, bins) == 0x38, "arena bin ABI");
_Static_assert(ALLOCATOR_OFFSET(struct runtime_allocator_arena, bin_map) == 0x430, "arena map ABI");
_Static_assert(ALLOCATOR_OFFSET(struct runtime_allocator_arena, next) == 0x440, "arena next ABI");
_Static_assert(ALLOCATOR_OFFSET(struct runtime_allocator_arena, system_bytes) == 0x444, "arena accounting ABI");
_Static_assert(ALLOCATOR_OFFSET(struct runtime_allocator_arena, maximum_system_bytes) == 0x448, "arena maximum ABI");
#undef ALLOCATOR_OFFSET

extern struct runtime_allocator_arena runtime_allocator_main_arena;
extern volatile runtime_allocator_word runtime_allocator_max_fast;

/* Owned by runtime_allocator_mapped.c; do not define another copy. */
extern volatile runtime_allocator_word runtime_allocator_check_action;

extern void runtime_allocator_assert(const char *, const char *, runtime_allocator_word,
                                     const char *) __attribute__((noreturn));
extern void runtime_allocator_error(runtime_allocator_word, const char *, void *);

void runtime_allocator_consolidate(struct runtime_allocator_arena *);

#endif
