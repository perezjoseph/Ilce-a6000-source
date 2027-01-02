/* Ordinary diagnostic bodies from supplied libosal_uipc.so: dump_trace at
 * 0x27e4 and uipc_oom at 0x29b8. Entry frames are in osal_trace_entries.S so
 * the stack words printed by dump_trace are the actual supplied-frame words.
 * File, formatting, process and thread functions remain external boundaries.
 */
typedef unsigned word;
typedef unsigned char byte;
extern int prctl(int, void *, word, word, word);
extern int printf(const char *, ...), snprintf(char *, word, const char *, ...);
extern int putchar(int), getpid(void), open(const char *, int, ...);
extern word pthread_self(void);
extern int read(int, void *, word), write(int, const void *, word), close(int);

int osal_dump_trace_body(word identifier, const word *stack_start, byte *buffer) {
    word first = (word)stack_start;
    word limit = first | 0x1fffu;
    prctl(16, buffer, 0, 0, 0);
    printf("[U]**UIPC ERROR** %s: *****************************************\n", "dump_trace");
    int process = getpid();
    printf("[U]**UIPC ERROR** %s: %s pid=%d (q/s)id=%x may have corrupted memory\n",
           "dump_trace", buffer, process, identifier);
    printf("[U]**UIPC ERROR** %s: *****************************************\n", "dump_trace");
    if (limit >= pthread_self()) limit = first | 0xfffu;
    printf("[U]**UIPC ERROR** %s: dumping stack: %p ~ %p\n", "dump_trace", stack_start, limit);
    word index = 0;
    for (word address = first; address < limit; address += 4, ++index) {
        if (!(index & 3)) printf("%p : ", address);
        printf("%08lx ", *(volatile const word *)address);
        if ((index & 3) == 3) putchar('\n');
    }
    putchar('\n');
    buffer[19] = 0;
    int descriptor = open("/proc/self/maps", 0);
    for (;;) {
        int count = read(descriptor, buffer, 19);
        if (count <= 0) break;
        write(1, buffer, (word)count);
    }
    return close(descriptor);
}

int osal_uipc_oom_body(word identifier, byte *buffer) {
    int output = open("/tmp/uipc_stat_user.txt", 0xc1, 0x124);
    if (output < 0) return output;
    int input = open("/proc/osal/uipc", 0);
    if (input >= 0) {
        int count = snprintf((char *)buffer, 512, "oom triggered by qid:0x%lx\n", identifier);
        write(output, buffer, (word)count + 1);
        for (;;) {
            count = read(input, buffer, 512);
            if (count <= 0) break;
            write(output, buffer, (word)count);
        }
        close(input);
    }
    return close(output);
}
