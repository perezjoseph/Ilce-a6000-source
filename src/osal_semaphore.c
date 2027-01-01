/* Semaphore bodies independently reconstructed from supplied libosal_uipc.so.
 * Low wrappers 0x2260/0x22ac/0x22f8; allocation 0x2a38/0x2a80;
 * registry 0x2ac0; status 0x2c2c/0x2c6c; wait 0x2ca0;
 * signal 0x2da0; reset 0x2f24. The diagnostic dump is separate.
 */
typedef unsigned word;
typedef unsigned short half;
typedef struct semaphore_waiter {
    struct semaphore_waiter *next;
    word transferred, state;
} semaphore_waiter;
typedef struct semaphore {
    word lock;
    half held, reserved;
    semaphore_waiter *waiting;
    word owner, diagnostic;
} semaphore;
typedef struct semaphore_table { void *slot[8]; } semaphore_table;
struct semaphore_registry {
    word direct_lock;
    semaphore *direct[64];
    word indirect_lock;
    semaphore_table *indirect[64];
};
_Static_assert(sizeof(semaphore) == 20 && sizeof(semaphore_waiter) == 12,
               "ARM32 semaphore ABI");
_Static_assert(sizeof(struct semaphore_registry) == 520, "ARM32 registry ABI");

struct semaphore_registry osal_semaphore_state;
struct uipc_configuration { int descriptor; word fields[8]; };
extern struct uipc_configuration uconf;
extern word uipc_stat[5];
extern void *alloc_fblock(word, word *);
extern int free_fblock(void *);
extern int osal_lock(word *), osal_unlock(word *), do_sleep_tmo(word *, word);
extern int wakeup(word *), ioctl(int, word, void *), *__errno_location(void);
extern word osal_route_tls(void);
extern void *memset(void *, int, word);
extern int printf(const char *, ...);

static int semaphore_ioctl(word operation, word id, word argument) {
    word request[2] = {id, argument};
    int result;
    do {
        result = ioctl(uconf.descriptor, operation, request);
        if (result == -1) result = (int)(0u - (word)*__errno_location());
    } while (result == -1021);
    return result;
}
int u_osal_stat_sem(word id, word *output) {
    return semaphore_ioctl(0x80000000u, id, (word)output);
}
int u_osal_wai_sem_tmo(word id, word timeout) {
    return semaphore_ioctl(0x80000001u, id, timeout);
}
int u_osal_sig_sem(word id) { return semaphore_ioctl(0x80000002u, id, 0); }

semaphore *osal_semaphore_alloc(void) {
    semaphore *item = alloc_fblock(0, (void *)0);
    if (item) {
        word *words = (word *)item;
        for (word i = 0; i < 5; ++i) words[i] = 0;
        __atomic_fetch_add(&uipc_stat[3], 1, __ATOMIC_RELAXED);
    }
    return item;
}
semaphore_table *osal_semaphore_table_alloc(void) {
    semaphore_table *table = alloc_fblock(0, (void *)0);
    if (table) {
        memset(table, 0, 32);
        __asm__ volatile ("dmb sy" ::: "memory");
        __atomic_fetch_add(&uipc_stat[4], 1, __ATOMIC_RELAXED);
    }
    return table;
}

static semaphore *indirect_lookup(word root, word branch, word leaf, word item) {
    semaphore_table *first = osal_semaphore_state.indirect[root];
    if (!first) return (void *)0;
    semaphore_table *second = first->slot[branch];
    if (!second) return (void *)0;
    semaphore_table *third = second->slot[leaf];
    return third ? third->slot[item] : (void *)0;
}

