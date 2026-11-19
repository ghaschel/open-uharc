#include "cli_internal.h"
#include "encode.h"
#include "fs_metadata.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* CLI entry point: parse invocation, apply options, and dispatch commands. */

/* --------------------------------------------------------------------------
 * Main Entry Point
 * -------------------------------------------------------------------------- */
static int uha_main(int argc, char **argv)
{
    if (argc < 2) {
        uha_cli_print_usage();
        return 0;
    }

    /* Help switches */
    if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0 ||
        strcmp(argv[1], "-?") == 0 || strcmp(argv[1], "/?") == 0 ||
        strcmp(argv[1], "help") == 0) {
        uha_cli_print_usage();
        return 0;
    }

    /* Self-test switch */
    if (strcmp(argv[1], "--selftest") == 0 || strcmp(argv[1], "--test") == 0) {
        return uha_cli_run_selftests();
    }

    uha_cli_options opts;
    memset(&opts, 0, sizeof(opts));
    opts.display_mode = 1;
    opts.method = 1;
    opts.alz_class = 1;
    opts.ph_mode = 1;
    opts.path_mode = -1; /* default: canonical / basename */
    opts.buffer_kb = 1024;
    opts.list_char = '@';
    opts.excl_char = '!';
    opts.preserve_metadata = 1;
    opts.empty_dirs = -1; /* metadata archives retain empty dirs by default */
    strcpy(opts.target_dir, ".");

    /* Parse UHARC_OPT environment variable */
    const char *env_opt = getenv("UHARC_OPT");
    if (env_opt && *env_opt) {
        int e_argc = 0;
        char **e_argv = NULL;
        uha_cli_tokenize_environment_options(env_opt, &e_argc, &e_argv);
        for (int i = 0; i < e_argc; i++) {
            if (e_argv[i][0] == '-' || e_argv[i][0] == '/') {
                if (uha_cli_parse_switch(e_argv[i], &opts) < 0) {
                    for (int j = 0; j < e_argc; j++) free(e_argv[j]);
                    free(e_argv);
                    return 255;
                }
            }
        }
        for (int j = 0; j < e_argc; j++) free(e_argv[j]);
        free(e_argv);
    }

    /* Command */
    int start_arg = 2;
    char cmd = 0;

    if (strcmp(argv[1], "-1") == 0 || strcmp(argv[1], "--bare") == 0) {
        cmd = 'l';
        opts.bare_list = 1;
        start_arg = 2;
    } else {
        if (strlen(argv[1]) != 1 || !strchr("amxelvth", tolower((unsigned char)argv[1][0]))) {
            uha_cli_print_banner();
            uha_cli_message(0, "ERROR: Invalid command \"%s\"\n\nProcess aborted.\n", argv[1]);
            return 255;
        }
        cmd = (char)tolower((unsigned char)argv[1][0]);
    }

    /* Parse argv switches and arguments */
    const char *arc_raw = NULL;
    char **pos_args = (char **)calloc((size_t)argc, sizeof(char *));
    int n_pos = 0;
    int stop_switches = 0;

    for (int a = start_arg; a < argc; a++) {
        const char *arg = argv[a];
        int is_sw = 0;
        if (!stop_switches) {
            if (arg[0] == '-')
                is_sw = 1;
            else if (arg[0] == '/' && !strchr(arg + 1, '/'))
                is_sw = 1;
        }

        if (is_sw) {
            if (strcmp(arg, "-t") == 0 || strcmp(arg, "/t") == 0) {
                if (a + 1 < argc) {
                    strncpy(opts.target_dir, argv[++a], sizeof(opts.target_dir) - 1);
                    continue;
                }
            } else if (strcmp(arg, "-lg") == 0 || strcmp(arg, "/lg") == 0) {
                if (a + 1 < argc) {
                    strncpy(opts.log_file, argv[++a], sizeof(opts.log_file) - 1);
                    continue;
                }
            }
            int prc = uha_cli_parse_switch(arg, &opts);
            if (prc == 100) {
                stop_switches = 1;
            } else if (prc < 0) {
                free(pos_args);
                return 255;
            }
        } else {
            if (!arc_raw)
                arc_raw = arg;
            else
                pos_args[n_pos++] = (char *)arg;
        }
    }

    if (!arc_raw) {
        uha_cli_print_banner();
        uha_cli_message(0, "ERROR: No archive specified\n\nProcess aborted.\n");
        free(pos_args);
        return 255;
    }

    /* Apply global display mode and logging */
    uha_cli_set_display_mode(opts.display_mode);
    if (opts.log_file[0]) {
        char full_cmd[2048] = "";
        for (int i = 0; i < argc; i++) {
            if (i > 0) strncat(full_cmd, " ", sizeof(full_cmd) - strlen(full_cmd) - 1);
            strncat(full_cmd, argv[i], sizeof(full_cmd) - strlen(full_cmd) - 1);
        }
        uha_cli_open_log(opts.log_file, full_cmd, env_opt);
    }

    /* Apply process priority */
    if (opts.idle_priority)
        uha_cli_set_idle_priority();

    /* Apply compression tuning settings */
    if (opts.have_md)
        uha_set_dict_kb(opts.dict_kb);
    if (opts.nomm >= 0)
        uha_set_nomm(opts.nomm);
    if (opts.recurse && opts.path_mode < 0)
        opts.path_mode = 1;
    uha_set_path_mode(opts.path_mode);

    /* Normalize archive name */
    char arc_path[1024];
    int is_create = (cmd == 'a' || cmd == 'm');
    uha_cli_normalize_archive_name(arc_raw, arc_path, sizeof(arc_path), opts.sfx, is_create);

    /* Handle password interactive query if needed */
    if (opts.have_pw == 2) {
        if (uha_cli_prompt_password(opts.password, sizeof(opts.password)) != 0) {
            free(pos_args);
            uha_cli_close_log();
            if (opts.pause_exit) uha_cli_pause_before_exit();
            return 255;
        }
        opts.have_pw = 1;
    }

    const char *pw_arg = opts.have_pw ? opts.password : NULL;
    if (opts.empty_dirs < 0) opts.empty_dirs = opts.preserve_metadata;
    int res = 0;

    switch (cmd) {
    case 'a':
        res = uha_cli_create_archive(arc_path, n_pos, pos_args, opts.method, opts.alz_class, 0,
                      opts.recurse, opts.empty_dirs, opts.ae_mask,
                      opts.list_char, opts.excl_char, opts.path_mode,
                      opts.overwrite_mode, opts.assume_yes,
                      opts.clear_archive_attr, opts.sfx, opts.sfx_stub,
                      pw_arg, opts.ph_mode, opts.buffer_kb, opts.preserve_metadata);
        break;

    case 'm':
        res = uha_cli_create_archive(arc_path, n_pos, pos_args, opts.method, opts.alz_class, 1,
                      opts.recurse, opts.empty_dirs, opts.ae_mask,
                      opts.list_char, opts.excl_char, opts.path_mode,
                      opts.overwrite_mode, opts.assume_yes,
                      opts.clear_archive_attr, opts.sfx, opts.sfx_stub,
                      pw_arg, opts.ph_mode, opts.buffer_kb, opts.preserve_metadata);
        break;

    case 'x':
        res = uha_cli_extract_archive(arc_path, opts.target_dir, pw_arg, 0, opts.unix_paths,
                          opts.overwrite_mode, opts.assume_yes,
                          n_pos, pos_args, opts.preserve_metadata);
        break;

    case 'e':
        res = uha_cli_extract_archive(arc_path, opts.target_dir, pw_arg, 1, opts.unix_paths,
                          opts.overwrite_mode, opts.assume_yes,
                          n_pos, pos_args, opts.preserve_metadata);
        break;

    case 'l':
        res = uha_cli_list_archive(arc_path, pw_arg, (opts.display_mode == 2), opts.unix_paths,
                       opts.bare_list, opts.bpb_mode, n_pos, pos_args,
                       opts.assume_yes);
        break;

    case 't':
        res = uha_cli_test_archive(arc_path, pw_arg);
        break;

    default:
        uha_cli_message(0, "ERROR: Invalid command \"%c\"\n\nProcess aborted.\n", cmd);
        res = 255;
        break;
    }

    uha_cli_progress_finish();
    free(pos_args);
    uha_cli_close_log();
    if (opts.pause_exit)
        uha_cli_pause_before_exit();
    return res;
}

int main(int argc, char **argv)
{
#ifdef _WIN32
    if (uha_windows_utf8_argv(&argc, &argv) != 0) return 1;
    int result = uha_main(argc, argv);
    uha_windows_free_argv(argc, argv);
    return result;
#else
    return uha_main(argc, argv);
#endif
}
