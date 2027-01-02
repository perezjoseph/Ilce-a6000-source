/* Public message routing reconstructed from the supplied libosal_uipc.so ARM.
 * Entries: receive 0x3b68, allocate 0x3c7c, free 0x3d18, sync 0x420c,
 * send 0x421c. The shared sync body at 0x40b0 is included. Private queue,
 * allocator, dispatch, lock and system effects stay at their actual boundaries.
 */
typedef unsigned word;
typedef unsigned char byte;
typedef unsigned short half;
typedef struct route_queue route_queue;
typedef struct route_waiter route_waiter;
typedef int (*route_callback)(byte *, route_waiter *, route_queue *);
typedef int (*route_filter)(route_waiter *, void *);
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
_Static_assert(sizeof(route_queue) == 32 && sizeof(route_waiter) == 32, "ARM32 routing ABI");

byte *uipc_opt;
word vpool[7];
extern int u_osal_valloc_msg_wait(word, byte **, word, word);
extern int u_osal_free_msg(word, byte *);
extern int u_osal_snd_msg(word, byte *);
extern int u_osal_rcv_msg_tmo(word, byte **, word);
extern int u_osal_snd_sync_msg(word, byte *);
extern route_queue *osal_route_lookup(word);                  /* 0x3198 */
extern route_queue *osal_route_ensure(word);                  /* 0x3654 */
extern route_queue *osal_route_create(word);                  /* 0x346c */
extern int osal_route_allocate(word, byte **, word, word);     /* 0x366c */
extern void osal_route_dispatch(route_queue *);               /* 0x31f0 */
extern void osal_route_enqueue(route_queue *, route_waiter *); /* 0x3438 */
extern void osal_route_remove(route_waiter *);                 /* 0x3084 */
extern int osal_route_log(word, byte *, int, int);             /* 0x4068 */
extern word osal_route_tls(void);                             /* MRC TLS */
extern int osal_lock(void *), osal_unlock(void *);
extern int do_sleep_tmo(word *, word);
extern void wakeup(word *);
extern void uipc_oom(word);
extern int vpool_free(void *, void *, word), free_fblock(void *);
extern int printf(const char *, ...);

static word read32(const void *pointer) {
    const byte *p = pointer;
    return p[0] | ((word)p[1] << 8) | ((word)p[2] << 16) | ((word)p[3] << 24);
}
static void write32(void *pointer, word value) {
    byte *p = pointer;
    for (word i = 0; i < 4; ++i) p[i] = value >> (8 * i);
}
static int category(word id) { return (id >> 16) & 0x7fff; }

int osal_valloc_msg_wait(word id, byte **output, word size, word wait) {
    if (!(id & 0x8000)) return u_osal_valloc_msg_wait(id, output, size, wait);
    if ((int)id < 0 || (int)size > 2048) return -1024;
    word local = id & 0x7fff;
    int result = osal_route_allocate(local, output, size, 0);
    if (result != -1023) return result;
    route_queue *queue = osal_route_ensure(local);
    if (!queue || (queue->flags & 8) || !queue->pool ||
        (category(id) != 0x3e && category(id) != 0x8f))
        uipc_oom(id);
    return wait ? osal_route_allocate(local, output, size, wait) : result;
}

int osal_free_msg(word id, byte *message) {
    if (!(id & 0x8000)) return u_osal_free_msg(id, message);
    if ((int)id < 0 || !message) return -1024;
    route_queue *queue = osal_route_lookup(id & 0x7fff);
    if (!queue) return -1024;
    half remaining = __atomic_fetch_sub((half *)((word)message - 6), 1, __ATOMIC_RELAXED) - 1;
    if (remaining) return 0;
    word header_address = (word)message - 12;
    if (!header_address) return 0;
    byte *header = (byte *)header_address;
    __atomic_fetch_sub(&queue->references, 1, __ATOMIC_RELAXED);
    if (!(queue->flags & 8) && queue->pool)
        vpool_free(queue->pool, header, header[4] ? (word)header[4] << 5 : 32);
    else if (header[4])
        vpool_free(vpool, header, (word)header[4] << 5);
    else free_fblock(header);
    return 0;
}

int osal_route_receive_callback(byte *header, route_waiter *waiter, route_queue *queue) {
    (void)queue;
    *waiter->output = header + 12;
    wakeup(&waiter->state);
    return 0;
}

