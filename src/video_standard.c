typedef unsigned char byte;
extern void backup_read(unsigned key, byte *value);
unsigned video_standard(byte input) {
    if (input != 255) return input;
    byte value;
    backup_read(0x010704fd, &value);
    return value < 2 ? 1 - value : 0;
}
