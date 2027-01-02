/* Reconstructed from the supplied root7 /sbin/init (ARM addresses 0x9018-0x93f0).
 * The I/O and diagnostic adapters belong to the surrounding init runtime.
 * Diagnostics retain the stock format, function, source line and final argument;
 * text is non-null for a %s argument, otherwise number supplies the %d argument.
 */
typedef unsigned int mode_word;

extern int init_mode_open(const char *, int);
extern int init_mode_read(int, void *, mode_word);
extern int init_mode_close(int);
extern int *init_mode_errno_location(void);
extern void init_mode_report(const char *format, const char *function,
                             mode_word line, const char *text, int number);

mode_word init_is_qemu;
mode_word init_is_nfs;
mode_word init_is_oreore_env;
mode_word init_is_kernel_only;
mode_word init_is_kmcenv;
mode_word init_is_gdb;
mode_word init_is_duma;
mode_word init_is_efence;
mode_word init_is_bis;
mode_word init_is_cho;
mode_word init_is_forced_senser;
mode_word init_is_enable_ctrl_c;
mode_word init_kernel_cmdline_sz;
char init_kernel_cmdline[4096];

static void clear_buffer(char *buffer) {
    for (mode_word i = 0; i < 1024; ++i) buffer[i] = 0;
}

static int prefix_equal(const char *left, const char *right, mode_word count) {
    for (mode_word i = 0; i < count; ++i) {
        unsigned char a = (unsigned char)left[i];
        unsigned char b = (unsigned char)right[i];
        if (a != b) return 0;
        if (a == 0) return 1;
    }
    return 1;
}

int init_check_forced_senser(void) {
    char buffer[1024];
    clear_buffer(buffer);
    int fd = init_mode_open("/setting/sen/smode", 0);
    if (fd < 0) return -1;
    int amount = init_mode_read(fd, buffer, 256);
    if (amount != 0 && prefix_equal(buffer, "UU", 2) && init_is_bis == 0)
        init_is_forced_senser = 1;
    init_mode_close(fd);
    return 0;
}

int init_check_mode_file(void) {
    char buffer[1024];
    clear_buffer(buffer);
    int fd = init_mode_open("/setting/mode/dmode", 0);
    if (fd < 0) return -1;
    int amount = init_mode_read(fd, buffer, 1024);
    init_mode_close(fd);
    init_is_oreore_env = 1;
    mode_word kernel_only = init_is_kernel_only;
    mode_word kmcenv = init_is_kmcenv;
    mode_word gdb = init_is_gdb;
    mode_word duma = init_is_duma;
    mode_word efence = init_is_efence;
    for (int i = 0; i < amount; ++i) {
        switch (buffer[i]) {
        case '0': kernel_only = 1; break;
        case 'k': case 'K': kmcenv = 1; break;
        case 'g': case 'G': gdb = 1; break;
        case 'd': case 'D': duma = 1; break;
        case 'e': case 'E': efence = 1; break;
        }
    }
    init_is_kernel_only = kernel_only;
    init_is_kmcenv = kmcenv;
    init_is_duma = duma;
    init_is_gdb = gdb;
    init_is_efence = efence;
    return 0;
}

int init_check_qemu(void) {
    char buffer[1024];
    clear_buffer(buffer);
    int fd = init_mode_open("/proc/version", 0);
    if (fd < 0) {
        init_mode_report("init %s:(%d): %s: error reading /proc/version\n",
                         "check_qemu", 252, "check_qemu", 0);
        return -1;
    }
    int amount = init_mode_read(fd, buffer, 1024);
    init_mode_close(fd);
    buffer[1023] = 0;
    /* The ARM loop uses signed comparison after a wrapping subtraction. Its
     * strict bound deliberately omits the final complete-match position. */
    int limit = (int)((mode_word)amount - 4u);
    for (int i = 0; i < limit; ++i) {
        if (buffer[i] == 'q' && buffer[i + 1] == 'e' &&
            buffer[i + 2] == 'm' && buffer[i + 3] == 'u') {
            init_is_qemu = 1;
            break;
        }
    }
    return 0;
}

int init_check_nfs(void) {
    char buffer[1024];
    int fd = init_mode_open("/proc/mounts", 0);
    if (fd < 0) {
        init_mode_report("init %s:(%d): %s: error reading /proc/mounts\n",
                         "check_nfs", 289, "check_nfs", 0);
        return -1;
    }
    int amount = init_mode_read(fd, buffer, 1024);
    init_mode_close(fd);
    buffer[1023] = 0;
    int limit = (int)((mode_word)amount - 3u);
    for (int i = 0; i < limit; ++i) {
        if (buffer[i] == 'n' && buffer[i + 1] == 'f' && buffer[i + 2] == 's') {
            init_is_nfs = 1;
            break;
        }
    }
    return 0;
}

int init_check_bootmode(void) {
    char buffer[1024];
    clear_buffer(buffer);
    int fd = init_mode_open("/proc/udm/upm_bootmode", 0);
    if (fd < 0) {
        int error = *init_mode_errno_location();
        init_mode_report("init %s:(%d): /proc/udm/upm_bootmode open failed. errno(%d)\n",
                         "check_bootmode", 359, (const char *)0, error);
        return 0;
    }
    int amount = init_mode_read(fd, buffer, 1024);
    if (amount != 0) {
        if (prefix_equal(buffer, "ADJUST", 6)) init_is_cho = 1;
        else if (prefix_equal(buffer, "BIS", 3)) init_is_bis = 1;
    }
    init_mode_close(fd);
    return 0;
}

void init_parse_cmdline(void) {
    int fd = init_mode_open("/proc/cmdline", 0);
    if (fd < 0) {
        int error = *init_mode_errno_location();
        init_mode_report("init %s:(%d): /proc/cmdline failed(errno:%d)\n",
                         "parse_cmdline", 397, (const char *)0, error);
    } else {
        mode_word amount = (mode_word)init_mode_read(fd, init_kernel_cmdline, 4096);
        init_kernel_cmdline_sz = amount;
        if (amount > 13) {
            /* The supplied executable retains an unsigned read result and
             * scans i < amount - 14, including on a negative read result.
             * Do not replace this with a clamped or terminator-based scan. */
            for (mode_word i = 0; i < amount - 14; ++i) {
                if (prefix_equal("console=ttyAM0", init_kernel_cmdline + i, 14)) {
                    init_is_enable_ctrl_c = 1;
                    break;
                }
            }
        } else {
            init_mode_report("init %s:(%d): /proc/cmdline too short(sz:%d)\n",
                             "parse_cmdline", 403, (const char *)0, (int)amount);
        }
    }
    init_mode_close(fd);
}