int osal_rcv_msg_tmo(word id, byte **output, word timeout) {
    if ((int)id < 0) return -1024;
    if (!(id & 0x8000)) return u_osal_rcv_msg_tmo(id, output, timeout);
    if (timeout + 1u > 0x1b7741u || !output) return -1024;
    route_queue *queue = osal_route_ensure(id & 0x7fff);
    if (!queue) return -1023;
    osal_lock(queue);
    if (!(queue->flags & 2) && queue->first) {
        if (queue->flags & 1)
            printf("[U]**UIPC ERROR** %s: %x %p\n", "osal_rcv_msg_tmo", queue->flags, queue->first);
        byte *header = queue->first;
        *output = header + 12;
        queue->first = (byte *)read32(header);
        osal_unlock(queue);
        return 0;
    }
    if (!timeout) {
        osal_unlock(queue);
        return -1022;
    }
    route_waiter waiter;
    *output = (void *)0;
    waiter.next = (void *)0;
    waiter.reserved = 0;
    waiter.callback = osal_route_receive_callback;
    waiter.busy = 0;
    waiter.flags = 4;
    waiter.spare = 0;
    waiter.owner = 0;
    waiter.state = 0;
    waiter.output = output;
    waiter.tail = 0;
    osal_route_enqueue(queue, &waiter);
    osal_unlock(queue);
    int result = do_sleep_tmo(&waiter.state, timeout);
    osal_lock(queue);
    if (!*output) {
        route_waiter **link = &queue->waiting;
        while (*link && *link != &waiter) link = &(*link)->next;
        if (*link) *link = waiter.next;
        if (!result) result = -1021;
    } else result = 0;
    osal_unlock(queue);
    return result;
}

int osal_snd_msg(word id, byte *message) {
    if (!(id & 0x8000)) return u_osal_snd_msg(id, message);
    if ((int)id < 0 || !message) return -1024;
    route_queue *queue = osal_route_ensure(id & 0x7fff);
    if (!queue) return -1023;
    if ((queue->flags & 8) &&
        (!queue->pool || (category(id) && id != (word)queue->pool)))
        printf("[U]**UIPC ERROR** %s: snd to invalid qid %08x != %08x @ %p\n",
               "osal_snd_msg", id, queue->pool, __builtin_return_address(0));
    byte *header = message - 12;
    if (uipc_opt[0x15] && !(queue->flags & 4) && category(id) != 0x8f && category(id) != 0x91)
        osal_route_log(id, header, 0, (short)queue->references);
    osal_lock(queue);
    if (!queue->first) {
        queue->first = queue->last = header;
        write32(header, 0);
    } else if ((header[5] & 63) <= (queue->last[5] & 63)) {
        write32(queue->last, (word)header);
        queue->last = header;
        write32(header, 0);
    } else {
        byte **link = &queue->first;
        byte *current = *link;
        while (current && (header[5] & 63) <= (current[5] & 63)) {
            link = (byte **)current;
            current = (byte *)read32(current);
        }
        write32(header, (word)current);
        if (!*link) {
            /* Literal stock 0x4380 behavior for an inconsistent tail/list.
             * Preserve its address-zero write without C null-pointer UB.
             */
            word zero = 0;
            __asm__ volatile("str %0, [%0]" : : "r"(zero) : "memory");
        }
        *link = header;
    }
    if (!(queue->flags & 2)) osal_route_dispatch(queue);
    osal_unlock(queue);
    return 0;
}

int __osal_snd_sync_msg(word id, byte *message, route_filter filter, void *argument) {
    if (!(id & 0x8000)) return u_osal_snd_sync_msg(id, message);
    if ((int)id < 0 || !message) return -1024;
    word local = id & 0x7fff;
    route_queue *queue = osal_route_lookup(local);
    if (!queue) queue = osal_route_create(local);
    if (!queue) return -1020;
    byte *header = message - 12;
    if (uipc_opt[0x16] && !(queue->flags & 4) && category(id) != 0x8f && category(id) != 0x91)
        osal_route_log(id, header, 1, (short)queue->references);
    osal_lock(queue);
    route_waiter *callback = queue->synchronous;
    if (!callback) {
        osal_unlock(queue);
        return -1020;
    }
    if ((callback->flags & 8) && filter && filter(callback, argument)) {
        ++callback->busy;
        header[5] |= 0x80;
        osal_unlock(queue);
        return 0;
    }
    header[5] |= 0x80;
    int independent = callback->flags & 4;
    if (!independent) {
        callback->owner = osal_route_tls();
        ++callback->busy;
    }
    int result = callback->callback(header, callback, queue);
    if (!(result | independent)) {
        --callback->busy;
        if (callback->flags & 2) osal_route_remove(callback);
    }
    header[5] &= 0x7f;
    osal_unlock(queue);
    return 0;
}

int osal_snd_sync_msg(word id, byte *message) {
    return __osal_snd_sync_msg(id, message, (route_filter)0, (void *)0);
}
