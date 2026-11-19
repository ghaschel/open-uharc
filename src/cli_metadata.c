#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "cli_internal.h"
#include "fs_metadata.h"
#include "crypto.h"
#include "wildcard.h"
#include "progress.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void uha_cli_metadata_issue(void *context, const char *path, const char *field, const char *detail)
{
    (void)context;
    if (context) {
        size_t *count = context;
        if ((*count)++ >= 20) {
            if (*count == 21) uha_cli_message(0, "Further metadata warnings suppressed; totals follow below.\n");
            return;
        }
    }
    uha_cli_message(0, "Metadata warning: %s: %s: %s\n", path ? path : "", field, detail);
}

int uha_cli_open_archive(const char *path, const char *password, uint8_t **raw,
                         size_t *size, uha_header *header, uha_entrylist *entries,
                         uha_metadata *metadata)
{
    memset(entries, 0, sizeof(*entries));
    memset(metadata, 0, sizeof(*metadata));
    *raw = uha_cli_read_file(path, size);
    if (!*raw) {
        uha_cli_message(0, "Error: cannot open archive %s\n", path);
        return -1;
    }
    int rc = uha_parse_header(*raw, *size, header);
    const char *phase = "header";
    if (!rc) {
        phase = "metadata (damaged, unsupported, or incorrect password)";
        rc = uha_metadata_read(*raw, *size, header, password, metadata);
    }
    if (!rc) { phase = "decryption"; rc = uha_decrypt(*raw, *size, header, password); }
    if (!rc) {
        phase = "entries";
        rc = uha_read_entries(*raw, *size, entries);
        if (rc >= 0) rc = 0;
    }
    if (!rc && metadata->present) {
        phase = "metadata member validation";
        rc = uha_metadata_validate(metadata, entries);
    }
    if (rc) {
        uha_cli_message(0, "Error: %s error %d in %s\n", phase, rc, path);
        uha_metadata_free(metadata);
        uha_entrylist_free(entries);
        free(*raw);
        *raw = NULL;
        return -1;
    }
    return 0;
}

typedef struct {
    const uha_meta_record *record;
    char *path;
    int selected, written;
    size_t target;
} restore_item;

static int directory_order(const void *a, const void *b)
{
    const restore_item *x = *(const restore_item * const *)a;
    const restore_item *y = *(const restore_item * const *)b;
    size_t nx = strlen(x->path), ny = strlen(y->path);
    return nx < ny ? 1 : nx > ny ? -1 : strcmp(x->path, y->path);
}

static int confirm_output(uha_fs_root *root, const char *outdir, const char *path,
                          int mode, int yes, int *always)
{
    int exists = uha_fs_exists(root, path);
    if (exists < 0) return -2;
    if (!exists || mode == 1 || yes || *always) return 1;
    if (mode == 2) return 0;
    size_t len = strlen(outdir) + strlen(path) + 2;
    char *full = malloc(len);
    if (!full) return -2;
    snprintf(full, len, "%s/%s", outdir, path);
    int answer = uha_cli_confirm_file_overwrite(full, mode, yes, always);
    free(full);
    return answer;
}

