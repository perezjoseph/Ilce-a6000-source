typedef unsigned char byte;
typedef unsigned short half;
typedef unsigned word;

extern void audio_message_construct(void *object);
extern void audio_message_destroy(void *object);
extern int dataflow_set(void *object, const byte *message, half length);
extern word audio_queue(void);
extern unsigned audio_complete(void *object, word queue, word destination, word code);

enum {
    ADF_SET_PATH = 0x0102,
    ADF_SET_OUTPUT = 0x0301,
    ADF_SET_VOLUME = 0x0311,
    ADF_SET_ANTI_CLIPPING = 0x0313,
    ADF_DESTINATION = 0x58003f,
    ADF_COMPLETION = 0x8000,
};

static unsigned send_audio_setting(half command, byte setting) {
    word object[68];
    const byte message[12] = {
        0x04, 0x20, (byte)command, (byte)(command >> 8),
        0x0c, 0x00, 0x01, 0x00, setting, 0x00, 0x00, 0x00,
    };
    unsigned result = 0;
    audio_message_construct(object);
    if (dataflow_set(object, message, sizeof(message)) == 0)
        result = audio_complete(object, audio_queue(), ADF_DESTINATION, command | ADF_COMPLETION);
    audio_message_destroy(object);
    return result;
}

unsigned audio_start(const byte *settings) {
    if (!send_audio_setting(ADF_SET_PATH, 0xa1))
        return 1;
    // The stock entry reads one setting byte after the path request succeeds.
    byte anti_clipping = settings[0];
    if (anti_clipping > 1)
        return 2;
    if (!send_audio_setting(ADF_SET_ANTI_CLIPPING, anti_clipping))
        return 3;
    return 0;
}

unsigned audio_stop(void) {
    if (!send_audio_setting(ADF_SET_PATH, 0))
        return 1;
    if (!send_audio_setting(ADF_SET_OUTPUT, 0))
        return 2;
    if (!send_audio_setting(ADF_SET_VOLUME, 1))
        return 3;
    if (!send_audio_setting(ADF_SET_ANTI_CLIPPING, 0))
        return 4;
    return 0;
}
