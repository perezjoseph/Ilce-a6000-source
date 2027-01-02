/* Independently reconstructed from supplied ARM glibc-2.11.2 instructions.
 * Shared scanner 0x89dd4, exchange 0x89c68, global bridge 0x8a988;
 * public wrappers 0x8a9f0/0x8aa08/0x8aa20/0x8aa54 (Thumb).
 * Inputs require valid terminated argv/option arrays and valid optind state.
 * The -W; extension requires a long-option table. Diagnostic localization,
 * allocation and output remain explicit adapters. No host libc is required.
 */
typedef unsigned int getopt_word;
typedef struct {
    const char *name;
    int has_arg;
    int *flag;
    int val;
} getopt_option;
typedef struct {
    int index, errors, option;
    char *argument;
    int initialized;
    const char *next;
    int ordering, posix;
    int first_nonoption, last_nonoption;
} getopt_state;

extern unsigned int strlen(const char *);
extern char *strchr(const char *, int);
extern int strncmp(const char *, const char *, unsigned int);
extern char *runtime_getopt_getenv(const char *);
extern void runtime_getopt_report(const char *, getopt_word, getopt_word, getopt_word);

int optind = 1;
int opterr = 1;
int optopt = '?';
char *optarg;
getopt_state runtime_getopt_state;

static void diagnostic(int enabled, const char *format,
                       getopt_word a, getopt_word b, getopt_word c) {
    if (enabled) runtime_getopt_report(format, a, b, c);
}

static void exchange(const char **argv, getopt_state *state) {
    int bottom = state->first_nonoption;
    int middle = state->last_nonoption;
    int top = state->index;
    while (top > middle && middle > bottom) {
        if (top - middle > middle - bottom) {
            int length = middle - bottom;
            for (int i = 0; i < length; ++i) {
                const char *temporary = argv[bottom + i];
                argv[bottom + i] = argv[top - length + i];
                argv[top - length + i] = temporary;
            }
            top -= length;
        } else {
            int length = top - middle;
            for (int i = 0; i < length; ++i) {
                const char *temporary = argv[bottom + i];
                argv[bottom + i] = argv[middle + i];
                argv[middle + i] = temporary;
            }
            bottom += length;
        }
    }
    state->first_nonoption += state->index - state->last_nonoption;
    state->last_nonoption = state->index;
}

static const getopt_option *find_long(const getopt_option *options,
                                     const char *text, unsigned length,
                                     int long_only, int *index, int *ambiguous) {
    const getopt_option *found = (const getopt_option *)0;
    *ambiguous = 0;
    for (int i = 0; options[i].name != (const char *)0; ++i) {
        const getopt_option *candidate = options + i;
        if (strncmp(candidate->name, text, length) != 0) continue;
        if (strlen(candidate->name) == length) {
            *index = i;
            *ambiguous = 0;
            return candidate;
        }
        if (found == (const getopt_option *)0) {
            found = candidate;
            *index = i;
        } else if (long_only || found->has_arg != candidate->has_arg ||
                   found->flag != candidate->flag || found->val != candidate->val) {
            *ambiguous = 1;
        }
    }
    return found;
}

static int finish_long(int argc, const char **argv, const char *optstring,
                       getopt_state *state, const getopt_option *found,
                       int selected, int *longindex, const char *text,
                       const char *end, int errors, int forwarded,
                       const char *original_argument) {
    if (*end != 0) {
        if (found->has_arg == 0) {
            if (forwarded) {
                diagnostic(errors, "%s: option '-W %s' doesn't allow an argument\n",
                           (getopt_word)argv[0], (getopt_word)found->name, 0);
            } else if (original_argument[1] == '-') {
                diagnostic(errors, "%s: option '--%s' doesn't allow an argument\n",
                           (getopt_word)argv[0], (getopt_word)found->name, 0);
            } else {
                diagnostic(errors, "%s: option '%c%s' doesn't allow an argument\n",
                           (getopt_word)argv[0], (unsigned char)original_argument[0],
                           (getopt_word)found->name);
            }
            state->next = text + strlen(text);
            if (!forwarded) state->option = found->val;
            return '?';
        }
        state->argument = (char *)(end + 1);
    } else if (found->has_arg == 1) {
        if (state->index >= argc) {
            diagnostic(errors, forwarded ? "%s: option '-W %s' requires an argument\n" :
                       "%s: option '--%s' requires an argument\n",
                       (getopt_word)argv[0], (getopt_word)found->name, 0);
            state->next = text + strlen(text);
            if (!forwarded) state->option = found->val;
            return optstring[0] == ':' ? ':' : '?';
        }
        state->argument = (char *)argv[state->index++];
    } else if (forwarded) {
        state->argument = (char *)0;
    }
    state->next = text + strlen(text);
    if (longindex != (int *)0) *longindex = selected;
    if (found->flag != (int *)0) {
        *found->flag = found->val;
        return 0;
    }
    return found->val;
}

