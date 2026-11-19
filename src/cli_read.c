#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include "cli_internal.h"
#include "uha.h"
#include "crypto.h"
#include "crc32.h"
#include "wildcard.h"
#include "progress.h"
#include "fs_metadata.h"

#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

/* List, extract, and integrity-test commands for existing archives. */

static int restore_legacy_directories(const uha_entrylist *entries,
                                      const char *outdir, int unix_paths)
{
    uha_fs_root *root = NULL;
    if (uha_fs_root_open(outdir, &root) != 0) return -1;
    int result = 0;
    for (uint32_t i = 0; i < entries->directory_count; ++i) {
        const char *name = entries->directories[i];
        char clean[1024];
        if (isalpha((unsigned char)name[0]) && name[1] == ':') name += 2;
        while (*name == '/' || *name == '\\') ++name;
        if (!*name) continue;
        if (!uha_cli_is_safe_relative_path(name)) { result = -1; break; }
        if (strlen(name) >= sizeof(clean)) { result = -1; break; }
        uha_cli_normalize_extract_path(clean, sizeof(clean), name, unix_paths);
        /* Legacy names may contain redundant separators or current-directory
         * components. Remove only these; the rooted API still rejects '..'. */
        char *read = clean, *write = clean;
        while (*read) {
            while (*read == '/') ++read;
            char *part = read;
            while (*read && *read != '/') ++read;
            size_t length = (size_t)(read - part);
            if (!length || (length == 1 && part[0] == '.')) continue;
            if (write != clean) *write++ = '/';
            memmove(write, part, length);
            write += length;
        }
        *write = 0;
        if (*clean && uha_fs_mkdir_legacy(root, clean) != 0) { result = -1; break; }
    }
    uha_fs_root_close(root);
    return result;
}

