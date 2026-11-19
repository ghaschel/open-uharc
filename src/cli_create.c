#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include "cli_internal.h"
#include "uha.h"
#include "encode.h"
#include "archive_writer.h"
#include "frontier.h"
#include "selclk.h"
#include "wildcard.h"
#include "progress.h"
#include "metadata.h"
#include "fs_metadata.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#endif

/* Source collection, archive member ordering, and add/move commands. */

static void clear_source_archive_attribute(const char *path, int clear_flag)
{
    if (!clear_flag || !path)
        return;
#if defined(_WIN32)
    if (uha_windows_clear_archive_attribute(path) != 0)
        uha_cli_message(0, "Warning: cannot clear archive attribute on %s\n", path);
#else
    (void)path;
#endif
}

static uint8_t *read_self_extractor_stub(const char *stub_path, size_t *out_len)
{
    FILE *fp = NULL;
    if (stub_path && stub_path[0]) {
        fp = uha_fs_fopen(stub_path, "rb");
    } else {
        fp = uha_fs_fopen("UHARCSFX.EXE", "rb");
        if (!fp) fp = uha_fs_fopen("uharcsfx.exe", "rb");
    }
    if (!fp)
        return NULL;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return NULL; }
    long sz = ftell(fp);
    if (sz <= 0 || fseek(fp, 0, SEEK_SET) != 0) { fclose(fp); return NULL; }
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(fp); return NULL; }
    if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
        free(buf);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    *out_len = (size_t)sz;
    return buf;
}

