/* ILCE-6000 3.21 START_HDMI pin requests and completion interpretation. */
typedef unsigned char byte;
typedef unsigned short half;
typedef unsigned word;

extern void hdmi_message_construct(void *);
extern void hdmi_message_destroy(void *);
extern int dataflow_set(void *, const byte *, half);
extern word hdmi_queue(void);
extern unsigned video_completion_base(byte *, void *, word, word, word, byte);

static word read32(const byte *p) {
    return (word)p[0] | ((word)p[1] << 8) |
           ((word)p[2] << 16) | ((word)p[3] << 24);
}

unsigned hdmi_pin_complete(void *request, word queue, word destination, word code) {
    byte result[84];
    if (!video_completion_base(result, request, queue, destination, code, 0))
        return 0;
    return read32(result + 16) == 0;
}

unsigned hdmi_pin_get_complete(void *request, word queue, word destination, word code) {
    byte result[84];
    if (!video_completion_base(result, request, queue, destination, code, 0))
        return 0;
    return read32(result + 20) == 0 && read32(result + 12) == 1;
}

static unsigned request_connect(word type, word producer, word destination) {
    word object[68];
    const word frame[10] = {
        0x00011000, 0x00020028,
        type, 2, 0, producer,
        type, 1, 0, 0x009a015a,
    };
    unsigned result = 0;
    hdmi_message_construct(object);
    if (dataflow_set(object, (const byte *)frame, sizeof(frame)) == 0)
        result = hdmi_pin_complete(object, hdmi_queue(), destination, 0x8001);
    hdmi_message_destroy(object);
    return result;
}

unsigned hdmi_connect_video(void) {
    return request_connect(4, 0x0059000e, 0x0059000e);
}

unsigned hdmi_connect_subvideo(void) {
    /* The frame producer stays the main VDF; the destination has bit 31 set. */
    return request_connect(4, 0x0059000e, 0x8059000e);
}

unsigned hdmi_connect_audio(void) {
    return request_connect(5, 0x0058003f, 0x0058003f);
}

static unsigned audio_request(half command) {
    word object[68];
    const word frame[5] = {
        ((word)command << 16) | 0x1000, 0x00020014, 5, 2, 0,
    };
    unsigned result = 0;
    hdmi_message_construct(object);
    if (dataflow_set(object, (const byte *)frame, sizeof(frame)) == 0) {
        if (command == 0)
            result = hdmi_pin_get_complete(object, hdmi_queue(), 0x0058003f, 0x8000);
        else
            result = hdmi_pin_complete(object, hdmi_queue(), 0x0058003f, 0x8002);
    }
    hdmi_message_destroy(object);
    return result;
}

unsigned hdmi_get_audio(void) {
    return audio_request(0);
}

unsigned hdmi_disconnect_audio(void) {
    return audio_request(2);
}

unsigned hdmi_check_disconnect_audio(void) {
    if (hdmi_get_audio())
        return 1;
    return hdmi_disconnect_audio();
}
