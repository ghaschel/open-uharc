#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include "cli_internal.h"
#include "fs_metadata.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#include <conio.h>
#include <windows.h>
#else
#include <unistd.h>
#include <termios.h>
#endif

/* Interactive overwrite/password prompts, paging, and process controls. */

int uha_cli_confirm_archive_overwrite(const char *arc_path, int overwrite_mode, int assume_yes)
{
    struct stat st;
    if (!uha_fs_kind(arc_path))
        return 1;

    if (overwrite_mode == 2) {
        uha_cli_message(0, "\nERROR: Can't create archive file\n\nProcess aborted.\n");
        return 0;
    }
    if (overwrite_mode == 1 || assume_yes) {
        return 1;
    }

    if (stat(arc_path, &st) == 0 && st.st_size == 0) {
        return 1;
    }

    uha_cli_message(0, "\nArchive \"%s\" already exists. Overwrite (y/n) ? ", arc_path);
    fflush(stdout);
    char line[64];
    if (!fgets(line, sizeof(line), stdin)) {
        uha_cli_message(0, "\nProcess aborted.\n");
        return 0;
    }
    if (tolower((unsigned char)line[0]) == 'y')
        return 1;

    uha_cli_message(0, "Process aborted.\n");
    return 0;
}

int uha_cli_confirm_file_overwrite(const char *file_path, int overwrite_mode, int assume_yes, int *always_yes)
{
    if (!uha_fs_kind(file_path))
        return 1;

    if (overwrite_mode == 1 || assume_yes || *always_yes)
        return 1;
    if (overwrite_mode == 2)
        return 0;

#if defined(_WIN32)
    int is_tty = _isatty(_fileno(stdin));
#else
    int is_tty = isatty(STDIN_FILENO);
#endif

    if (!is_tty) {
        return 0;
    }

    uha_cli_message(0, "File \"%s\" already exists. Overwrite (y/n/a/c) ? ", file_path);
    fflush(stdout);
    char line[64];
    if (!fgets(line, sizeof(line), stdin))
        return -1;
    char c = (char)tolower((unsigned char)line[0]);
    if (c == 'y')
        return 1;
    if (c == 'a') {
        *always_yes = 1;
        return 1;
    }
    if (c == 'c')
        return -1;
    return 0;
}

int uha_cli_prompt_password(char *out_pw, size_t max_len)
{
    char p1[128], p2[128];
    p1[0] = '\0'; p2[0] = '\0';

#if defined(_WIN32)
    HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(hStdin, &mode);
    printf("Enter password: ");
    fflush(stdout);
    SetConsoleMode(hStdin, mode & (~ENABLE_ECHO_INPUT));
    if (!fgets(p1, sizeof(p1), stdin)) { SetConsoleMode(hStdin, mode); return -1; }
    SetConsoleMode(hStdin, mode);
    printf("\nRe-enter password: ");
    fflush(stdout);
    SetConsoleMode(hStdin, mode & (~ENABLE_ECHO_INPUT));
    if (!fgets(p2, sizeof(p2), stdin)) { SetConsoleMode(hStdin, mode); return -1; }
    SetConsoleMode(hStdin, mode);
    printf("\n");
#else
    struct termios oldt, newt;
    int is_t = isatty(STDIN_FILENO);
    if (is_t) {
        tcgetattr(STDIN_FILENO, &oldt);
        newt = oldt;
        newt.c_lflag &= ~(ECHO);
    }
    printf("Enter password: ");
    fflush(stdout);
    if (is_t) tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    if (!fgets(p1, sizeof(p1), stdin)) { if (is_t) tcsetattr(STDIN_FILENO, TCSANOW, &oldt); return -1; }
    if (is_t) tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    printf("\nRe-enter password: ");
    fflush(stdout);
    if (is_t) tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    if (!fgets(p2, sizeof(p2), stdin)) { if (is_t) tcsetattr(STDIN_FILENO, TCSANOW, &oldt); return -1; }
    if (is_t) tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    printf("\n");
#endif

    char *n1 = strpbrk(p1, "\r\n"); if (n1) *n1 = '\0';
    char *n2 = strpbrk(p2, "\r\n"); if (n2) *n2 = '\0';

    if (strcmp(p1, p2) != 0) {
        uha_cli_message(0, "\nERROR: Passwords don't match !\n\nProcess aborted.\n");
        return -1;
    }
    strncpy(out_pw, p1, max_len - 1);
    out_pw[max_len - 1] = '\0';
    return 0;
}

void uha_cli_pause_before_exit(void)
{
    printf("Press any key to continue ...\n");
    fflush(stdout);
#if defined(_WIN32)
    _getch();
#else
    getchar();
#endif
}

void uha_cli_set_idle_priority(void)
{
#if defined(_WIN32)
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
#else
    int r = nice(10);
    (void)r;
#endif
}

int uha_cli_pause_listing_page(int *line_count, int assume_yes)
{
    if (assume_yes) return 0;
#if defined(_WIN32)
    if (!_isatty(_fileno(stdout))) return 0;
#else
    if (!isatty(STDOUT_FILENO)) return 0;
#endif
    if (++(*line_count) >= 23) {
        *line_count = 0;
        printf("Press RETURN for next line, ESCAPE to cancel, other key for next page ... ");
        fflush(stdout);
        int ch = getchar();
        if (ch == 27)
            return -1;
    }
    return 0;
}
