/* Supplied libosal_uipc.so fixed blocks: alloc_fblock 0x4a44,
 * free_fblock 0x4b00, fblock_init 0x4b44. The private state was at 0xef18.
 * Memory backing is supplied by the initializer's caller. Lock, indefinite
 * sleep and wakeup effects remain at their actual OSAL boundaries.
 */
typedef unsigned word;
typedef unsigned char byte;
typedef struct fblock_waiter {
    struct fblock_waiter *next;
    void *block;
    word state;
} fblock_waiter;
struct fblock_pool {
    word lock;
    void *first;
    fblock_waiter *waiting;
    void *base;
    word capacity, available, minimum;
};
_Static_assert(sizeof(struct fblock_pool) == 28 && sizeof(fblock_waiter) == 12,
               "ARM32 fixed-block ABI");
struct fblock_pool osal_fblock_state;
extern int osal_lock(void *), osal_unlock(void *);
extern int do_sleep_tmo(word *, word);
extern void wakeup(word *);

void *alloc_fblock(word wait, word *fallback) {
    osal_lock(&osal_fblock_state);
    void *block = osal_fblock_state.first;
    if (block) {
        osal_fblock_state.first = *(void **)block;
        word available = osal_fblock_state.available - 32;
        osal_fblock_state.available = available;
        if ((int)available < (int)osal_fblock_state.minimum)
            osal_fblock_state.minimum = available;
    } else if (wait) {
        fblock_waiter waiter = {(void *)0, (void *)0, 0};
        fblock_waiter **link = &osal_fblock_state.waiting;
        while (*link) link = &(*link)->next;
        *link = &waiter;
        osal_unlock(&osal_fblock_state);
        if (fallback) *fallback = 1;
        do_sleep_tmo(&waiter.state, 0xffffffffu);
        osal_lock(&osal_fblock_state);
        block = waiter.block;
        if (!block) {
            link = &osal_fblock_state.waiting;
            while (*link && *link != &waiter) link = &(*link)->next;
            if (*link) *link = waiter.next;
        }
    }
    osal_unlock(&osal_fblock_state);
    return block;
}

int free_fblock(void *block) {
    osal_lock(&osal_fblock_state);
    fblock_waiter *waiter = osal_fblock_state.waiting;
    if (waiter) {
        osal_fblock_state.waiting = waiter->next;
        waiter->block = block;
        wakeup(&waiter->state);
    } else {
        osal_fblock_state.available += 32;
        *(void **)block = osal_fblock_state.first;
        osal_fblock_state.first = block;
    }
    return osal_unlock(&osal_fblock_state);
}

void fblock_init(void *base, word size) {
    /* The supplied initializer commits these fields before touching backing.
     * Keep the initial empty head observable if a backing access faults. */
    volatile struct fblock_pool *state = &osal_fblock_state;
    state->lock = 0;
    state->base = base;
    state->capacity = size;
    state->available = size;
    state->minimum = size;
    state->first = (void *)0;
    void *first = (void *)0;
    for (word remaining = size; (int)remaining > 31; remaining -= 32) {
        void *block = (void *)((word)base + remaining - 32);
        *(void **)block = first;
        first = block;
    }
    state->first = first;
}
