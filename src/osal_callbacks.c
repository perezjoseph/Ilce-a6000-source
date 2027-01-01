/* Callback cancellation/completion and direct synchronous send reconstructed
 * from supplied libosal_uipc.so: wait 0x2fa4, unregister 0x39e4,
 * finish 0x3afc, direct send 0x3dc4, low unregister 0x2688.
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
typedef struct callback_waiter {
    struct callback_waiter *next;
    route_waiter *callback;
    word state;
} callback_waiter;
struct queue_registry;
extern struct queue_registry osal_queue_state;
struct uipc_configuration { int descriptor; word fields[8]; };
extern struct uipc_configuration uconf;
extern word uipc_stat[5];
extern route_queue *osal_route_lookup(word), *osal_route_create(word), *osal_route_ensure(word);
extern void osal_route_remove(route_waiter *);
extern int osal_lock(void *), osal_unlock(void *), do_sleep_tmo(word *, word);
extern word osal_route_tls(void);
extern int free_fblock(void *), ioctl(int, word, void *), *__errno_location(void);
extern int u_osal_snd_sync_direct(word, void *), osal_valloc_msg_wait(word, byte **, word, word);
extern int osal_free_msg(word, byte *);
extern void *memcpy(void *, const void *, word);

static void *removal_lock(void) { return (byte *)&osal_queue_state + 0x208; }
static callback_waiter **removal_head(void) {
    return (callback_waiter **)((byte *)&osal_queue_state + 0x20c);
}

int u_osal_unreg_msg_queue_cb(word id, route_waiter *callback) {
    word arguments[2] = {id, (word)callback};
    int result;
    do {
        result = ioctl(uconf.descriptor, 0x80000009u, arguments);
        if (result == -1) result = (int)(0u - (word)*__errno_location());
    } while (result == -1021);
    if (!result) __atomic_fetch_sub(&uconf.fields[7], 1, __ATOMIC_RELAXED);
    return result;
}

int osal_callbacks_wait(route_queue *queue, route_waiter *callback) {
    callback_waiter waiter = {(void *)0, callback, 0};
    if (!callback->busy || callback->owner == osal_route_tls()) return 0;
    osal_lock(removal_lock());
    callback_waiter **link = removal_head();
    while (*link) link = &(*link)->next;
    *link = &waiter;
    osal_unlock(removal_lock());
    osal_unlock(queue);
    do_sleep_tmo(&waiter.state, 0xffffffffu);
    osal_lock(queue);
    if (!waiter.callback) return 0;
    osal_lock(removal_lock());
    link = removal_head();
    while (*link && *link != &waiter) link = &(*link)->next;
    if (*link) *link = waiter.next;
    osal_unlock(removal_lock());
    callback->flags &= (byte)~2u;
    return -1021;
}

int osal_unreg_msg_queue_cb(word id, route_waiter *callback) {
    if ((int)id < 0) return -1024;
    if (!(id & 0x8000)) return u_osal_unreg_msg_queue_cb(id, callback);
    route_queue *queue = osal_route_lookup(id & 0x7fff);
    if (!queue) queue = osal_route_create(id & 0x7fff);
    if (!queue) return -1023;
    osal_lock(queue);
    int result;
    if (callback && callback == queue->synchronous) {
        callback->flags |= 2;
        result = osal_callbacks_wait(queue, callback);
        if (!result) {
            __atomic_fetch_sub(&uipc_stat[2], 1, __ATOMIC_RELAXED);
            free_fblock(callback);
            queue->synchronous = (void *)0;
        }
    } else {
        route_waiter **link = &queue->waiting;
        while (*link && *link != callback) link = &(*link)->next;
        if (!*link) result = -1024;
        else if (queue->flags & 2) {
            callback->flags |= 2;
            result = osal_callbacks_wait(queue, callback);
        } else {
            *link = callback->next;
            __atomic_fetch_sub(&uipc_stat[2], 1, __ATOMIC_RELAXED);
            free_fblock(callback);
            result = 0;
        }
    }
    osal_unlock(queue);
    return result;
}

int __osal_finish_sync_cb(word id, byte *message) {
    if (!message) return -1024;
    route_queue *queue = osal_route_lookup(id);
    if (!queue) queue = osal_route_create(id);
    /* The supplied body returns the null create result on this path. */
    if (!queue) return 0;
    osal_lock(queue);
    route_waiter *callback = queue->synchronous;
    int result = -1020;
    if (callback) {
        --callback->busy;
        if (callback->flags & 2) osal_route_remove(callback);
        message[-7] &= (byte)~128u;
        result = 0;
    }
    osal_unlock(queue);
    return result;
}

int osal_snd_sync_direct(word id, void *buffer) {
    if (!buffer) return -1024;
    word total = *(word *)buffer;
    if (total <= 16) return -1024;
    if (!(id & 0x8000)) return u_osal_snd_sync_direct(id, buffer);
    if ((int)id < 0) return -1024;
    word local = id & 0x7fff;
    route_queue *queue = osal_route_ensure(local);
    if (!queue) return -1020;
    osal_lock(queue);
    route_waiter *callback = queue->synchronous;
    if (!callback) {
        osal_unlock(queue);
        return -1020;
    }
    byte *original = (byte *)buffer + 16;
    byte *message = original;
    word payload_size = total - 16;
    word copy = callback->flags & 8;
    if (copy) {
        ++callback->busy;
        osal_unlock(queue);
        int result = osal_valloc_msg_wait(local, &message, payload_size, 1);
        if (result) {
            osal_lock(queue);
            --callback->busy;
            osal_unlock(queue);
            return result;
        }
        memcpy(message, original, payload_size);
        *(word *)(message - 4) = *(word *)(original - 4);
        osal_lock(queue);
        --callback->busy;
    } else {
        message[-8] = (int)(total + 15u) / 32;
    }
    word independent = callback->flags & 4;
    if (!independent) {
        ++callback->busy;
        callback->owner = osal_route_tls();
    }
    int result = callback->callback(message - 12, callback, queue);
    if (!(result | independent)) {
        --callback->busy;
        if (callback->flags & 2) osal_route_remove(callback);
    }
    osal_unlock(queue);
    if (copy) {
        memcpy(original, message, payload_size);
        osal_free_msg(local, message);
    }
    return 0;
}