static void format_dos_datetime(uint16_t dos_date, uint16_t dos_time,
                                char *out_date, size_t out_date_sz,
                                char *out_time, size_t out_time_sz,
                                int with_sec)
{
    static const char *const months[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    unsigned sec  = (unsigned)(dos_time & 0x1Fu) * 2u;
    unsigned min  = (unsigned)((dos_time >> 5) & 0x3Fu);
    unsigned hour = (unsigned)((dos_time >> 11) & 0x1Fu);
    unsigned day  = (unsigned)(dos_date & 0x1Fu);
    unsigned mon  = (unsigned)((dos_date >> 5) & 0x0Fu);
    unsigned year = (unsigned)((dos_date >> 9) & 0x7Fu) + 1980u;
    if (mon < 1 || mon > 12) mon = 1;
    if (day < 1 || day > 31) day = 1;

    snprintf(out_date, out_date_sz, "%02u-%s-%04u", day, months[mon - 1], year);
    if (with_sec)
        snprintf(out_time, out_time_sz, "%02u:%02u:%02u", hour, min, sec);
    else
        snprintf(out_time, out_time_sz, "%02u:%02u", hour, min);
}

static void format_dos_attributes(uint8_t attr, char *out_attr, size_t out_sz)
{
    if (out_sz < 5) return;
    out_attr[0] = (attr & 0x01) ? 'R' : '-';
    out_attr[1] = (attr & 0x02) ? 'H' : '-';
    out_attr[2] = (attr & 0x04) ? 'S' : '-';
    out_attr[3] = (attr & 0x20) ? 'A' : '-';
    out_attr[4] = '\0';
}

static void format_archive_creation_time(const char *arc_path, char *out_buf, size_t out_sz)
{
    struct stat st;
    time_t t = time(NULL);
    if (stat(arc_path, &st) == 0 && st.st_mtime > 0)
        t = (time_t)st.st_mtime;
    struct tm *tm = localtime(&t);
    static const char *const months[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    if (tm) {
        snprintf(out_buf, out_sz, "%02d-%s-%04d, %02d:%02d",
                 tm->tm_mday, months[tm->tm_mon], tm->tm_year + 1900,
                 tm->tm_hour, tm->tm_min);
    } else {
        snprintf(out_buf, out_sz, "01-Jan-2000, 00:00");
    }
}

/* --------------------------------------------------------------------------
 * Command: List (l)
 * -------------------------------------------------------------------------- */
int uha_cli_list_archive(const char *arc, const char *pw, int verbose, int unix_paths,
                    int bare_list, int bpb_mode, int n_filter_args, char **filter_args,
                    int assume_yes)
{
    uint8_t *raw;
    size_t rawlen;
    uha_header h;
    uha_entrylist el;
    int i;
    uint64_t total_usize = 0;
    int matched_count = 0;

    uha_metadata metadata = {0};
    if (uha_cli_open_archive(arc, pw, &raw, &rawlen, &h, &el, &metadata) != 0) return 1;
    /* Only listing extends this view; payload decoding still uses core members. */
    for (size_t m = 0; m < metadata.count; ++m) {
        const uha_meta_record *record = &metadata.records[m];
        if (record->member_index != UHA_META_NONE) continue;
        uha_entry *expanded = realloc(el.items, ((size_t)el.count + 1) * sizeof(*el.items));
        if (!expanded) { uha_metadata_free(&metadata); uha_entrylist_free(&el); free(raw); return 1; }
        el.items = expanded;
        uha_entry *entry = &el.items[el.count];
        memset(entry, 0, sizeof(*entry));
        size_t len = strlen(record->path) + 2;
        entry->name = malloc(len);
        if (!entry->name) { uha_metadata_free(&metadata); uha_entrylist_free(&el); free(raw); return 1; }
        snprintf(entry->name, len, "%s%s", record->path, record->kind == UHA_META_DIRECTORY ? "/" : "");
        entry->dos_attr = record->kind == UHA_META_DIRECTORY ? 0x10 : 0;
        el.count++;
    }
    uha_metadata_free(&metadata);

    /* Separate filter patterns and excludes */
    char **pos_patterns = NULL;
    int n_pos = 0;
    char **excludes = NULL;
    int n_excl = 0;
    if (n_filter_args > 0) {
        pos_patterns = (char **)malloc((size_t)n_filter_args * sizeof(char *));
        excludes = (char **)malloc((size_t)n_filter_args * sizeof(char *));
        for (i = 0; i < n_filter_args; i++) {
            if (filter_args[i][0] == '!' && filter_args[i][1])
                excludes[n_excl++] = filter_args[i] + 1;
            else
                pos_patterns[n_pos++] = filter_args[i];
        }
    }

    for (i = 0; i < el.count; i++) {
        const char *nm = el.items[i].name ? el.items[i].name : "";
        if (n_filter_args > 0 && !uha_matches_masks(nm, pos_patterns, n_pos, excludes, n_excl))
            continue;
        matched_count++;
    }

    if (n_filter_args > 0 && matched_count == 0) {
        uha_cli_message(0, "\nNo matching files found !\n\nProcess aborted.\n");
        free(pos_patterns);
        free(excludes);
        uha_entrylist_free(&el);
        free(raw);
        return 255;
    }

    if (bare_list) {
        for (i = 0; i < el.count; i++) {
            const char *nm = el.items[i].name ? el.items[i].name : "";
            if (n_filter_args > 0 && !uha_matches_masks(nm, pos_patterns, n_pos, excludes, n_excl))
                continue;
            char p[1024];
            uha_cli_format_display_path(p, sizeof(p), nm, unix_paths);
            printf("%s\n", p);
        }
        free(pos_patterns);
        free(excludes);
        uha_entrylist_free(&el);
        free(raw);
        return 0;
    }

    uha_cli_print_banner();
    char created_str[64];
    format_archive_creation_time(arc, created_str, sizeof(created_str));
    uha_cli_message(1, "Processing archive \"%s\" (created: %s).\n\n", arc, created_str);

    if (verbose) {
        uha_cli_message(1, "file                                size     date        time    attr   crc-32 \n");
        uha_cli_message(1, "-------------------------------------------------------------------------------\n");
    } else {
        uha_cli_message(1, "file                                             size     date      time   attr\n");
        uha_cli_message(1, "-------------------------------------------------------------------------------\n");
    }

    int line_count = 0;
    for (i = 0; i < el.count; i++) {
        const char *nm = el.items[i].name ? el.items[i].name : "<unknown>";
        if (n_filter_args > 0 && !uha_matches_masks(nm, pos_patterns, n_pos, excludes, n_excl))
            continue;

        uint32_t sz = el.items[i].size;
        char disp_name[1024];
        uha_cli_format_display_path(disp_name, sizeof(disp_name), nm, unix_paths);

        char d_str[32], t_str[32], a_str[8];
        format_dos_datetime(el.items[i].dos_date, el.items[i].dos_time,
                            d_str, sizeof(d_str), t_str, sizeof(t_str), verbose);
        format_dos_attributes(el.items[i].dos_attr, a_str, sizeof(a_str));

        total_usize += sz;

        if (verbose) {
            uha_cli_message(1, "%s\n", disp_name);
            uha_cli_message(1, "                               %10u  %s  %s  %s  %08X\n",
                    sz, d_str, t_str, a_str, el.items[i].crc);
        } else {
            char short_name[49];
            if (strlen(disp_name) > 48) {
                strncpy(short_name, disp_name, 45);
                strcpy(short_name + 45, "...");
            } else {
                snprintf(short_name, sizeof(short_name), "%-48s", disp_name);
            }
            uha_cli_message(1, "%-48s %9u  %s  %s  %s\n",
                    short_name, sz, d_str, t_str, a_str);
        }

        if (uha_cli_pause_listing_page(&line_count, assume_yes) < 0) {
            uha_cli_message(1, "\nListing cancelled.\n");
            break;
        }
    }

    uha_cli_message(1, "-------------------------------------------------------------------------------\n");
    if (verbose) {
        if (bpb_mode) {
            double bpb = total_usize ? ((double)h.psize * 8.0 / (double)total_usize) : 0.0;
            uha_cli_message(1, "%d file%s                               %10" PRIu64 "\n",
                    matched_count, matched_count == 1 ? "" : "s", total_usize);
            uha_cli_message(1, "                               %10u packed (%s-mode), ratio: %.3f bpb\n\n",
                    h.psize, uha_codec_name(&h), bpb);
        } else {
            double ratio = total_usize ? ((double)h.psize / (double)total_usize * 100.0) : 0.0;
            uha_cli_message(1, "%d file%s                               %10" PRIu64 "\n",
                    matched_count, matched_count == 1 ? "" : "s", total_usize);
            uha_cli_message(1, "                               %10u packed (%s-mode), ratio: %.1f%%\n\n",
                    h.psize, uha_codec_name(&h), ratio);
        }
    } else {
        if (bpb_mode) {
            double bpb = total_usize ? ((double)h.psize * 8.0 / (double)total_usize) : 0.0;
            uha_cli_message(1, "%d file%s                               %10" PRIu64 "\n",
                    matched_count, matched_count == 1 ? "" : "s", total_usize);
            uha_cli_message(1, "                               %10u packed, ratio: %.3f bpb\n\n",
                    h.psize, bpb);
        } else {
            double ratio = total_usize ? ((double)h.psize / (double)total_usize * 100.0) : 0.0;
            uha_cli_message(1, "%d file%s                               %10" PRIu64 "\n",
                    matched_count, matched_count == 1 ? "" : "s", total_usize);
            uha_cli_message(1, "                               %10u packed, ratio: %.1f%%\n\n",
                    h.psize, ratio);
        }
    }

    free(pos_patterns);
    free(excludes);
    uha_entrylist_free(&el);
    free(raw);
    return 0;
}

/* --------------------------------------------------------------------------
 * Command: Extract (x) & Extract Flat (e)
 * -------------------------------------------------------------------------- */
int uha_cli_extract_archive(const char *arc, const char *outdir, const char *pw, int flat,
                       int unix_paths, int overwrite_mode, int assume_yes,
                       int n_filter_args, char **filter_args, int preserve_metadata)
{
    uint8_t *raw, *plain;
    size_t rawlen;
    uha_header h;
    uha_entrylist el;
    int rc, i;
    int errors = 0;
    uint64_t ofs;
    int always_yes = 0;
    int matched_count = 0;

    uha_cli_progress_begin();
    uha_progress_report("Reading archive", 0, 0, UHA_PROGRESS_SIZE_UNKNOWN);
    uha_metadata metadata = {0};
    if (uha_cli_open_archive(arc, pw, &raw, &rawlen, &h, &el, &metadata) != 0) return 1;
    if (metadata.present) {
        int result = uha_cli_extract_metadata(raw, rawlen, &h, &el, &metadata,
                                              outdir, flat, unix_paths, overwrite_mode,
                                              assume_yes, n_filter_args, filter_args, preserve_metadata);
        uha_metadata_free(&metadata);
        uha_entrylist_free(&el);
        free(raw);
        return result;
    }
    uha_metadata_free(&metadata);

    /* Separate filter patterns and excludes */
    char **pos_patterns = NULL;
    int n_pos = 0;
    char **excludes = NULL;
    int n_excl = 0;
    if (n_filter_args > 0) {
        pos_patterns = (char **)malloc((size_t)n_filter_args * sizeof(char *));
        excludes = (char **)malloc((size_t)n_filter_args * sizeof(char *));
        for (i = 0; i < n_filter_args; i++) {
            if (filter_args[i][0] == '!' && filter_args[i][1])
                excludes[n_excl++] = filter_args[i] + 1;
            else
                pos_patterns[n_pos++] = filter_args[i];
        }
    }

    for (i = 0; i < el.count; i++) {
        const char *nm = el.items[i].name ? el.items[i].name : "";
        if (n_filter_args > 0 && !uha_matches_masks(nm, pos_patterns, n_pos, excludes, n_excl))
            continue;
        matched_count++;
    }

    if (n_filter_args > 0 && matched_count == 0) {
        uha_cli_message(0, "\nNo matching files found !\n\nProcess aborted.\n");
        free(pos_patterns);
        free(excludes);
        uha_entrylist_free(&el);
        free(raw);
        return 255;
    }

    plain = NULL;
    if (h.usize > 0) {
        plain = (uint8_t *)malloc(h.usize);
        if (!plain) {
            uha_cli_message(0, "Error: out of memory allocating %u bytes\n", h.usize);
            free(pos_patterns);
            free(excludes);
            uha_entrylist_free(&el);
            free(raw);
            return 1;
        }
        uha_progress_report("Decompressing archive", 0, 0, UHA_PROGRESS_SIZE_UNKNOWN);
        rc = uha_decode_payload(raw, rawlen, &h, &el, plain);
        if (rc != 0) {
            uha_cli_message(0, "Error: payload decoding error %d (codec=%s order=0x%02X)\n",
                    rc, uha_codec_name(&h), h.order);
            free(plain);
            free(pos_patterns);
            free(excludes);
            uha_entrylist_free(&el);
            free(raw);
            return 1;
        }
    }

    if (uha_cli_create_directory_if_missing(outdir) != 0) {
        uha_cli_message(0, "Error: cannot create target directory %s\n", outdir);
        free(plain);
        free(pos_patterns);
        free(excludes);
        uha_entrylist_free(&el);
        free(raw);
        return 1;
    }

    /* Legacy directory tables also describe empty directories. Like UHARC,
     * recreate them for x (including filtered extraction), never for e. */
    if (!flat && restore_legacy_directories(&el, outdir, unix_paths) != 0) {
        uha_cli_message(0, "Error: cannot safely restore archive directories\n");
        free(plain);
        free(pos_patterns);
        free(excludes);
        uha_entrylist_free(&el);
        free(raw);
        return 1;
    }

    uha_cli_print_banner();
    char created_str[64];
    format_archive_creation_time(arc, created_str, sizeof(created_str));
    uha_cli_message(1, "Processing archive \"%s\" (created: %s).\n\n", arc, created_str);
    uha_cli_message(1, "Extracting %d file%s (%u bytes)\n", matched_count, matched_count == 1 ? "" : "s", h.usize);
    uha_cli_message(1, "-------------------------------------------------------------------------------\n");

    ofs = 0;
    for (i = 0; i < el.count; i++) {
        char clean_name[1024];
        char path[1200];
        const char *raw_name = el.items[i].name ? el.items[i].name : "file";
        uint32_t sz = el.items[i].size;

        if ((uint64_t)ofs + sz > h.usize) {
            uha_cli_message(0, "Error: member size exceeds payload boundary\n");
            free(plain);
            free(pos_patterns);
            free(excludes);
            uha_entrylist_free(&el);
            free(raw);
            return 1;
        }

        if (n_filter_args > 0 && !uha_matches_masks(raw_name, pos_patterns, n_pos, excludes, n_excl)) {
            ofs += sz;
            continue;
        }

        if (flat) {
            const char *bname = uha_cli_path_basename(raw_name);
            uha_cli_normalize_extract_path(clean_name, sizeof(clean_name), bname, unix_paths);
        } else {
            /* Restore -pf prefixes beneath the target, never at the original
             * filesystem root or drive. Validate traversal after rebasing. */
            const char *relative_name = raw_name;
            if (isalpha((unsigned char)relative_name[0]) && relative_name[1] == ':')
                relative_name += 2;
            while (*relative_name == '/' || *relative_name == '\\')
                relative_name++;
            if (!uha_cli_is_safe_relative_path(relative_name)) {
                uha_cli_progress_break_line();
                fprintf(stderr, "Security warning: skipping unsafe path traversal: %s\n", raw_name);
                errors++;
                ofs += sz;
                continue;
            }
            uha_cli_normalize_extract_path(clean_name, sizeof(clean_name), relative_name, unix_paths);
        }

        if (strcmp(outdir, ".") == 0)
            snprintf(path, sizeof(path), "%s", clean_name);
        else
            snprintf(path, sizeof(path), "%s/%s", outdir, clean_name);

        int ow = uha_cli_confirm_file_overwrite(path, overwrite_mode, assume_yes, &always_yes);
        if (ow == 0) {
            ofs += sz;
            continue;
        }
        if (ow < 0) {
            uha_cli_message(0, "Process aborted.\n");
            free(plain);
            free(pos_patterns);
            free(excludes);
            uha_entrylist_free(&el);
            free(raw);
            return 255;
        }

        if (uha_cli_create_parent_directories(path) != 0) {
            uha_cli_message(0, "Error: failed to create parent directory for %s\n", path);
            free(plain);
            free(pos_patterns);
            free(excludes);
            uha_entrylist_free(&el);
            free(raw);
            return 1;
        }

        if (uha_cli_write_file(path, plain ? plain + ofs : (const uint8_t *)"", sz) != 0) {
            uha_cli_message(0, "Error: failed to write %s\n", path);
            free(plain);
            free(pos_patterns);
            free(excludes);
            uha_entrylist_free(&el);
            free(raw);
            return 1;
        }

        uint32_t computed_crc = uha_crc32(plain ? plain + ofs : (const uint8_t *)"", sz);
        if (el.items[i].has_crc && computed_crc != el.items[i].crc) {
            uha_cli_progress_break_line();
            fprintf(stderr, "  %-40s [CRC MISMATCH: computed %08X, expected %08X]\n",
                    clean_name, computed_crc, el.items[i].crc);
            errors++;
        } else {
            uha_cli_message(1, "Extracting %-40s                                     OK\n", clean_name);
        }
        uha_cli_restore_file_metadata(path, el.items[i].dos_date, el.items[i].dos_time, el.items[i].dos_attr);

        ofs += sz;
    }

    free(pos_patterns);
    free(excludes);
    free(plain);
    uha_entrylist_free(&el);
    free(raw);
    if (errors > 0) {
        uha_cli_message(0, "\nExtraction FAILED: %d error(s) detected.\n", errors);
        return 1;
    }
    uha_cli_message(1, "Completed successfully (%.3f sec)                                   All files OK\n",
                    uha_cli_progress_elapsed());
    return 0;
}

/* --------------------------------------------------------------------------
 * Command: Test (t)
 * -------------------------------------------------------------------------- */
int uha_cli_test_archive(const char *arc, const char *pw)
{
    uint8_t *raw, *plain;
    size_t rawlen;
    uha_header h;
    uha_entrylist el;
    int rc, i;
    uint64_t ofs;
    int errors = 0;

    uha_cli_progress_begin();
    uha_progress_report("Reading archive", 0, 0, UHA_PROGRESS_SIZE_UNKNOWN);
    uha_metadata metadata = {0};
    if (uha_cli_open_archive(arc, pw, &raw, &rawlen, &h, &el, &metadata) != 0) return 1;
    if (metadata.present) uha_cli_message(1, "Metadata validated: %zu filesystem entries\n", metadata.count);
    uha_metadata_free(&metadata);

    plain = NULL;
    if (h.usize > 0) {
        plain = (uint8_t *)malloc(h.usize);
        if (!plain) {
            uha_cli_message(0, "Error: out of memory allocating %u bytes\n", h.usize);
            uha_entrylist_free(&el);
            free(raw);
            return 1;
        }
        uha_progress_report("Decompressing archive", 0, 0, UHA_PROGRESS_SIZE_UNKNOWN);
        rc = uha_decode_payload(raw, rawlen, &h, &el, plain);
        if (rc != 0) {
            uha_cli_message(0, "Error: payload decoding error %d (codec=%s order=0x%02X)\n",
                    rc, uha_codec_name(&h), h.order);
            free(plain);
            uha_entrylist_free(&el);
            free(raw);
            return 1;
        }
    }

    uha_cli_print_banner();
    char created_str[64];
    format_archive_creation_time(arc, created_str, sizeof(created_str));
    uha_cli_message(1, "Processing archive \"%s\" (created: %s).\n\n", arc, created_str);
    uha_cli_message(1, "Testing %d file%s (%u bytes)\n", el.count, el.count == 1 ? "" : "s", h.usize);
    uha_cli_message(1, "-------------------------------------------------------------------------------\n");

    ofs = 0;
    for (i = 0; i < el.count; i++) {
        uint32_t sz = el.items[i].size;
        const char *nm = el.items[i].name ? el.items[i].name : "<unknown>";
        uint32_t computed_crc;

        if ((uint64_t)ofs + sz > h.usize) {
            uha_cli_message(0, "Error: member size exceeds payload boundary\n");
            free(plain);
            uha_entrylist_free(&el);
            free(raw);
            return 1;
        }
        computed_crc = uha_crc32(plain ? plain + ofs : (const uint8_t *)"", sz);

        if (el.items[i].has_crc && computed_crc != el.items[i].crc) {
            uha_cli_message(0, "Testing %-40s FAILED (CRC %08X != %08X)\n", nm, computed_crc, el.items[i].crc);
            errors++;
        } else {
            uha_cli_message(1, "Testing %-40s                                       OK\n", nm);
        }
        ofs += sz;
    }

    free(plain);
    uha_entrylist_free(&el);
    free(raw);

    if (errors == 0) {
        uha_cli_message(1, "Completed successfully (%.3f sec)                                   All files OK\n",
                        uha_cli_progress_elapsed());
        return 0;
    } else {
        uha_cli_message(0, "\nIntegrity test FAILED: %d error(s) detected.\n", errors);
        return 1;
    }
}
