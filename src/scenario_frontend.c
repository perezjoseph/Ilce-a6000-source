/* Partition-15 scenario.elf, Thumb main 0x8b94 and argument cursors. */
typedef unsigned word;

typedef struct {
    word input_file, input_binary_file, output_binary_file;
    word fields[2];
    word index;
    int remaining;
    const char **arguments;
    word tail;
} frontend_state;

typedef void (*frontend_function)(void);
typedef struct {
    word size;
    frontend_function read, write;
    word fields[3];
} frontend_command;

typedef struct {
    frontend_function callback;
    void *context;
    const char *help;
} frontend_callback;

typedef struct {
    const char *name;
    word arguments, flags, callback_index;
} frontend_option;

typedef struct {
    frontend_callback *callbacks;
    const frontend_option *options;
    word count;
} frontend_options;

extern void cmdline_init(frontend_command *, frontend_state *);
extern int cmdline_get_opts(frontend_state *, frontend_options *, int, const char **);
extern int cmdline_get_size(frontend_command *, frontend_state *);
extern void cmdline_show_usage(const char *, const char *, frontend_options *);
extern void cmdline_show_revision(void);
extern void cmdline_get_ifile(void);
extern void cmdline_get_ibfile(void);
extern void cmdline_get_obfile(void);
extern void cmdline_read_data_from_ibfile(void);
extern void cmdline_read_data_from_file(void);
extern void cmdline_read_data_from_args(void);
extern void cmdline_write_data_to_obfile(void);
extern void cmdline_write_bindata_to_stdout(void);
extern int testcmd_run_scenario(const char *, frontend_command *);
extern void frontend_missing_name(void);

_Static_assert(sizeof(frontend_state) == 36, "ARM32 parser state required");
_Static_assert(sizeof(frontend_command) == 24, "ARM32 command required");

const char *frontend_next_argument(frontend_state *state) {
    if (state->remaining <= 0) {
        frontend_missing_name();
        return (void *)0;
    }
    const char *argument = state->arguments[state->index];
    state->remaining--;
    state->index++;
    return argument;
}

int frontend_take_scenario(const char **name, frontend_command *command,
                           frontend_state *state) {
    *name = frontend_next_argument(state);
    if (!*name)
        return -1;
    /* The stock helper deliberately ignores cmdline_get_size's return. */
    cmdline_get_size(command, state);
    return 0;
}

int scenario_frontend_main(int argc, const char **argv) {
    frontend_state state;
    frontend_command command;
    frontend_callback callbacks[4] = {
        {cmdline_show_revision, (void *)0,
         "\t--ver\n\t\tshow version number of testcmd module\n\n"},
        {cmdline_get_ifile, &state,
         "\t--ifile ifile\n\t\tpayload text filename to input\n\n"},
        {cmdline_get_ibfile, &state,
         "\t--ibfile ibfile\n\t\tpayload binary filename to input\n\n"},
        {cmdline_get_obfile, &state,
         "\t--obfile obfile\n\t\tpayload binary filename to output\n\n"},
    };
    const frontend_option options[5] = {
        {"ver", 0, 0, 0}, {"ifile", 1, 0, 1},
        {"ibfile", 1, 0, 2}, {"obfile", 1, 0, 3},
        {(void *)0, 0, 0, 0},
    };
    frontend_options catalog = {callbacks, options, 4};
    const char *name;
    cmdline_init(&command, &state);
    if (cmdline_get_opts(&state, &catalog, argc, argv) < 0 || argc < 2 ||
        frontend_take_scenario(&name, &command, &state) < 0) {
        cmdline_show_usage(argv[0],
            "<options> [scenario_name] [size]:[data] ...\n\n"
            "\tscenario_name\n\t\tspecified scenario name like below\n"
            "\t\t\t/usr/scenario/xxxx.so\n\t\t\t              ^^^^\n"
            "\tsize\n\t\tb|w|d|digit\n\n"
            "\tdata\n\t\tdecimal or hex(0x) or string\n\n", &catalog);
        return -1;
    }
    command.read = state.input_binary_file ? cmdline_read_data_from_ibfile :
                   state.input_file ? cmdline_read_data_from_file :
                                      cmdline_read_data_from_args;
    command.write = state.output_binary_file ? cmdline_write_data_to_obfile :
                                               cmdline_write_bindata_to_stdout;
    return testcmd_run_scenario(name, &command) == 0 ? 0 : -1;
}
