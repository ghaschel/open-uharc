#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include "cli_internal.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

/* Legacy switch parsing and tokenization of UHARC_OPT. */

static int parse_dictionary_size_switch(const char *arg, const char *val, int *dict_kb)
{
    if (!val[0] || strcmp(val, "+") == 0) {
        *dict_kb = 0;
        return 0;
    }
    if (strcmp(val, "-") == 0) {
        *dict_kb = -1;
        return 0;
    }
    if (isalpha((unsigned char)val[0]) && val[1] == '\0') {
        int c = tolower((unsigned char)val[0]);
        if (c >= 'a' && c <= 'p') {
            *dict_kb = 1 << (c - 'a');
            return 0;
        }
        uha_cli_message(0, "\nERROR: Invalid switch \"%s\"\n\nProcess aborted.\n", arg);
        return -1;
    }
    if (isdigit((unsigned char)val[0])) {
        unsigned long v = 0;
        for (const char *p = val; *p; p++) {
            if (!isdigit((unsigned char)*p)) {
                uha_cli_message(0, "\nERROR: Invalid switch \"%s\"\n\nProcess aborted.\n", arg);
                return -1;
            }
            v = v * 10ul + (unsigned long)(*p - '0');
            if (v > 32768ul) {
                uha_cli_message(0, "\nERROR: Invalid switch \"%s\"\n\nProcess aborted.\n", arg);
                return -1;
            }
        }
        if (v < 1ul || (v & (v - 1ul)) != 0ul) {
            uha_cli_message(0, "\nERROR: Invalid switch \"%s\"\n\nProcess aborted.\n", arg);
            return -1;
        }
        *dict_kb = (int)v;
        return 0;
    }
    uha_cli_message(0, "\nERROR: Invalid switch \"%s\"\n\nProcess aborted.\n", arg);
    return -1;
}

void uha_cli_tokenize_environment_options(const char *opt_str, int *argc_out, char ***argv_out)
{
    if (!opt_str || !*opt_str) {
        *argc_out = 0;
        *argv_out = NULL;
        return;
    }
    int cap = 16;
    int count = 0;
    char **arr = (char **)malloc((size_t)cap * sizeof(char *));
    const char *p = opt_str;

    while (*p) {
        while (*p && isspace((unsigned char)*p))
            p++;
        if (!*p)
            break;

        char tok[1024];
        int ti = 0;
        if (*p == '"') {
            p++;
            while (*p && *p != '"' && ti < (int)sizeof(tok) - 1)
                tok[ti++] = *p++;
            if (*p == '"')
                p++;
        } else {
            while (*p && !isspace((unsigned char)*p) && ti < (int)sizeof(tok) - 1)
                tok[ti++] = *p++;
        }
        tok[ti] = '\0';
        if (ti > 0) {
            if (count >= cap) {
                cap *= 2;
                arr = (char **)realloc(arr, (size_t)cap * sizeof(char *));
            }
#if defined(_WIN32)
            arr[count++] = _strdup(tok);
#else
            arr[count++] = strdup(tok);
#endif
        }
    }
    *argc_out = count;
    *argv_out = arr;
}

