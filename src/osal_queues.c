/* Private message queue registry/list helpers from the supplied libosal_uipc.so.
 * lookup 0x3198, create 0x346c, ensure 0x3654, enqueue 0x3438,
 * callback-removal notification 0x3084, table allocation 0x2f64.
 * The registry was at 0xe908 and uipc_stat at 0xef84 in the supplied ELF.
 * Fixed-block allocation, dispatch, locks and wakeup remain real boundaries.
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
typedef struct removal_waiter {
    struct removal_waiter *next;
    route_waiter *callback;
    word state;
} removal_waiter;
typedef struct queue_table {
    void *slot[8];
} queue_table;
struct queue_registry {
    word direct_lock;
    route_queue *direct[64];
    word indirect_lock;
    queue_table *indirect[64];
    word removal_lock;
    removal_waiter *removal;
};
_Static_assert(sizeof(route_queue) == 32 && sizeof(route_waiter) == 32, "ARM32 queue ABI");
_Static_assert(sizeof(struct queue_registry) == 528 && sizeof(queue_table) == 32,
               "ARM32 registry ABI");

struct queue_registry osal_queue_state;
word uipc_stat[5];
extern void *alloc_fblock(word, word *);
extern int free_fblock(void *);
extern int osal_lock(void *), osal_unlock(void *);
extern void wakeup(word *);
extern void osal_route_dispatch(route_queue *);

static void clear_block(void *block) {
    word *p = block;
    for (word i = 0; i < 8; ++i) p[i] = 0;
}

queue_table *osal_queue_table_alloc(void) {
    queue_table *table = alloc_fblock(0, (void *)0);
    if (table) {
        clear_block(table);
        __asm__ volatile ("dmb sy" ::: "memory");
        __atomic_fetch_add(&uipc_stat[4], 1, __ATOMIC_RELAXED);
    }
    return table;
}

route_queue *osal_route_lookup(word id) {
    if (id <= 63) return osal_queue_state.direct[id];
    queue_table *first = osal_queue_state.indirect[(id >> 9) & 63];
    if (!first) return (void *)0;
    queue_table *second = first->slot[(id >> 6) & 7];
    if (!second) return (void *)0;
    queue_table *third = second->slot[(id >> 3) & 7];
    if (!third) return (void *)0;
    return third->slot[id & 7];
}

route_queue *osal_route_create(word id) {
    route_queue *queue;
    if (id <= 63) {
        osal_lock(&osal_queue_state.direct_lock);
        queue = osal_queue_state.direct[id];
        if (!queue) {
            queue = alloc_fblock(0, (void *)0);
            if (queue) {
                clear_block(queue);
                __atomic_fetch_add(&uipc_stat[0], 1, __ATOMIC_RELAXED);
                queue->id = 0;
            }
            osal_queue_state.direct[id] = queue;
        }
        osal_unlock(&osal_queue_state.direct_lock);
        return queue;
    }

    word root = (id >> 9) & 63, branch = (id >> 6) & 7;
    word leaf = (id >> 3) & 7, item = id & 7;
    osal_lock(&osal_queue_state.indirect_lock);
    queue_table *first = osal_queue_state.indirect[root];
    queue_table *second = first ? first->slot[branch] : (void *)0;
    queue_table *third = second ? second->slot[leaf] : (void *)0;
    queue = third ? third->slot[item] : (void *)0;
    if (!queue) {
        queue = alloc_fblock(0, (void *)0);
        if (queue) {
            clear_block(queue);
            __atomic_fetch_add(&uipc_stat[0], 1, __ATOMIC_RELAXED);
            if (id - 0x4000u < 0x2000u) queue->flags |= 1;
            if (id - 0x6000u < 0x2000u) queue->flags |= 8;
            queue->id = 0;
            if (!first) {
                first = osal_queue_table_alloc();
                if (!first) goto failed;
                osal_queue_state.indirect[root] = first;
            }
            if (!second) {
                second = osal_queue_table_alloc();
                if (!second) goto failed;
                first->slot[branch] = second;
            }
            if (!third) {
                third = osal_queue_table_alloc();
                if (!third) goto failed;
                second->slot[leaf] = third;
            }
            third->slot[item] = queue;
        }
    }
    osal_unlock(&osal_queue_state.indirect_lock);
    return queue;

failed:
    free_fblock(queue);
    __atomic_fetch_sub(&uipc_stat[0], 1, __ATOMIC_RELAXED);
    osal_unlock(&osal_queue_state.indirect_lock);
    return (void *)0;
}

route_queue *osal_route_ensure(word id) {
    route_queue *queue = osal_route_lookup(id);
    return queue ? queue : osal_route_create(id);
}

void osal_route_enqueue(route_queue *queue, route_waiter *waiter) {
    route_waiter **link = &queue->waiting;
    while (*link) link = &(*link)->next;
    waiter->next = (void *)0;
    *link = waiter;
    if (!(queue->flags & 2) && queue->first) osal_route_dispatch(queue);
}

void osal_route_remove(route_waiter *callback) {
    if (callback->busy) return;
    osal_lock(&osal_queue_state.removal_lock);
    removal_waiter **link = &osal_queue_state.removal;
    while (*link) {
        removal_waiter *waiter = *link;
        if (waiter->callback == callback) {
            waiter->callback = (void *)0;
            *link = waiter->next;
            wakeup(&waiter->state);
            break;
        }
        link = &waiter->next;
    }
    osal_unlock(&osal_queue_state.removal_lock);
}
