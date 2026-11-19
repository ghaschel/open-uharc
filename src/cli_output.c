#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include "cli_internal.h"
#include "fs_metadata.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

/* Display-level output and log lifetime for one CLI invocation. */

static FILE *g_log_fp = NULL;
static int g_display_mode = 1; /* 0 = quiet, 1 = default, 2 = verbose */

void uha_cli_message(int min_level, const char *fmt, ...)
{
    if (g_display_mode >= min_level) {
        uha_cli_progress_break_line();
        va_list ap;
        va_start(ap, fmt);
        vprintf(fmt, ap);
        va_end(ap);
        fflush(stdout);
    }
    if (g_log_fp) {
        va_list ap;
        va_start(ap, fmt);
        vfprintf(g_log_fp, fmt, ap);
        va_end(ap);
    }
}

void uha_cli_print_banner(void)
{
    uha_cli_message(1, "\nUHARC 0.6b  -----   high compression multimedia archiver   -----   BETA version\n");
    uha_cli_message(1, "Copyright (c) 1997-2005 by Uwe Herklotz     All rights reserved     01 Oct 2005\n");
    uha_cli_message(1, "****  Freeware for non-commercial use  ****  contact: uwe.herklotz@gmx.de  ****\n\n");
}

void uha_cli_print_usage(void)
{
    uha_cli_print_banner();
    printf("Usage: UHARC command [-switches..] archive[.uha] [files..@listfile..!exclude..]\n");
    printf("---< Commands >----------------------------------------------------------------\n");
    printf(" a  create archive and Add files         e  Extract files to current directory\n");
    printf(" m  create archive and Move files        x  eXtract files with full pathname\n");
    printf(" l  List files in archive                t  Test files in archive\n");
    printf("---< Switches >----------------------------------------------------------------\n");
    printf(" d<0..2>     Set display mode (0 = quiet, 1 = default, 2 = verbose)\n");
    printf(" m<0..3,x,z> Set cmp.mode (0 = STORE, 1..3 = ALZ:fast..best, x = PPM, z = LZP)\n");
    printf(" md<n>       Set dictionary size in KByte (must be power of 2 : 1 .. 32768)\n");
    printf(" mm[-,+]     Disable/enable built-in multimedia detection/compression\n");
    printf(" o[-,+,p]    Overwrite existing files (- = never, + = always, p = prompt)\n");
    printf(" p<-,r,f,e>  Store (- = no, r = relative, f = full, e = excluded) pathnames\n");
    printf(" ph[-,+]     Archive header encryption   |  ac[-,+]    Clear file archive attr\n");
    printf(" pw[passwd]  Set password                |  ae<attr>   Set attr exclusion mask\n");
    printf(" r[-,+]      Recurse subdirectories      |  b<n>       Set max filebuffer size\n");
    printf(" t<dir>      Set extract target dir      |  bpb[-,+]   bpb instead of %c ratio\n", '%');
    printf(" vm[-,+]     Set virtual memory usage    |  ed[-,+]    Store empty directories\n");
    printf(" y[-,+]      Assume yes on all queries   |  lg<file>   Log output to <file>\n");
    printf(" --metadata=on   Preserve filesystem metadata and links (default)\n");
    printf(" --metadata=off  Create legacy archives / skip metadata attribute restoration\n");
    printf("-------------------------------------------------------------------------------\n\n");
}

void uha_cli_open_log(const char *log_path, const char *cmdline, const char *uharc_opt)
{
    if (!log_path || !*log_path)
        return;
    if (strcasecmp(log_path, "NUL") == 0 || strcmp(log_path, "/dev/null") == 0)
        return;
    g_log_fp = uha_fs_fopen(log_path, "a");
    if (!g_log_fp)
        return;

    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    static const char *const months[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    char dt[64];
    if (tm) {
        snprintf(dt, sizeof(dt), "%02d-%s-%04d  %02d:%02d:%02d",
                 tm->tm_mday, months[tm->tm_mon], tm->tm_year + 1900,
                 tm->tm_hour, tm->tm_min, tm->tm_sec);
    } else {
        snprintf(dt, sizeof(dt), "01-Jan-2000  00:00:00");
    }
    fprintf(g_log_fp, "\n=== UHARC 0.6 LOG =================================== %s ===\n", dt);
    fprintf(g_log_fp, "Environment: \"%s\"\n", uharc_opt ? uharc_opt : "");
    fprintf(g_log_fp, "Commandline: \"%s\"\n\n", cmdline ? cmdline : "");
    fflush(g_log_fp);
}

void uha_cli_close_log(void)
{
    if (g_log_fp) {
        fprintf(g_log_fp, "===============================================================================\n\n");
        fclose(g_log_fp);
        g_log_fp = NULL;
    }
}

void uha_cli_set_display_mode(int mode)
{
    g_display_mode = mode;
    uha_cli_progress_set_display_mode(mode);
}