int uha_cli_parse_switch(const char *arg, uha_cli_options *opts)
{
    const char *sw = arg + 1;
    if (strcmp(sw, "-") == 0) {
        return 100; /* stop scanning */
    }
    if (strcmp(sw, "-metadata=on") == 0) {
        opts->preserve_metadata = 1; return 0;
    }
    if (strcmp(sw, "-metadata=off") == 0 || strcmp(sw, "-legacy") == 0) {
        opts->preserve_metadata = 0; return 0;
    }
    if (strcmp(sw, "m0") == 0) {
        opts->method = 0; return 0;
    }
    if (strcasecmp(sw, "mr") == 0) {
        opts->method = 4; return 0;
    }
    if (strcasecmp(sw, "mw") == 0) {
        opts->method = 5; return 0;
    }
    if (strcmp(sw, "m1") == 0) {
        opts->method = 1; opts->alz_class = 0; return 0;
    }
    if (strcmp(sw, "m2") == 0) {
        opts->method = 1; opts->alz_class = 1; return 0;
    }
    if (strcmp(sw, "m3") == 0) {
        opts->method = 1; opts->alz_class = 2; return 0;
    }
    if (strcmp(sw, "mx") == 0) {
        opts->method = 2; return 0;
    }
    if (strcmp(sw, "mz") == 0) {
        opts->method = 3; return 0;
    }
    if (strncmp(sw, "md", 2) == 0) {
        if (parse_dictionary_size_switch(arg, sw + 2, &opts->dict_kb) != 0)
            return -1;
        opts->have_md = 1;
        return 0;
    }
    if (strcmp(sw, "mm-") == 0) {
        opts->nomm = 1; return 0;
    }
    if (strcmp(sw, "mm+") == 0 || strcmp(sw, "mm") == 0) {
        opts->nomm = 0; return 0;
    }
    if (strncmp(sw, "pw", 2) == 0) {
        if (sw[2]) {
            strncpy(opts->password, sw + 2, sizeof(opts->password) - 1);
            opts->have_pw = 1;
        } else {
            opts->have_pw = 2;
        }
        return 0;
    }
    if (strcmp(sw, "ph+") == 0 || strcmp(sw, "ph") == 0) {
        opts->ph_mode = 1; return 0;
    }
    if (strcmp(sw, "ph-") == 0) {
        opts->ph_mode = 0; return 0;
    }
    if (strcmp(sw, "p-") == 0) {
        opts->path_mode = 0; return 0;
    }
    if (strcmp(sw, "pr") == 0) {
        opts->path_mode = 1; return 0;
    }
    if (strcmp(sw, "pf") == 0) {
        opts->path_mode = 2; return 0;
    }
    if (strcmp(sw, "pe") == 0) {
        opts->path_mode = 3; return 0;
    }
    if (strcmp(sw, "op") == 0) {
        opts->overwrite_mode = 0; return 0;
    }
    if (strcmp(sw, "o+") == 0 || strcmp(sw, "o") == 0) {
        opts->overwrite_mode = 1; return 0;
    }
    if (strcmp(sw, "o-") == 0) {
        opts->overwrite_mode = 2; return 0;
    }
    if (sw[0] == 't') {
        strncpy(opts->target_dir, sw + 1, sizeof(opts->target_dir) - 1);
        return 0;
    }
    if (strcmp(sw, "y+") == 0 || strcmp(sw, "y") == 0 || strcmp(sw, "yes") == 0) {
        opts->assume_yes = 1; return 0;
    }
    if (strcmp(sw, "y-") == 0) {
        opts->assume_yes = 0; return 0;
    }
    if (strcmp(sw, "ac+") == 0 || strcmp(sw, "ac") == 0) {
        opts->clear_archive_attr = 1; return 0;
    }
    if (strcmp(sw, "ac-") == 0) {
        opts->clear_archive_attr = 0; return 0;
    }
    if (strncmp(sw, "ae", 2) == 0) {
        strncpy(opts->ae_mask, sw + 2, sizeof(opts->ae_mask) - 1);
        return 0;
    }
    if (strcmp(sw, "bpb+") == 0 || strcmp(sw, "bpb") == 0) {
        opts->bpb_mode = 1; return 0;
    }
    if (strcmp(sw, "bpb-") == 0) {
        opts->bpb_mode = 0; return 0;
    }
    if (sw[0] == 'b' && isdigit((unsigned char)sw[1])) {
        opts->buffer_kb = atoi(sw + 1);
        if (opts->buffer_kb < 50) opts->buffer_kb = 50;
        return 0;
    }
    if (strcmp(sw, "d0") == 0) {
        opts->display_mode = 0; return 0;
    }
    if (strcmp(sw, "d1") == 0) {
        opts->display_mode = 1; return 0;
    }
    if (strcmp(sw, "d2") == 0) {
        opts->display_mode = 2; return 0;
    }
    if (strcmp(sw, "ed+") == 0 || strcmp(sw, "ed") == 0) {
        opts->empty_dirs = 1; return 0;
    }
    if (strcmp(sw, "ed-") == 0) {
        opts->empty_dirs = 0; return 0;
    }
    if (strcmp(sw, "idle") == 0) {
        opts->idle_priority = 1; return 0;
    }
    if (strncmp(sw, "lg", 2) == 0) {
        strncpy(opts->log_file, sw + 2, sizeof(opts->log_file) - 1);
        return 0;
    }
    if (strcmp(sw, "px") == 0) {
        opts->pause_exit = 1; return 0;
    }
    if (strcmp(sw, "r+") == 0 || strcmp(sw, "r") == 0) {
        opts->recurse = 1; return 0;
    }
    if (strcmp(sw, "r-") == 0) {
        opts->recurse = 0; return 0;
    }
    if (strncmp(sw, "sfx", 3) == 0) {
        opts->sfx = 1;
        if (sw[3])
            strncpy(opts->sfx_stub, sw + 3, sizeof(opts->sfx_stub) - 1);
        return 0;
    }
    if (strcmp(sw, "vm+") == 0 || strcmp(sw, "vm") == 0) {
        opts->vm_mode = 1; return 0;
    }
    if (strcmp(sw, "vm-") == 0) {
        opts->vm_mode = 0; return 0;
    }
    if (sw[0] == '@') {
        opts->list_char = sw[1];
        return 0;
    }
    if (sw[0] == '!') {
        opts->excl_char = sw[1];
        return 0;
    }
    if (strcmp(sw, "u") == 0 || strcmp(sw, "-unix") == 0) {
        opts->unix_paths = 1; return 0;
    }
    if (strcmp(sw, "1") == 0 || strcmp(sw, "-bare") == 0) {
        opts->bare_list = 1; return 0;
    }

    uha_cli_message(0, "\nERROR: Invalid switch \"%s\"\n\nProcess aborted.\n", arg);
    return -1;
}
