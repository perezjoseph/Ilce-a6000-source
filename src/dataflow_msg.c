// Reconstructed 32-bit DataflowInfraMsg state, excluding its C++ vtable.
typedef unsigned char byte;
typedef unsigned short half;
typedef unsigned word;
static half get16(const byte *p) { return p[0] | ((half)p[1] << 8); }
static word get32(const byte *p) { return (word)p[0] | ((word)p[1]<<8) | ((word)p[2]<<16) | ((word)p[3]<<24); }
static void put16(byte *p,half v) { p[0]=v; p[1]=v>>8; }
static void put32(byte *p,word v) { for (int i=0;i<4;i++) p[i]=v>>(i*8); }
void dataflow_construct(void *p, word vtable) {
    byte *b=p; put32(b,vtable); put32(b+4,0); put16(b+8,0); put32(b+12,0); b[16]=0;
}
void dataflow_header(void *p) {
    byte *b=p; put32(b+16,0); put32(b+20,0xa0a0a0a0);
    put16(b+24,0); put16(b+26,20); put32(b+28,20); put32(b+32,20);
}
int dataflow_set(void *p, const byte *msg, half length) {
    byte *b=p;
    word type=get32(b+4);
    if (type==2) return -30;
    if (type==1 && get32(b+28)!=20) return -29;
    if (get16(msg+4)!=length || length<=7) return -32;
    if (!type) { dataflow_header(p); put32(b+4,1); }
    half total=get16(b+26), payload=get16(msg+4);
    if ((unsigned)total+payload>255) return -28;
    word pos=get32(b+32);
    put16(b+26,total+length);
    put16(b+24,get16(b+24)+1);
    for (unsigned i=0;i<payload;i++) b[16+pos+i]=msg[i];
    put32(b+32,pos+payload);
    return 0;
}
int dataflow_source(void *p, word source) { put32((byte *)p+12,source); return 0; }
int dataflow_reply(void *p, word reply) {
    byte *b=p; word type=get32(b+4);
    if (type==1) put32(b+16,reply);
    else if (type==2) return -30;
    else if (type==0) { dataflow_header(p); put32(b+16,reply); put32(b+4,1); }
    else return 65535;
    return 0;
}
void dataflow_clear(void *p) {
    byte *b=p; word type=get32(b+4); unsigned n=type==1?get16(b+26):type==2?get16(b+8):0;
    if (n>256) n=256;
    for (unsigned i=0;i<n;i++) b[16+i]=0;
    put16(b+8,0);put32(b+4,0);put32(b+12,0);
}
int dataflow_get(void *p, byte *output, half capacity) {
    byte *b=p; word type=get32(b+4);
    if (type==1) {
        half count=get16(b+24);
        if (!count) return -27;
        word offset=get32(b+28); byte *msg=b+16+offset; half n=get16(msg+4);
        if (capacity<n) return -28;
        for (unsigned i=0;i<n;i++) output[i]=msg[i];
        put16(b+24,count-1);put32(b+28,offset+n);
        if ((half)(count-1)==0) dataflow_clear(p);
        return 0;
    }
    if (type==2) {
        half n=get16(b+8); if (capacity<n) n=capacity;
        for (unsigned i=0;i<n;i++) output[i]=b[16+i];
        dataflow_clear(p);return 0;
    }
    return type==0 ? -27 : 65535;
}
unsigned dataflow_count(const void *p) { const byte *b=p; word type=get32(b+4); return type==2?1:type==1?get16(b+24):0; }
unsigned dataflow_top_size(const void *p) { const byte *b=p; word type=get32(b+4); return type==2?get16(b+8):type==1?get16(b+20+get32(b+28)):0; }
int dataflow_set_global(void *p, const byte *msg, half length) {
    byte *b=p;
    if (get32(b+4)) return -29;
    if (length>255) return -28;
    put16(b+8,length);put32(b+4,2);
    for (unsigned i=0;i<length;i++) b[16+i]=msg[i];
    return 0;
}
int dataflow_get_reply(const void *p,word *reply) {
    const byte *b=p; word type=get32(b+4);
    if (type==1) { *reply=get32(b+16);return 0; }
    if (type==0 || type==2) return -30;
    return 65535;
}
int dataflow_get_source(const void *p,word *source) { *source=get32((const byte*)p+12);return 0; }
