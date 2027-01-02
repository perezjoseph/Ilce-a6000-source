/* libtestcmd.so payload callbacks. Length handling follows the supplied ARM. */
typedef unsigned char byte;
typedef unsigned word;
typedef unsigned long long wide;
typedef struct {
    const char *input_file, *input_binary_file, *output_binary_file;
    word flags, source, index;
    int remaining;
    const char **arguments;
    word tail;
} cmdline_state;
extern int cmdline_parse_width(const char *, word *, word *);
extern const char *cmdline_line_token(const char *);
extern void cmdline_error(const char *, word, word);
extern wide strtoull(const char *, char **, int);
extern void *fopen(const char *, const char *);
extern char *fgets(char *, int, void *);
extern word fread(void *, word, word, void *), fwrite(const void *, word, word, void *);
extern int feof(void *), fclose(void *);
extern int fprintf(void *, const char *, ...), fputc(int, void *);
extern int fputs(const char *, void *);
extern void exit(int) __attribute__((noreturn));
extern void perror(const char *);
extern void *stdout;

static word get32(const byte *p) {
    return (word)p[0] | ((word)p[1] << 8) | ((word)p[2] << 16) | ((word)p[3] << 24);
}
static void put32(byte *p, word value) {
    for (unsigned i = 0; i < 4; i++) p[i] = value >> (8 * i);
}
static byte *copy_until(byte *out, const char *input, int count, int colon) {
    for (int i = 0; i < count; i++) {
        byte value = input[i];
        if (!value || value == '\n' || value == '\r' || (colon && value == ':')) {
            *out = 0;
            return out;
        }
        *out++ = value;
    }
    return out;
}

int cmdline_decode_token(byte *output, const char *token) {
    word mask = 0, consumed = 0;
    int length = cmdline_parse_width(token, &mask, &consumed);
    if (length >= 0 && token[consumed] == ':') {
        const char *data = token + consumed + 1;
        if (!mask) {
            for (int i = 0; i < length; i++) output[i] = 0;
            copy_until(output, data, length, 0);
            return length;
        }
        char *end;
        wide value = strtoull(data, &end, 0);
        if ((!*end || *end == '\n' || *end == '\r') &&
            !(value >> 32) && !((word)value & ~mask)) {
            /* Stock writes four bytes for b, w and d alike. */
            put32(output, (word)value & mask);
            return length;
        }
    }
    cmdline_error("Error: invalid data: %s\n", (word)token, 0);
    return -1;
}

int cmdline_format_token(cmdline_state *state, const byte *data, const char *format) {
    word mask = 0;
    int length = cmdline_parse_width(format, &mask, (void *)0);
    if (length < 0) {
        cmdline_error("invalid data = %s\n", (word)format, 0);
        return -1;
    }
    if (mask) {
        if (state->flags) return length;
        fprintf(stdout, "%c:0x%x", (byte)*format, get32(data) & mask);
    } else {
        /* The stock buffer is followed by the zero mask word. */
        byte label[65];
        label[64] = 0;
        byte *end = copy_until(label, format, 64, 1);
        if (*end) {
            cmdline_error("Error: too long fmt %s\n", (word)format, 0);
            return length;
        }
        if (state->flags) return length;
        fprintf(stdout, "%s:%s", label, data);
    }
    fputc('\n', stdout);
    return length;
}

word cmdline_read_data_from_args(byte *buffer, word capacity, cmdline_state *state) {
    word total = 0, index = state->index;
    while ((int)index < (int)((word)state->remaining + state->index)) {
        int length = cmdline_decode_token(buffer, state->arguments[index]);
        if (length < 0) return 0xffffffffu;
        total += (word)length;
        if (total >= capacity) return total;
        buffer += length;
        index++;
    }
    return total;
}

word cmdline_write_data_via_args(const byte *buffer, word capacity, cmdline_state *state) {
    word total = 0, index = state->index;
    while ((int)index < (int)((word)state->remaining + state->index)) {
        int length = cmdline_format_token(state, buffer, state->arguments[index]);
        if (length < 0) return 0xffffffffu;
        total += (word)length;
        if (total >= capacity) return total;
        buffer += length;
        index++;
    }
    return total;
}

static void *open_file(const char *name, const char *mode) {
    if (!name) return (void *)0;
    void *file = fopen(name, mode);
    if (!file) perror(name);
    return file;
}

word cmdline_read_data_from_ibfile(byte *buffer, word capacity, cmdline_state *state) {
    void *file = open_file(state->input_binary_file, "rb");
    if (!file) return 0xffffffffu;
    word index;
    for (index = 0; index < capacity; index++) {
        word count = fread(buffer + index, 1, 1, file);
        if (feof(file)) break;
        if (count != 1) {
            cmdline_error("Error: read %s, ret = %d\n", (word)state->input_binary_file, count);
            fclose(file);
            return 0xffffffffu;
        }
    }
    fclose(file);
    return index;
}

word cmdline_write_data_to_obfile(const byte *buffer, word capacity, cmdline_state *state) {
    void *file = open_file(state->output_binary_file, "wb");
    if (!file) return 0xffffffffu;
    word index;
    for (index = 0; index < capacity; index++) {
        word count = fwrite(buffer + index, 1, 1, file);
        if (feof(file)) break;
        if (count != 1) {
            cmdline_error("Error: write %s, ret = %d\n", (word)state->output_binary_file, count);
            fclose(file);
            return 0xffffffffu;
        }
    }
    fclose(file);
    return index;
}

word cmdline_read_data_from_file(byte *buffer, word capacity, cmdline_state *state) {
    void *file = open_file(state->input_file, "r");
    if (!file) return 0xffffffffu;
    word total = 0;
    char line[64];
    while (total < capacity && fgets(line, 64, file)) {
        const char *token = cmdline_line_token(line);
        if (!token) continue;
        int length = cmdline_decode_token(buffer, token);
        if (length < 0) {
            fclose(file);
            return 0xffffffffu;
        }
        buffer += length;
        total += (word)length;
    }
    fclose(file);
    return total;
}

word cmdline_write_data_via_file(const byte *buffer, word capacity, cmdline_state *state) {
    void *file = open_file(state->input_file, "r");
    if (!file) return 0xffffffffu;
    word total = 0;
    char line[64];
    while (total < capacity && fgets(line, 64, file)) {
        const char *token = cmdline_line_token(line);
        if (!token) continue;
        int length = cmdline_format_token(state, buffer, token);
        if (length < 0) {
            fclose(file);
            return 0xffffffffu;
        }
        buffer += length;
        total += (word)length;
    }
    fclose(file);
    return total;
}

word cmdline_write_bindata_to_stdout(const byte *buffer, word length) {
    for (word i = 0; i < length; i++) {
        fprintf(stdout, "0x%02x ", (word)buffer[i]);
        if ((i & 15) == 15) fputc('\n', stdout);
    }
    fputc('\n', stdout);
    return length;
}

void cmdline_show_usage(const char *program, const char *syntax, const word *catalog) {
    fprintf(stdout, "Usage: %s %s", program, syntax);
    fputs("options\n", stdout);
    const word *callbacks = (const word *)catalog[0];
    for (int i = 0; i < (int)catalog[2]; i++) {
        const char *help = (const char *)callbacks[3 * i + 2];
        if (help) fputs(help, stdout);
    }
}

void cmdline_show_revision(void) {
    fprintf(stdout, "verion: %s @ %s %s\n", "1.7", "Jan 24 2019", "08:46:19");
    exit(0);
}
