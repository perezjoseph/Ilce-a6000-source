/* Independently reconstructed libtestcmd.so command-line control, ARM32 ABI. */
typedef unsigned char byte;
typedef unsigned short half;
typedef unsigned word;
typedef struct {
    const char *input_file, *input_binary_file, *output_binary_file;
    word flags, source, index;
    int remaining;
    const char **arguments;
    word tail;
} cmdline_state;
typedef int (*option_callback)(const char *, void *);
typedef struct { option_callback callback; void *context; const char *help; } callback_entry;
typedef struct { const char *name; word arguments; void *flag; int value; } option_entry;
typedef struct { callback_entry *callbacks; option_entry *options; int count; } option_catalog;

extern word strtoul(const char *, char **, int);
extern int getopt_long(int, const char **, const char *, const option_entry *, int *);
extern char *optarg;
extern int optind;
extern void *fopen(const char *, const char *);
extern char *fgets(char *, int, void *);
extern int fclose(void *);
extern int __xstat(int, const char *, void *);
extern void perror(const char *);
extern const half **__ctype_b_loc(void);
extern void cmdline_error(const char *, word, word);
extern void cmdline_read_data_from_args(void), cmdline_read_data_from_file(void);
extern void cmdline_read_data_from_ibfile(void), cmdline_write_data_via_args(void);
extern void cmdline_write_data_via_file(void), cmdline_write_data_to_obfile(void);

static word get32(const byte *p) {
    return (word)p[0] | ((word)p[1] << 8) | ((word)p[2] << 16) | ((word)p[3] << 24);
}
static void put32(byte *p, word v) {
    for (unsigned i = 0; i < 4; i++) p[i] = v >> (8 * i);
}

int testcmd_init(void *command) {
    if (!command) {
        cmdline_error("invalid cmd\n", 0, 0);
        return -1024;
    }
    for (unsigned i = 0; i < 24; i++) ((byte *)command)[i] = 0;
    return 0;
}

void cmdline_init(void *command, cmdline_state *state) {
    testcmd_init(command);
    for (unsigned i = 0; i < 36; i++) ((byte *)state)[i] = 0;
    state->source = 0xdc0000;
    put32((byte *)command + 16, (word)state);
}

int cmdline_parse_unsigned(const char *text, word *value, word *consumed) {
    char *end;
    *value = strtoul(text, &end, 0);
    if (consumed) *consumed = (word)(end - text);
    return *end ? -1 : 0;
}

int cmdline_parse_width(const char *text, word *mask, word *consumed) {
    if (!text) return -1;
    word value, length;
    cmdline_parse_unsigned(text, &value, &length);
    word bits = 0;
    if (!length) {
        length = 1;
        switch ((byte)*text) {
        case 'b': case 'B': value = 1; bits = 0xff; break;
        case 'w': case 'W': value = 2; bits = 0xffff; break;
        case 'd': case 'D': value = 4; bits = 0xffffffffu; break;
        default: return -1;
        }
    }
    if (mask) *mask = bits;
    if (consumed) *consumed = length;
    return (int)value;
}

static int add_width(void *command, const char *text) {
    int amount = cmdline_parse_width(text, (void *)0, (void *)0);
    if (amount < 0) {
        cmdline_error("invalid data: %s\n", (word)text, 0);
        return -1;
    }
    put32(command, get32(command) + (word)amount);
    return 0;
}

const char *cmdline_line_token(const char *text) {
    if ((byte)*text == '#') return (void *)0;
    const half *classes = *__ctype_b_loc();
    for (unsigned i = 0; i < 65; i++, text++)
        if (!(classes[(byte)*text] & 1)) return text;
    cmdline_error("too short buffer, size = %d, i = %d\n", 64, 65);
    return (void *)0;
}

