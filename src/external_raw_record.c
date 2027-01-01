// Independently reconstructed from CAMERA_SCN_EXTERNAL_RAW_RECORD.so 3.21.
// Diagnostics are omitted. OSAL allocation return values are ignored by stock;
// the caller must supply the same valid message pointer even on that test path.
typedef unsigned char byte;

extern int allocate(unsigned, byte **, unsigned, unsigned);
extern int send_msg(unsigned, byte *);
extern int receive(unsigned, byte **, unsigned);
extern int release(unsigned, byte *);
extern void set_source(byte *, unsigned);

int external_raw_output(unsigned mode, unsigned function_id, byte argument,
                        unsigned value) {
    const unsigned destination = 0x30001, source = 0xdc0000;
    byte *message;
    (void)function_id; // Used only by the omitted diagnostic records.
    allocate(destination, &message, 20, 1);
    set_source(message, source);
    message[0] = 5;
    message[2] = 0xbd;
    message[3] = 0x40;
    message[8] = (byte)mode;
    message[9] = argument;
    message[10] = (byte)value;
    message[11] = (byte)(value >> 8);
    message[12] = (byte)(value >> 16);
    message[13] = (byte)(value >> 24);
    if (send_msg(destination, message) != 0) return 0;
    if (receive(source, &message, 5000) != 0) return 0;
    int accepted = message[0] != 1 ||
                   (message[2] == 0xbd && message[3] == 0x40);
    int freed = release(source, message);
    return accepted && freed == 0;
}

int external_raw_record(byte *arguments, int length) {
    if (length != 12) return -1;
    unsigned operation = (unsigned)arguments[0] |
                         (unsigned)arguments[1] << 8 |
                         (unsigned)arguments[2] << 16 |
                         (unsigned)arguments[3] << 24;
    unsigned value = (unsigned)arguments[8] |
                     (unsigned)arguments[9] << 8 |
                     (unsigned)arguments[10] << 16 |
                     (unsigned)arguments[11] << 24;
    int result = 1;
    if (operation < 4)
        result = external_raw_output(operation, operation + 1,
                                     arguments[4], value);
    arguments[0] = (byte)result;
    return 1;
}
