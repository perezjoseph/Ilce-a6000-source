typedef unsigned char byte;
typedef unsigned word;
extern int receive(word, byte **, word);
extern unsigned message_size(byte *);
extern int release(word, byte *);
static word read32(const byte *p) { return (word)p[0] | ((word)p[1]<<8) | ((word)p[2]<<16) | ((word)p[3]<<24); }
static void write32(byte *p,word v) { for (int i=0;i<4;i++) p[i]=v>>(8*i); }
int dataflow_receive_error(int err) {
    if (err==-1023) return -20;
    if (err < -1023) return -32;
    if (err==-1022) return -31;
    return err==0 ? 0 : 65535;
}
int dataflow_receive_async(void *receiver,word queue,byte *object,word timeout) {
    (void)receiver;
    if (timeout!=0 && timeout!=0xffffffffu && timeout>0x1b773f) return -32;
    byte *input;
    int result=dataflow_receive_error(receive(queue,&input,timeout));
    if (result) return result;
    word source=read32(input-4);
    write32(object+12,source);
    unsigned n=message_size(input);
    if (n>256) n=256;
    for (unsigned i=0;i<n;i++) object[16+i]=input[i];
    if (source==0xc2019f || source==0xc20219 || source==0x61003c || source==0x1590438 || read32(object+20)!=0xa0a0a0a0) {
        object[8]=n;object[9]=n>>8;write32(object+4,2);
    } else {
        write32(object+4,1);
        if (source & 0x80000000u) write32(object+16,read32(object+16)|0x80000000u);
    }
    release(queue,input);
    return 0;
}