int cmdline_get_size(void *command, cmdline_state *state) {
    if (state->input_binary_file) {
        byte info[88];
        int result = __xstat(3, state->input_binary_file, info);
        if (!result) put32(command, get32(command) + get32(info + 44));
        else perror(state->input_binary_file);
        return result;
    }
    if (state->input_file) {
        void *file = fopen(state->input_file, "r");
        if (!file) {
            perror(state->input_file);
            return -1;
        }
        char line[64];
        int result = -1;
        while (fgets(line, 64, file)) {
            const char *token = cmdline_line_token(line);
            if (token && (result = add_width(command, token)) != 0) break;
        }
        fclose(file);
        return result;
    }
    cmdline_state *cursor = (cmdline_state *)get32((byte *)command + 16);
    word index = cursor->index;
    while ((int)index < (int)((word)cursor->remaining + cursor->index)) {
        if (add_width(command, cursor->arguments[index])) return -1;
        index++;
    }
    return 0;
}

static int set_file(const char **destination, const char *name) {
    if (!name) {
        cmdline_error("Error: invalid filename\n", 0, 0);
        return -1;
    }
    *destination = name;
    return 0;
}
int cmdline_get_ifile(const char *name, cmdline_state *state) {
    return set_file(&state->input_file, name);
}
int cmdline_get_ibfile(const char *name, cmdline_state *state) {
    return set_file(&state->input_binary_file, name);
}
int cmdline_get_obfile(const char *name, cmdline_state *state) {
    return set_file(&state->output_binary_file, name);
}
int cmdline_setup_logio(const char *unused, cmdline_state *state) {
    (void)unused;
    state->flags = 1;
    return 0;
}
int cmdline_get_sync(const char *unused, cmdline_state *state) {
    (void)unused;
    state->flags |= 1;
    return 0;
}
int cmdline_get_sid(const char *text, cmdline_state *state) {
    word value;
    if (cmdline_parse_unsigned(text, &value, (void *)0)) {
        cmdline_error("Error: invalid source OSAL_ID %s\n", (word)text, 0);
        return -1;
    }
    state->source = value;
    return 0;
}
int cmdline_get_id(word *value, cmdline_state *state) {
    if (state->remaining <= 0) {
        cmdline_error("cannot get ID\n", 0, 0);
        return -1;
    }
    const char *text = state->arguments[state->index];
    if (cmdline_parse_unsigned(text, value, (void *)0)) {
        cmdline_error("Error: invalid ID: %s\n", (word)text, 0);
        return -1;
    }
    state->remaining--;
    state->index++;
    return 0;
}

int cmdline_get_opts(cmdline_state *state, option_catalog *catalog, int argc, const char **argv) {
    word remaining = (word)argc - 1;
    for (;;) {
        int index = 0;
        int value = getopt_long(argc, argv, "", catalog->options, &index);
        if (value < 0) {
            if (value != -1) continue;
            state->remaining = (int)remaining;
            state->arguments = argv;
            if (optind > argc) {
                cmdline_error("something wrong: argc = %d, idx = %d\n", (word)argc, (word)optind);
                return -1;
            }
            state->index = (word)optind;
            return 0;
        }
        int result = 0;
        if (value < catalog->count) {
            remaining += ~catalog->options[index].arguments;
            callback_entry *entry = &catalog->callbacks[index];
            if (entry->callback) result = entry->callback(optarg, entry->context);
        }
        if (value == '?' || result) return -1;
    }
}

void cmdline_setup_cb(void *command, cmdline_state *state, int input, int output) {
    if (input) {
        word function = state->input_binary_file ? (word)cmdline_read_data_from_ibfile :
                        state->input_file ? (word)cmdline_read_data_from_file :
                                            (word)cmdline_read_data_from_args;
        put32((byte *)command + 4, function);
    }
    if (output) {
        word function = state->output_binary_file ? (word)cmdline_write_data_to_obfile :
                        state->input_file ? (word)cmdline_write_data_via_file :
                                            (word)cmdline_write_data_via_args;
        put32((byte *)command + 8, function);
    }
}
