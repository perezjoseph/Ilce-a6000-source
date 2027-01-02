/* Queue configuration/status and callback registration from supplied
 * libosal_uipc.so. Status helper 0x3794, controls 0x43e8..0x454a,
 * registration 0x3810/0x38c4/0x3914, callback bridge 0x2f40, and their
 * low ioctl wrappers 0x2348/0x2394/0x23e4/0x25c0/0x2624.
 */
typedef unsigned word;
typedef unsigned char byte;
typedef unsigned short half;
typedef struct route_queue route_queue;
typedef struct route_waiter route_waiter;
typedef int (*route_callback)(byte *, route_waiter *, route_queue *);
typedef void (*user_callback)(void *, void *);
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
struct uipc_configuration { int descriptor; word fields[8]; };
extern struct uipc_configuration uconf;
extern word uipc_stat[5];
extern route_queue *osal_route_lookup(word), *osal_route_create(word), *osal_route_ensure(word);
extern void osal_route_enqueue(route_queue *, route_waiter *);
extern void *alloc_fblock(word, word *), *memset(void *, int, word);
extern int free_fblock(void *), osal_lock(void *), osal_unlock(void *);
extern int ioctl(int, word, void *), *__errno_location(void), printf(const char *, ...);
extern void osal_control_start_callback_worker(void); /* Actual private call 0x1c8c. */

static int control_request(word operation, word *arguments) {
    int result;
    do {
        result = ioctl(uconf.descriptor, operation, arguments);
        if (result == -1) result = (int)(0u - (word)*__errno_location());
    } while (result == -1021);
    return result;
}

int u_osal_stat_msgq(word id, word *status) {
    word arguments[2] = {id, (word)status};
    return control_request(0x80000003u, arguments);
}
int u_osal_set_msgq_broadcast_mode(word id) {
    word arguments[2] = {id, 0};
    return control_request(0x8000000eu, arguments);
}
int u_osal_set_msgq_log_mode(word id, word enabled) {
    word arguments[2] = {id, enabled};
    return control_request(0x8000000fu, arguments);
}

static int register_remote(word id, route_waiter **output, user_callback callback,
                           void *context, word synchronous) {
    word parameters[4] = {(word)output, (word)callback, (word)context, synchronous};
    word arguments[2] = {id, (word)parameters};
    int result = control_request(0x80000008u, arguments);
    if (!result) osal_control_start_callback_worker();
    return result;
}
int u_osal_reg_msg_queue_cb(word id, route_waiter **output, user_callback callback, void *context) {
    return register_remote(id, output, callback, context, 0);
}
int u_osal_reg_sync_msg_queue_cb(word id, route_waiter **output, user_callback callback, void *context) {
    return register_remote(id, output, callback, context, 1);
}

int osal_control_queue_status(word id, word *status) {
    route_queue *queue = osal_route_lookup(id);
    if (!queue) queue = osal_route_create(id);
    if (!queue) return -1023;
    osal_lock(queue);
    status[0] = 0;
    status[2] = queue->flags & 1;
    for (byte *message = queue->first; message; message = *(byte **)message) ++status[0];
    status[1] = 0;
    for (route_waiter *waiter = queue->waiting; waiter; waiter = waiter->next)
        if (!(waiter->flags & 2)) ++status[1];
    status[3] = queue->synchronous ? 1 : 0;
    osal_unlock(queue);
    return 0;
}
int osal_stat_msgq(word id, word *status) {
    if (!(id & 0x8000)) return u_osal_stat_msgq(id, status);
    if ((int)id < 0 || !status) return -1024;
    return osal_control_queue_status(id & 0x7fff, status);
}
int osal_set_msgq_broadcast_mode(word id) {
    if (!(id & 0x8000)) return u_osal_set_msgq_broadcast_mode(id);
    if ((int)id < 0) return -1024;
    route_queue *queue = osal_route_lookup(id & 0x7fff);
    if (!queue) queue = osal_route_create(id & 0x7fff);
    if (!queue) return -1023;
    osal_lock(queue);
    if (queue->flags & 2)
        printf("[U]**UIPC ERROR** %s: !\n", "osal_set_msgq_broadcast_mode");
    if (!(queue->flags & 1)) {
        queue->active = (void *)0;
        queue->flags |= 1;
    }
    osal_unlock(queue);
    return 0;
}
int osal_set_msgq_log_mode(word id, word enabled) {
    if (!(id & 0x8000)) return u_osal_set_msgq_log_mode(id, enabled);
    if ((int)id < 0) return -1024;
    route_queue *queue = osal_route_lookup(id & 0x7fff);
    if (!queue) queue = osal_route_create(id & 0x7fff);
    if (!queue) return -1023;
    osal_lock(queue);
    if (enabled) queue->flags &= (byte)~4u;
    else queue->flags |= 4;
    osal_unlock(queue);
    return 0;
}
int osal_set_msgq_rt_mode(word id, void *pool) {
    route_queue *queue = osal_route_lookup(id);
    if (!queue) queue = osal_route_create(id);
    if (!queue) return -1023;
    osal_lock(queue);
    queue->pool = pool;
    osal_unlock(queue);
    return 0;
}

int osal_control_callback_bridge(byte *header, route_waiter *waiter, route_queue *queue) {
    osal_unlock(queue);
    ((user_callback)waiter->state)(header + 12, waiter->output);
    osal_lock(queue);
    return 0;
}
static route_waiter *new_callback(user_callback callback, void *context) {
    route_waiter *waiter = alloc_fblock(0, (void *)0);
    if (!waiter) return (void *)0;
    memset(waiter, 0, 32);
    __atomic_fetch_add(&uipc_stat[2], 1, __ATOMIC_RELAXED);
    waiter->callback = osal_control_callback_bridge;
    waiter->state = (word)callback;
    waiter->output = context;
    return waiter;
}
int osal_reg_msg_queue_cb(word id, route_waiter **output, user_callback callback, void *context) {
    if ((int)id < 0) return -1024;
    if (!(id & 0x8000)) return u_osal_reg_msg_queue_cb(id, output, callback, context);
    if (!callback) return -1024;
    route_queue *queue = osal_route_ensure(id & 0x7fff);
    if (!queue) return -1023;
    route_waiter *waiter = new_callback(callback, context);
    if (!waiter) return -1023;
    *output = waiter;
    osal_lock(queue);
    osal_route_enqueue(queue, waiter);
    osal_unlock(queue);
    return 0;
}
int reg_sync_msg_queue_cb(word id, route_waiter *waiter) {
    route_queue *queue = osal_route_lookup(id);
    if (!queue) queue = osal_route_create(id);
    if (!queue) return -1023;
    osal_lock(queue);
    int result = queue->synchronous ? -1024 : 0;
    if (!queue->synchronous) {
        waiter->flags |= 1;
        queue->synchronous = waiter;
    }
    osal_unlock(queue);
    return result;
}
int osal_reg_sync_msg_queue_cb(word id, route_waiter **output, user_callback callback, void *context) {
    if ((int)id < 0) return -1024;
    if (!(id & 0x8000)) return u_osal_reg_sync_msg_queue_cb(id, output, callback, context);
    if (!callback) return -1024;
    route_waiter *waiter = new_callback(callback, context);
    if (!waiter) return -1023;
    *output = waiter;
    int result = reg_sync_msg_queue_cb(id & 0x7fff, waiter);
    if (result) {
        __atomic_fetch_sub(&uipc_stat[2], 1, __ATOMIC_RELAXED);
        free_fblock(waiter);
    }
    return result;
}
