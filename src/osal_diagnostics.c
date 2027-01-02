/* Ordinary diagnostic rendering from supplied libosal_uipc.so.
 * Complete entries: stream 0x1a5c, bitmap 0x3100, bsem_dump 0x2e00,
 * msgq_dump 0x4598, did_dump 0x4948, fblock_dump 0x4bb4, vpool_dump 0x4da0.
 * The formatting and malloc/free calls retain their original boundaries.
 * Registry scans include every ID below 0x8000 even when output is full.
 */
typedef unsigned word;
typedef unsigned char byte;
typedef unsigned short half;

typedef struct block { struct block *next; word size; } block;
typedef struct fixed_pool {
    word lock; block *first; void *waiting, *base;
    word capacity, available, minimum;
} fixed_pool;
typedef struct variable_pool {
    word lock; block *first; void *base; word capacity;
    void *waiting; word available, minimum;
} variable_pool;
typedef struct dynamic_bank { word lock, first, count; word *bitmap; } dynamic_bank;
typedef struct queue {
    word lock; byte flags, allocation_flags; half references;
    void *waiting, *first, *last, *active, *synchronous, *pool;
} queue;
typedef struct semaphore {
    word lock; half held, tag; void *waiting; word owner, diagnostic;
} semaphore;
typedef struct table { void *slot[8]; } table;
typedef struct semaphore_registry {
    word direct_lock; semaphore *direct[64];
    word indirect_lock; table *indirect[64];
} semaphore_registry;
typedef struct stream {
    word offset, requested, remaining; byte *buffer; byte output[];
} stream;
_Static_assert(sizeof(fixed_pool) == 28 && sizeof(variable_pool) == 28 &&
    sizeof(dynamic_bank) == 16 && sizeof(queue) == 32 && sizeof(semaphore) == 20 &&
    sizeof(semaphore_registry) == 520 && sizeof(stream) == 16, "ARM32 diagnostic ABI");

extern fixed_pool osal_fblock_state;
extern variable_pool vpool;
extern dynamic_bank osal_dynamic_sem, osal_dynamic_broadcast, osal_dynamic_queue;
extern semaphore_registry osal_semaphore_state;
extern int osal_lock(void *), osal_unlock(void *);
extern queue *osal_route_lookup(word);
extern int osal_control_queue_status(word, word *);
extern semaphore *get_bsem(word);
extern int osal_semaphore_status(word, word *);
extern int osal_get_uipc_stat(word *);
extern int snprintf(char *, word, const char *, ...);
extern void *malloc(word), *memcpy(void *, const void *, word);
extern void free(void *);

/* Only complete writes contribute to the returned count. A negative format
 * result is accepted by the supplied signed comparisons, not sanitized. */
static word literal(byte *output, word capacity, const char *format) {
    if ((int)capacity <= 0) return 0;
    int result = snprintf((char *)output, capacity, format);
    return result >= (int)capacity ? 0 : (word)result;
}

int osal_diagnostic_bitmap(word count, word **bitmap, byte *output, word capacity) {
    word free_count = 0, words = count >> 5;
    if (words) {
        word *bits = *bitmap;
        for (word index = 0; index < words; ++index) {
            word value = bits[index];
            if (!value) free_count += 32;
            else if (value != 0xffffffffu) {
                for (word bit = 0; bit < 32; ++bit)
                    if (!(value & (1u << bit))) ++free_count;
            }
        }
    }
    if ((int)capacity <= 0) return 0;
    int result = snprintf((char *)output, capacity, "A=%d F=%d\n", count, free_count);
    return result >= (int)capacity ? 0 : result;
}

int did_dump(byte *output, word capacity) {
    word length = literal(output, capacity, "SEM\t");
    length += (word)osal_diagnostic_bitmap(osal_dynamic_sem.count,
        &osal_dynamic_sem.bitmap, output + length, capacity - length);
    length += literal(output + length, capacity - length, "BMSGQ\t");
    length += (word)osal_diagnostic_bitmap(osal_dynamic_broadcast.count,
        &osal_dynamic_broadcast.bitmap, output + length, capacity - length);
    length += literal(output + length, capacity - length, "MSGQ\t");
    length += (word)osal_diagnostic_bitmap(osal_dynamic_queue.count,
        &osal_dynamic_queue.bitmap, output + length, capacity - length);
    return (int)length;
}

int fblock_dump(byte *output, word capacity) {
    osal_lock(&osal_fblock_state);
    word blocks = 0;
    for (block *item = osal_fblock_state.first; item; item = item->next) ++blocks;
    osal_unlock(&osal_fblock_state);
    if ((int)capacity <= 0) return 0;
    int result = snprintf((char *)output, capacity, "(%d) free=%d\n",
        osal_fblock_state.capacity - osal_fblock_state.minimum, blocks << 5);
    return result >= (int)capacity ? 0 : result;
}

