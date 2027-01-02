typedef unsigned char byte;
typedef unsigned short half;
typedef unsigned word;
extern int allocate(word, byte **, word, word);
extern int send_msg(word, byte *);
extern int release(word, byte *);
static half read16(const byte *p) { return p[0] | ((half)p[1]<<8); }
static word read32(const byte *p) { return p[0] | ((word)p[1]<<8) | ((word)p[2]<<16) | ((word)p[3]<<24); }
int dataflow_error(int err) {
    if (err == -1023) return -20;
    if (err < -1023) return -32;
    return err == 0 ? 0 : 65535;
}
int dataflow_send_async(void *sender, word dest, const byte *message) {
    (void)sender;
    word type=read32(message+4);
    unsigned n;
    if (type==1) n=read16(message+26);
    else if (type==2) n=read16(message+8);
    else return type==0 ? -27 : 65535;
    byte *buffer;
    int error=allocate(dest,&buffer,n,1);
    if (error) return dataflow_error(error);
    for (unsigned i=0;i<n;i++) buffer[i]=message[16+i];
    word source=read32(message+12);
    for (unsigned i=0;i<4;i++) buffer[(int)i-4]=source>>(8*i);
    error=send_msg(dest,buffer);
    if (error) { release(dest,buffer); return dataflow_error(error); }
    return 0;
}
extern int sync_msg(word, byte *);
int dataflow_send_sync(void *sender, word dest, byte *message) {
    (void)sender;
    word type=read32(message+4);
    unsigned n;
    if (type==1) n=read16(message+26);
    else if (type==2) n=read16(message+8);
    else return type==0 ? -27 : 65535;
    byte *buffer;
    int error=allocate(dest,&buffer,n,1);
    if (error) return dataflow_error(error);
    for (unsigned i=0;i<n;i++) buffer[i]=message[16+i];
    word source=read32(message+12);
    for (unsigned i=0;i<4;i++) buffer[(int)i-4]=source>>(8*i);
    error=sync_msg(dest,buffer);
    for (unsigned i=0;i<n;i++) message[16+i]=buffer[i];
    if (dest==0xc2019f || dest==0xc20219 || dest==0x61003c || read32(message+20)!=0xa0a0a0a0) {
        message[8]=n;message[9]=n>>8;
        for (unsigned i=0;i<4;i++) message[4+i]=2>>(8*i);
    } else {
        for (unsigned i=0;i<4;i++) message[4+i]=1>>(8*i);
    }
    release(dest,buffer);
    return dataflow_error(error);
}
