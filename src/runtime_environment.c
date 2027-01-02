/* Independently reconstructed supplied ARM glibc-2.11.2 environment store.
 * getenv 0x267cc; putenv 0x26890; add 0x268e0; setenv 0x26c78;
 * unsetenv 0x26cb4; clearenv 0x26db4; intern tree 0x99ebc..0x9a0a0.
 * Strings/vectors must remain valid, terminated storage. Inputs and allocator
 * results are bounded by the caller; concurrency is an explicit lock adapter.
 */
typedef unsigned int env_size;
typedef struct env_node {
    const char *key;
    struct env_node *left, *right;
    unsigned char color;
    unsigned char unused[3];
} env_node;

extern env_size strlen(const char *);
extern char *strchr(const char *, int);
extern int strcmp(const char *, const char *);
extern int strncmp(const char *, const char *, env_size);
extern void *memcpy(void *, const void *, env_size);
extern void *runtime_environment_malloc(env_size);
extern void *runtime_environment_realloc(void *, env_size);
extern void runtime_environment_free(void *);
extern int *runtime_environment_errno_location(void);
extern int runtime_environment_compare_exchange(unsigned, unsigned, volatile unsigned *);
extern void runtime_environment_lock_wait(volatile unsigned *);
extern int runtime_environment_futex(volatile unsigned *, unsigned, unsigned, void *);

char **__environ;
extern char **environ __attribute__((weak, alias("__environ")));
extern char **_environ __attribute__((weak, alias("__environ")));
char **runtime_environment_last_environ;
env_node *runtime_environment_known_values;
volatile unsigned runtime_environment_mutex;

static void lock_environment(void) {
    for (;;) {
        if (runtime_environment_mutex != 0) {
            runtime_environment_lock_wait(&runtime_environment_mutex);
            return;
        }
        if (runtime_environment_compare_exchange(0, 1, &runtime_environment_mutex) == 0) return;
    }
}

static void unlock_environment(void) {
    unsigned previous;
    do {
        previous = runtime_environment_mutex;
    } while (runtime_environment_compare_exchange(previous, 0, &runtime_environment_mutex) != 0);
    if ((int)previous > 1)
        (void)runtime_environment_futex(&runtime_environment_mutex, 129, 1, (void *)0);
}

/* Preserve the supplied node's unused color bits, including malloc contents. */
static void black(env_node *node) { node->color &= 0xfe; }
static void red(env_node *node) { node->color |= 1; }

static void split_node(env_node *node, env_node **parent_link,
                       env_node **grand_link, int parent_direction,
                       int grand_direction, int force) {
    env_node *right = node->right;
    env_node *left = node->left;
    if (force != 1 && (right == (env_node *)0 || left == (env_node *)0 ||
        !(right->color & 1) || !(left->color & 1))) return;
    red(node);
    if (right != (env_node *)0) black(right);
    if (left != (env_node *)0) black(left);
    if (parent_link != (env_node **)0 && ((*parent_link)->color & 1)) {
        env_node *parent = *parent_link;
        env_node *grand = *grand_link;
        int crossed = parent_direction > 0;
        if (grand_direction > 0) crossed = !crossed;
        if (crossed) {
            red(parent);
            red(grand);
            black(node);
            if (parent_direction < 0) {
                node->right = parent;
                parent->left = right;
                env_node *temporary = node->left;
                node->left = grand;
                grand->right = temporary;
            } else {
                parent->right = left;
                env_node *temporary = node->right;
                node->left = parent;
                node->right = grand;
                grand->left = temporary;
            }
            *grand_link = node;
        } else {
            *grand_link = parent;
            black(parent);
            red(grand);
            if (parent_direction < 0) {
                env_node *temporary = parent->right;
                parent->right = grand;
                grand->left = temporary;
            } else {
                env_node *temporary = parent->left;
                parent->left = grand;
                grand->right = temporary;
            }
        }
    }
}

static const char *find_value(const char *key) {
    env_node *node = runtime_environment_known_values;
    while (node != (env_node *)0) {
        int order = strcmp(key, node->key);
        if (order == 0) return node->key;
        node = order < 0 ? node->left : node->right;
    }
    return (const char *)0;
}

static void remember_value(const char *key) {
    env_node **link = &runtime_environment_known_values;
    env_node **parent = (env_node **)0;
    env_node **grand = (env_node **)0;
    int parent_direction = 0, grand_direction = 0;
    env_node *node = *link;
    if (node != (env_node *)0) black(node);
    while (node != (env_node *)0) {
        int order = strcmp(key, node->key);
        if (order == 0) return;
        split_node(*link, parent, grand, parent_direction, grand_direction, 0);
        env_node **next = order < 0 ? &node->left : &node->right;
        if (*next == (env_node *)0) {
            env_node *fresh = runtime_environment_malloc(sizeof(env_node));
            if (fresh == (env_node *)0) return;
            *next = fresh;
            fresh->key = key;
            fresh->left = fresh->right = (env_node *)0;
            red(fresh);
            split_node(fresh, link, parent, order, parent_direction, 1);
            return;
        }
        grand_direction = parent_direction;
        parent_direction = order;
        grand = parent;
        parent = link;
        link = next;
        node = *link;
    }
    node = runtime_environment_malloc(sizeof(env_node));
    if (node != (env_node *)0) {
        *link = node;
        node->key = key;
        node->left = node->right = (env_node *)0;
        red(node);
    }
}