int _getopt_internal_r(int argc, const char **argv, const char *optstring,
                       const getopt_option *longopts, int *longindex,
                       int long_only, getopt_state *state, int posix) {
    if (argc < 1) return -1;
    state->argument = (char *)0;
    if (state->index == 0 || !state->initialized) {
        if (state->index == 0) state->index = 1;
        state->first_nonoption = state->last_nonoption = state->index;
        state->next = (const char *)0;
        state->posix = posix | (runtime_getopt_getenv("POSIXLY_CORRECT") != (char *)0);
        if (*optstring == '-') {
            state->ordering = 2;
            ++optstring;
        } else if (*optstring == '+') {
            state->ordering = 0;
            ++optstring;
        } else {
            state->ordering = state->posix ? 0 : 1;
        }
        state->initialized = 1;
    } else if (*optstring == '+' || *optstring == '-') {
        ++optstring;
    }
    int errors = optstring[0] == ':' ? 0 : state->errors;
    if (state->next == (const char *)0 || *state->next == 0) {
        if (state->last_nonoption > state->index) state->last_nonoption = state->index;
        if (state->first_nonoption > state->index) state->first_nonoption = state->index;
        if (state->ordering == 1) {
            if (state->first_nonoption != state->last_nonoption &&
                state->last_nonoption != state->index) {
                exchange(argv, state);
            } else if (state->last_nonoption != state->index) {
                state->first_nonoption = state->index;
            }
            while (state->index < argc &&
                   (argv[state->index][0] != '-' || argv[state->index][1] == 0)) {
                ++state->index;
            }
            state->last_nonoption = state->index;
        }
        if (state->index == argc) {
            if (state->first_nonoption != state->last_nonoption)
                state->index = state->first_nonoption;
            return -1;
        }
        const char *argument = argv[state->index];
        if (argument[0] == '-' && argument[1] == '-' && argument[2] == 0) {
            ++state->index;
            if (state->first_nonoption == state->last_nonoption) {
                state->first_nonoption = state->index;
            } else if (state->last_nonoption != state->index) {
                exchange(argv, state);
            }
            state->last_nonoption = argc;
            state->index = argc;
            if (state->first_nonoption != state->last_nonoption)
                state->index = state->first_nonoption;
            return -1;
        }
        if (argument[0] != '-' || argument[1] == 0) {
            if (state->ordering == 0) return -1;
            state->argument = (char *)argument;
            ++state->index;
            return 1;
        }
        state->next = argument + 1 + (longopts != (const getopt_option *)0 && argument[1] == '-');
    }

    if (longopts != (const getopt_option *)0) {
        const char *argument = argv[state->index];
        if (argument[1] == '-' || (long_only &&
            (argument[2] != 0 || strchr(optstring, (unsigned char)argument[1]) == (char *)0))) {
            const char *text = state->next;
            const char *end = text;
            while (*end != 0 && *end != '=') ++end;
            int selected = -1, ambiguous;
            const getopt_option *found = find_long(longopts, text, (unsigned)(end - text),
                                                   long_only, &selected, &ambiguous);
            if (ambiguous) {
                diagnostic(errors, "%s: option '%s' is ambiguous\n",
                           (getopt_word)argv[0], (getopt_word)argument, 0);
                state->next = text + strlen(text);
                ++state->index;
                state->option = 0;
                return '?';
            }
            if (found != (const getopt_option *)0) {
                ++state->index;
                return finish_long(argc, argv, optstring, state, found, selected,
                                   longindex, text, end, errors, 0, argument);
            }
            if (!long_only || argument[1] == '-' ||
                strchr(optstring, (unsigned char)*text) == (char *)0) {
                if (argument[1] == '-') {
                    diagnostic(errors, "%s: unrecognized option '--%s'\n",
                               (getopt_word)argv[0], (getopt_word)text, 0);
                } else {
                    diagnostic(errors, "%s: unrecognized option '%c%s'\n",
                               (getopt_word)argv[0], (unsigned char)argument[0], (getopt_word)text);
                }
                state->next = "";
                ++state->index;
                state->option = 0;
                return '?';
            }
        }
    }

    unsigned char option = (unsigned char)*state->next++;
    const char *definition = strchr(optstring, option);
    if (*state->next == 0) ++state->index;
    if (definition == (const char *)0 || option == ':' || option == ';') {
        diagnostic(errors, "%s: invalid option -- '%c'\n", (getopt_word)argv[0], option, 0);
        state->option = option;
        return '?';
    }
    if (option == 'W' && definition[1] == ';') {
        if (*state->next != 0) {
            state->argument = (char *)state->next;
            ++state->index;
        } else if (state->index == argc) {
            diagnostic(errors, "%s: option requires an argument -- '%c'\n",
                       (getopt_word)argv[0], option, 0);
            state->option = option;
            return optstring[0] == ':' ? ':' : '?';
        } else {
            state->argument = (char *)argv[state->index++];
        }
        const char *text = state->argument;
        const char *end = text;
        state->next = text;
        while (*end != 0 && *end != '=') ++end;
        int selected = 0, ambiguous;
        const getopt_option *found = find_long(longopts, text, (unsigned)(end - text),
                                               long_only, &selected, &ambiguous);
        if (ambiguous) {
            diagnostic(errors, "%s: option '-W %s' is ambiguous\n",
                       (getopt_word)argv[0], (getopt_word)text, 0);
            state->next = text + strlen(text);
            ++state->index;
            return '?';
        }
        if (found == (const getopt_option *)0) {
            state->next = (const char *)0;
            return 'W';
        }
        return finish_long(argc, argv, optstring, state, found, selected,
                           longindex, text, end, errors, 1, (const char *)0);
    }
    if (definition[1] == ':') {
        if (definition[2] == ':') {
            if (*state->next != 0) {
                state->argument = (char *)state->next;
                ++state->index;
            }
        } else if (*state->next != 0) {
            state->argument = (char *)state->next;
            ++state->index;
        } else if (state->index == argc) {
            diagnostic(errors, "%s: option requires an argument -- '%c'\n",
                       (getopt_word)argv[0], option, 0);
            state->option = option;
            option = optstring[0] == ':' ? ':' : '?';
        } else {
            state->argument = (char *)argv[state->index++];
        }
        state->next = (const char *)0;
    }
    return option;
}

