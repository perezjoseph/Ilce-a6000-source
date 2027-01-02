// Reconstructed libtestcmd_scn module cache and message worker, ARM32 ABI.
typedef unsigned char byte;
typedef unsigned word;
typedef struct scn_link { struct scn_link *next, *previous; } scn_link;
typedef int (*scn_entry)(void *, int, int);
typedef struct {
    char name[32];
    void *library;
    scn_entry entry;
    scn_link link;
} scn_module;
typedef struct { char name[32]; int length, capacity; byte payload[]; } scn_message;

_Static_assert(sizeof(scn_module) == 48, "ARM32 module record required");
scn_link scenario_modules = { &scenario_modules, &scenario_modules };
int scenario_thread;

extern void *scn_allocate(word);
extern void scn_free(void *);
extern int scn_format(char *, word, const char *, const char *, const char *, const char *);
extern void *scn_dlopen(const char *, int);
extern scn_entry scn_dlsym(void *, const char *);
extern const char *scn_dlerror(void);
extern int scn_dlclose(void *);
extern int scn_receive(word, scn_message **, word);
extern int scn_send(word, scn_message *);
extern int scn_allocate_message(word, scn_message **, word, word);
extern int scn_free_message(word, scn_message *);
extern int scn_create_thread(const word *, int *);
extern int scn_wait_thread(int);
extern void scn_exit_thread(void);

static word bounded_length(const char *text) {
    word length = 0;
    while (length < 128 && text[length]) length++;
    return length;
}

static int same_name(const char *left, const char *right) {
    while (*left && *left == *right) { left++; right++; }
    return *left == *right;
}

scn_module *scn_open(const char *name) {
    static const char prefix[] = "/usr/scenario/";
    static const char suffix[] = ".so";
    word capacity = bounded_length(prefix) + bounded_length(name) + bounded_length(suffix) + 1;
    char *path = scn_allocate(capacity);
    if (!path) return (void *)0;
    int count = scn_format(path, capacity, "%s%s%s", prefix, name, suffix);
    if (count < 0 || (int)capacity <= count) {
        scn_free(path);
        return (void *)0;
    }
    void *library = scn_dlopen(path, 1);
    if (!library) {
        scn_free(path);
        return (void *)0;
    }
    scn_free(path);
    scn_dlerror();
    scn_entry entry = scn_dlsym(library, "scenario_run");
    if (scn_dlerror()) {
        scn_dlclose(library);
        return (void *)0;
    }
    scn_module *module = scn_allocate(sizeof(*module));
    if (!module) return (void *)0;
    for (word i = 0; i < 32; i++) module->name[i] = name[i];
    module->library = library;
    module->entry = entry;
    module->link.previous = &scenario_modules;
    module->link.next = scenario_modules.next;
    scenario_modules.next = &module->link;
    module->link.next->previous = &module->link;
    return module;
}

void scn_close(scn_module *module) {
    module->link.previous->next = module->link.next;
    module->link.next->previous = module->link.previous;
    scn_dlclose(module->library);
    scn_free(module);
}

int scn_run(scn_module *module, void *payload, int length, int capacity) {
    int result = module->entry(payload, length, capacity);
    return result > capacity ? -0x4f9 : result;
}

void scn_worker(void) {
    for (;;) {
        scn_message *message;
        if (scn_receive(0xdc0292, &message, 0xffffffffu)) continue;
        if (!message) {
            scn_free_message(0xdc0292, message);
            continue;
        }
        if (message->length == -1) {
            scn_free_message(0xdc0292, message);
            while (scenario_modules.previous != &scenario_modules)
                scn_close((scn_module *)((byte *)scenario_modules.previous - 40));
            scn_exit_thread();
            return;
        }
        scn_module *module = (void *)0;
        for (scn_link *link = scenario_modules.previous; link != &scenario_modules; link = link->previous) {
            scn_module *candidate = (scn_module *)((byte *)link - 40);
            if (same_name(candidate->name, message->name)) {
                module = candidate;
                break;
            }
        }
        if (!module) module = scn_open(message->name);
        if (!module) message->length = -0x500;
        else message->length = scn_run(module, message->payload, message->length, message->capacity);
        word destination = ((word *)message)[-1];
        if (scn_send(destination, message)) scn_free_message(0xdc0292, message);
    }
}

void scn_init(void) {
    word configuration[6] = { (word)"testcmd_scn", 0, (word)scn_worker, 0, 0xdc, 0 };
    if (!scenario_thread) scn_create_thread(configuration, &scenario_thread);
}

void scn_exit(void) {
    if (!scenario_thread) return;
    scn_message *message;
    if (scn_allocate_message(0xdc0292, &message, 43, 1)) return;
    message->length = -1;
    if (scn_send(0xdc0292, message)) {
        scn_free_message(0xdc0292, message);
        return;
    }
    if (!scn_wait_thread(scenario_thread)) scenario_thread = 0;
}
