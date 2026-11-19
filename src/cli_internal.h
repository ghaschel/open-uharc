#ifndef UHA_CLI_INTERNAL_H
#define UHA_CLI_INTERNAL_H

/* Private interfaces between the CLI translation units; not a codec API. */
#include <stddef.h>
#include <stdint.h>
#include "metadata.h"

typedef struct {
    int display_mode;       /* 0, 1, 2 */
    int method;             /* 0..4 */
    int alz_class;          /* 0=-m1, 1=-m2, 2=-m3 */
    int dict_kb;
    int have_md;
    int nomm;               /* -1=auto, 0=mm+, 1=mm- */
    int overwrite_mode;     /* 0=prompt (-op), 1=always (-o+), 2=never (-o-) */
    int assume_yes;         /* -y */
    int path_mode;          /* 0=-p-, 1=-pr, 2=-pf, 3=-pe */
    int ph_mode;            /* -ph */
    char password[256];
    int have_pw;            /* 0=no, 1=inline, 2=interactive */
    int recurse;            /* -r */
    int empty_dirs;         /* -ed */
    int clear_archive_attr; /* -ac */
    char ae_mask[64];       /* -ae */
    int bpb_mode;           /* -bpb */
    int buffer_kb;          /* -b<n> */
    int pause_exit;         /* -px */
    int sfx;                /* -sfx */
    char sfx_stub[1024];
    char target_dir[1024];  /* -t */
    char log_file[1024];    /* -lg */
    char list_char;         /* -@ */
    char excl_char;         /* -! */
    int unix_paths;         /* -u, --unix */
    int bare_list;          /* -1, --bare */
    int idle_priority;      /* -idle */
    int vm_mode;            /* -vm */
    int preserve_metadata;  /* --metadata=on (default), --metadata=off */
} uha_cli_options;

/* Display-level output and log lifetime for one CLI invocation. */
void uha_cli_message(int min_level, const char *fmt, ...);
void uha_cli_print_banner(void);
void uha_cli_print_usage(void);
void uha_cli_open_log(const char *log_path, const char *cmdline, const char *uharc_opt);
void uha_cli_close_log(void);
void uha_cli_set_display_mode(int mode);

/* Live, phase-specific progress and elapsed-time accounting. */
void uha_cli_progress_set_display_mode(int mode);
void uha_cli_progress_begin(void);
void uha_cli_progress_reading(uint64_t completed, uint64_t total, uint64_t bytes);
void uha_cli_progress_entries(const char *stage, uint64_t completed, uint64_t total);
void uha_cli_progress_break_line(void);
double uha_cli_progress_elapsed(void);
void uha_cli_progress_finish(void);

/* File transfer, DOS metadata restoration, and extraction path handling. */
uint8_t *uha_cli_read_file(const char *path, size_t *outlen);
int uha_cli_write_file(const char *path, const uint8_t *buf, size_t n);
void uha_cli_restore_file_metadata(const char *path, uint16_t dos_date, uint16_t dos_time, uint8_t dos_attr);
int uha_cli_create_directory_if_missing(const char *path);
const char *uha_cli_path_basename(const char *s);
int uha_cli_is_safe_relative_path(const char *path);
void uha_cli_format_display_path(char *dst, size_t dst_sz, const char *src, int unix_mode);
void uha_cli_normalize_extract_path(char *dst, size_t dst_sz, const char *src, int unix_mode);
int uha_cli_create_directory_tree(const char *path);
int uha_cli_create_parent_directories(const char *path);
void uha_cli_normalize_archive_name(const char *src, char *dst, size_t dst_sz, int is_sfx, int is_create);

/* Interactive overwrite/password prompts, paging, and process controls. */
int uha_cli_confirm_archive_overwrite(const char *arc_path, int overwrite_mode, int assume_yes);
int uha_cli_confirm_file_overwrite(const char *file_path, int overwrite_mode, int assume_yes, int *always_yes);
int uha_cli_prompt_password(char *out_pw, size_t max_len);
void uha_cli_pause_before_exit(void);
void uha_cli_set_idle_priority(void);
int uha_cli_pause_listing_page(int *line_count, int assume_yes);

/* Built-in validation invoked by --selftest and --test. */
int uha_cli_run_selftests(void);

/* List, extract, and integrity-test commands for existing archives. */
int uha_cli_list_archive(const char *arc, const char *pw, int verbose, int unix_paths,
                    int bare_list, int bpb_mode, int n_filter_args, char **filter_args,
                    int assume_yes);
int uha_cli_extract_archive(const char *arc, const char *outdir, const char *pw, int flat,
                       int unix_paths, int overwrite_mode, int assume_yes,
                       int n_filter_args, char **filter_args, int preserve_metadata);
int uha_cli_test_archive(const char *arc, const char *pw);

/* Source collection, archive member ordering, and add/move commands. */
int uha_cli_create_archive(const char *arc, int n_file_args, char **file_args,
                   int method, int alz_class, int move_files,
                   int recurse, int empty_dirs, const char *ae_mask,
                   char list_char, char excl_char, int path_mode,
                   int overwrite_mode, int assume_yes,
                   int clear_archive_attr, int sfx, const char *sfx_stub,
                   const char *pw, int ph_mode, int buf_kb, int preserve_metadata);

void uha_cli_metadata_issue(void *, const char *, const char *, const char *);
int uha_cli_open_archive(const char *, const char *, uint8_t **, size_t *,
                         uha_header *, uha_entrylist *, uha_metadata *);
int uha_cli_extract_metadata(const uint8_t *, size_t, const uha_header *,
                             const uha_entrylist *, const uha_metadata *,
                             const char *outdir, int flat, int unix_paths,
                             int overwrite_mode, int assume_yes,
                             int n_filter_args, char **filter_args, int preserve_metadata);

/* Legacy switch parsing and tokenization of UHARC_OPT. */
void uha_cli_tokenize_environment_options(const char *opt_str, int *argc_out, char ***argv_out);
int uha_cli_parse_switch(const char *arg, uha_cli_options *opts);

#endif
