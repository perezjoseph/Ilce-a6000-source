/* Reconstructed from root7 init main, 0x96cc-0x9c02, and shell_loop_pvt.
 * Tables are supplied as decoded records by the surrounding runtime. This file
 * contains the finite startup prefix and one iteration of each shell loop;
 * callers repeat a cycle when exec/fork returns. No stock image is a payload.
 */
typedef unsigned int start_word;
typedef struct { const char *path; const char *arguments; } start_driver;
typedef struct {
    const char *source, *target, *type;
    start_word flags;
    const char *options;
} start_partition;
typedef struct {
    start_word is_qemu, is_nfs, is_oreore_env, is_kernel_only, is_bis;
    start_word is_enable_ctrl_c, is_kmcenv, is_efence, is_duma, is_gdb;
    start_word is_forced_senser, is_cho, pvtroot_done;
    int profile_fd;
} start_state;
typedef struct {
    const start_partition *partitions;
    const start_driver *early_drivers, *main_drivers;
} start_tables;

enum { START_BIS_SHELL = 1, START_PIVOT_SHELL = 2, START_LOGIN_LOOP = 3 };
enum { START_RETRY = 0, START_RETURN = 1 };

extern int init_start_mount_partition(const start_partition *);
extern int init_start_open(const char *, int, int);
extern void init_start_profile(const char *);
extern void init_start_profile_exit(void);
extern int init_start_putenv(const char *);
extern void init_start_stack_limit(void);
extern start_word init_start_signal(int, start_word);
extern void init_start_child_handler(int);
extern void init_start_check_modes(start_state *, start_word);
extern int init_start_load_drivers(const start_driver *, int);
extern int init_start_chdir(const char *);
extern int init_start_syscall(start_word, const char *, const char *);
extern int init_start_chroot(const char *);
extern int init_start_snprintf(char *, start_word, const char *, const char *);
extern int init_start_mount(const char *, const char *, const char *, start_word, const void *);
extern int init_start_close(int);
extern int *init_start_errno_location(void);
extern int init_start_printf(const char *, const char *, int);
extern void init_start_report(const char *, const char *, start_word, const char *, int);
extern int init_start_dup2(int, int);
extern int init_start_fcntl(int, int, start_word);
extern int init_start_environment(void);
extern int init_start_write(int, const void *, start_word);
extern int init_start_umount(const char *);
extern int init_start_system(const char *);
extern void init_start_run_bg(const char *);
extern void init_start_low_memory(void);
extern void init_start_term_echo(void);
extern int init_start_fork(void);
extern int init_start_wait4(int, void *, int, void *);
extern unsigned int init_start_sleep(unsigned int);
extern int init_start_setsid(void);
extern int init_start_execv(const char *, const char *const *);
extern void init_start_exit(int) __attribute__((noreturn));

static int reopen_console(start_state *state, int force_tty,
                          const char *function, start_word line) {
    init_start_close(1);
    init_start_close(2);
    init_start_close(0);
    int *error = init_start_errno_location();
    *error = 0;
    const char *path = force_tty || state->is_enable_ctrl_c ? "/dev/ttycons" : "/dev/console";
    int fd = init_start_open(path, 0x802, 0);
    if (fd < 0) {
        init_start_report("init %s:(%d): shell_loop: can not open %s: errno=%d\n",
                          function, line, "/dev/ttycons", *error);
        return -1;
    }
    init_start_dup2(fd, 0);
    init_start_dup2(fd, 1);
    init_start_dup2(fd, 2);
    if (fd > 2) init_start_close(fd);
    if (force_tty || state->is_enable_ctrl_c) {
        start_word flags = (start_word)init_start_fcntl(0, 3, 0);
        init_start_fcntl(0, 4, flags & ~0x800u);
    }
    return 0;
}

