/* Variable pools from supplied libosal_uipc.so: allocate 0x4c20/free 0x4d0c.
 * Initialization below represents the inline do_init region 0x2026..0x204a,
 * not a separately exported stock function or the whole do_init routine.
 */
typedef unsigned word;
typedef struct vblock { struct vblock *next; word size; } vblock;
typedef struct vwaiter { struct vwaiter *next; word ready, state; } vwaiter;
typedef struct variable_pool {
    word lock;
    vblock *first;
    void *base;
    word capacity;
    vwaiter *waiting;
    word available, minimum;
} variable_pool;
_Static_assert(sizeof(variable_pool) == 28 && sizeof(vwaiter) == 12, "ARM32 variable pool ABI");
extern word vpool[7];
extern int osal_lock(void *), osal_unlock(void *), do_sleep_tmo(word *, word);
extern void wakeup(word *);

void *vpool_alloc(variable_pool *pool, word size, word wait, word *fallback) {
    word rounded = (size + 7u) & ~7u;
    osal_lock(pool);
    if ((int)rounded > (int)pool->capacity) {
        osal_unlock(pool);
        return (void *)0;
    }
    for (;;) {
        vblock **link = &pool->first;
        vblock *block = *link;
        void *result = (void *)0;
        while (block) {
            if ((int)rounded < (int)block->size) {
                block->size -= rounded;
                result = (void *)((word)block + block->size);
                break;
            }
            if (rounded == block->size) {
                *link = block->next;
                result = block;
                break;
            }
            link = &block->next;
            block = *link;
        }
        if (result || !wait) {
            if (result) {
                pool->available -= rounded;
                if ((int)pool->available < (int)pool->minimum)
                    pool->minimum = pool->available;
            }
            osal_unlock(pool);
            return result;
        }
        vwaiter waiter = {(void *)0, 0, 0};
        vwaiter **waiting = &pool->waiting;
        while (*waiting) waiting = &(*waiting)->next;
        *waiting = &waiter;
        osal_unlock(pool);
        if (fallback) *fallback = 1;
        do_sleep_tmo(&waiter.state, 0xffffffffu);
        osal_lock(pool);
        if (waiter.ready) continue;
        waiting = &pool->waiting;
        while (*waiting && *waiting != &waiter) waiting = &(*waiting)->next;
        if (*waiting) *waiting = waiter.next;
        osal_unlock(pool);
        return (void *)0;
    }
}

int vpool_free(variable_pool *pool, void *pointer, word size) {
    word rounded = (size + 7u) & ~7u;
    vblock *released = pointer;
    osal_lock(pool);
    vblock **link = &pool->first;
    vblock *block = *link;
    while (block && (int)((word)block + block->size) < (int)(word)released) {
        link = &block->next;
        block = *link;
    }
    if (!block) {
        released->size = rounded;
        released->next = (void *)0;
        *link = released;
    } else if ((word)released + rounded == (word)block) {
        released->size = block->size + rounded;
        released->next = block->next;
        *link = released;
    } else if ((word)block + block->size == (word)released) {
        block->size += rounded;
        vblock *next = block->next;
        if ((word)next == (word)block + block->size) {
            block->next = next->next;
            block->size += next->size;
        }
    } else {
        *link = released;
        released->next = block;
        released->size = rounded;
    }
    pool->available += rounded;
    while (pool->waiting) {
        vwaiter *waiter = pool->waiting;
        pool->waiting = waiter->next;
        waiter->ready = 1;
        wakeup(&waiter->state);
    }
    return osal_unlock(pool);
}

void osal_vpool_initialize_region(void *backing, word fixed_size, word variable_size) {
    variable_pool *pool = (variable_pool *)vpool;
    vblock *block = (vblock *)((word)backing + fixed_size);
    pool->base = block;
    pool->first = block;
    pool->lock = 0;
    block->size = variable_size;
    block->next = (void *)0;
    pool->capacity = variable_size;
    pool->available = variable_size;
    pool->minimum = variable_size;
}
