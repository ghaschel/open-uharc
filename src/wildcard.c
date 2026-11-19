#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1
#include "wildcard.h"
#include "fs_metadata.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <limits.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#if defined(_WIN32)
#include <windows.h>
#endif

int uha_has_wildcard(const char *pattern)
{
    if (!pattern)
        return 0;
    return (strchr(pattern, '*') != NULL || strchr(pattern, '?') != NULL);
}

static int path_characters_match(char p, char s)
{
    if (p == '/' || p == '\\')
        return (s == '/' || s == '\\');
    return tolower((unsigned char)p) == tolower((unsigned char)s);
}

int uha_wildcard_match(const char *pat, const char *str)
{
    if (!pat || !str)
        return 0;
    if (strcmp(pat, "*") == 0)
        return 1;

    const char *p = pat;
    const char *s = str;
    const char *star = NULL;
    const char *ss = s;

    while (*s) {
        if (*p == '?') {
            if (*s == '/' || *s == '\\') {
                if (star) {
                    p = star + 1;
                    s = ++ss;
                    continue;
                }
                return 0;
            }
            p++;
            s++;
        } else if (*p == '*') {
            star = p++;
            ss = s;
        } else if (path_characters_match(*p, *s)) {
            p++;
            s++;
        } else if (star) {
            p = star + 1;
            s = ++ss;
        } else {
            return 0;
        }
    }

    while (*p == '*')
        p++;
    return (*p == '\0');
}

int uha_matches_masks(const char *filename,
                      char **patterns, int num_patterns,
                      char **excludes, int num_excludes)
{
    int i;
    const char *bn = filename;
    const char *q;

    if (!filename)
        return 0;

    for (q = filename; *q; q++) {
        if (*q == '/' || *q == '\\')
            bn = q + 1;
    }

    /* Check exclude masks first: if any exclude matches, reject */
    if (excludes && num_excludes > 0) {
        for (i = 0; i < num_excludes; i++) {
            const char *ex = excludes[i];
            if (!ex || !*ex)
                continue;
            if (uha_wildcard_match(ex, filename) || uha_wildcard_match(ex, bn))
                return 0;
        }
    }

    /* Check inclusion patterns: if no patterns given, default match */
    if (!patterns || num_patterns <= 0)
        return 1;

    for (i = 0; i < num_patterns; i++) {
        const char *pat = patterns[i];
        if (!pat || !*pat)
            continue;
        if (uha_wildcard_match(pat, filename) || uha_wildcard_match(pat, bn))
            return 1;
    }

    return 0;
}

void uha_file_list_init(uha_file_list *fl)
{
    if (!fl)
        return;
    fl->items = NULL;
    fl->count = 0;
    fl->cap = 0;
}

void uha_file_list_add(uha_file_list *fl, const char *path)
{
    if (!fl || !path)
        return;
    if (fl->count >= fl->cap) {
        int nc = fl->cap ? fl->cap * 2 : 16;
        char **p = (char **)realloc(fl->items, (size_t)nc * sizeof(char *));
        if (!p)
            return;
        fl->items = p;
        fl->cap = nc;
    }
#if defined(_WIN32)
    fl->items[fl->count++] = _strdup(path);
#else
    fl->items[fl->count++] = strdup(path);
#endif
}

void uha_file_list_free(uha_file_list *fl)
{
    int i;
    if (!fl)
        return;
    for (i = 0; i < fl->count; i++)
        free(fl->items[i]);
    free(fl->items);
    fl->items = NULL;
    fl->count = 0;
    fl->cap = 0;
}

int uha_read_listfile(const char *listfile_path, uha_file_list *fl)
{
    FILE *fp;
    char line[4096];

    if (!listfile_path || !fl)
        return -1;

    fp = uha_fs_fopen(listfile_path, "r");
    if (!fp)
        return -1;

    while (fgets(line, sizeof(line), fp)) {
        char *p = line;
        while (*p) {
            /* Skip whitespace */
            while (*p && isspace((unsigned char)*p))
                p++;
            if (!*p)
                break;

            char token[4096];
            int ti = 0;
            if (*p == '"') {
                p++; /* skip opening quote */
                while (*p && *p != '"' && *p != '\r' && *p != '\n' && ti < (int)sizeof(token) - 1)
                    token[ti++] = *p++;
                if (*p == '"')
                    p++;
            } else {
                while (*p && !isspace((unsigned char)*p) && ti < (int)sizeof(token) - 1)
                    token[ti++] = *p++;
            }
            token[ti] = '\0';
            if (ti > 0)
                uha_file_list_add(fl, token);
        }
    }

    fclose(fp);
    return 0;
}

