// libtestcmd.so testcmd_run_scenario at 0x14a4, ILCE-6000 3.21.
// Calls to the OSAL transport and command I/O are unresolved host-test boundaries.
typedef unsigned char byte;
typedef unsigned word;
extern byte *get_buffer(word);
extern void put_buffer(byte *);
extern int read_input(void *,byte *,word), write_output(void *,byte *,word);
extern int allocate(word, byte **, word, word);
extern int send_msg(word, byte *), sync_msg(word, byte *);
extern int receive(word, byte **, word), release(word, byte *);
extern void set_source(byte *, word);

static void copy(byte *to, const byte *from, word n) {
    for (word i = 0; i < n; ++i) to[i] = from[i];
}

int testcmd_run_scenario(const byte *name, void *command) {
    const word broker = 0x94016a, endpoint = 0xdc0292, reply = 0xdc0293;
    if (!name || !command) return -1024;
    word size = 0;
    copy((byte *)&size, command, 4);
    if (size > 0xffffffffu - 43) return -1024;
    byte *buf = size ? get_buffer(size) : (byte *)0;
    if (size && !buf) return -1023;
    for (word i = 0; i < size; ++i) buf[i] = 0;
    int count = read_input(command,buf,size);
    int result = -1279;
    byte *msg, *ack;
    if (count < 0) goto done;

    result = -1277;
    if (allocate(broker,&msg,16,1)) goto done;
    set_source(msg,endpoint);
    word *header = (word *)msg;
    header[0] = 0x940021;
    header[1] = 0xdc;
    header[2] = 3;
    header[3] = endpoint;
    int failed = sync_msg(broker,msg) || header[1];
    release(broker,msg);
    if (failed) goto done;

    result = -1276;
    if (allocate(endpoint,&msg,size+43,1)) goto done;
    set_source(msg,reply);
    copy(msg,name,32);
    copy(msg+32,(byte *)&count,4);
    copy(msg+36,(byte *)&size,4);
    copy(msg+40,buf,size);
    if (send_msg(endpoint,msg)) result = -1275;
    else if (receive(reply,&ack,0xffffffffu)) result = -1274;
    else {
        copy(buf,msg+40,size);
        copy((byte *)&result,msg+32,4);
    }
    release(endpoint,msg);
    if (result >= 0) result = write_output(command,buf,result) < 0 ? -1278 : 0;
done:
    if (buf) put_buffer(buf);
    return result;
}