int _getopt_internal(int argc, const char **argv, const char *optstring,
                     const getopt_option *longopts, int *longindex,
                     int long_only, int posix) {
    runtime_getopt_state.index = optind;
    runtime_getopt_state.errors = opterr;
    int result = _getopt_internal_r(argc, argv, optstring, longopts, longindex,
                                    long_only, &runtime_getopt_state, posix);
    optind = runtime_getopt_state.index;
    optarg = runtime_getopt_state.argument;
    optopt = runtime_getopt_state.option;
    return result;
}

int getopt(int argc, const char **argv, const char *optstring) {
    return _getopt_internal(argc, argv, optstring, (const getopt_option *)0, (int *)0, 0, 0);
}
int __posix_getopt(int argc, const char **argv, const char *optstring) {
    return _getopt_internal(argc, argv, optstring, (const getopt_option *)0, (int *)0, 0, 1);
}
int getopt_long(int argc, const char **argv, const char *optstring,
                const getopt_option *longopts, int *longindex) {
    return _getopt_internal(argc, argv, optstring, longopts, longindex, 0, 0);
}
int getopt_long_only(int argc, const char **argv, const char *optstring,
                     const getopt_option *longopts, int *longindex) {
    return _getopt_internal(argc, argv, optstring, longopts, longindex, 1, 0);
}