uint8_t uha_get_file_dos_attr(const char *path)
{
#if defined(_WIN32)
    return uha_windows_dos_attributes(path);
#else
    struct stat st;
    if (stat(path, &st) != 0)
        return 0x20;
    uint8_t attr = 0x20; /* default archive */
    if (S_ISDIR(st.st_mode))
        attr |= 0x10;
    if (!(st.st_mode & S_IWUSR))
        attr |= 0x01; /* read-only */
    const char *bn = strrchr(path, '/');
    bn = bn ? bn + 1 : path;
    if (bn[0] == '.' && bn[1] != '\0')
        attr |= 0x02; /* hidden */
    return attr;
#endif
}

int uha_attr_excluded(const char *path, uint8_t dos_attr, const char *ae_mask)
{
    (void)path;
    if (!ae_mask || !*ae_mask)
        return 0;
    const char *p = ae_mask;
    while (*p) {
        char attr_char = (char)toupper((unsigned char)*p++);
        char sign = '+';
        if (*p == '+' || *p == '-')
            sign = *p++;
        uint8_t bit = 0;
        if (attr_char == 'A') bit = 0x20;
        else if (attr_char == 'H') bit = 0x02;
        else if (attr_char == 'R') bit = 0x01;
        else if (attr_char == 'S') bit = 0x04;
        if (bit != 0) {
            if (sign == '+' && (dos_attr & bit))
                return 1;
            if (sign == '-' && !(dos_attr & bit))
                return 1;
        }
    }
    return 0;
}

static char *build_archive_member_name(const char *disk, const char *prefix, int mode)
{
    char *name;
    if (mode <= 0) {
        const char *base = disk;
        for (const char *p = disk; *p; ++p)
            if (*p == '/' || *p == '\\') base = p + 1;
        name = strdup(base);
    } else if (mode == 2) {
        /* The current directory and its children must share the same stored
         * parent, whether selected as '.', '*', 'file' or './file'. */
        while (disk[0] == '.' && (disk[1] == '/' || disk[1] == '\\')) disk += 2;
        name = uha_fs_absolute(disk);
        if (name && strcmp(disk, ".") == 0) {
            size_t length = strlen(name);
            if (length >= 2 && strcmp(name + length - 2, "/.") == 0)
                name[length - 2] = 0;
        }
    } else {
        const char *start = disk;
        size_t length = prefix ? strlen(prefix) : 0;
        if (mode == 3 && length && strncmp(disk, prefix, length) == 0 &&
            (!disk[length] || disk[length] == '/' || disk[length] == '\\' ||
             prefix[length - 1] == '/' || prefix[length - 1] == '\\')) {
            start += length;
            while (*start == '/' || *start == '\\') ++start;
        }
        while (start[0] == '.' && (start[1] == '/' || start[1] == '\\')) start += 2;
        name = strdup(start);
    }
    if (name) for (char *p = name; *p; ++p) if (*p == '\\') *p = '/';
    return name;
}

typedef struct {
    const uha_scan_options *options;
    uha_file_list *disk, *names;
    int path_mode;
    const char *directory, *pattern, *prefix;
    unsigned depth;
    uha_source_layout *layout;
    uint32_t directory_index;
} scan_context;

static int collect_directory_members(scan_context *ctx);