static int compare_ascii_case_insensitive(const char *a, const char *b)
{
    for (;;) {
        unsigned char ca = (unsigned char)*a++;
        unsigned char cb = (unsigned char)*b++;
        if (ca >= 'A' && ca <= 'Z')
            ca = (unsigned char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z')
            cb = (unsigned char)(cb - 'A' + 'a');
        if (ca != cb)
            return (int)ca - (int)cb;
        if (ca == 0)
            return 0;
    }
}

typedef struct {
    uha_member member;
    const char *bn;
    uint32_t score;
    int empty;
} uha_sort_item;

static int compare_archive_member_order(const void *pa, const void *pb)
{
    const uha_sort_item *a = (const uha_sort_item *)pa;
    const uha_sort_item *b = (const uha_sort_item *)pb;
    int c;

    if (a->empty != b->empty)
        return a->empty - b->empty;
    if (a->empty == 0) {
        c = compare_ascii_case_insensitive(a->bn, b->bn);
        if (c != 0)
            return c;
        return (a->member.cmd_rank < b->member.cmd_rank) ? -1 :
               (a->member.cmd_rank > b->member.cmd_rank) ? 1 : 0;
    }
    if (a->score != b->score)
        return (a->score < b->score) ? -1 : 1;
    if (a->member.size != b->member.size)
        return (a->member.size > b->member.size) ? -1 : 1;
    c = compare_ascii_case_insensitive(a->bn, b->bn);
    if (c != 0)
        return c;
    return (a->member.cmd_rank < b->member.cmd_rank) ? -1 :
           (a->member.cmd_rank > b->member.cmd_rank) ? 1 : 0;
}

static uint32_t archive_extension_sort_key(const char *bn)
{
    /* Canonical 170-entry UHARC extension table: 0..67 -> group 0x0D, 68..169 -> group 0x0F */
    static const char *const EXTS[170] = {
        /* 0x0D (0..67): text, source, executables */
        "TXT", "FAQ", "ME",  "1ST", "FRM", "DIZ", "BAT", "CMD",
        "CNT", "INF", "INI", "URL", "HTM", "DOK", "DOC", "DOT",
        "RTF", "WRI", "HLP", "GID", "GRP", "LNK", "PIF", "PS",
        "TEX", "LST", "LOG", "MAK", "CFG", "REG", "H",   "HPP",
        "HXX", "C",   "CPP", "CXX", "CC",  "ASM", "INC", "PAS",
        "BAS", "BIN", "FLT", "DLL", "EXE", "COM", "OVL", "OVR",
        "OCX", "VXD", "DRV", "ACM", "CPL", "SYS", "OBJ", "LIB",
        "VBX", "OLB", "MPD", "PDR", "3GR", "386", "TTF", "FON",
        "FNT", "BGI", "CHR", "CPI",
        /* 0x0F (68..169): compressed, audio, image, archive */
        "PDF", "PFB", "RMI", "MID", "SMP", "RAW", "WAV", "VOC",
        "MOD", "669", "STM", "ULT", "UWF", "S3I", "S3M", "MTM",
        "XM",  "OKT", "SND", "SOU", "XI",  "AIF", "DSF", "SF",
        "FSM", "PAT", "SAM", "SDX", "AU",  "IFF", "LBM", "PCX",
        "CUR", "ICO", "BMP", "TGA", "RAS", "TIF", "FLI", "FLC",
        "AVI", "GIF", "PNG", "JPE", "JPG", "MPG", "MP2", "MP3",
        "MPE", "MOV", "WA",  "X",   "Z",   "777", "ACE", "AIN",
        "ARC", "ARI", "ARJ", "BIX", "BOA", "B58", "CAB", "DWC",
        "ESP", "ERI", "GZ",  "HA",  "HAP", "HPK", "HYP", "ICT",
        "LG",  "LHA", "LIM", "LZH", "PAK", "Q",   "RAR", "SLC",
        "SQZ", "UC2", "UFA", "YC",  "ZIP", "ZOO", "ACB", "BMF",
        "BA",  "BC",  "BZ",  "BZ2", "DST", "IMP", "J",   "PMD",
        "RK",  "RKV", "SZ",  "UHA", "TGZ", "TAZ"
    };
    const char *dot = strrchr(bn, '.');
    char ext3[4] = {0, 0, 0, 0};
    int i;

    if (dot && dot[1]) {
        for (i = 0; i < 3 && dot[1 + i]; i++) {
            unsigned char ch = (unsigned char)dot[1 + i];
            if (ch >= 'a' && ch <= 'z')
                ch = (unsigned char)(ch - 'a' + 'A');
            ext3[i] = (char)ch;
        }
    }
    if (ext3[0]) {
        for (i = 0; i < 170; i++) {
            if (strcmp(ext3, EXTS[i]) == 0) {
                uint32_t grp = (i < 68) ? 0x0Du : 0x0Fu;
                return (grp << 24) | (uint32_t)i;
            }
        }
    }
    return (0x0Eu << 24) |
           ((uint32_t)(uint8_t)ext3[0] << 16) |
           ((uint32_t)(uint8_t)ext3[1] << 8) |
           (uint32_t)(uint8_t)ext3[2];
}

/* --------------------------------------------------------------------------
 * Command: Add (a) & Move (m)
 * -------------------------------------------------------------------------- */
int uha_cli_create_archive(const char *arc, int n_file_args, char **file_args,
                   int method, int alz_class, int move_files,
                   int recurse, int empty_dirs, const char *ae_mask,
                   char list_char, char excl_char, int path_mode,
                   int overwrite_mode, int assume_yes,
                   int clear_archive_attr, int sfx, const char *sfx_stub,
                   const char *pw, int ph_mode, int buf_kb, int preserve_metadata)
{
    (void)buf_kb;
    if (!uha_cli_confirm_archive_overwrite(arc, overwrite_mode, assume_yes)) return 255;
    int result = 1, nfiles = 0, i;
    uint8_t *raw = NULL, *sfx_stub_data = NULL;
    char *archive_absolute = NULL;
    uha_meta_record existing_archive = {0};
    int have_existing_archive = 0;
    size_t rawlen = 0, sfx_stub_len = 0;
    uint64_t total_add_size = 0;
    uha_member *members = NULL;
    uha_metadata metadata = {0};
    uha_meta_report report = {0};
    size_t warning_count = 0;
    report.issue = uha_cli_metadata_issue;
    report.context = &warning_count;
    uha_file_list disk_paths, arc_names;
    uha_source_layout source_layout = {0};
    uha_directory_layout directory_layout = {0};
    uha_file_list_init(&disk_paths);
    uha_file_list_init(&arc_names);
    uha_cli_progress_begin();
    uha_cli_print_banner();
    uha_cli_message(1, "Searching files ...\n");
    uha_scan_options opts = {0};
    opts.recurse = recurse;
    opts.empty_dirs = empty_dirs;
    opts.preserve_metadata = preserve_metadata;
    opts.ae_mask = ae_mask;
    opts.list_spec = list_char;
    opts.exclude_spec = excl_char;
    if (uha_collect_files(n_file_args, file_args, &opts, &disk_paths, &arc_names,
                          path_mode, &source_layout) != 0) {
        uha_cli_message(0, "Error: source scan failed (unreadable path, unsupported object, or conflicting archive names)\n");
        goto done;
    }
    if (disk_paths.count == 0) {
        uha_cli_message(0, "\nNo matching files found !\n\nProcess aborted.\n");
        result = 255;
        goto done;
    }
    archive_absolute = uha_fs_absolute(arc);
    if (!archive_absolute) goto done;
    if (uha_fs_kind(arc)) {
        uha_meta_report ignored = {0};
        if (uha_fs_capture(arc, &existing_archive, &ignored) != 0) {
            uha_cli_message(0, "Error: cannot inspect existing output archive\n"); goto done;
        }
        have_existing_archive = 1;
    }
    if (sfx) {
        sfx_stub_data = read_self_extractor_stub(sfx_stub, &sfx_stub_len);
        if (!sfx_stub_data) {
            uha_cli_message(0, "Error: cannot read self-extractor stub; supply -sfx<path> or UHARCSFX.EXE in the current directory\n");
            goto done;
        }
    }
    metadata.count = (size_t)disk_paths.count;
    metadata.present = preserve_metadata;
    metadata.records = calloc(metadata.count, sizeof(*metadata.records));
    members = calloc(metadata.count, sizeof(*members));
    if (!metadata.records || !members) goto done;
    uha_cli_progress_reading(0, metadata.count, 0);
    for (i = 0; i < disk_paths.count; ++i) {
        uha_meta_record *record = &metadata.records[i];
        record->member_index = UHA_META_NONE;
        record->path = strdup(arc_names.items[i]);
        uha_meta_report ignored = {0};
        if (!record->path || uha_fs_capture(disk_paths.items[i], record, preserve_metadata ? &report : &ignored) != 0) {
            uha_cli_message(0, "Error: cannot capture source %s\n", disk_paths.items[i]);
            goto done;
        }
        char *source_absolute = uha_fs_absolute(disk_paths.items[i]);
        int self_selected = source_absolute && !strcmp(source_absolute, archive_absolute);
        free(source_absolute);
        if (self_selected || (have_existing_archive && record->device == existing_archive.device &&
            record->inode == existing_archive.inode && record->inode_high == existing_archive.inode_high)) {
            uha_cli_message(0, "Error: output archive is also selected as a source (%s); exclude it or choose another output\n", disk_paths.items[i]);
            goto done;
        }
        if (!preserve_metadata && record->kind != UHA_META_FILE) {
            uha_cli_message(0, "Error: links require metadata preservation (%s)\n", disk_paths.items[i]);
            goto done;
        }
        if (record->kind == UHA_META_SYMLINK && path_mode <= 0) {
            uha_cli_message(0, "Error: symbolic links need preserved paths; use -pr, -pf, or -pe (%s)\n", disk_paths.items[i]);
            goto done;
        }
        if (record->kind == UHA_META_FILE) {
            if (record->file_size > UINT32_MAX || total_add_size + record->file_size > UINT32_MAX) {
                uha_cli_message(0, "Error: total uncompressed size exceeds UHA 4 GiB limit (file: %s)\n", disk_paths.items[i]);
                goto done;
            }
            size_t size = 0;
            uint8_t *data = uha_fs_read_source(disk_paths.items[i], record, &size);
            if (!data || size > UINT32_MAX || total_add_size + size > UINT32_MAX) {
                free(data);
                uha_cli_message(0, "Error: cannot read source or source changed: %s\n", disk_paths.items[i]);
                goto done;
            }
            uha_member *member = &members[nfiles++];
            member->arcname = arc_names.items[i];
            member->data = data;
            member->size = (uint32_t)size;
            member->mtime = record->mtime.sec > 0 ? (uint32_t)record->mtime.sec : 0;
            member->cmd_rank = (uint32_t)i;
            member->dos_attr = uha_get_file_dos_attr(disk_paths.items[i]);
            total_add_size += size;
            if (preserve_metadata && record->nlink > 1) {
                for (int j = 0; j < i; ++j) {
                    uha_meta_record *target = &metadata.records[j];
                    if (target->kind == UHA_META_FILE && target->nlink > 1 &&
                        target->device == record->device && target->inode == record->inode &&
                        target->inode_high == record->inode_high) {
                        record->kind = UHA_META_HARDLINK;
                        record->link_target = strdup(target->path);
                        /* All names refer to one inode. Reading the first name
                         * can update atime before the next name is captured. */
                        record->atime = target->atime;
                        if (!record->link_target) goto done;
                        break;
                    }
                }
            }
        }
        uha_cli_progress_reading((uint64_t)i + 1, metadata.count, total_add_size);
    }

    /* Multi-file frontier permutation model */
    uha_progress_report("Analyzing files", 0, 0, UHA_PROGRESS_SIZE_UNKNOWN);
    int use_frontier = (nfiles > 1);

    if (use_frontier && nfiles > 0) {
        int arena = (method == 2);      /* -mx = PPM = arena */
        uha_sort_item *items = (uha_sort_item *)calloc((size_t)nfiles, sizeof(*items));
        if (items) {
            int k;
            for (k = 0; k < nfiles; k++) {
                const char *bn = members[k].arcname;
                const char *q;
                for (q = bn; *q; q++) {
                    if (*q == '/' || *q == '\\')
                        bn = q + 1;
                }
                items[k].member = members[k];
                items[k].bn = bn;
                if (members[k].size == 0) {
                    items[k].empty = 0;
                    items[k].score = 0;
                } else {
                    uint32_t base_key = archive_extension_sort_key(bn);
                    uint32_t pal = arena ? uha_frontier_pal(members[k].data, members[k].size) : 0u;
                    items[k].empty = 1;
                    items[k].score = base_key - pal;
                }
            }
            qsort(items, (size_t)nfiles, sizeof(*items), compare_archive_member_order);
            for (k = 0; k < nfiles; k++)
                members[k] = items[k].member;

            if (arena) {
                uint64_t armement = 0, tot = 0;
                uint32_t f;
                for (f = 0; f < (uint32_t)nfiles; f++) {
                    tot += members[f].size;
                    if (uha_frontier_addoue(members[f].data, members[f].size))
                        armement += members[f].size;
                }
                if (tot <= 0xFFFFFFFFULL) {
                    uint32_t sel = uha_selclk_delta_members(members, nfiles, (uint32_t)tot, (uint32_t)armement);
                    uha_selclk_set(sel);
                }
            }
            free(items);
        }
    }

    for (i = 0; i < nfiles; ++i)
        metadata.records[members[i].cmd_rank].member_index = (uint32_t)i;
    uha_set_password(pw, ph_mode);
    directory_layout.directories = (const char *const *)source_layout.directories.items;
    directory_layout.directory_count = (uint32_t)source_layout.directories.count;
    directory_layout.member_directories = source_layout.member_directories;
    directory_layout.member_count = (size_t)disk_paths.count;
    uha_set_directory_layout(&directory_layout);
    uha_cli_message(1, "Creating archive \"%s\".\n\n", arc);
    const char *mode_str = "STORE";
    int rc = 0;

    if (nfiles == 0) {
        rc = uha_metadata_empty_core(&raw, &rawlen, pw);
    } else if (method == 4) {
        rc = uha_encode_rle(members, nfiles, &raw, &rawlen);
        mode_str = "RLE";
    } else if (method == 5) {
        rc = uha_encode_lz78(members, nfiles, &raw, &rawlen);
        mode_str = "LZ78";
    } else if (method == 3) {
        int lzorder = 8;
        rc = uha_encode_lzp(members, nfiles, lzorder, &raw, &rawlen);
        mode_str = "LZP";
    } else if (method == 2) {
        rc = uha_encode_ppm(members, nfiles, 0x1E, &raw, &rawlen);
        mode_str = "PPM";
    } else if (method == 1) {
        rc = uha_encode_alz(members, nfiles, alz_class, &raw, &rawlen);
        mode_str = (alz_class == 1) ? "ALZ-m2" : (alz_class == 2) ? "ALZ-m3" : "ALZ-m1";
    } else {
        rc = uha_encode_store(members, nfiles, &raw, &rawlen);
        mode_str = "STORE";
    }

    if (rc != 0) {
        uha_cli_message(0, "Error: compression failed (code %d)\n", rc);
        goto done;
    }
    if (preserve_metadata) {
        uha_entrylist check = {0};
        check.count = nfiles;
        check.items = calloc(nfiles ? (size_t)nfiles : 1, sizeof(*check.items));
        if (!check.items) goto done;
        for (i = 0; i < nfiles; ++i) {
            check.items[i].name = (char *)members[i].arcname;
            check.items[i].size = members[i].size;
            check.items[i].has_crc = 1;
            check.items[i].crc = uha_crc32(members[i].data, members[i].size);
        }
        rc = uha_metadata_validate(&metadata, &check);
        free(check.items);
        if (rc == 0) rc = uha_metadata_append(&raw, &rawlen, &metadata, pw);
        if (rc != 0) {
            uha_cli_message(0, "Error: cannot encode metadata (code %d)\n", rc);
            goto done;
        }
    }
    uha_progress_report("Writing archive", 0, rawlen + sfx_stub_len, UHA_PROGRESS_SIZE_UNKNOWN);
    uint8_t *archive_data = raw;
    if (sfx_stub_len) {
        if (sfx_stub_len > SIZE_MAX - rawlen) goto done;
        archive_data = malloc(sfx_stub_len + rawlen);
        if (!archive_data) goto done;
        memcpy(archive_data, sfx_stub_data, sfx_stub_len);
        memcpy(archive_data + sfx_stub_len, raw, rawlen);
    }
    char *output_directory = strdup(archive_absolute);
    uha_fs_root *output_root = NULL;
    int write_failed = 1;
    if (output_directory) {
        char *separator = strrchr(output_directory, '/');
        char *backslash = strrchr(output_directory, '\\');
        if (backslash && (!separator || backslash > separator)) separator = backslash;
        if (separator) {
            char *leaf = strdup(separator + 1);
            if (separator == output_directory ||
                (separator == output_directory + 2 && output_directory[1] == ':')) separator[1] = 0;
            else *separator = 0;
            if (leaf && uha_fs_root_open(output_directory, &output_root) == 0)
                write_failed = uha_fs_write(output_root, leaf, archive_data, rawlen + sfx_stub_len, 1) != 0;
            free(leaf);
        }
    }
    uha_fs_root_close(output_root);
    free(output_directory);
    if (archive_data != raw) free(archive_data);
    if (write_failed) { uha_cli_message(0, "Error: cannot write archive %s\n", arc); goto done; }
    uha_progress_report("Writing archive", rawlen + sfx_stub_len, rawlen + sfx_stub_len, UHA_PROGRESS_SIZE_UNKNOWN);
    size_t archive_size = rawlen + sfx_stub_len;
    double elapsed = uha_cli_progress_elapsed();
    result = (report.failed || report.unsupported || report.different) ? 2 : 0;
    uha_cli_message(result ? 0 : 1, "%s (%.3f sec)\n",
                    result ? "Archive saved with incomplete metadata" : "Completed successfully", elapsed);
    uha_cli_message(1, "Files: %d | Input: %" PRIu64 " bytes | Archive: %zu bytes | %s\n",
                    nfiles, total_add_size, archive_size, mode_str);
    if (preserve_metadata)
        uha_cli_message(1, "Metadata: %zu filesystem entry records saved\n", metadata.count);
    if (result)
        uha_cli_message(0, "Metadata: %zu unsupported, %zu failed, %zu different\n",
                        report.unsupported, report.failed, report.different);
    if (total_add_size)
        uha_cli_message(1, "Ratio: %.2f%% of input | Average: %.2f MiB/s\n",
                        100.0 * (double)archive_size / (double)total_add_size,
                        elapsed > 0 ? (double)total_add_size / 1048576.0 / elapsed : 0);
    else uha_cli_message(1, "Ratio: n/a (empty input)\n");
    if (result == 0 && clear_archive_attr)
        for (i = 0; i < disk_paths.count; ++i) clear_source_archive_attribute(disk_paths.items[i], 1);
    if (result == 0 && move_files) {
        /* Scanner emits directories after their children. Never delete sources
         * when capture or archive writing was incomplete. */
        for (i = 0; i < disk_paths.count; ++i) {
            uha_meta_record current = {0};
            uha_meta_report ignored = {0};
            const uha_meta_record *saved = &metadata.records[i];
            int changed = uha_fs_capture(disk_paths.items[i], &current, &ignored) != 0 ||
                          current.device != saved->device || current.inode != saved->inode ||
                          current.inode_high != saved->inode_high ||
                          current.kind != (saved->kind == UHA_META_HARDLINK ? UHA_META_FILE : saved->kind);
            if (!changed && saved->kind != UHA_META_DIRECTORY)
                changed = current.file_size != saved->file_size || current.mtime.sec != saved->mtime.sec ||
                          current.mtime.nsec != saved->mtime.nsec;
            if (!changed && saved->kind == UHA_META_SYMLINK)
                changed = strcmp(current.link_target, saved->link_target) != 0;
            uha_meta_record_free(&current);
            if (changed) {
                uha_cli_message(0, "Warning: source changed; keeping %s\n", disk_paths.items[i]);
                result = 2;
                continue;
            }
            if (uha_fs_remove(disk_paths.items[i]) != 0) {
                uha_cli_message(0, "Warning: could not delete %s\n", disk_paths.items[i]);
                result = 2;
            }
        }
    }
done:
    uha_set_directory_layout(NULL);
    if (members) for (i = 0; i < nfiles; ++i) free((void *)members[i].data);
    free(members);
    free(raw);
    free(sfx_stub_data);
    free(archive_absolute);
    uha_meta_record_free(&existing_archive);
    if (metadata.records) uha_metadata_free(&metadata);
    uha_file_list_free(&disk_paths);
    uha_file_list_free(&arc_names);
    uha_file_list_free(&source_layout.directories);
    free(source_layout.member_directories);
    return result;
}
