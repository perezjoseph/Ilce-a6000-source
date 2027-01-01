/* Independent reconstruction of the supplied libosal_uipc.so message ioctl
 * layer. Public u_osal_* entries: 0x2430, 0x247c, 0x2520, 0x256c,
 * 0x26e8 and 0x2740. The outer osal_* local-queue routing, initialization,
 * memory pools and mutex implementation are outside this source slice.
 */
typedef unsigned int uipc_word;
typedef unsigned char uipc_byte;
typedef void (*uipc_callback)(void *, void *);

/* The supplied export is 36 bytes; only its first (descriptor) word is read
 * by these wrappers. Initialization supplies this state separately.
 */
struct uipc_configuration { int descriptor; uipc_word fields[8]; } uconf;

extern int ioctl(int, uipc_word, void *);
extern int *__errno_location(void);

static int request(uipc_word operation, uipc_word *arguments) {
    int result;
    do {
        result = ioctl(uconf.descriptor, operation, arguments);
        if (result == -1)
            result = (int)(0u - (uipc_word)*__errno_location());
    } while (result == -1021);
    return result;
}

int u_osal_snd_msg(uipc_word destination, void *message) {
    uipc_word arguments[2] = {destination, (uipc_word)message};
    return request(0x80000004u, arguments);
}

int u_osal_snd_sync_direct(uipc_word destination, void *message) {
    uipc_word arguments[2] = {destination, (uipc_word)message};
    return request(0x80000006u, arguments);
}

int u_osal_free_msg(uipc_word destination, void *message) {
    uipc_word arguments[2] = {destination, (uipc_word)message};
    return request(0x8000000bu, arguments);
}

int u_osal_rcv_msg_tmo(uipc_word source, void **message, uipc_word timeout) {
    uipc_word parameters[2] = {(uipc_word)message, timeout};
    uipc_word arguments[2] = {source, (uipc_word)parameters};
    return request(0x80000007u, arguments);
}

int u_osal_valloc_msg_wait(uipc_word destination, void **message,
                          uipc_word size, uipc_word wait) {
    uipc_word parameters[3] = {(uipc_word)message, size, wait};
    uipc_word arguments[2] = {destination, (uipc_word)parameters};
    return request(0x8000000au, arguments);
}

int u_osal_snd_sync_msg(uipc_word destination, void *message) {
    uipc_word parameters[3] = {(uipc_word)message, 0, 0};
    uipc_word arguments[2] = {destination, (uipc_word)parameters};
    int result = request(0x80000005u, arguments);
    if (result != 0 || parameters[1] == 0)
        return result;
    ((uipc_callback)parameters[1])(message, (void *)parameters[2]);
    /* Only the outer descriptor is rebuilt after the callback. The callback
     * slot is not examined again after the second request completes.
     */
    arguments[0] = destination;
    arguments[1] = (uipc_word)parameters;
    return request(0x80000005u, arguments);
}

int osal_msg_size(const void *message) {
    if (!message) return -1024;
    const uipc_byte *header = (const uipc_byte *)message - 12;
    int size = header[4] ? ((int)header[4] << 5) - 12 : 20;
    return size - ((header[5] & 0x40) ? 24 : 0);
}

int osal_set_msg_pri(void *message, uipc_word priority) {
    if (!message || priority > 2) return -1024;
    uipc_byte *field = (uipc_byte *)message - 7;
    *field = (uipc_byte)((*field & 0xc0) | priority);
    return 0;
}

int osal_get_msg_pri(const void *message, uipc_word *priority) {
    if (!message || !priority) return -1024;
    *priority = ((const uipc_byte *)message)[-7] & 0x3f;
    return 0;
}
