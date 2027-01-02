// Reconstructed driver loading and partition mounting from the rootfs init.
typedef unsigned char byte;
typedef unsigned word;
typedef struct { const char *path; const char *arguments; } init_driver;
typedef struct {
    const char *source;
    const char *target;
    const char *type;
    word flags;
    const void *options;
} init_partition;

extern void init_profile(const char *);
extern int init_open(const char *, int, int);
extern int init_close(int);
extern int init_fstat(int, void *);
extern void *init_mmap(void *, word, int, int, int, word);
extern int init_munmap(void *, word);
extern int init_syscall(word, void *, word, const char *);
extern int init_mount(const char *, const char *, const char *, word, const void *);
extern int init_statfs(const char *, void *);
extern int init_umount(const char *);
extern int init_snprintf(char *, word, const char *, const char *);
extern int init_system(const char *);
extern int *init_errno_location(void);
/* Raw ARM32 variadic argument words preserve each stock diagnostic's order. */
extern void init_rootfs_report(const char *, const char *, word,
                               word, word, word, word);

int init_load_drivers(const init_driver *drivers, int count) {
    int result = 0;
    init_profile("<<insmod start>>");
    for (int i = 0; i < count; i++) {
        init_profile(drivers[i].path);
        int fd = init_open(drivers[i].path, 0, 0);
        if (fd < 0) {
            result = -1;
            init_rootfs_report("init %s:(%d): error: open file: %s , option: %s \n",
                               "ko_insmod", 1315, (word)drivers[i].path,
                               (word)drivers[i].arguments, 0, 0);
            continue;
        }
        word stat_buffer[24];
        init_fstat(fd, stat_buffer);
        word size = stat_buffer[11];
        void *module = init_mmap((void *)0, size, 1, 1, fd, 0);
        if (module == (void *)0xffffffffu) {
            result = -1;
            init_rootfs_report("init %s:(%d): mmap `%s' error\n", "ko_insmod",
                               1323, (word)drivers[i].path, 0, 0, 0);
            init_close(fd);
            continue;
        }
        result = init_syscall(0x80, module, size, drivers[i].arguments);
        if (result != 0) {
            int error = *init_errno_location();
            init_rootfs_report("init %s:(%d): error(%d): insmod %s %s\n",
                               "ko_insmod", 1330, (word)error,
                               (word)drivers[i].path, (word)drivers[i].arguments, 0);
        }
        init_munmap(module, size);
        init_close(fd);
    }
    init_profile("<<insmod end>>");
    return result;
}

int init_mount_partition(const init_partition *partition) {
    char command[256];
    for (unsigned i = 0; i < sizeof(command); i++) command[i] = 0;
    init_profile(partition->target);
    int result = init_mount(partition->source, partition->target, partition->type,
                            partition->flags, partition->options);
    if (result != 0) {
        int error = *init_errno_location();
        init_rootfs_report("init %s:(%d): mounting1 %s -> %s as %s failed.  errno(%d)\n",
                           "mount_partition", 1252, (word)partition->source,
                           (word)partition->target, (word)partition->type, (word)error);
        return result;
    }
    if (partition->flags != 0xc0ed0490u) return result;
    const char *type = partition->type;
    if (type[0] != 'v' || type[1] != 'f' || type[2] != 'a' || type[3] != 't') return result;
    word filesystem[16];
    if (init_statfs(partition->target, filesystem) != 0) {
        int error = *init_errno_location();
        init_rootfs_report("init %s:(%d): %s: statfs() error=%d\n",
                           "mount_partition", 1262, (word)partition->target,
                           (word)error, 0, 0);
        return result;
    }
    if (filesystem[3] * filesystem[1] > 0x32000u) return result;
    init_profile("go dosfsck");
    if (init_umount(partition->target) != 0) {
        int error = *init_errno_location();
        init_rootfs_report("init %s:(%d): %s: statfs() error=%d",
                           "mount_partition", 1275, (word)partition->target,
                           (word)error, 0, 0);
        return result;
    }
    init_snprintf(command, sizeof(command), "/sbin/dosfsck -Y %s", partition->source);
    if (init_system(command) != 0) {
        int error = *init_errno_location();
        init_rootfs_report("init %s:(%d): %s: dosfsck failed, err=%d.",
                           "mount_partition", 1282, (word)partition->target,
                           (word)error, 0, 0);
    }
    init_profile("go dosfsck done.");
    result = init_mount(partition->source, partition->target, partition->type,
                        partition->flags, partition->options);
    if (result != 0) {
        int error = *init_errno_location();
        init_rootfs_report("init %s:(%d): mounting2 %s -> %s as %s failed.  errno(%d)",
                           "mount_partition", 1293, (word)partition->source,
                           (word)partition->target, (word)partition->type, (word)error);
    }
    return result;
}