int vpool_dump(variable_pool *pool, byte *output, word capacity) {
    osal_lock(pool);
    word length = 0;
    if ((int)capacity > 0) {
        int result = snprintf((char *)output, capacity, "(%d)",
                              pool->capacity - pool->minimum);
        if (result < (int)capacity) length = (word)result;
    }
    block *item = pool->first;
    if (!item) length += literal(output + length, capacity - length, "\n");
    else do {
        word remaining = capacity - length;
        if ((int)remaining > 0) {
            int result = snprintf((char *)output + length, remaining,
                                  "\t%p %d\n", item, item->size);
            if (result < (int)remaining) length += (word)result;
        }
        item = item->next;
    } while (item);
    osal_unlock(pool);
    return (int)length;
}

int msgq_dump(byte *output, word capacity) {
    word length = literal(output, capacity, "ID(Hex)\tM C S B L A F W\n");
    for (word id = 0; id < 0x8000; ++id) {
        queue *item = osal_route_lookup(id);
        if (!item) continue;
        word status[4];
        if (osal_control_queue_status(id, status)) continue;
        word remaining = capacity - length;
        if ((int)remaining > 0) {
            int result = snprintf((char *)output + length, remaining,
                "%X\t%d %d %d %d %d %d %d %d", id,
                status[0], status[1], status[3], status[2],
                !(item->flags & 4), (int)(short)item->references,
                (item->allocation_flags >> 1) & 1, item->allocation_flags & 1);
            if (result < (int)remaining) length += (word)result;
        }
        if (item->flags & 8) {
            remaining = capacity - length;
            if ((int)remaining > 0) {
                int result = snprintf((char *)output + length, remaining,
                    " %04lx %lx", (int)(short)((word)item->pool >> 16), item->active);
                if (result < (int)remaining) length += (word)result;
            }
        }
        length += literal(output + length, capacity - length, "\n");
    }
    return (int)length;
}

static int semaphore_present(word id) {
    if (id <= 63) return osal_semaphore_state.direct[id] != (void *)0;
    osal_lock(&osal_semaphore_state.indirect_lock);
    table *first = osal_semaphore_state.indirect[(id >> 9) & 63];
    table *second = first ? first->slot[(id >> 6) & 7] : (void *)0;
    table *third = second ? second->slot[(id >> 3) & 7] : (void *)0;
    int result = third && third->slot[id & 7];
    osal_unlock(&osal_semaphore_state.indirect_lock);
    return result;
}

int bsem_dump(byte *output, word capacity) {
    word length = literal(output, capacity, "ID(Hex)\tL W O\n");
    for (word id = 0; id < 0x8000; ++id) {
        if (!semaphore_present(id)) continue;
        word status[3];
        if (osal_semaphore_status(id, status)) continue;
        semaphore *item = get_bsem(id);
        word remaining = capacity - length;
        if ((int)remaining > 0) {
            int result = snprintf((char *)output + length, remaining,
                "%X\t%d %d %d %04x %lx\n", id, status[0], status[2], status[1],
                item->tag, item->diagnostic);
            if (result < (int)remaining) length += (word)result;
        }
    }
    return (int)length;
}

int osal_worker_diagnostic_read(stream *state) {
    byte *buffer;
    if (!state->offset) {
        buffer = malloc(0x3ff8);
        word status[5];
        osal_get_uipc_stat(status);
        int first = snprintf((char *)buffer + 4, 0x3ff0, "\n[] Resource\n");
        word length = first <= 0x3fef ? (word)first : 0;
        word capacity = 0x3ff0 - length;
        int result = snprintf((char *)buffer + 4 + length, capacity,
            "msgqs\t%d\nsems\t%d\nmsgs\t%d\ncbs\t%d\nmisc\t%d\n",
            status[0], status[3], status[1], status[2], status[4]);
        if (result < (int)capacity) length += (word)result;
        length += literal(buffer + 4 + length, 0x3ff0 - length, "- fblock\n");
        length += (word)fblock_dump(buffer + 4 + length, 0x3ff0 - length);
        length += literal(buffer + 4 + length, 0x3ff0 - length, "- normal vblock\n");
        length += (word)vpool_dump(&vpool, buffer + 4 + length, 0x3ff0 - length);
        length += literal(buffer + 4 + length, 0x3ff0 - length, "- dynamic ids\n");
        length += (word)did_dump(buffer + 4 + length, 0x3ff0 - length);
        length += literal(buffer + 4 + length, 0x3ff0 - length, "\n[] LMSGQ\n");
        length += (word)msgq_dump(buffer + 4 + length, 0x3ff0 - length);
        length += literal(buffer + 4 + length, 0x3ff0 - length, "\n[] LSEM\n");
        length += (word)bsem_dump(buffer + 4 + length, 0x3ff0 - length);
        /* Preserve publication order if the generated-buffer header faults:
         * the stock stores its pointer before the header and remaining count. */
        volatile stream *published = state;
        published->buffer = buffer;
        *(volatile word *)buffer = length;
        published->remaining = length;
    } else buffer = state->buffer;
    word count = (int)state->remaining >= (int)state->requested ?
                 state->requested : state->remaining;
    memcpy(state->output, buffer + 4 + state->offset, count);
    state->remaining -= count;
    state->offset += count;
    if ((int)state->remaining <= 0) {
        free(buffer);
        state->buffer = (void *)0;
        state->requested = count;
        return 0;
    }
    state->requested = count;
    return (int)state->remaining;
}
