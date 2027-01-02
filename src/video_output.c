typedef unsigned char byte;
typedef unsigned short half;
extern void video_object_construct(void *);
extern void video_object_destroy(void *);
extern unsigned dataflow_set(void *, const byte *, half);
extern unsigned dataflow_target(void);
extern unsigned dataflow_send(void *, unsigned, unsigned, unsigned);

unsigned video_output(byte kind, byte standard, byte setting, byte option) {
    byte object[272];
    byte msg[180];
    unsigned result = 0;
    video_object_construct(object);
    if (kind <= 3) {
        msg[0]=1; msg[1]=0x20; msg[2]=6; msg[3]=1;
        msg[4]=0xb4; msg[5]=0; msg[6]=1; msg[7]=0;
        msg[8]=kind==1; msg[9]=kind==3 ? setting : 0;
        msg[10]=kind==2;
        msg[11]=0; msg[12]=0; msg[13]=standard; msg[14]=0;
        msg[15]=option;
        for (int i=16; i<20; i++) msg[i]=0;
        if (dataflow_set(object,msg,180)==0)
            result=dataflow_send(object,dataflow_target(),0x59000e,0x1106);
    }
    video_object_destroy(object);
    return result;
}