int uha_cli_extract_metadata(const uint8_t *raw, size_t rawlen, const uha_header *header,
                             const uha_entrylist *entries, const uha_metadata *metadata,
                             const char *outdir, int flat, int unix_paths,
                             int overwrite_mode, int assume_yes,
                             int n_filter_args, char **filter_args, int preserve_metadata)
{
    int result = 1, always = 0;
    uha_fs_root *root = NULL;
    uint8_t *plain = NULL;
    size_t *offsets = NULL;
    restore_item *items = NULL, **directories = NULL;
    char **positive = NULL, **excluded = NULL;
    int n_positive = 0, n_excluded = 0;
    size_t matched = 0, directory_count = 0;
    size_t warning_count = 0, written_count = 0;
    uha_meta_report report = {0};
    report.issue = uha_cli_metadata_issue;
    report.context = &warning_count;
    items = calloc(metadata->count ? metadata->count : 1, sizeof(*items));
    directories = calloc(metadata->count ? metadata->count : 1, sizeof(*directories));
    offsets = calloc((size_t)entries->count + 1, sizeof(*offsets));
    positive = calloc((size_t)n_filter_args + 1, sizeof(*positive));
    excluded = calloc((size_t)n_filter_args + 1, sizeof(*excluded));
    if (!items || !directories || !offsets || !positive || !excluded) goto done;
    for (int i = 0; i < n_filter_args; ++i) {
        if (filter_args[i][0] == '!' && filter_args[i][1]) excluded[n_excluded++] = filter_args[i] + 1;
        else positive[n_positive++] = filter_args[i];
    }
    /* Plan every destination and link before creating the output directory. */
    for (size_t i = 0; i < metadata->count; ++i) {
        const uha_meta_record *r = &metadata->records[i];
        restore_item *item = &items[i];
        item->record = r;
        item->target = SIZE_MAX;
        item->path = uha_meta_relative_path(flat ? uha_cli_path_basename(r->path) : r->path);
        if (!item->path) goto invalid;
        if (unix_paths) for (char *p = item->path; *p; ++p) *p = (char)tolower((unsigned char)*p);
        item->selected = !(flat && r->kind == UHA_META_DIRECTORY) &&
                         uha_matches_masks(r->path, positive, n_positive, excluded, n_excluded);
        if (item->selected && (flat || unix_paths) &&
            (r->kind == UHA_META_SYMLINK || r->kind == UHA_META_HARDLINK)) {
            uha_cli_message(0, "Error: flattening or lowercasing selected links changes their targets; use x without -u\n");
            goto done;
        }
        if (r->kind == UHA_META_HARDLINK) {
            char *target_name = uha_meta_relative_path(r->link_target);
            if (!target_name) goto invalid;
            for (size_t j = 0; j < metadata->count; ++j) {
                char *candidate = uha_meta_relative_path(metadata->records[j].path);
                int same = candidate && !strcmp(candidate, target_name);
                free(candidate);
                if (same) { item->target = j; break; }
            }
            free(target_name);
            if (item->target == SIZE_MAX) goto invalid;
        }
    }
    /* Ancestor directories carry metadata even when only a child mask matches. */
    if (!flat) for (size_t i = 0; i < metadata->count; ++i) {
        if (!items[i].selected) continue;
        for (size_t j = 0; j < metadata->count; ++j) {
            if (items[j].record->kind != UHA_META_DIRECTORY) continue;
            size_t n = strlen(items[j].path);
            if (!strncmp(items[i].path, items[j].path, n) && items[i].path[n] == '/' &&
                uha_matches_masks(items[j].record->path, NULL, 0, excluded, n_excluded))
                items[j].selected = 1;
        }
    }
    for (size_t i = 0; i < metadata->count; ++i) {
        if (!items[i].selected) continue;
        ++matched;
        for (size_t j = 0; j < i; ++j)
            if (items[j].selected && !strcmp(items[i].path, items[j].path)) goto invalid;
    }
    if (!matched && n_filter_args) {
        uha_cli_message(0, "No matching files found !\n");
        result = 255;
        goto done;
    }
    plain = malloc(header->usize ? header->usize : 1);
    if (!plain) goto done;
    if (header->usize && uha_decode_payload(raw, rawlen, header, entries, plain) != 0) {
        uha_cli_message(0, "Error: payload decoding failed\n"); goto done;
    }
    for (int i = 0; i < entries->count; ++i) {
        const uha_entry *e = &entries->items[i];
        if (e->size > (uint64_t)header->usize - offsets[i]) goto invalid;
        offsets[i + 1] = offsets[i] + e->size;
        if (e->has_crc && uha_crc32(plain + offsets[i], e->size) != e->crc) {
            uha_cli_message(0, "Error: CRC mismatch in %s; nothing extracted\n", e->name);
            goto done;
        }
    }
    if (offsets[entries->count] != header->usize) goto invalid;
    uha_cli_print_banner();
    uha_cli_message(1, "Extracting %zu filesystem entries (%u bytes)\n", matched, header->usize);
    if (uha_fs_root_open(outdir, &root) != 0) {
        uha_cli_message(0, "Error: cannot safely open output directory %s\n", outdir); goto done;
    }
    /* Parent traversal and destination aliases are checked by the OS backend. */
    for (size_t i = 0; i < metadata->count; ++i) {
        if (items[i].selected && uha_fs_exists(root, items[i].path) < 0) {
            uha_cli_message(0, "Error: unsafe or unsupported destination %s\n", items[i].path); goto done;
        }
    }
    for (size_t i = 0; i < metadata->count; ++i) {
        restore_item *item = &items[i];
        if (!item->selected || item->record->kind != UHA_META_DIRECTORY) continue;
        if (uha_fs_mkdir(root, item->path) != 0) {
            uha_cli_message(0, "Error: cannot create directory %s\n", item->path); goto done;
        }
        item->written = 1;
        uha_cli_progress_entries("Restoring files", ++written_count, matched);
        directories[directory_count++] = item;
    }
    /* Regular contents first; no created symlink can redirect later writes. */
    for (size_t i = 0; i < metadata->count; ++i) {
        restore_item *item = &items[i];
        const uha_meta_record *r = item->record;
        if (!item->selected || (r->kind != UHA_META_FILE && r->kind != UHA_META_HARDLINK)) continue;
        if (r->kind == UHA_META_HARDLINK && items[item->target].selected) continue;
        int answer = confirm_output(root, outdir, item->path, overwrite_mode, assume_yes, &always);
        if (!answer) continue;
        if (answer < 0) goto aborted;
        if (uha_fs_write(root, item->path, plain + offsets[r->member_index],
                         entries->items[r->member_index].size, 1) != 0) {
            uha_cli_message(0, "Error: cannot write %s\n", item->path); goto done;
        }
        item->written = 1;
        uha_cli_progress_entries("Restoring files", ++written_count, matched);
    }
    for (size_t i = 0; i < metadata->count; ++i) {
        restore_item *item = &items[i];
        const uha_meta_record *r = item->record;
        if (!item->selected || item->written || (r->kind != UHA_META_SYMLINK && r->kind != UHA_META_HARDLINK)) continue;
        int answer = confirm_output(root, outdir, item->path, overwrite_mode, assume_yes, &always);
        if (!answer) continue;
        if (answer < 0) goto aborted;
        int rc;
        if (r->kind == UHA_META_SYMLINK)
            rc = uha_fs_symlink(root, item->path, r->link_target, !!(r->present & UHA_META_LINK_DIRECTORY), 1);
        else if (items[item->target].written)
            rc = uha_fs_hardlink(root, item->path, items[item->target].path, 1);
        else
            /* A filtered/skipped target must never bind us to pre-existing
             * unrelated contents. This member still has its own core bytes. */
            rc = uha_fs_write(root, item->path, plain + offsets[r->member_index],
                               entries->items[r->member_index].size, 1);
        if (rc != 0) { uha_cli_message(0, "Error: cannot restore link %s\n", item->path); goto done; }
        item->written = 1;
        uha_cli_progress_entries("Restoring files", ++written_count, matched);
    }
    if (preserve_metadata) {
        for (size_t i = 0; i < metadata->count; ++i) {
            restore_item *item = &items[i];
            if (!item->written || item->record->kind == UHA_META_DIRECTORY) continue;
            /* Shared inode metadata is applied once, after every link exists. */
            if (item->record->kind == UHA_META_HARDLINK && items[item->target].written) continue;
            if (uha_fs_apply(root, item->path, item->record, &report) != 0) {
                uha_cli_message(0, "Error: cannot access metadata for %s\n", item->path); goto done;
            }
        }
        qsort(directories, directory_count, sizeof(*directories), directory_order);
        for (size_t i = 0; i < directory_count; ++i)
            if (uha_fs_apply(root, directories[i]->path, directories[i]->record, &report) != 0) {
                uha_cli_message(0, "Error: cannot restore directory metadata for %s\n", directories[i]->path); goto done;
            }
        /* Directory metadata can cause OS-managed attributes to propagate to
         * children, so read back the completed tree, after every apply call. */
        uha_cli_progress_entries("Verifying metadata", 0, written_count);
        size_t verified = 0;
        for (size_t i = 0; i < metadata->count; ++i) {
            if (!items[i].written) continue;
            if (uha_fs_verify(root, items[i].path, items[i].record, &report) != 0)
                uha_meta_problem(&report, items[i].path, "verification", "cannot inspect restored object", 0, 0);
            uha_cli_progress_entries("Verifying metadata", ++verified, written_count);
        }
    }
    result = report.failed || report.unsupported || report.different ? 2 : 0;
    uha_cli_message(result ? 0 : 1, "%s (%.3f sec) | %zu selected entries\n",
                    result ? "Contents extracted; metadata restoration incomplete" : "Completed successfully",
                    uha_cli_progress_elapsed(), matched);
    if (result) uha_cli_message(0, "Metadata: %zu unsupported, %zu failed, %zu different after restoration\n",
                                report.unsupported, report.failed, report.different);
    goto done;
invalid:
    uha_cli_message(0, "Error: invalid metadata paths or payload layout; nothing extracted\n");
    goto done;
aborted:
    uha_cli_message(0, "Extraction aborted: unsafe destination or overwrite declined\n");
done:
    uha_fs_root_close(root);
    if (items) for (size_t i = 0; i < metadata->count; ++i) free(items[i].path);
    free(items); free(directories); free(offsets); free(positive); free(excluded); free(plain);
    return result;
}
