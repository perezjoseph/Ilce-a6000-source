typedef unsigned char byte;
typedef unsigned word;
typedef unsigned short half;
extern void completion_sender_init(void *);
extern void completion_sender_destroy(void *);
extern int completion_reply(void *,word);
extern int completion_source(void *,word);
extern int completion_send(void *,word,void *);
extern void completion_message_init(void *);
extern void completion_message_destroy(void *);
extern void completion_receiver_init(void *);
extern void completion_receiver_destroy(void *);
extern int completion_receive(void *,word,void *,word);
extern int completion_get_source(void *,word *);
extern unsigned completion_top_size(void *);
extern int completion_get(void *,byte *,half);

// Stock uses a fixed 80-byte reply buffer and performs an unchecked size-8 copy.
unsigned video_completion_base(byte *out,void *request,word queue,word dest,word code,byte skip_reply) {
    word sender[2];
    unsigned success=0;
    completion_sender_init(sender);
    if ((skip_reply || !completion_reply(request,queue)) && !completion_source(request,queue) && !completion_send(sender,dest,request)) {
        word response_object[68],receiver[1],source;
        byte response[80];
        completion_message_init(response_object);
        completion_receiver_init(receiver);
        if (!completion_receive(receiver,queue,response_object,0xffffffffu)) {
            completion_get_source(response_object,&source);
            unsigned length=completion_top_size(response_object);
            if (completion_get(response_object,response,(half)length)!=-27) {
                for (word i=0;i<length-8;i++) out[i]=response[8+i];
                half response_code=(half)response[2]|((half)response[3]<<8);
                if (source==dest && response_code==code) success=1;
            }
        }
        completion_receiver_destroy(receiver);
        completion_message_destroy(response_object);
    }
    completion_sender_destroy(sender);
    return success;
}
unsigned video_completion(void *request,word queue,word dest,word code) {
    byte result[84];
    if (!video_completion_base(result,request,queue,dest,code,0)) return 0;
    return (result[0]|result[1]|result[2]|result[3])==0;
}
