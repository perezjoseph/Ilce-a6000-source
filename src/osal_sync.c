/* Supplied libosal_uipc.so synchronization primitives: lock 0x4e5c,
 * unlock 0x4ec8, sleep 0x4efc and wakeup 0x4f98. Kernel futex effects,
 * errno and diagnostic output remain external. Atomic operations and DMB
 * instructions are part of these reconstructed bodies.
 */
typedef unsigned word;
extern int syscall(word, word *, word, word, void *);
extern int *__errno_location(void);
extern int printf(const char *, ...);

static word enter_lock(word *lock) {
    word old = __atomic_load_n(lock, __ATOMIC_RELAXED);
    while (!__atomic_compare_exchange_n(lock, &old, (old | 0x80000000u) + 1,
                                         1, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) {}
    return old;
}

int osal_lock(word *lock) {
    word old = enter_lock(lock);
    int result = old | 0x80000000u;
    if ((int)old < 0) {
        for (;;) {
            old = __atomic_fetch_or(lock, 0x80000000u, __ATOMIC_RELAXED);
            if ((int)old >= 0) break;
            result = syscall(240, lock, 128, old | 0x80000000u, (void *)0);
        }
    }
    __asm__ volatile ("dmb sy" ::: "memory");
    return result;
}

int osal_unlock(word *lock) {
    __asm__ volatile ("dmb sy" ::: "memory");
    word old = __atomic_load_n(lock, __ATOMIC_RELAXED);
    word next;
    do {
        next = (old & 0x7fffffffu) - 1;
    } while (!__atomic_compare_exchange_n(lock, &old, next, 1,
                                          __ATOMIC_RELAXED, __ATOMIC_RELAXED));
    return next ? syscall(240, lock, 129, 1, (void *)0) : (int)old;
}

int do_sleep_tmo(word *state, word timeout) {
    word timespec[2];
    word *pointer = (void *)0;
    if (timeout != 0xffffffffu) {
        timespec[0] = timeout / 1000;
        timespec[1] = (timeout - 1000 * timespec[0]) * 1000000;
        pointer = timespec;
    }
    for (;;) {
        int result = syscall(240, state, 128, 0, pointer);
        if (result < 0) result = *__errno_location();
        if (!result) return 0;
        if (*state) return 0;
        if (result == 4) continue;
        if (result != 110) printf("%s: strange err=%d\n", "do_sleep_tmo", result);
        return -1022;
    }
}

int wakeup(word *state) {
    *state = 1;
    return syscall(240, state, 129, 1, (void *)0);
}
