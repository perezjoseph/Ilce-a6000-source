// CAMERA_SCN_MOVIE_REC_START, entry 0x870. Diagnostics omitted.
// OSAL allocations are assumed to succeed, as in the stock control flow.
typedef unsigned char byte;
extern int allocate(unsigned, byte **, unsigned, unsigned);
extern int send_msg(unsigned, byte *);
extern int receive(unsigned, byte **, unsigned);
extern int release(unsigned, byte *);
extern void set_source(byte *, unsigned);

int scenario_run(byte *args, int length) {
    if (length != 3) return -1;
    const unsigned dst = 0x30001, src = 0xdc0000;
    byte *msg;
    int configured = 0, started = 0;
    if (args[0] < 4 && args[1] < 4 && args[2] < 3) {
        allocate(dst, &msg, 23, 1);
        for (unsigned i = 0; i < 23; i++) msg[i] = 0;
        msg[0] = 5;
        msg[3] = 0x40;
        for (unsigned i = 0; i < 3; i++) msg[8+i] = args[i];
        configured = send_msg(dst, msg) == 0;
    }
    allocate(dst, &msg, 20, 1);
    set_source(msg, src);
    msg[0] = 0;
    msg[2] = 1;
    msg[3] = 0x30;
    if (send_msg(dst, msg) == 0) {
        int status = receive(src, &msg, 5000);
        int accepted = msg[0] != 1 || (msg[2] == 1 && msg[3] == 0x30);
        int freed = release(src, msg);
        started = status == 0 && accepted && freed == 0;
    }
    args[0] = configured | started;
    return 1;
}
