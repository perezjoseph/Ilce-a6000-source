/* Message-log record builder at 0x4068 in supplied libosal_uipc.so.
 * Input is the 12-byte message header preceding the user payload. The
 * private reporter is a separately reconstructed callee, not a log sink.
 */
typedef unsigned word;
typedef unsigned short half;
typedef unsigned char byte;
typedef struct message_log_record {
    word identifier, destination;
    half flags, capacity;
    word first, second;
} message_log_record;
_Static_assert(sizeof(message_log_record) == 20, "ARM32 message-log ABI");
extern int osal_admin_record_event(word, const void *, word);

int osal_route_log(word id, const void *header, int synchronous, int references) {
    const byte *bytes = header;
    const word *words = header;
    message_log_record record;
    record.identifier = id;
    record.destination = words[2];
    record.flags = (half)(((word)references << 1) | (synchronous != 0));
    record.capacity = bytes[4] ? (half)((word)bytes[4] << 5) : 32;
    record.first = words[3];
    record.second = words[4];
    return osal_admin_record_event(0, &record, 20);
}
