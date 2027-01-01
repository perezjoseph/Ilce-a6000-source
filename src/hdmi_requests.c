// HDMI global requests recovered from AVBB_SCN_START_HDMI.so.
typedef unsigned char byte;
typedef unsigned short half;
typedef unsigned word;

extern void hdmi_message_construct(void *);
extern void hdmi_message_destroy(void *);
extern int dataflow_set_global(void *, const byte *, half);
extern word hdmi_queue(void);
extern unsigned hdmi_global_complete(void *, word, word, word);

static unsigned setting(half command, half completion, byte value, byte resolution) {
    word object[68];
    byte request[12];
    half length = resolution ? 12 : 10;
    request[0] = 0; request[1] = 0x25;
    request[2] = command; request[3] = command >> 8;
    request[4] = length; request[5] = 0;
    request[6] = 1; request[7] = 0;
    request[8] = value;
    if (resolution) {
        request[9] = value;
        request[10] = 0; request[11] = 0;
    }
    // The two 3D request constructors leave request[9] untouched.
    unsigned result = 0;
    hdmi_message_construct(object);
    if (!dataflow_set_global(object, request, length))
        result = hdmi_global_complete(object, hdmi_queue(), 0x9a015a, completion);
    hdmi_message_destroy(object);
    return result;
}

unsigned hdmi_set_resolution(byte value) { return setting(0x101, 0x8101, value, 1); }
unsigned hdmi_set_3d_format(byte value) { return setting(0x10c, 0x800c, value, 0); }
unsigned hdmi_set_3d_mode(byte value) { return setting(0x10d, 0x810d, value, 0); }
