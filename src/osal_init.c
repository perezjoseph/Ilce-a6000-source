/* Supplied libosal_uipc initialization/exit: do_init 0x1f84, cleanup
 * 0x1e68/0x1e88, atfork child 0x2130, init 0x2160 and exit 0x217c.
 * Driver mappings, pthread operations and loader DSO identity are external.
 * Worker startup/body and diagnostic streams are not reconstructed here.
 */
typedef unsigned word;
typedef unsigned char byte;
struct uipc_configuration {
    int descriptor;
    word options, options_size, backing, backing_size, variable_size;
    word workers, callback_queue, next_worker;
};
_Static_assert(sizeof(struct uipc_configuration) == 36, "uconf ARM32 ABI");
extern volatile struct uipc_configuration uconf;
extern byte *uipc_opt;

/* Private pthread mutex at stock 0xe2e8. Its implementation remains external. */
word osal_init_mutex[6];
/* Loader-owned word corresponding to the supplied DSO handle at 0xe2ac. */
extern void *osal_init_dso_handle;

extern int open(const char *, int, ...), close(int), fcntl(int, int, ...);
extern int ioctl(int, word, void *), *__errno_location(void);
extern void *mmap(void *, word, int, int, int, word);
extern int munmap(void *, word), printf(const char *, ...);
extern void perror(const char *), free(void *);
extern int pthread_mutex_init(void *, const void *);
extern int pthread_mutex_lock(void *), pthread_mutex_unlock(void *);
extern word pthread_self(void);
extern int pthread_cancel(word), pthread_join(word, void **), pthread_detach(word);
extern int __register_atfork(void (*)(void), void (*)(void), void (*)(void), void *);
extern void fblock_init(void *, word);
extern void osal_vpool_initialize_region(void *, word, word);
extern void *reset_msgq(void), *reset_bsem(void);

int osal_init_unmap_backing(void) {
    return munmap((void *)uconf.backing, uconf.backing_size);
}

int osal_init_unmap_options(void) {
    return munmap((void *)uconf.options, uconf.options_size);
}

int do_init(void) {
    int descriptor = open("/dev/uipc", 2);
    uconf.descriptor = descriptor;
    if (descriptor < 0) {
        perror("open /dev/uipc error: ");
        return -1;
    }

    word information[4];
    word request[2] = {0, (word)information};
    int result;
    do {
        result = ioctl(uconf.descriptor, 0x80000010U, request);
        if (result == -1) result = (int)(0U - (word)*__errno_location());
    } while (result == -1021);
    if (result != 0) {
        perror("ioctl :");
        goto close_failure;
    }
    uconf.options_size = information[0];
    uconf.backing_size = information[1];
    uconf.variable_size = information[2];
    uconf.callback_queue = information[3];
    (void)fcntl(uconf.descriptor, 2, 1);
    word mapped = (word)mmap((void *)0, uconf.options_size, 3, 1,
                             uconf.descriptor, 0);
    uconf.options = mapped;
    if (mapped == ~0U) {
        perror("mmap error: ");
        goto close_failure;
    }
    uipc_opt = (byte *)mapped;

    word backing = uconf.backing;
    word total = uconf.backing_size, variable = uconf.variable_size;
    if (!backing) {
        backing = (word)mmap((void *)0, total, 3, 0x22, 0, 0);
        uconf.backing = backing;
        if (backing == ~0U) {
            perror("mmap error: ");
            uconf.backing = 0;
            (void)osal_init_unmap_options();
            goto close_failure;
        }
    }
    word fixed = total - variable;
    fblock_init((void *)backing, fixed);
    osal_vpool_initialize_region((void *)uconf.backing, fixed, uconf.variable_size);
    result = pthread_mutex_init(osal_init_mutex, (void *)0);
    if (result != 0) {
        (void)printf("[U]**UIPC ERROR** %s: pthread_mutex_init = %d\n", "do_init", result);
        (void)osal_init_unmap_backing();
        (void)osal_init_unmap_options();
        goto close_failure;
    }
    word workers = uconf.workers;
    if (workers) {
        free((void *)workers);
        uconf.workers = 0;
    }
    uconf.next_worker = 0;
    return 0;

close_failure:
    (void)close(uconf.descriptor);
    return -1;
}

int osal_init_after_fork(void) {
    (void)osal_init_unmap_options();
    (void)close(uconf.descriptor);
    (void)reset_msgq();
    (void)reset_bsem();
    return do_init();
}

int osal_init_register_fork(void (*prepare)(void), void (*parent)(void),
                            void (*child)(void)) {
    return __register_atfork(prepare, parent, child, osal_init_dso_handle);
}

int u_uipc_init(void) {
    (void)osal_init_register_fork((void *)0, (void *)0,
                                 (void (*)(void))osal_init_after_fork);
    return do_init();
}

int u_osal_init(void) {
    (void)u_uipc_init();
    return 0;
}

int u_uipc_exit(void) {
    (void)pthread_mutex_lock(osal_init_mutex);
    if (uconf.workers) {
        for (int index = 0; index < *(volatile int *)(uipc_opt + 16); ++index) {
            word thread = ((volatile word *)uconf.workers)[index];
            if (!thread) continue;
            if (thread == pthread_self()) {
                (void)pthread_detach(thread);
                (void)printf("[U]**UIPC ERROR** %s: exit() from proxy thread!\n",
                             "destroy_proxy_thread");
            } else if (pthread_cancel(thread) == 0) {
                (void)pthread_join(((volatile word *)uconf.workers)[index], (void *)0);
            } else {
                (void)printf("[U]**UIPC ERROR** %s: cancel proxy thread error!\n",
                             "destroy_proxy_thread");
            }
        }
    }
    (void)pthread_mutex_unlock(osal_init_mutex);
    (void)osal_init_unmap_backing();
    (void)osal_init_unmap_options();
    return close(uconf.descriptor);
}

int u_osal_exit(void) { return u_uipc_exit(); }
