// 32-bit extended dataflow object. Built for the ARM target ABI.
typedef unsigned char byte;
typedef unsigned short half;
typedef unsigned word;
typedef struct { word vtable, type; half size, reserved; word source; byte *buffer; byte inline_buffer[320]; } dataflow_ex;
static half get16(const byte *p) { return p[0] | ((half)p[1]<<8); }
static word get32(const byte *p) { return p[0] | ((word)p[1]<<8) | ((word)p[2]<<16) | ((word)p[3]<<24); }
static void put16(byte *p,half v) { p[0]=v;p[1]=v>>8; }
static void put32(byte *p,word v) { for (int i=0;i<4;i++) p[i]=v>>(8*i); }
void dataflow_ex_construct(dataflow_ex *o,word vtable) { o->vtable=vtable;o->type=0;o->size=0;o->source=0;o->buffer=o->inline_buffer; }
void dataflow_ex_header(dataflow_ex *o) {
    byte *b=o->buffer;put32(b,0);put32(b+4,0xa0a0a0a0);put16(b+8,0);put16(b+10,20);put32(b+12,20);put32(b+16,20);
}
int dataflow_ex_set(dataflow_ex *o,const byte *msg,half length) {
    byte *b=o->buffer;if(!b)return -20;
    if(o->type==2)return -30;
    if(o->type==1 && get32(b+12)!=20)return -29;
    if(get16(msg+4)!=length || length<8)return -32;
    if(!o->type){dataflow_ex_header(o);o->type=1;}
    half n=get16(msg+4),total=get16(b+10);
    if((word)n+total>=320)return -28;
    word pos=get32(b+16);put16(b+8,get16(b+8)+1);put16(b+10,total+length);
    for(unsigned i=0;i<n;i++)b[pos+i]=msg[i];
    put32(b+16,pos+get16(msg+4));return 0;
}
int dataflow_ex_global(dataflow_ex *o,const byte *msg,half length) {
    if(!o->buffer)return -20;if(o->type)return -29;if(length>=320)return -28;
    o->size=length;o->type=2;for(unsigned i=0;i<length;i++)o->buffer[i]=msg[i];return 0;
}
void dataflow_ex_clear(dataflow_ex *o) {
    byte *b=o->buffer;if(!b)return;
    word n=o->type==1?get16(b+10):o->type==2?o->size:0;if(n>320)n=320;
    for(word i=0;i<n;i++)b[i]=0;o->size=0;o->type=0;o->source=0;
}
int dataflow_ex_get(dataflow_ex *o,byte *out,half capacity) {
    byte *b=o->buffer;if(!b)return -20;
    if(o->type==1){half count=get16(b+8);if(!count)return -27;word pos=get32(b+12);half n=get16(b+pos+4);if(capacity<n)return -28;
        for(unsigned i=0;i<n;i++)out[i]=b[pos+i];put16(b+8,count-1);put32(b+12,pos+get16(b+pos+4));if((half)(count-1)==0)dataflow_ex_clear(o);return 0;}
    if(o->type==2){half n=o->size;if(capacity<n)n=capacity;for(unsigned i=0;i<n;i++)out[i]=b[i];dataflow_ex_clear(o);return 0;}
    return o->type==0?-27:65535;
}
int dataflow_ex_source(dataflow_ex *o,word source){o->source=source;return 0;}
int dataflow_ex_get_source(dataflow_ex *o,word *source){*source=o->source;return 0;}
int dataflow_ex_reply(dataflow_ex *o,word reply){byte *b=o->buffer;if(!b)return -20;if(o->type==1)put32(b,reply);else if(o->type==2)return -30;else if(o->type==0){dataflow_ex_header(o);put32(b,reply);o->type=1;}else return 65535;return 0;}
int dataflow_ex_get_reply(dataflow_ex *o,word *reply){if(!o->buffer)return -20;if(o->type==1){*reply=get32(o->buffer);return 0;}return o->type==0||o->type==2?-30:65535;}
unsigned dataflow_ex_count(dataflow_ex *o){if(!o->buffer)return 0;return o->type==2?1:o->type==1?get16(o->buffer+8):0;}
unsigned dataflow_ex_top_size(dataflow_ex *o){if(!o->buffer)return 0;return o->type==2?o->size:o->type==1?get16(o->buffer+get32(o->buffer+12)+4):0;}
unsigned dataflow_ex_type(dataflow_ex *o){return o->type;}
unsigned dataflow_ex_max(void){return 320;}
