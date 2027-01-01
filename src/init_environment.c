/* Independently reconstructed from root7 /sbin/init, ARM 0x9424-0x96a0.
 * Callers supply a valid bounded input extent. The retained environment strings
 * and unchecked fstat output mirror the supplied executable's ownership and
 * error behavior; the surrounding runtime supplies the adapters below.
 */
typedef unsigned int env_word;

extern const unsigned short **init_env_ctype_b_loc(void);
extern void *init_env_malloc(env_word);
extern int init_env_putenv(char *);
extern int init_env_unsetenv(const char *);
extern void init_env_profile(const char *);
extern int init_env_open(const char *, int);
extern int init_env_fstat(int, void *);
extern void *init_env_mmap(void *, env_word, int, int, int, env_word);
extern int init_env_munmap(void *, env_word);
extern int init_env_close(int);
extern int init_env_write(int, const void *, env_word);
extern int init_env_setrlimit(int, const env_word *);
extern int *init_env_errno_location(void);
/* The original diagnostic formats use zero, one or both of text and number. */
extern void init_env_report(const char *format, const char *function,
                            env_word line, const char *text, int number);

const char *init_skip_comment_and_space(const char *buffer, int length) {
    if (length <= 0) return buffer;
    const char *end = buffer + length;
    const char *cursor = buffer;
    while (cursor < end) {
        unsigned char value = (unsigned char)*cursor;
        if (value == 0) {
            ++cursor;
            continue;
        }
        const unsigned short *classes = *init_env_ctype_b_loc();
        if (classes[value] & 0x2000) {
            ++cursor;
            continue;
        }
        if (value != '#') break;
        do {
            value = (unsigned char)*cursor;
            if ((classes[value] & 0x2000) && value != ' ' && value != '\t')
                break;
            ++cursor;
        } while (cursor < end);
    }
    return cursor;
}

int init_parse_and_set_env(const char *buffer, int length) {
    const char *end = buffer + length;
    const char *cursor = buffer;
    while (cursor < end) {
        const char *next = init_skip_comment_and_space(cursor, (int)(end - cursor));
        if (next != cursor) {
            cursor = next;
            continue;
        }
        const char *token_end = cursor;
        while (token_end < end) {
            const unsigned short *classes = *init_env_ctype_b_loc();
            if (classes[(unsigned char)*token_end] & 0x2000) break;
            ++token_end;
        }
        int token_length = (int)(token_end - cursor);
        if (token_length <= 0) {
            ++cursor;
            continue;
        }
        env_word copied = token_length >= 1024 ? 1024 : (env_word)token_length;
        char *entry = init_env_malloc(copied + 1);
        if (entry == (char *)0) {
            init_env_report("init %s:(%d): malloc for putenv failed.\n",
                            "parse_and_set_env", 542, (const char *)0, 0);
        } else {
            for (env_word i = 0; i <= copied; ++i) entry[i] = 0;
            for (env_word i = 0; i < copied; ++i) entry[i] = cursor[i];
            entry[copied] = 0;
            env_word i = 0;
            while (i < copied && entry[i] != '=') ++i;
            if (i == copied) {
                init_env_unsetenv(entry);
                init_env_profile(entry);
            } else {
                int result = init_env_putenv(entry);
                if (result != 0) {
                    init_env_report("init %s:(%d): putenv(%s) failed(%d)\n",
                                    "parse_and_set_env", 560, entry, result);
                } else {
                    init_env_profile(entry);
                }
            }
        }
        cursor = token_end;
    }
    return 0;
}

int init_set_oreore_env(void) {
    int fd = init_env_open("/setting/env.txt", 0);
    if (fd < 0) return 0;
    env_word status[22];
    init_env_fstat(fd, status);
    env_word length = status[11];
    int result = 0;
    if (length != 0) {
        void *buffer = init_env_mmap((void *)0, length, 1, 1, fd, 0);
        if (buffer == (void *)0xffffffffu) {
            init_env_report("init %s:(%d): mmap '%s', len:%d error\n",
                            "set_oreore_env", 597, "/setting/env.txt", (int)length);
            result = -1;
        } else {
            init_env_profile("set_oreore_env");
            init_parse_and_set_env(buffer, (int)length);
            init_env_munmap(buffer, length);
        }
    }
    init_env_close(fd);
    return result;
}

void init_setup_low_memory_killer(void) {
    int fd = init_env_open("/proc/1/oom_adj", 1);
    if (fd < 0) {
        init_env_report("init %s:(%d): %s: error open /proc/1/oom_adj\n",
                        "setup_low_memory_killer", 646, "setup_low_memory_killer", 0);
        return;
    }
    init_env_write(fd, "-16", 3);
    init_env_close(fd);
}

void init_set_stack_size_to_2MB(void) {
    env_word limit[2] = {0x200000, 0x200000};
    if (init_env_setrlimit(3, limit) == -1) {
        int error = *init_env_errno_location();
        init_env_report("init %s:(%d): %s: setrlimit(2MB)failed. errno(%d)\n",
                        "set_stack_size_to_2MB", 664, "set_stack_size_to_2MB", error);
    }
}
