// ILCE-6000 3.21 AVBB_SCN_START_HDMI, Thumb entry 0x257c.
// Recovered control flow. Helper bodies and diagnostic output are separate.
typedef unsigned char byte;
extern int video(void), audio_free(void), audio(void), subvideo(void);
extern void backup_read(unsigned key, byte *value);
extern int cable(byte), resolution(byte), format3d(byte), operating3d(byte);

int scenario_run(const byte *input, int length) {
    if (length != 5) return -1;
    byte mode = input[0], secondary, format = 0;
    if (!video()) return 1;
    if (!audio_free()) return 2;
    if (!audio()) return 3;
    backup_read(0x10a0000, &secondary);
    if (secondary == 1 && !subvideo()) return 7;
    if (!cable(0)) return 4;
    if (mode == 5 || mode == 6) {
        format = mode - 4;
        mode = 2;
    }
    if (!resolution((byte)(mode + 1))) return 5;
    if (secondary == 1) {
        if (!format3d(format)) return 8;
        if (!operating3d(format != 0)) return 9;
    }
    return cable(1) ? 0 : 6;
}
