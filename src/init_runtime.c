/* Root7 init's small runtime helpers: 0x8cac-0x8d18, 0x8e34-0x8e88,
 * and 0x8ff8-0x9014. OS adapters remain external. */
typedef unsigned int runtime_word;

extern int init_runtime_close(int);
extern int init_runtime_write(int, const void *, runtime_word);
extern int init_runtime_tcgetattr(int, void *);
extern int init_runtime_tcsetattr(int, int, const void *);
extern int init_runtime_fork(void);
extern int init_runtime_execv(const char *, const char *const *);
extern void init_runtime_exit(int) __attribute__((noreturn));
extern int init_runtime_waitpid(int, int *, int);
extern void init_runtime_report(const char *, const char *, runtime_word,
                                const char *, const char *, int);

int init_profile_fd = -1;

void init_runtime_profile(const char *text) {
    int fd = init_profile_fd;
    if (fd > 0) {
        runtime_word length = 0;
        while (text[length] != 0) ++length;
        init_runtime_write(fd, text, length);
    }
}

void init_runtime_profile_exit(void) {
    if (init_profile_fd > 0) {
        init_runtime_close(init_profile_fd);
        init_profile_fd = -1;
    }
}

void init_runtime_term_echo(void) {
    runtime_word attributes[15];
    if (init_runtime_tcgetattr(1, attributes) == 0) {
        attributes[3] |= 8;
        init_runtime_tcsetattr(1, 0, attributes);
    }
}

int init_runtime_run_bg(const char *path) {
    int pid = init_runtime_fork();
    if (pid == 0) {
        const char *arguments[] = {path, (const char *)0};
        init_runtime_profile(path);
        init_runtime_execv(path, arguments);
        init_runtime_exit(-1);
    }
    if (pid < 0)
        init_runtime_report("init %s:(%d): %s: error fork %s\n",
                            "run_bg_process", 631, "run_bg_process", path, 0);
    return pid;
}

void init_runtime_child_handler(int signal) {
    int status;
    (void)signal;
    while (init_runtime_waitpid(-1, &status, 1) > 0) { }
}
