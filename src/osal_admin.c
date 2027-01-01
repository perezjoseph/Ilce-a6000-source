/* Administrative controls from supplied libosal_uipc.so: dynamic ioctl 0x278c,
 * statistics 0x454c, queue reset 0x46dc and dynamic IDs 0x471c. The private
 * message-reporting routine at 0x3f14 is reconstructed in osal_report.c.
 */
typedef unsigned word;
typedef unsigned short half;
typedef unsigned char byte;
typedef struct route_queue {
    word lock;
    byte flags, allocation_flags;
    half references;
    void *waiting, *first, *last, *active, *synchronous, *pool;
} route_queue;
typedef struct semaphore {
    word lock;
    half held, tag;
    void *waiting;
    word owner, diagnostic;
} semaphore;
typedef struct dynamic_bank {
    word lock, first, count;
    word *bitmap;
} dynamic_bank;
_Static_assert(sizeof(route_queue) == 32 && sizeof(semaphore) == 20 &&
               sizeof(dynamic_bank) == 16, "ARM32 administrative ABI");
word osal_dynamic_sem_bits[256];
word osal_dynamic_queue_bits[128];
word osal_dynamic_broadcast_bits[128];
dynamic_bank osal_dynamic_sem = {0, 0x6000, 0x2000, osal_dynamic_sem_bits};
dynamic_bank osal_dynamic_queue = {0, 0x6000, 0x1000, osal_dynamic_queue_bits};
dynamic_bank osal_dynamic_broadcast = {0, 0x7000, 0x1000, osal_dynamic_broadcast_bits};
struct queue_registry;
extern struct queue_registry osal_queue_state;
struct uipc_configuration { int descriptor; word fields[8]; };
extern struct uipc_configuration uconf;
extern word uipc_stat[5];
extern route_queue *osal_route_lookup(word), *osal_route_create(word);
extern semaphore *get_bsem(word);
extern int osal_lock(word *), osal_unlock(word *);
extern int osal_set_msgq_broadcast_mode(word), ioctl(int, word, void *);
extern int *__errno_location(void);
extern void *memset(void *, int, word);
extern int osal_admin_record_event(word, const word *, word);

int u_osal_dynamic_id(word flags, word owner, word argument) {
    word parameters[3] = {flags, owner, argument};
    word request[2] = {0, (word)parameters};
    int result;
    do {
        result = ioctl(uconf.descriptor, 0x8000000cu, request);
        if (result == -1) result = (int)(0u - (word)*__errno_location());
    } while (result == -1021);
    return result;
}

int osal_get_uipc_stat(word output[5]) {
    word sum = 0;
    int last = 0;
    output[0] = uipc_stat[0];
    for (word id = 0; id < 0x8000; ++id) {
        route_queue *queue = osal_route_lookup(id);
        last = queue ? (short)queue->references : 0;
        sum += (word)last;
    }
    output[1] = sum;
    /* The stock LDM reads these three words before any output stores. */
    word callbacks = uipc_stat[2], semaphores = uipc_stat[3], tables = uipc_stat[4];
    output[2] = callbacks;
    output[3] = semaphores;
    output[4] = tables;
    return last;
}

void *reset_msgq(void) {
    volatile word *statistics = uipc_stat;
    statistics[1] = 0;
    statistics[0] = 0;
    statistics[2] = 0;
    statistics[3] = 0;
    statistics[4] = 0;
    return memset(&osal_queue_state, 0, 528);
}

int osal_dynamic_id(word flags, word owner, word argument) {
    word caller = (word)__builtin_return_address(0);
    if (!argument) return -1024;
    if (flags & 2) return u_osal_dynamic_id(flags, owner, argument);
    dynamic_bank *bank = flags & 16 ? &osal_dynamic_sem :
                         flags & 4 ? &osal_dynamic_broadcast : &osal_dynamic_queue;
    osal_lock(&bank->lock);
    int result = 0;
    if (flags & 64) {
        /* This branch receives the encoded ID value, not an output pointer. */
        word id = argument & 0x7fff, first = bank->first;
        if (id < first || id >= first + bank->count) result = -1024;
        else {
            if (flags & 16) {
                semaphore *item = get_bsem(id);
                if (!item) { result = -1023; goto done; }
                first = bank->first;
                item->diagnostic = 0;
            } else {
                route_queue *queue = osal_route_lookup(id);
                if (!queue) {
                    queue = osal_route_create(id);
                    if (!queue) { result = -1023; goto done; }
                    first = bank->first;
                }
                queue->pool = (void *)0;
            }
            word offset = id - first;
            bank->bitmap[offset >> 5] &= ~(1u << (offset & 31));
        }
    } else {
        word count = bank->count >> 5, index = 0;
        while (index < count && bank->bitmap[index] == 0xffffffffu) ++index;
        if (index == count) { result = -1023; goto done; }
        word bit = 31u - (word)__builtin_clz(~bank->bitmap[index]);
        word *output = (word *)argument;
        *output = (owner << 16) | 0x8000 | (bank->first + (index << 5) + bit);
        if ((flags & 4) && osal_set_msgq_broadcast_mode(*output)) {
            result = -1023;
            goto done;
        }
        word id = bank->first + (index << 5) + bit;
        if (flags & 16) {
            semaphore *item = get_bsem(id);
            if (!item) { result = -1023; goto done; }
            item->tag = *output >> 16;
            item->diagnostic = caller;
        } else {
            route_queue *queue = osal_route_lookup(id);
            if (!queue) queue = osal_route_create(id);
            if (!queue) { result = -1023; goto done; }
            queue->pool = (void *)*output;
            if (!(queue->flags & 1)) queue->active = (void *)caller;
        }
        bank->bitmap[index] |= 1u << bit;
        word record[2] = {flags, *output};
        osal_admin_record_event(2, record, 8);
    }
done:
    osal_unlock(&bank->lock);
    return result;
}