int init_startup(start_state *state, const start_tables *tables) {
    const start_partition *p = tables->partitions;
    char command[256];
    int result = init_start_mount_partition(p);
    if (result != 0) goto finish;
    state->profile_fd = init_start_open("/proc/snsc_boot_time", 1, 0);
    init_start_profile("<<init start>>");
    init_start_putenv("HOME=/");
    init_start_putenv("PATH=/sbin:/bin:/usr/sbin:/usr/bin:/devel/usr/bin");
    init_start_putenv("TOPRC=/etc/toprc");
    init_start_putenv("MALLOC_OPTIONS=gfffffffff");
    init_start_putenv("LT_ABORTREASON=0");
    init_start_stack_limit();
    init_start_signal(17, (start_word)&init_start_child_handler);
    init_start_check_modes(state, 1);
    init_start_load_drivers(tables->early_drivers, 5);

    if (!state->is_qemu) {
        if (!state->is_nfs) {
            result = init_start_mount_partition(p + 18);
            if (result != 0) result = init_start_mount_partition(p + 19);
            if (result == 0) {
                init_start_chdir("/rootfs");
                if (init_start_syscall(0xda, ".", "initrd") != 0)
                    init_start_printf("%s: pivot_root failed: errno = %d\n", "main",
                                      *init_start_errno_location());
                init_start_chroot(".");
                init_start_snprintf(command, 128, "/initrd/%s", p[0].target);
                if (init_start_mount(command, p[0].target, p[0].type, 0x2000, (void *)0) != 0)
                    init_start_printf("%s: move_partition failed: errno = %d\n", "main",
                                      *init_start_errno_location());
                reopen_console(state, 0, "reopen_fds", 701);
                state->pvtroot_done = 1;
            }
            result = init_start_mount_partition(p + 7);
            if (result != 0) {
                init_start_printf("%s: mounting /usr as ext2 failed(%d), trying no-compress\n", "main", result);
                result = init_start_mount_partition(p + 16);
                if (result != 0) {
                    init_start_printf("%s: mounting /usr as ext2(no-compress) failed(%d), trying cramfs\n", "main", result);
                    result = init_start_mount_partition(p + 6);
                    if (result != 0) {
                        init_start_printf("%s: mounting /usr as cramfs failed(%d), trying vfat\n", "main", result);
                        init_start_mount_partition(p + 8);
                    }
                }
            }
            init_start_mount_partition(p + 5);
        }
        result = init_start_mount_partition(p + 3);
        if (result != 0) {
            init_start_printf("%s: mounting compressed /system failed(%d), trying vfat\n", "main", result);
            init_start_mount_partition(p + 4);
        }
        result = init_start_mount_partition(p + 2);
        if (result != 0)
            init_start_printf("%s: mounting /setting failed(%d).\n", "main", result);
        init_start_mount_partition(p + 17);
        init_start_mount_partition(p + 15);
    }
    init_start_check_modes(state, 2);
    if (state->is_oreore_env) init_start_environment();
    if (state->is_kernel_only) goto finish;

    int fd = init_start_open("/proc/udm/drivers", 1, 0);
    if (fd < 0) {
        init_start_report("init %s:(%d): %s: error open /proc/udm/drivers\n",
                          "set_mindrv", 181, "set_mindrv", 0);
    } else {
        init_start_write(fd, "set", 3);
        init_start_close(fd);
    }
    init_start_load_drivers(tables->main_drivers, 33);
    init_start_check_modes(state, 3);
    if (state->is_bis) {
        for (start_word i = 0; i < sizeof(command); ++i) command[i] = 0;
        init_start_umount(p[17].target);
        init_start_snprintf(command, 256, "/sbin/mkdosfs -s 32 %s", p[17].source);
        init_start_system(command);
        init_start_mount_partition(p + 17);
        init_start_mount_partition(p + 1);
        init_start_system("/usr/bin/swap_prepare.sh");
    }
    const char *preload = (const char *)0;
    int duma = 0;
    if (state->is_kmcenv) preload = "LD_PRELOAD=/usr/tool/libkmcsup.so.2.0.0";
    else if (state->is_efence) preload = "LD_PRELOAD=/usr/tool/libsonyefence.so";
    else if (state->is_duma) {
        preload = "LD_PRELOAD=/usr/tool/libduma.so";
        duma = 1;
    }
    if (preload) {
        init_start_profile(preload);
        if (duma) {
            init_start_putenv("DUMA_MALLOC_0_STRATEGY=1");
            init_start_putenv("DUMA_PROTECT_FREE=1");
            init_start_putenv("DUMA_ALIGNMENT=4");
            init_start_putenv("DUMA_OUTPUT_FILE=/root/dumaLog.txt");
            init_start_system("echo 1000000 > /proc/sys/vm/max_map_count");
        }
        init_start_putenv(preload);
    }
    if (state->is_gdb) {
        init_start_profile("GDB");
        init_start_system("/usr/bin/bootin.elf");
    } else init_start_run_bg("/usr/bin/bootin.elf");
    if (state->is_forced_senser) init_start_run_bg("/usr/bin/sen.elf");
    init_start_low_memory();
    if (!state->is_cho) init_start_run_bg("/usr/bin/s_start_android.sh");
    init_start_run_bg("/usr/bin/net_cmdd.elf");
    init_start_profile("<<init end>>");
    init_start_profile_exit();

finish:
    if (!state->is_bis) init_start_mount_partition(p + 1);
    init_start_putenv("LD_PRELOAD=");
    init_start_profile_exit();
    if (state->is_bis) return START_BIS_SHELL;
    if (state->pvtroot_done) return START_PIVOT_SHELL;
    return START_LOGIN_LOOP;
}

/* One exec attempt. A returned exec is followed by another identical cycle in
 * the original infinite loop. BIS adds a one-second delay inside its script. */
void init_start_shell_once(int handoff) {
    const char *script = handoff == START_BIS_SHELL
        ? "sleep 1; umount /initrd;freeramdisk /dev/ram0;while true;do /bin/ash --login;echo shell_loop_pvt;done"
        : "umount /initrd;freeramdisk /dev/ram0;while true;do /bin/ash --login;echo shell_loop_pvt;done";
    const char *arguments[] = {"/bin/ash", "-c", script, (const char *)0};
    init_start_term_echo();
    init_start_signal(17, 1);
    init_start_execv(arguments[0], arguments);
}

/* One ordinary fork-loop iteration. START_RETURN reproduces main returning zero
 * after a child console-open failure. A returned exec terminates via exit(1). */
int init_start_login_once(start_state *state) {
    init_start_term_echo();
    int pid = init_start_fork();
    if (pid != 0) {
        if (pid > 0) init_start_wait4(pid, (void *)0, 0, (void *)0);
        init_start_sleep(2);
        return START_RETRY;
    }
    const char *arguments[] = {"/bin/ash", "--login", (const char *)0};
    init_start_signal(17, 1);
    if (init_start_setsid() < 0) {
        init_start_report("init %s:(%d): shell_loop: setsid failed: errno=%d\n",
                          "shell_loop", 1102, (const char *)0, *init_start_errno_location());
    } else if (state->is_enable_ctrl_c) {
        if (reopen_console(state, 1, "shell_loop", 1114) < 0) return START_RETURN;
    }
    init_start_execv(arguments[0], arguments);
    init_start_exit(1);
}
