/* Local message allocation (0x366c) and dispatch (0x31f0), independently
 * reconstructed from the supplied libosal_uipc.so. Registry operations are
 * the reconstructed osal_queues bodies; pool, lock, TLS and system effects
 * remain at their original boundaries.
 */
typedef unsigned word;
typedef unsigned char byte;
typedef unsigned short half;
typedef struct route_queue route_queue;
typedef struct route_waiter route_waiter;
typedef int (*route_callback)(byte *, route_waiter *, route_queue *);
struct route_waiter {
    route_waiter *next;
    word reserved;
    route_callback callback;
    byte busy, flags;
    half spare;
    word owner, state;
    byte **output;
    word tail;
};
struct route_queue {
    word id;
    byte flags, allocation_flags;
    half references;
    route_waiter *waiting;
    byte *first, *last;
    route_waiter *active, *synchronous;
    void *pool;
};
_Static_assert(sizeof(route_queue) == 32 && sizeof(route_waiter) == 32, "ARM32 local queue ABI");
extern word vpool[7], uipc_stat[5];
extern route_queue *osal_route_lookup(word), *osal_route_create(word);
extern void osal_route_remove(route_waiter *);
extern void *alloc_fblock(word, word *), *vpool_alloc(void *, word, word, word *);
extern int free_fblock(void *), vpool_free(void *, void *, word);
extern word osal_route_tls(void);

static byte *next_message(byte *header) {
    return *(byte **)header;
}

int osal_route_allocate(word id, byte **output, word size, word wait) {
    route_queue *queue = osal_route_lookup(id);
    if (!queue) queue = osal_route_create(id);
    if (!output) return -1024;
    if (!queue) return -1023;
    word fallback = 0;
    word rounded = (size + 43u) & ~31u;
    byte *header;
    if (!(queue->flags & 8) && queue->pool) {
        header = vpool_alloc(queue->pool, rounded, wait, &fallback);
        if (header) header[4] = (int)rounded / 32;
    } else if (size <= 20) {
        header = alloc_fblock(wait, &fallback);
        if (header) header[4] = 0;
    } else {
        header = vpool_alloc(vpool, rounded, wait, &fallback);
        if (header) header[4] = (int)rounded / 32;
    }
    if (!header) {
        __atomic_fetch_or(&queue->allocation_flags, 2, __ATOMIC_RELAXED);
        return -1023;
    }
    __atomic_fetch_add(&queue->references, 1, __ATOMIC_RELAXED);
    if (fallback) __atomic_fetch_or(&queue->allocation_flags, 1, __ATOMIC_RELAXED);
    header[5] = 1;
    *(half *)(header + 6) = 1;
    *(word *)(header + 8) = 0xa5a5a5a5;
    *output = header + 12;
    return 0;
}

static void release_header(route_queue *queue, byte *header) {
    __atomic_fetch_sub(&queue->references, 1, __ATOMIC_RELAXED);
    if (!(queue->flags & 8) && queue->pool)
        vpool_free(queue->pool, header, header[4] ? (word)header[4] << 5 : 32);
    else if (header[4]) vpool_free(vpool, header, (word)header[4] << 5);
    else free_fblock(header);
}

void osal_route_dispatch(route_queue *queue) {
    word flags = queue->flags;
    queue->flags = flags | 2;
    word owner = osal_route_tls();
    if (!(flags & 1)) {
        for (;;) {
            route_waiter *waiter = queue->waiting;
            if (!waiter) break;
            if (waiter->flags & 2) {
                queue->waiting = waiter->next;
                __atomic_fetch_sub(&uipc_stat[2], 1, __ATOMIC_RELAXED);
                free_fblock(waiter);
                continue;
            }
            for (;;) {
                byte *header = queue->first;
                if (!header) goto finished;
                queue->first = next_message(header);
                word independent = waiter->flags & 4;
                if (independent) queue->waiting = queue->waiting->next;
                word current_independent = waiter->flags & 4;
                if (!current_independent) {
                    waiter->owner = owner;
                    ++waiter->busy;
                }
                int result = waiter->callback(header, waiter, queue);
                if (!(result | current_independent)) {
                    --waiter->busy;
                    if (waiter->flags & 2) osal_route_remove(waiter);
                }
                if (result) return;
                if (independent || (waiter->flags & 2)) break;
            }
        }
    } else {
        for (;;) {
            byte *header = queue->first;
            if (!header) break;
            queue->first = next_message(header);
            route_waiter **link = &queue->waiting;
            route_waiter *waiter = *link;
            while (waiter) {
                if (waiter->flags & 2) {
                    route_waiter *removed = *link;
                    route_waiter *next = waiter->next;
                    *link = removed->next;
                    __atomic_fetch_sub(&uipc_stat[2], 1, __ATOMIC_RELAXED);
                    free_fblock(removed);
                    waiter = next;
                    continue;
                }
                if (!(waiter->flags & 4)) link = &waiter->next;
                else *link = waiter->next;
                queue->active = (route_waiter *)link;
                __atomic_fetch_add((half *)(header + 6), 1, __ATOMIC_RELAXED);
                word independent = waiter->flags & 4;
                if (!independent) {
                    waiter->owner = owner;
                    ++waiter->busy;
                }
                int result = waiter->callback(header, waiter, queue);
                if (!(result | independent)) {
                    --waiter->busy;
                    if (waiter->flags & 2) osal_route_remove(waiter);
                }
                if (result) return;
                waiter = *link;
            }
            half remaining = __atomic_fetch_sub((half *)(header + 6), 1, __ATOMIC_RELAXED) - 1;
            if (!remaining) release_header(queue, header);
        }
    }
finished:
    queue->flags &= (byte)~2u;
}
