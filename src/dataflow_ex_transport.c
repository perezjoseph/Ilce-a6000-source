typedef unsigned char byte;
typedef unsigned short half;
typedef unsigned word;
typedef struct { word vtable,type; half size,reserved; word source; byte *buffer; byte inline_buffer[320]; } dataflow_ex;
extern int allocate(word,byte **,word,word);
extern int send_msg(word,byte *);
extern int receive(word,byte **,word);
extern unsigned message_size(byte *);
extern int release(word,byte *);
static half get16(const byte *p){return p[0]|((half)p[1]<<8);}
static word get32(const byte *p){return (word)p[0]|((word)p[1]<<8)|((word)p[2]<<16)|((word)p[3]<<24);}
static void put32(byte *p,word v){for(unsigned i=0;i<4;i++)p[i]=v>>(8*i);}
static int sender_error(int e){if(e==-1023)return -20;if(e< -1023)return -32;return e?65535:0;}
static int receiver_error(int e){if(e==-1023)return -20;if(e< -1023)return -32;if(e==-1022)return -31;return e?65535:0;}
int dataflow_ex_send(void *sender,word dest,dataflow_ex *o){
    (void)sender;if(!o->buffer)return -20;
    unsigned n;if(o->type==1)n=get16(o->buffer+10);else if(o->type==2)n=o->size;else return o->type?65535:-27;
    byte *m;int e=allocate(dest,&m,n,1);if(e)return sender_error(e);
    for(unsigned i=0;i<n;i++)m[i]=o->buffer[i];for(unsigned i=0;i<4;i++)m[(int)i-4]=o->source>>(8*i);
    e=send_msg(dest,m);if(e){release(dest,m);return sender_error(e);}return 0;
}
int dataflow_ex_receive(void *receiver,word queue,dataflow_ex *o,word timeout){
    (void)receiver;if(!o->buffer)return -20;
    if(timeout && timeout!=0xffffffffu && timeout>0x1b773f)return -32;
    byte *m;int e=receiver_error(receive(queue,&m,timeout));if(e)return e;
    word src=get32(m-4);o->source=src;unsigned n=message_size(m);if(n>320)n=320;
    for(unsigned i=0;i<n;i++)o->buffer[i]=m[i];
    if(src==0xc2019f||src==0xc20219||src==0x61003c||src==0x1590438||get32(o->buffer+4)!=0xa0a0a0a0){o->size=n;o->type=2;}
    else{o->type=1;if(src&0x80000000u)put32(o->buffer,get32(o->buffer)|0x80000000u);}
    release(queue,m);return 0;
}