static int begin_source_directory(scan_context *ctx, const char *directory)
{
    if (!ctx->layout) return 0;
    char *name = ctx->path_mode <= 0 ? strdup("") :
        build_archive_member_name(directory, ctx->prefix, ctx->path_mode);
    if (!name) return -1;
    if (strcmp(name, ".") == 0) name[0] = 0;
    size_t length = strlen(name);
    if (length && name[length - 1] != '/') {
        char *terminated = realloc(name, length + 2);
        if (!terminated) { free(name); return -1; }
        name = terminated;
        name[length] = '/';
        name[length + 1] = 0;
    }
    int before = ctx->layout->directories.count;
    uha_file_list_add(&ctx->layout->directories, name);
    free(name);
    if (ctx->layout->directories.count != before + 1 ||
        !ctx->layout->directories.items[before]) return -1;
    ctx->directory_index = (uint32_t)before;
    return 0;
}

static int add_scanned_path(scan_context *ctx, const char *disk, int kind)
{
    if (kind == UHA_META_DIRECTORY && (!ctx->options->preserve_metadata || ctx->path_mode <= 0))
        return 0;
    char *name = build_archive_member_name(disk, ctx->prefix, ctx->path_mode);
    if (!name) return -1;
    if (!*name || strcmp(name, ".") == 0 || strcmp(name, "./") == 0) {
        free(name);
        return 0;
    }
    for (int i = 0; i < ctx->names->count; ++i) {
        if (strcmp(ctx->names->items[i], name) == 0) {
            char *a = uha_fs_absolute(ctx->disk->items[i]);
            char *b = uha_fs_absolute(disk);
            int same = a && b && strcmp(a, b) == 0;
            free(a); free(b); free(name);
            return same ? 0 : -1;
        }
    }
    int before = ctx->disk->count;
    uha_file_list_add(ctx->disk, disk);
    uha_file_list_add(ctx->names, name);
    free(name);
    if (ctx->disk->count != before + 1 || ctx->names->count != before + 1 ||
        !ctx->disk->items[before] || !ctx->names->items[before]) return -1;
    if (ctx->layout) {
        if ((size_t)ctx->disk->count > ctx->layout->capacity) {
            size_t capacity = (size_t)ctx->disk->cap;
            uint32_t *groups = realloc(ctx->layout->member_directories, capacity * sizeof(*groups));
            if (!groups) return -1;
            ctx->layout->member_directories = groups;
            ctx->layout->capacity = capacity;
        }
        ctx->layout->member_directories[before] = ctx->directory_index;
    }
    return 0;
}

static int visit_scanned_child(void *opaque, const char *base)
{
    scan_context *ctx = (scan_context *)opaque;
    size_t n = strlen(ctx->directory) + strlen(base) + 2;
    if (n > UHA_META_MAX_PATH) return -1;
    char *path = malloc(n);
    if (!path) return -1;
    if (strcmp(ctx->directory, ".") == 0) snprintf(path, n, "%s", base);
    else snprintf(path, n, "%s/%s", ctx->directory, base);
    int kind = uha_fs_kind(path), rc = 0;
    uint8_t attr = uha_get_file_dos_attr(path);
    if (!kind) { free(path); return -1; }
    if (!uha_matches_masks(path, NULL, 0, ctx->options->excludes, ctx->options->num_excludes) ||
        uha_attr_excluded(path, attr, ctx->options->ae_mask)) { free(path); return 0; }
    if (kind == UHA_META_DIRECTORY) {
        /* Excluding all children still retains this directory with -ed+.
         * collect_directory_members rolls empty searches back with -ed-. */
        if (ctx->options->recurse) {
            scan_context child = *ctx;
            child.directory = path;
            child.depth++;
            rc = collect_directory_members(&child);
        }
    } else if (!ctx->pattern || !*ctx->pattern || uha_wildcard_match(ctx->pattern, base)) {
        rc = add_scanned_path(ctx, path, kind);
    }
    free(path);
    return rc;
}

static int collect_directory_members(scan_context *ctx)
{
    if (ctx->depth > 512) return -1;
    /* Each search retains its directory entry, including an empty root, before
     * recursing. Separate explicit arguments are separate searches too. */
    int directories_before = ctx->layout ? ctx->layout->directories.count : 0;
    if (begin_source_directory(ctx, ctx->directory) != 0) return -1;
    int before = ctx->disk->count;
    if (uha_fs_enumerate(ctx->directory, visit_scanned_child, ctx) != 0) return -1;
    if (ctx->options->empty_dirs || ctx->disk->count != before)
        return add_scanned_path(ctx, ctx->directory, UHA_META_DIRECTORY);
    /* No member in this subtree: -ed- omits its search entries as well. */
    if (ctx->layout) {
        while (ctx->layout->directories.count > directories_before)
            free(ctx->layout->directories.items[--ctx->layout->directories.count]);
    }
    return 0;
}

