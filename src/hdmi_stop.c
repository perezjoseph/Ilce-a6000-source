typedef unsigned char byte;
typedef unsigned short half;
typedef unsigned word;

extern void hdmi_message_construct(void *);
extern void hdmi_message_destroy(void *);
extern unsigned dataflow_set(void *, const byte *, half);
extern unsigned dataflow_set_global(void *, const byte *, half);
extern unsigned dataflow_source(void *, word);
extern word hdmi_queue(void);
extern unsigned hdmi_complete(void *, word, word, word);
extern void hdmi_sender_construct(void *);
extern void hdmi_sender_destroy(void *);
extern unsigned hdmi_sender_send(void *, word, void *);

/* This wrapper's success convention differs from the transport API: 1 succeeds. */
unsigned hdmi_stop_async(void *message, word source, word destination) {
    word sender;
    unsigned result = 0;
    hdmi_sender_construct(&sender);
    if (dataflow_source(message, source) == 0 &&
        hdmi_sender_send(&sender, destination, message) == 0)
        result = 1;
    hdmi_sender_destroy(&sender);
    return result;
}

static unsigned audio_setting(half command, byte first, byte second) {
    word object[68];
    const byte message[12] = {
        4, 0x20, (byte)command, (byte)(command >> 8),
        12, 0, 1, 0, first, second, 0, 0,
    };
    unsigned result = 0;
    hdmi_message_construct(object);
    if (dataflow_set(object, message, sizeof(message)) == 0)
        result = hdmi_complete(object, hdmi_queue(), 0x58003f, command | 0x8000);
    hdmi_message_destroy(object);
    return result;
}

unsigned hdmi_stop_path(byte setting) {
    return audio_setting(0x0102, setting, 0);
}

unsigned hdmi_stop_input(byte first, byte second) {
    return audio_setting(0x0401, first, second);
}

unsigned hdmi_stop_output(half setting) {
    return audio_setting(0x0301, (byte)setting, 0);
}

unsigned hdmi_stop_anti_clip(byte setting) {
    return audio_setting(0x0313, setting, 0);
}

unsigned hdmi_stop_detect_jack(half setting) {
    return audio_setting(0x0303, (byte)setting, 0);
}

unsigned hdmi_stop_line_out(byte kind, byte standard, byte setting, byte option) {
    word object[68];
    byte message[180];
    unsigned result = 0;
    hdmi_message_construct(object);
    if (kind <= 3) {
        message[0] = 1; message[1] = 0x20;
        message[2] = 6; message[3] = 1;
        message[4] = 180; message[5] = 0;
        message[6] = 1; message[7] = 0;
        message[8] = kind == 1;
        message[9] = kind == 3 ? setting : 0;
        message[10] = kind == 2;
        message[11] = 0; message[12] = 0;
        message[13] = standard; message[14] = 0;
        message[15] = option;
        for (unsigned i = 16; i < 20; ++i)
            message[i] = 0;
        /* Stock leaves bytes 20..179 untouched in this stack frame. */
        if (dataflow_set(object, message, sizeof(message)) == 0)
            result = hdmi_complete(object, hdmi_queue(), 0x59000e, 0x1106);
    }
    hdmi_message_destroy(object);
    return result;
}

unsigned hdmi_stop_cable(byte setting) {
    word object[68];
    const byte message[5] = {0xff, 0xff, 0xff, 1, setting};
    unsigned result = 0;
    hdmi_message_construct(object);
    if (dataflow_set_global(object, message, sizeof(message)) == 0)
        result = hdmi_stop_async(object, hdmi_queue(), 0x28017d);
    hdmi_message_destroy(object);
    return result;
}

unsigned hdmi_stop(void) {
    if (!hdmi_stop_cable(0))
        return 6;
    if (!hdmi_stop_line_out(0, 0, 0, 0))
        return 1;
    if (!hdmi_stop_output(0))
        return 2;
    if (!hdmi_stop_detect_jack(0))
        return 3;
    if (!hdmi_stop_path(0))
        return 4;
    if (!hdmi_stop_anti_clip(0))
        return 5;
    if (!hdmi_stop_input(0, 2))
        return 6;
    return 0;
}
