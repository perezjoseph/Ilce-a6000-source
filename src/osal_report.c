/* Private event/message reporter at 0x3f14 in supplied libosal_uipc.so.
 * The public transport routines remain separate callees. In particular, a
 * fallback notification does not replace the original allocation/send error.
 */
typedef unsigned word;
typedef unsigned short half;
typedef unsigned char byte;
typedef struct report_header {
    half kind, category;
    word event, length, reserved, timestamp_low, timestamp_high;
} report_header;
_Static_assert(sizeof(report_header) == 24, "ARM32 report header ABI");
extern int osal_valloc_msg_wait(word, byte **, word, word);
extern int osal_snd_sync_direct(word, void *);
extern int osal_snd_msg(word, byte *), osal_snd_sync_msg(word, byte *);
extern int osal_free_msg(word, byte *);
extern void *memcpy(void *, const void *, word);

static void timestamp(report_header *header) {
    word request[8] = {32, 0, 0, 0, 0, 0, 0, 0};
    osal_snd_sync_direct(0x910042, request);
    header->timestamp_low = request[6];
    header->timestamp_high = request[7];
}

int osal_admin_record_event(word event, const void *data, word length) {
    if (!data || !length) return -1024;
    byte *message;
    int result = osal_valloc_msg_wait(0x8f013a, &message, length + 32u, 0);
    if (!result) {
        report_header *header = (report_header *)message;
        header->kind = 2;
        header->category = 0x3f;
        header->event = event;
        header->length = length;
        header->timestamp_low = 0;
        header->timestamp_high = 0;
        timestamp(header);
        memcpy(message + 24, data, length);
        *(word *)(message - 4) = 0x8f013a;
        result = osal_snd_msg(0x8f013a, message);
        if (!result) return 0;
    }
    int fallback = osal_valloc_msg_wait(0x8f0313, &message, 32, 0);
    if (!fallback) {
        report_header *header = (report_header *)message;
        header->kind = 15;
        header->category = 0x3f;
        header->event = event;
        header->length = 0;
        header->timestamp_low = 0;
        header->timestamp_high = 0;
        timestamp(header);
        *(word *)(message - 4) = 0x8f013a;
        osal_snd_sync_msg(0x8f0313, message);
        osal_free_msg(0x8f0313, message);
    }
    return result;
}