static char *copy_end(char *destination, const void *source, env_size count) {
    memcpy(destination, source, count);
    return destination + count;
}

static char *owned_value(const char *name, env_size name_length,
                         const char *value, env_size value_length, char **append_slot) {
    env_size size = name_length + 1 + value_length;
    char temporary[size];
    char *cursor = copy_end(temporary, name, name_length);
    cursor = copy_end(cursor, "=", 1);
    copy_end(cursor, value, value_length);
    const char *existing = find_value(temporary);
    if (existing != (const char *)0) {
        if (append_slot != (char **)0) *append_slot = (char *)existing;
        return (char *)existing;
    }
    char *result = runtime_environment_malloc(size);
    if (append_slot != (char **)0) *append_slot = result;
    if (result != (char *)0) {
        memcpy(result, temporary, size);
        remember_value(result);
    }
    return result;
}

static int add_environment(const char *name, const char *value,
                            char *combined, int replace) {
    env_size name_length = strlen(name);
    env_size value_length = value != (const char *)0 ? strlen(value) + 1 : 0;
    lock_environment();
    env_size count = 0;
    char **entry = __environ;
    if (entry != (char **)0) {
        while (*entry != (char *)0) {
            if (strncmp(*entry, name, name_length) == 0 && (*entry)[name_length] == '=') break;
            ++count;
            ++entry;
        }
        if (*entry != (char *)0) {
            if (replace != 0) {
                char *stored = combined != (char *)0 ? combined :
                    owned_value(name, name_length, value, value_length, (char **)0);
                if (stored == (char *)0) {
                    unlock_environment();
                    return -1;
                }
                *entry = stored;
            }
            unlock_environment();
            return 0;
        }
    }
    char **grown = runtime_environment_realloc(runtime_environment_last_environ,
                                                (count + 2) * sizeof(char *));
    if (grown == (char **)0) {
        unlock_environment();
        return -1;
    }
    grown[count] = combined != (char *)0 ? combined :
        owned_value(name, name_length, value, value_length, grown + count);
    if (grown[count] == (char *)0) {
        *runtime_environment_errno_location() = 12;
        unlock_environment();
        return -1;
    }
    if (__environ != runtime_environment_last_environ)
        memcpy(grown, __environ, count * sizeof(char *));
    grown[count + 1] = (char *)0;
    __environ = runtime_environment_last_environ = grown;
    unlock_environment();
    return 0;
}

char *getenv(const char *name) {
    env_size length = strlen(name);
    if (__environ == (char **)0 || name[0] == 0) return (char *)0;
    for (char **entry = __environ; *entry != (char *)0; ++entry) {
        if (strncmp(*entry, name, length) == 0 && (*entry)[length] == '=')
            return *entry + length + 1;
    }
    return (char *)0;
}

__attribute__((weak)) int setenv(const char *name, const char *value, int replace) {
    if (name == (const char *)0 || name[0] == 0 || strchr(name, '=') != (char *)0) {
        *runtime_environment_errno_location() = 22;
        return -1;
    }
    return add_environment(name, value, (char *)0, replace);
}

__attribute__((weak)) int unsetenv(const char *name) {
    if (name == (const char *)0 || name[0] == 0 || strchr(name, '=') != (char *)0) {
        *runtime_environment_errno_location() = 22;
        return -1;
    }
    env_size length = strlen(name);
    lock_environment();
    char **entry = __environ;
    if (entry != (char **)0) {
        while (*entry != (char *)0) {
            if (strncmp(*entry, name, length) == 0 && (*entry)[length] == '=') {
                char **cursor = entry;
                do {
                    *cursor = cursor[1];
                    ++cursor;
                } while (*cursor != (char *)0);
            } else {
                ++entry;
            }
        }
    }
    unlock_environment();
    return 0;
}

int putenv(char *string) {
    char *equal = strchr(string, '=');
    if (equal == (char *)0) {
        (void)unsetenv(string);
        return 0;
    }
    env_size length = (env_size)(equal - string);
    char name[length + 1];
    name[length] = 0;
    memcpy(name, string, length);
    return add_environment(name, (const char *)0, string, 1);
}

__attribute__((weak)) int clearenv(void) {
    lock_environment();
    if (__environ == runtime_environment_last_environ && __environ != (char **)0) {
        runtime_environment_free(__environ);
        runtime_environment_last_environ = (char **)0;
    }
    __environ = (char **)0;
    unlock_environment();
    return 0;
}