semaphore *get_bsem(word id) {
    semaphore *object;
    if (id <= 63) {
        object = osal_semaphore_state.direct[id];
        if (object) return object;
        osal_lock(&osal_semaphore_state.direct_lock);
        object = osal_semaphore_state.direct[id];
        if (!object) {
            object = osal_semaphore_alloc();
            if (object) object->lock = 0;
            osal_semaphore_state.direct[id] = object;
        }
        osal_unlock(&osal_semaphore_state.direct_lock);
        return object;
    }
    word root = (id >> 9) & 63, branch = (id >> 6) & 7;
    word leaf = (id >> 3) & 7, item = id & 7;
    object = indirect_lookup(root, branch, leaf, item);
    if (object) return object;
    osal_lock(&osal_semaphore_state.indirect_lock);
    object = indirect_lookup(root, branch, leaf, item);
    if (!object) {
        object = osal_semaphore_alloc();
        if (object) {
            object->lock = 0;
            semaphore_table *first = osal_semaphore_state.indirect[root];
            if (!first) {
                first = osal_semaphore_table_alloc();
                if (!first) goto failed;
                osal_semaphore_state.indirect[root] = first;
            }
            semaphore_table *second = first->slot[branch];
            if (!second) {
                second = osal_semaphore_table_alloc();
                if (!second) goto failed;
                first->slot[branch] = second;
            }
            semaphore_table *third = second->slot[leaf];
            if (!third) {
                third = osal_semaphore_table_alloc();
                if (!third) goto failed;
                second->slot[leaf] = third;
            }
            third->slot[item] = object;
        }
    }
    osal_unlock(&osal_semaphore_state.indirect_lock);
    return object;
failed:
    free_fblock(object);
    __atomic_fetch_sub(&uipc_stat[3], 1, __ATOMIC_RELAXED);
    osal_unlock(&osal_semaphore_state.indirect_lock);
    return (void *)0;
}

int osal_semaphore_status(word id, word output[3]) {
    semaphore *object = get_bsem(id);
    if (!object) return -1023;
    osal_lock(&object->lock);
    output[0] = object->held;
    output[1] = object->owner;
    output[2] = 0;
    for (semaphore_waiter *item = object->waiting; item; item = item->next)
        ++output[2];
    osal_unlock(&object->lock);
    return 0;
}
int osal_stat_sem(word id, word *output) {
    if (!(id & 0x8000)) return u_osal_stat_sem(id, output);
    if ((int)id < 0 || !output) return -1024;
    return osal_semaphore_status(id & 0x7fff, output);
}

int osal_wai_sem_tmo(word id, word timeout) {
    if (timeout + 1u > 0x1b7741u) return -1024;
    if (!(id & 0x8000)) return u_osal_wai_sem_tmo(id, timeout);
    if ((int)id < 0) return -1024;
    semaphore *object = get_bsem(id & 0x7fff);
    if (!object) return -1023;
    osal_lock(&object->lock);
    int result;
    if (!object->held) {
        object->owner = osal_route_tls();
        object->held = 1;
        result = 0;
    } else if (!timeout) result = -1022;
    else {
        semaphore_waiter waiter = {(void *)0, 0, 0};
        semaphore_waiter **link = &object->waiting;
        while (*link) link = &(*link)->next;
        *link = &waiter;
        osal_unlock(&object->lock);
        result = do_sleep_tmo(&waiter.state, timeout);
        osal_lock(&object->lock);
        if (waiter.transferred) {
            object->owner = osal_route_tls();
            result = 0;
        } else {
            link = &object->waiting;
            while (*link && *link != &waiter) link = &(*link)->next;
            if (*link) *link = waiter.next;
            if (!result) {
                printf("[U]**UIPC ERROR** %s: %s waken up by unknown source!\n",
                       "osal_wai_sem_tmo", "osal_wai_sem_tmo");
                result = -1021;
            }
        }
    }
    osal_unlock(&object->lock);
    return result;
}
int osal_sig_sem(word id) {
    if (!(id & 0x8000)) return u_osal_sig_sem(id);
    if ((int)id < 0) return -1024;
    semaphore *object = get_bsem(id & 0x7fff);
    if (!object) return -1023;
    osal_lock(&object->lock);
    semaphore_waiter *waiter = object->waiting;
    if (waiter) {
        object->waiting = waiter->next;
        waiter->transferred = 1;
        wakeup(&waiter->state);
    } else {
        object->held = 0;
        object->owner = 0;
    }
    osal_unlock(&object->lock);
    return 0;
}
void *reset_bsem(void) { return memset(&osal_semaphore_state, 0, 520); }
