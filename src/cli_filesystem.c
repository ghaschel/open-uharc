#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include "cli_internal.h"
#include "fs_metadata.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#ifdef _WIN32
#include <io.h>
#include <sys/utime.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

/* File transfer, DOS metadata restoration, and extraction path handling. */

uint8_t *uha_cli_read_file(const char *path, size_t *outlen)
{
    FILE *fp;
    uint8_t *buf;
    int64_t n64;
    size_t total, done;

    fp = uha_fs_fopen(path, "rb");
    if (!fp)
        return NULL;
#ifdef _WIN32
    if (_fseeki64(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    n64 = (int64_t)_ftelli64(fp);
    if (n64 < 0 || _fseeki64(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }
#else
    if (fseeko(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    n64 = (int64_t)ftello(fp);
    if (n64 < 0 || fseeko(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }
#endif
    if ((uint64_t)n64 > (uint64_t)SIZE_MAX) {
        fclose(fp);
        return NULL;
    }
    total = (size_t)n64;
    buf = (uint8_t *)malloc(total ? total : 1);
    if (!buf) {
        fclose(fp);
        return NULL;
    }
    done = 0;
    while (done < total) {
        size_t chunk = total - done;
        size_t got;
        if (chunk > (16u << 20))
            chunk = (16u << 20);
        got = fread(buf + done, 1, chunk, fp);
        if (got == 0) {
            free(buf);
            fclose(fp);
            return NULL;
        }
        done += got;
    }
    fclose(fp);
    *outlen = total;
    return buf;
}

int uha_cli_write_file(const char *path, const uint8_t *buf, size_t n)
{
    FILE *fp = uha_fs_fopen(path, "wb");
    size_t done = 0;

    if (!fp)
        return -1;
    while (done < n) {
        size_t chunk = n - done;
        size_t put;
        if (chunk > (16u << 20))
            chunk = (16u << 20);
        put = fwrite(buf + done, 1, chunk, fp);
        if (put != chunk) {
            fclose(fp);
            return -1;
        }
        done += put;
    }
    if (fclose(fp) != 0)
        return -1;
    return 0;
}

static int dos_timestamp_to_unix_seconds(uint16_t dos_date, uint16_t dos_time, int64_t *out_sec)
{
    unsigned sec, min, hour, day, mon, year;
    struct tm local = {0};
    time_t instant;

    if (dos_date == 0 && dos_time == 0)
        return 0;
    sec  = (unsigned)(dos_time & 0x1Fu) * 2u;
    min  = (unsigned)((dos_time >> 5) & 0x3Fu);
    hour = (unsigned)((dos_time >> 11) & 0x1Fu);
    day  = (unsigned)(dos_date & 0x1Fu);
    mon  = (unsigned)((dos_date >> 5) & 0x0Fu);
    year = (unsigned)((dos_date >> 9) & 0x7Fu) + 1980u;
    if (mon < 1u || mon > 12u || day < 1u || day > 31u ||
        hour > 23u || min > 59u || sec > 59u)
        return 0;
    local.tm_year = (int)year - 1900;
    local.tm_mon = (int)mon - 1;
    local.tm_mday = (int)day;
    local.tm_hour = (int)hour;
    local.tm_min = (int)min;
    local.tm_sec = (int)sec;
    local.tm_isdst = -1;
    instant = mktime(&local);
    if (instant == (time_t)-1)
        return 0;
    *out_sec = (int64_t)instant;
    return 1;
}

void uha_cli_restore_file_metadata(const char *path, uint16_t dos_date, uint16_t dos_time, uint8_t dos_attr)
{
    int64_t tsec = 0;

    if (dos_timestamp_to_unix_seconds(dos_date, dos_time, &tsec)) {
#ifdef _WIN32
        struct __utimbuf64 ut;
        ut.actime = (__time64_t)tsec;
        ut.modtime = (__time64_t)tsec;
        _utime64(path, &ut);
#else
        struct timespec ts[2];
        ts[0].tv_sec = (time_t)tsec;
        ts[0].tv_nsec = 0;
        ts[1].tv_sec = (time_t)tsec;
        ts[1].tv_nsec = 0;
        utimensat(AT_FDCWD, path, ts, 0);
#endif
    }
    if (dos_attr & 0x01u) {
#ifdef _WIN32
        _chmod(path, _S_IREAD);
#else
        struct stat st;
        if (stat(path, &st) == 0)
            chmod(path, st.st_mode & ~(mode_t)0222);
        else
            chmod(path, 0444);
#endif
    }
}

int uha_cli_create_directory_if_missing(const char *path)
{
    struct stat st;
    if (stat(path, &st) == 0)
        return S_ISDIR(st.st_mode) ? 0 : -1;
#if defined(_WIN32)
    return mkdir(path);
#else
    return mkdir(path, 0755);
#endif
}

const char *uha_cli_path_basename(const char *s)
{
    const char *p;
    if (!s || !s[0])
        return "file";
    p = s;
    while (*p) {
        if (*p == '/' || *p == '\\')
            s = p + 1;
        p++;
    }
    return s[0] ? s : "file";
}

/* Check for path traversal: reject absolute paths, Windows drive letters, and components navigating above root */
int uha_cli_is_safe_relative_path(const char *path)
{
    if (!path || !path[0])
        return 0;
    if (path[0] == '/' || path[0] == '\\')
        return 0;
    if (isalpha((unsigned char)path[0]) && path[1] == ':')
        return 0;

    int depth = 0;
    const char *p = path;
    while (*p) {
        while (*p == '/' || *p == '\\')
            p++;
        if (!*p)
            break;
        const char *start = p;
        while (*p && *p != '/' && *p != '\\')
            p++;
        size_t len = (size_t)(p - start);
        if (len == 1 && start[0] == '.') {
            continue;
        }
        if (len == 2 && start[0] == '.' && start[1] == '.') {
            depth--;
            if (depth < 0)
                return 0;
        } else {
            depth++;
        }
    }
    return 1;
}

/* Format path: optionally convert to unix relative path (/ slashes, lowercase) */
void uha_cli_format_display_path(char *dst, size_t dst_sz, const char *src, int unix_mode)
{
    if (!dst || dst_sz == 0)
        return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t i = 0;
    while (src[i] && i + 1 < dst_sz) {
        char c = src[i];
        if (unix_mode) {
            if (c == '\\')
                c = '/';
            c = (char)tolower((unsigned char)c);
        }
        dst[i] = c;
        i++;
    }
    dst[i] = '\0';
}

/* Sanitize path for filesystem extraction: convert DOS backslashes to forward slashes, optional lowercase */
void uha_cli_normalize_extract_path(char *dst, size_t dst_sz, const char *src, int unix_mode)
{
    if (!dst || dst_sz == 0)
        return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t i = 0;
    while (src[i] && i + 1 < dst_sz) {
        char c = src[i];
        if (c == '\\')
            c = '/';
        if (unix_mode)
            c = (char)tolower((unsigned char)c);
        dst[i] = c;
        i++;
    }
    dst[i] = '\0';
}

int uha_cli_create_directory_tree(const char *path)
{
    char tmp[1024];
    size_t i, n;

    if (!path || !path[0] || strcmp(path, ".") == 0)
        return 0;
    n = strlen(path);
    if (n >= sizeof(tmp))
        return -1;
    memcpy(tmp, path, n + 1);
    for (i = 1; i < n; i++) {
        if (tmp[i] == '/' || tmp[i] == '\\') {
            char sep = tmp[i];
            tmp[i] = 0;
            if (tmp[0] && uha_cli_create_directory_if_missing(tmp) != 0)
                return -1;
            tmp[i] = sep;
        }
    }
    return uha_cli_create_directory_if_missing(tmp);
}

int uha_cli_create_parent_directories(const char *path)
{
    char tmp[1024];
    char *slash1, *slash2, *slash;
    size_t n = strlen(path);

    if (n >= sizeof(tmp))
        return -1;
    memcpy(tmp, path, n + 1);
    slash1 = strrchr(tmp, '/');
    slash2 = strrchr(tmp, '\\');
    slash = slash1 > slash2 ? slash1 : slash2;
    if (!slash || slash == tmp)
        return 0;
    *slash = 0;
    if (!tmp[0] || strcmp(tmp, ".") == 0)
        return 0;
    return uha_cli_create_directory_tree(tmp);
}

void uha_cli_normalize_archive_name(const char *src, char *dst, size_t dst_sz, int is_sfx, int is_create)
{
    size_t len = strlen(src);
    if (len >= dst_sz) {
        strncpy(dst, src, dst_sz - 1);
        dst[dst_sz - 1] = '\0';
        return;
    }
    strcpy(dst, src);

    if (!is_create) {
        struct stat st;
        if (stat(src, &st) == 0)
            return;
    }

    const char *bn = uha_cli_path_basename(src);
    const char *ext = strrchr(bn, '.');
    if (!ext) {
        const char *add_ext = is_sfx ? ".exe" : ".uha";
        if (len + strlen(add_ext) < dst_sz)
            strcat(dst, add_ext);
    }
}