int uha_collect_files(int argc_files, char **argv_files,
                      const uha_scan_options *opts, uha_file_list *out_disk,
                      uha_file_list *out_arc, int path_mode, uha_source_layout *layout)
{
    int rc = 0;
    uha_file_list inputs, positives, excludes;
    uha_file_list_init(&inputs);
    uha_file_list_init(&positives);
    uha_file_list_init(&excludes);
    for (int i = 0; i < argc_files; ++i) {
        const char *arg = argv_files[i];
        if (opts->list_spec && arg[0] == opts->list_spec && arg[1]) {
            if (uha_read_listfile(arg + 1, &inputs) != 0) { rc = -1; goto done; }
        } else uha_file_list_add(&inputs, arg);
    }
    for (int i = 0; i < opts->num_excludes; ++i) uha_file_list_add(&excludes, opts->excludes[i]);
    for (int i = 0; i < inputs.count; ++i) {
        const char *arg = inputs.items[i];
        if (opts->exclude_spec && arg[0] == opts->exclude_spec && arg[1])
            uha_file_list_add(&excludes, arg + 1);
        else uha_file_list_add(&positives, arg);
    }
    uha_scan_options options = *opts;
    options.excludes = excludes.items;
    options.num_excludes = excludes.count;
    scan_context ctx = { .options = &options, .disk = out_disk, .names = out_arc,
        .path_mode = path_mode, .directory = ".", .layout = layout };
    if (!positives.count) rc = collect_directory_members(&ctx);
    for (int i = 0; i < positives.count && rc == 0; ++i) {
        char *item = strdup(positives.items[i]);
        if (!item) { rc = -1; break; }
        for (char *p = item; *p; ++p) if (*p == '\\') *p = '/';
        size_t len = strlen(item);
        while (len > 1 && item[len - 1] == '/') item[--len] = 0;
        ctx.pattern = NULL;
        ctx.prefix = NULL;
        ctx.depth = 0;
        if (uha_has_wildcard(item)) {
            char *slash = strrchr(item, '/');
            char *directory = slash ? strndup(item, (size_t)(slash - item)) : strdup(".");
            if (slash == item) { free(directory); directory = strdup("/"); }
            if (!directory) { free(item); rc = -1; break; }
            ctx.directory = directory;
            ctx.pattern = slash ? slash + 1 : item;
            ctx.prefix = path_mode == 3 ? directory : NULL;
            if (uha_fs_kind(directory) != UHA_META_DIRECTORY) rc = -1;
            else rc = collect_directory_members(&ctx);
            free(directory);
        } else {
            int kind = uha_fs_kind(item);
            if (!kind) rc = -1;
            else if (uha_matches_masks(item, NULL, 0, options.excludes, options.num_excludes) &&
                     !uha_attr_excluded(item, uha_get_file_dos_attr(item), options.ae_mask)) {
                if (kind == UHA_META_DIRECTORY) {
                    ctx.directory = item;
                    ctx.prefix = path_mode == 3 ? item : NULL;
                    rc = collect_directory_members(&ctx);
                } else {
                    const char *slash = strrchr(item, '/');
                    char *directory = slash == item ? strdup("/") :
                        (slash ? strndup(item, (size_t)(slash - item)) : strdup("."));
                    if (!directory) rc = -1;
                    else {
                        ctx.prefix = path_mode == 3 ? directory : NULL;
                        rc = begin_source_directory(&ctx, directory);
                        if (rc == 0) rc = add_scanned_path(&ctx, item, kind);
                        free(directory);
                    }
                }
            }
        }
        free(item);
    }
done:
    uha_file_list_free(&inputs);
    uha_file_list_free(&positives);
    uha_file_list_free(&excludes);
    return rc;
}
