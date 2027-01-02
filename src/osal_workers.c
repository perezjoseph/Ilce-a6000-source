/* Supplied OSAL worker startup 0x1c8c and callback loop 0x1ea8.
 * Thread scheduling, pthread objects and driver callback delivery are external.
 * The diagnostic callback itself (0x1a5c) remains a separate dependency.
 */
typedef unsigned word;
typedef unsigned char byte;
struct uipc_configuration {
    int descriptor;
    word options, options_size, backing, backing_size, variable_size;
    word workers, callback_queue, next_worker;
};
extern volatile struct uipc_configuration uconf;
extern byte *uipc_opt;
extern word osal_init_mutex[6];
void *osal_worker_diagnostic_handle;
extern void osal_worker_diagnostic_read(void *, void *);
extern int osal_reg_sync_msg_queue_cb(word, void **, void (*)(void *, void *), void *);
extern int pthread_mutex_trylock(void *), pthread_mutex_unlock(void *);
extern int pthread_attr_init(void *), pthread_attr_destroy(void *);
extern int pthread_attr_setschedpolicy(void *, int);
extern int pthread_attr_setschedparam(void *, const int *);
extern int pthread_attr_setinheritsched(void *, int);
extern int pthread_create(word *, const void *, void *(*)(void *), void *);
extern int pthread_setcanceltype(int, int *);
extern void *malloc(word), *memset(void *, int, word);
extern int snprintf(char *, word, const char *, ...), prctl(int, ...);
extern int ioctl(int, word, void *), *__errno_location(void);
extern int printf(const char *, ...);
extern void abort(void) __attribute__((noreturn));

void *osal_worker_body(void *argument) {
    char name[20];
    (void)snprintf(name, sizeof(name), "%s_%d", "uipc_proxy", (int)(word)argument);
    (void)prctl(15, name, 0, 0, 0);
    volatile word record[4];
    memset((void *)record, 0, sizeof(record));
    record[3] = (word)argument;
    (void)pthread_setcanceltype(1, (void *)0);
    word request[2] = {0, (word)record};
    for (;;) {
        int result = ioctl(uconf.descriptor, 0x8000000dU, request);
        if (result == -1) result = (int)(0U - (word)*__errno_location());
        if (result == -1021) continue;
        if (result == 0) {
            ((void (*)(void *, void *))record[0])((void *)record[2], (void *)record[1]);
        } else {
            (void)printf("[U]**UIPC ERROR** %s: ioctl error %d\n", "__u_do_wait_cb", result);
        }
        request[0] = 0;
        request[1] = (word)record;
    }
}

static void attribute_failure(const char *message, int result) {
    (void)printf(message, "create_proxy_thread", result);
    (void)pthread_mutex_unlock(osal_init_mutex);
    abort();
}

int osal_control_start_callback_worker(void) {
    word previous = __atomic_fetch_add(&uconf.next_worker, 1, __ATOMIC_RELAXED);
    if (previous == 0) {
        (void)osal_reg_sync_msg_queue_cb(uconf.callback_queue,
            &osal_worker_diagnostic_handle, osal_worker_diagnostic_read, (void *)0);
    }
    int limit = *(volatile int *)(uipc_opt + 16);
    if (limit <= (int)previous) return limit;
    int result = pthread_mutex_trylock(osal_init_mutex);
    if (result != 0) return result;

    word workers = uconf.workers;
    /* Reload after trylock, then retain this options page across allocation.
     * Its count is read again after memset; the global pointer is not. */
    byte *options = uipc_opt;
    if (!workers) {
        word bytes = *(volatile word *)(options + 16) * 4U;
        void *handles = malloc(bytes);
        uconf.workers = (word)handles;
        /* The supplied body does not check a null allocation before memset. */
        memset(handles, 0, bytes);
    }
    limit = *(volatile int *)(options + 16);
    if (limit <= 0) return pthread_mutex_unlock(osal_init_mutex);
    workers = uconf.workers;
    int index;
    for (index = 0; index < limit; ++index) {
        if (((volatile word *)workers)[index] == 0) break;
    }
    if (index >= limit) return pthread_mutex_unlock(osal_init_mutex);

    word attributes[9];
    int priority = 6;
    result = pthread_attr_init(attributes);
    if (result != 0) attribute_failure(
        "[U]**UIPC ERROR** %s: pthread_attr_init() = %d\n", result);
    result = pthread_attr_setschedpolicy(attributes, 2);
    if (result != 0) attribute_failure(
        "[U]**UIPC ERROR** %s: pthread_attr_setschedpolicy() = %d\n", result);
    result = pthread_attr_setschedparam(attributes, &priority);
    if (result != 0) attribute_failure(
        "[U]**UIPC ERROR** %s: pthread_attr_setschedpara() = %d\n", result);
    result = pthread_attr_setinheritsched(attributes, 1);
    if (result != 0) attribute_failure(
        "[U]**UIPC ERROR** %s: pthread_attr_setinheritsched() = %d\n", result);
    result = pthread_create((word *)uconf.workers + index, attributes,
                             osal_worker_body, (void *)(word)index);
    if (result != 0) {
        (void)printf("[U]**UIPC ERROR** %s: pthread_create() = %d\n",
                     "create_proxy_thread", result);
        (void)pthread_attr_destroy(attributes);
        (void)pthread_mutex_unlock(osal_init_mutex);
        abort();
    }
    (void)pthread_attr_destroy(attributes);
    return pthread_mutex_unlock(osal_init_mutex);
}
