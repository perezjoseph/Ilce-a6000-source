typedef unsigned char byte;
typedef unsigned short half;
extern int allocate(unsigned,byte **,unsigned,unsigned);
extern int sync_msg(unsigned,byte *);
extern int release(unsigned,byte *);
byte video_sync(unsigned dst,half type,unsigned length,half code,half operation,byte arg) {
    byte *m;
    if (allocate(dst,&m,320,1)) return 0;
    m[0]=1; m[1]=1;
    m[2]=type; m[3]=type>>8;
    for (int i=0;i<4;i++) m[4+i]=length>>(8*i);
    m[8]=0x40;
    for (int i=9;i<24;i++) m[i]=0;
    m[24]=code; m[25]=code>>8; m[26]=operation; m[27]=operation>>8; m[28]=arg;
    if (sync_msg(dst,m) || m[1]!=1) return 0;
    return release(dst,m)==0;
}
