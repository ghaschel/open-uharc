#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdlib.h>
#include "fs_metadata.h"

void uha_windows_free_argv(int argc, char **argv)
{
    int i;
    if (!argv) return;
    for (i = 0; i < argc; ++i) free(argv[i]);
    free(argv);
}

int uha_windows_utf8_argv(int *argc, char ***argv)
{
    int count, i;
    LPWSTR *wide = CommandLineToArgvW(GetCommandLineW(), &count);
    char **converted;
    if (!wide) return -1;
    converted = (char **)calloc((size_t)count + 1u, sizeof(*converted));
    if (!converted) { LocalFree(wide); return -1; }
    for (i = 0; i < count; ++i) {
        int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide[i], -1,
                                    NULL, 0, NULL, NULL);
        if (!n || !(converted[i] = (char *)malloc((size_t)n)) ||
            !WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide[i], -1,
                                converted[i], n, NULL, NULL)) {
            uha_windows_free_argv(count, converted);
            LocalFree(wide);
            return -1;
        }
    }
    LocalFree(wide);
    *argc = count;
    *argv = converted;
    return 0;
}
#endif
