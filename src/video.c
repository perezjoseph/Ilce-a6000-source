typedef unsigned char byte;
extern byte video_standard(byte);
extern int video_output(byte, byte, byte, byte);
extern int video_send(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);
int scenario_run(const byte *input, int length) {
#ifdef VIDEO_STOP
    (void)input; (void)length;
    byte standard = video_standard(255);
    if (!video_output(0, standard, 0, 0)) return 1;
    return video_send(0x660232, 1, 4, 0x501, 2, 0) ? 0 : 2;
#else
    if (length != 4) return -1;
    byte standard = video_standard(input[1]);
    if (!video_output(input[0], standard, input[2], input[3])) return 1;
    return video_send(0x660232, 1, 4, 0x501, 1, 0) ? 0 : 2;
#endif
}
