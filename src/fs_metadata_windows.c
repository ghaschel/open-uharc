/* Windows filesystem backend. Native runtime coverage belongs in Windows CI. */
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <aclapi.h>
#include <winioctl.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "fs_metadata.h"

#ifndef SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE
#define SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE 0x2
#endif

#define SECURITY_NAME "win32.owner-group-dacl.v1"
#define SECURITY_SCOPE (OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION)
#define ATTRIBUTE_MASK (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED)

typedef struct { HANDLE *items; size_t count, capacity; } handle_list;
struct uha_fs_root {
    wchar_t *path;
    handle_list anchors;
    wchar_t **names;
    size_t name_count, name_capacity;
};

static void close_handles(handle_list *list)
{
    while (list->count) CloseHandle(list->items[--list->count]);
    free(list->items);
    memset(list, 0, sizeof(*list));
}

static int keep_handle(handle_list *list, HANDLE h)
{
    HANDLE *p;
    if (list->count == list->capacity) {
        size_t capacity = list->capacity ? list->capacity * 2u : 8u;
        p = (HANDLE *)realloc(list->items, capacity * sizeof(*p));
        if (!p) { CloseHandle(h); return -1; }
        list->items = p;
        list->capacity = capacity;
    }
    list->items[list->count++] = h;
    return 0;
}

static void win_problem(uha_meta_report *report, const char *path,
                        const char *field, DWORD error)
{
    char detail[96];
    snprintf(detail, sizeof(detail), "Windows error %lu", (unsigned long)error);
    uha_meta_problem(report, path, field, detail,
        error == ERROR_NOT_SUPPORTED || error == ERROR_INVALID_FUNCTION, 0);
}

static wchar_t *to_wide(const char *s)
{
    int n;
    wchar_t *out;
    if (!s || !(n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, NULL, 0)))
        return NULL;
    out = (wchar_t *)malloc((size_t)n * sizeof(*out));
    if (!out) return NULL;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, out, n)) {
        free(out); return NULL;
    }
    return out;
}

static char *to_utf8(const wchar_t *s, int length)
{
    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s, length,
                                NULL, 0, NULL, NULL);
    char *out;
    if (!n) return NULL;
    out = (char *)malloc((size_t)n + 1u);
    if (!out) return NULL;
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s, length,
                            out, n, NULL, NULL)) { free(out); return NULL; }
    out[n] = 0;
    return out;
}

/* Canonical absolute paths use the extended namespace only after lexical
 * normalization. This avoids MAX_PATH and never passes UTF-8 to an ANSI API. */
static wchar_t *full_path(const char *path)
{
    wchar_t *input = to_wide(path), *plain = NULL, *out = NULL;
    DWORD needed, got;
    size_t i, length;
    if (!input) return NULL;
    for (i = 0; input[i]; ++i) if (input[i] == L'/') input[i] = L'\\';
    if (!wcsncmp(input, L"\\\\.\\", 4) || !wcsncmp(input, L"\\??\\", 4)) goto done;
    /* Strip an explicit extended prefix so GetFullPathName normalizes dots. */
    if (!wcsncmp(input, L"\\\\?\\UNC\\", 8)) {
        memmove(input + 2, input + 8, (wcslen(input + 8) + 1u) * sizeof(*input));
        input[0] = input[1] = L'\\';
    } else if (!wcsncmp(input, L"\\\\?\\", 4)) {
        memmove(input, input + 4, (wcslen(input + 4) + 1u) * sizeof(*input));
    }
    needed = GetFullPathNameW(input, 0, NULL, NULL);
    if (!needed || needed > 32760u) goto done;
    plain = (wchar_t *)malloc(((size_t)needed + 1u) * sizeof(*plain));
    if (!plain) goto done;
    got = GetFullPathNameW(input, needed + 1u, plain, NULL);
    if (!got || got > needed) goto done;
    length = wcslen(plain);
    out = (wchar_t *)malloc((length + 9u) * sizeof(*out));
    if (!out) goto done;
    if (plain[0] == L'\\' && plain[1] == L'\\') {
        wcscpy(out, L"\\\\?\\UNC\\"); wcscpy(out + 8, plain + 2);
    } else if (length >= 3 && plain[1] == L':' && plain[2] == L'\\') {
        wcscpy(out, L"\\\\?\\"); wcscpy(out + 4, plain);
    } else { free(out); out = NULL; }
done:
    free(input); free(plain);
    return out;
}

char *uha_fs_absolute(const char *path)
{
    wchar_t *wide = full_path(path);
    char *result = NULL;
    size_t i;
    if (!wide) return NULL;
    if (!wcsncmp(wide, L"\\\\?\\UNC\\", 8)) {
        wide[6] = L'\\'; result = to_utf8(wide + 6, -1);
    } else result = to_utf8(wide + 4, -1);
    free(wide);
    if (result) for (i = 0; result[i]; ++i) if (result[i] == '\\') result[i] = '/';
    return result;
}

FILE *uha_fs_fopen(const char *path, const char *mode)
{
    wchar_t *p = full_path(path), *m = to_wide(mode);
    FILE *file = p && m ? _wfopen(p, m) : NULL;
    free(p); free(m);
    return file;
}

int uha_fs_remove(const char *path)
{
    wchar_t *wide = full_path(path);
    DWORD attributes = wide ? GetFileAttributesW(wide) : INVALID_FILE_ATTRIBUTES;
    int result = -1;
    if (attributes != INVALID_FILE_ATTRIBUTES)
        result = (attributes & FILE_ATTRIBUTE_DIRECTORY ? RemoveDirectoryW(wide) : DeleteFileW(wide)) ? 0 : -1;
    free(wide); return result;
}

uint8_t uha_windows_dos_attributes(const char *path)
{
    wchar_t *wide = full_path(path);
    DWORD attributes = wide ? GetFileAttributesW(wide) : INVALID_FILE_ATTRIBUTES;
    free(wide);
    return attributes == INVALID_FILE_ATTRIBUTES ? 0 : (uint8_t)(attributes & 0x37u);
}

int uha_windows_clear_archive_attribute(const char *path)
{
    wchar_t *wide = full_path(path);
    DWORD attributes = wide ? GetFileAttributesW(wide) : INVALID_FILE_ATTRIBUTES;
    int result = -1;
    if (attributes != INVALID_FILE_ATTRIBUTES) {
        attributes &= ~FILE_ATTRIBUTE_ARCHIVE;
        if (!attributes) attributes = FILE_ATTRIBUTE_NORMAL;
        if (SetFileAttributesW(wide, attributes)) result = 0;
    }
    free(wide); return result;
}

static HANDLE open_nofollow(const wchar_t *path, DWORD access, DWORD share)
{
    return CreateFileW(path, access, share, NULL, OPEN_EXISTING,
                      FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, NULL);
}

static int object_kind(HANDLE handle)
{
    FILE_ATTRIBUTE_TAG_INFO tag;
    if (!GetFileInformationByHandleEx(handle, FileAttributeTagInfo, &tag, sizeof(tag))) return 0;
    if (tag.FileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
        if (tag.ReparseTag == IO_REPARSE_TAG_SYMLINK) return UHA_META_SYMLINK;
        SetLastError(ERROR_NOT_SUPPORTED);
        return 0; /* Junctions and arbitrary filter tags are not followed. */
    }
    if (GetFileType(handle) != FILE_TYPE_DISK) { SetLastError(ERROR_NOT_SUPPORTED); return 0; }
    return tag.FileAttributes & FILE_ATTRIBUTE_DIRECTORY ? UHA_META_DIRECTORY : UHA_META_FILE;
}

int uha_fs_kind(const char *path)
{
    wchar_t *wide = full_path(path);
    HANDLE handle;
    int kind;
    if (!wide) return 0;
    handle = open_nofollow(wide, FILE_READ_ATTRIBUTES,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE);
    free(wide);
    if (handle == INVALID_HANDLE_VALUE) return 0;
    kind = object_kind(handle);
    CloseHandle(handle); return kind;
}

int uha_fs_enumerate(const char *path, int (*visit)(void *, const char *), void *context)
{
    wchar_t *wide = full_path(path), *pattern;
    HANDLE directory = INVALID_HANDLE_VALUE, search = INVALID_HANDLE_VALUE;
    WIN32_FIND_DATAW data;
    int result = -1;
    size_t length;
    if (!wide) return -1;
    directory = open_nofollow(wide, FILE_READ_ATTRIBUTES, FILE_SHARE_READ);
    if (directory == INVALID_HANDLE_VALUE || object_kind(directory) != UHA_META_DIRECTORY) goto done;
    length = wcslen(wide);
    pattern = (wchar_t *)realloc(wide, (length + 3u) * sizeof(*wide));
    if (!pattern) goto done;
    wide = pattern; wcscpy(wide + length, L"\\*");
    search = FindFirstFileW(wide, &data);
    if (search == INVALID_HANDLE_VALUE) {
        if (GetLastError() == ERROR_FILE_NOT_FOUND) result = 0;
        goto done;
    }
    do {
        char *name;
        if (!wcscmp(data.cFileName, L".") || !wcscmp(data.cFileName, L"..")) continue;
        name = to_utf8(data.cFileName, -1);
        if (!name) goto done;
        result = visit(context, name);
        free(name);
        if (result) goto done;
    } while (FindNextFileW(search, &data));
    result = GetLastError() == ERROR_NO_MORE_FILES ? 0 : -1;
done:
    if (search != INVALID_HANDLE_VALUE) FindClose(search);
    if (directory != INVALID_HANDLE_VALUE) CloseHandle(directory);
    free(wide); return result;
}

static uha_meta_time unix_time(LARGE_INTEGER value)
{
    uha_meta_time result;
    uint64_t ticks = (uint64_t)value.QuadPart;
    result.sec = (int64_t)(ticks / 10000000u) - INT64_C(11644473600);
    result.nsec = (uint32_t)(ticks % 10000000u) * 100u;
    return result;
}

static int windows_time(uha_meta_time value, FILETIME *out)
{
    uint64_t seconds, ticks;
    if (value.nsec >= 1000000000u || value.sec < -INT64_C(11644473600) ||
        value.sec > INT64_MAX - INT64_C(11644473600)) return -1;
    seconds = (uint64_t)(value.sec + INT64_C(11644473600));
    if (seconds > (UINT64_MAX - value.nsec / 100u) / 10000000u) return -1;
    ticks = seconds * 10000000u + value.nsec / 100u;
    /* SetFileTime reserves zero and all-ones as control values. */
    if (!ticks || ticks == UINT64_MAX) return -1;
    out->dwLowDateTime = (DWORD)ticks;
    out->dwHighDateTime = (DWORD)(ticks >> 32);
    return 0;
}

static int identity(HANDLE handle, uha_meta_record *record)
{
    BY_HANDLE_FILE_INFORMATION basic;
    FILE_ID_INFO id;
    if (!GetFileInformationByHandle(handle, &basic)) return -1;
    record->device = basic.dwVolumeSerialNumber;
    record->inode = ((uint64_t)basic.nFileIndexHigh << 32) | basic.nFileIndexLow;
    record->inode_high = 0;
    record->nlink = basic.nNumberOfLinks;
    record->file_size = ((uint64_t)basic.nFileSizeHigh << 32) | basic.nFileSizeLow;
    if (GetFileInformationByHandleEx(handle, FileIdInfo, &id, sizeof(id))) {
        record->device = id.VolumeSerialNumber;
        memcpy(&record->inode, id.FileId.Identifier, 8);
        memcpy(&record->inode_high, id.FileId.Identifier + 8, 8);
    }
    return 0;
}

static uint16_t read16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static uint32_t read32(const uint8_t *p) { return (uint32_t)read16(p) | ((uint32_t)read16(p + 2) << 16); }

static char *capture_link(HANDLE handle)
{
    uint8_t data[MAXIMUM_REPARSE_DATA_BUFFER_SIZE];
    DWORD got;
    uint16_t offset, length;
    uint32_t flags;
    char *target;
    if (!DeviceIoControl(handle, FSCTL_GET_REPARSE_POINT, NULL, 0,
                         data, sizeof(data), &got, NULL)) return NULL;
    if (got < 20u || read32(data) != IO_REPARSE_TAG_SYMLINK ||
        read16(data + 4) != got - 8u) return NULL;
    offset = read16(data + 8); length = read16(data + 10); flags = read32(data + 16);
    if ((offset | length) & 1u || !length || flags & ~1u ||
        (size_t)offset + length > got - 20u) return NULL;
    target = to_utf8((const wchar_t *)(const void *)(data + 20u + offset), length / 2);
    if (!target) return NULL;
    /* Canonical Win32 absolute targets use a DOS path, never an NT device path. */
    if (!(flags & 1u) && !strncmp(target, "\\??\\", 4)) {
        if (!strncmp(target + 4, "UNC\\", 4)) {
            memmove(target + 2, target + 8, strlen(target + 8) + 1u);
            target[0] = target[1] = '\\';
        } else memmove(target, target + 4, strlen(target + 4) + 1u);
    }
    return target;
}

static uint8_t *read_handle(HANDLE handle, uint64_t expected, size_t *size)
{
    uint8_t *data;
    size_t done = 0, total;
    LARGE_INTEGER current;
    if (expected > SIZE_MAX || !GetFileSizeEx(handle, &current) ||
        current.QuadPart < 0 || (uint64_t)current.QuadPart != expected) return NULL;
    total = (size_t)expected;
    data = (uint8_t *)malloc(total ? total : 1u);
    if (!data) return NULL;
    while (done < total) {
        DWORD got, amount = (DWORD)((total - done) > (16u << 20) ? (16u << 20) : total - done);
        if (!ReadFile(handle, data + done, amount, &got, NULL) || !got) { free(data); return NULL; }
        done += got;
    }
    if (!GetFileSizeEx(handle, &current) || (uint64_t)current.QuadPart != expected) { free(data); return NULL; }
    *size = total; return data;
}

/* Stream names exclude both colons from ":name:$DATA". */
static int valid_stream_name(const char *name)
{
    const unsigned char *p = (const unsigned char *)name;
    if (!p || !*p) return 0;
    for (; *p; ++p) if (*p < 32u || strchr(":\\/\"<>|?*", *p)) return 0;
    return 1;
}

static int capture_streams(const wchar_t *path, uha_meta_record *record, uha_meta_report *report,
                            int suppress_access)
{
    WIN32_FIND_STREAM_DATA info;
    HANDLE search = FindFirstStreamW(path, FindStreamInfoStandard, &info, 0);
    size_t total = 0;
    int result = 0;
    if (search == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        if (error == ERROR_HANDLE_EOF || error == ERROR_INVALID_PARAMETER || error == ERROR_NOT_SUPPORTED)
            return 0; /* Absent streams or a filesystem without stream support. */
        win_problem(report, record->path, "streams", error); return 0;
    }
    do {
        size_t n = wcslen(info.cStreamName), length, size;
        char *name;
        wchar_t *stream_path;
        HANDLE stream;
        uint8_t *data;
        if (!wcscmp(info.cStreamName, L"::$DATA")) continue;
        if (n < 8 || info.cStreamName[0] != L':' || wcscmp(info.cStreamName + n - 6, L":$DATA")) {
            uha_meta_problem(report, record->path, "stream", "unsupported stream type", 1, 0); continue;
        }
        name = to_utf8(info.cStreamName + 1, (int)(n - 7u));
        if (!name || !valid_stream_name(name)) { free(name); result = -1; break; }
        if (info.StreamSize.QuadPart < 0 ||
            (uint64_t)info.StreamSize.QuadPart > UHA_META_MAX_BYTES - total) {
            free(name); result = -1; break;
        }
        length = wcslen(path);
        stream_path = (wchar_t *)malloc((length + n + 1u) * sizeof(*stream_path));
        if (!stream_path) { free(name); result = -1; break; }
        wcscpy(stream_path, path); wcscpy(stream_path + length, info.cStreamName);
        stream = open_nofollow(stream_path, GENERIC_READ | (suppress_access ? FILE_WRITE_ATTRIBUTES : 0), FILE_SHARE_READ);
        free(stream_path);
        if (stream == INVALID_HANDLE_VALUE) {
            win_problem(report, record->path, "stream", GetLastError()); free(name); continue;
        }
        if (suppress_access) {
            FILETIME preserve = {0xFFFFFFFFu, 0xFFFFFFFFu};
            if (!SetFileTime(stream, NULL, &preserve, NULL)) {
                win_problem(report, record->path, "stream verification access time", GetLastError());
                CloseHandle(stream); free(name); continue;
            }
        }
        data = read_handle(stream, (uint64_t)info.StreamSize.QuadPart, &size);
        CloseHandle(stream);
        if (!data) { win_problem(report, record->path, "stream", GetLastError()); free(name); continue; }
        result = uha_meta_add_attribute(record, UHA_META_WINDOWS, UHA_META_STREAM, name, data, size);
        total += size; free(data); free(name);
        if (result) break;
    } while (FindNextStreamW(search, &info));
    if (!result && GetLastError() != ERROR_HANDLE_EOF)
        win_problem(report, record->path, "streams", GetLastError());
    FindClose(search); return result;
}

static int capture_native(const char *source, uha_meta_record *record, uha_meta_report *report,
                           int suppress_access)
{
    wchar_t *wide = full_path(source);
    HANDLE handle = INVALID_HANDLE_VALUE, security = INVALID_HANDLE_VALUE;
    FILE_BASIC_INFO basic;
    PSECURITY_DESCRIPTOR descriptor = NULL;
    DWORD error;
    int result = -1;
    if (!wide) return -1;
    handle = open_nofollow(wide, FILE_READ_ATTRIBUTES, FILE_SHARE_READ);
    if (handle == INVALID_HANDLE_VALUE) goto done;
    record->kind = (uint32_t)object_kind(handle);
    if (!record->kind) {
        uha_meta_problem(report, record->path, "entry type",
            "unsupported reparse point or non-disk object (junctions are not traversed)", 1, 0);
        goto done;
    }
    if (!GetFileInformationByHandleEx(handle, FileBasicInfo, &basic, sizeof(basic)) ||
        identity(handle, record)) goto done;
    record->platform = UHA_META_WINDOWS;
    record->windows_attributes = basic.FileAttributes;
    record->present |= UHA_META_WINATTR | UHA_META_ATIME | UHA_META_MTIME | UHA_META_BTIME;
    record->atime = unix_time(basic.LastAccessTime);
    record->mtime = unix_time(basic.LastWriteTime);
    record->btime = unix_time(basic.CreationTime);
    if (record->kind == UHA_META_SYMLINK) {
        record->link_target = capture_link(handle);
        if (!record->link_target) goto done;
        if (basic.FileAttributes & FILE_ATTRIBUTE_DIRECTORY) record->present |= UHA_META_LINK_DIRECTORY;
        record->file_size = 0;
    }
    security = open_nofollow(wide, READ_CONTROL,
                             FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE);
    if (security == INVALID_HANDLE_VALUE) win_problem(report, record->path, "owner/group/DACL", GetLastError());
    else {
        error = GetSecurityInfo(security, SE_FILE_OBJECT, SECURITY_SCOPE,
                                NULL, NULL, NULL, NULL, &descriptor);
        if (error) win_problem(report, record->path, "owner/group/DACL", error);
        else if (uha_meta_add_attribute(record, UHA_META_WINDOWS, UHA_META_SECURITY,
                    SECURITY_NAME, descriptor, GetSecurityDescriptorLength(descriptor))) goto done;
    }
    if (record->kind != UHA_META_SYMLINK && capture_streams(wide, record, report, suppress_access)) goto done;
    result = 0;
done:
    if (descriptor) LocalFree(descriptor);
    if (security != INVALID_HANDLE_VALUE) CloseHandle(security);
    if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
    free(wide); return result;
}

int uha_fs_capture(const char *source, uha_meta_record *record, uha_meta_report *report)
{
    return capture_native(source, record, report, 0);
}

uint8_t *uha_fs_read_source(const char *source, const uha_meta_record *record, size_t *size)
{
    wchar_t *wide = full_path(source);
    HANDLE handle;
    uha_meta_record current;
    FILE_BASIC_INFO before, after;
    uint8_t *data = NULL;
    if (!wide) return NULL;
    handle = open_nofollow(wide, GENERIC_READ, FILE_SHARE_READ);
    free(wide);
    if (handle == INVALID_HANDLE_VALUE) return NULL;
    memset(&current, 0, sizeof(current));
    if (object_kind(handle) == UHA_META_FILE && !identity(handle, &current) &&
        GetFileInformationByHandleEx(handle, FileBasicInfo, &before, sizeof(before)) &&
        current.device == record->device && current.inode == record->inode &&
        current.inode_high == record->inode_high && current.file_size == record->file_size &&
        (!(record->present & UHA_META_MTIME) ||
          (unix_time(before.LastWriteTime).sec == record->mtime.sec &&
           unix_time(before.LastWriteTime).nsec == record->mtime.nsec)))
        data = read_handle(handle, current.file_size, size);
    if (data && (!GetFileInformationByHandleEx(handle, FileBasicInfo, &after, sizeof(after)) ||
                 after.LastWriteTime.QuadPart != before.LastWriteTime.QuadPart)) {
        free(data); data = NULL;
    }
    CloseHandle(handle); return data;
}

static int component_safe(const char *name, size_t n)
{
    size_t i, base = 0;
    char upper[5];
    if (!n || name[n - 1] == ' ' || name[n - 1] == '.' ||
        (n == 1 && name[0] == '.') || (n == 2 && !memcmp(name, "..", 2))) return 0;
    for (i = 0; i < n; ++i) {
        unsigned char c = (unsigned char)name[i];
        if (c < 32u || strchr(":\\\"<>|?*", c)) return 0;
    }
    while (base < n && name[base] != '.') ++base;
    if (base <= 4) {
        for (i = 0; i < base; ++i) upper[i] = name[i] >= 'a' && name[i] <= 'z' ? name[i] - 32 : name[i];
        upper[base] = 0;
        if (!strcmp(upper, "CON") || !strcmp(upper, "PRN") || !strcmp(upper, "AUX") ||
            !strcmp(upper, "NUL") || (base == 4 && (!memcmp(upper, "COM", 3) || !memcmp(upper, "LPT", 3)) &&
            upper[3] >= '0' && upper[3] <= '9')) return 0;
    }
    /* Windows also treats superscript digits 1, 2, 3 as device suffixes. */
    if (base == 5 && (((name[0] == 'C' || name[0] == 'c') &&
         (name[1] == 'O' || name[1] == 'o') && (name[2] == 'M' || name[2] == 'm')) ||
         ((name[0] == 'L' || name[0] == 'l') && (name[1] == 'P' || name[1] == 'p') &&
         (name[2] == 'T' || name[2] == 't'))) &&
        (unsigned char)name[3] == 0xC2 && ((unsigned char)name[4] == 0xB9 ||
         (unsigned char)name[4] == 0xB2 || (unsigned char)name[4] == 0xB3)) return 0;
    return 1;
}

static int relative_safe(const char *path)
{
    const char *p = path, *start;
    if (!p || !*p || strlen(p) > UHA_META_MAX_PATH) return 0;
    while (*p) {
        start = p;
        while (*p && *p != '/') ++p;
        if (!component_safe(start, (size_t)(p - start))) return 0;
        if (*p && !*++p) return 0;
    }
    return 1;
}

static int guard_directory(wchar_t *path, int create, handle_list *guards)
{
    HANDLE handle = open_nofollow(path, FILE_READ_ATTRIBUTES, FILE_SHARE_READ);
    if (handle == INVALID_HANDLE_VALUE && create &&
        (GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND)) {
        if (!CreateDirectoryW(path, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return -1;
        handle = open_nofollow(path, FILE_READ_ATTRIBUTES, FILE_SHARE_READ);
    }
    if (handle == INVALID_HANDLE_VALUE) return -1;
    if (object_kind(handle) != UHA_META_DIRECTORY) { CloseHandle(handle); return -1; }
    return keep_handle(guards, handle);
}

static size_t volume_prefix(const wchar_t *path)
{
    const wchar_t *p;
    if (!wcsncmp(path, L"\\\\?\\UNC\\", 8)) {
        p = wcschr(path + 8, L'\\');
        if (!p) return 0;
        p = wcschr(p + 1, L'\\');
        return p ? (size_t)(p - path) + 1u : wcslen(path);
    }
    return wcslen(path) >= 7 && path[5] == L':' && path[6] == L'\\' ? 7u : 0u;
}

int uha_fs_root_open(const char *path, uha_fs_root **out)
{
    uha_fs_root *root = (uha_fs_root *)calloc(1, sizeof(*root));
    size_t i, begin, length;
    *out = NULL;
    if (!root) return -1;
    root->path = full_path(path);
    if (!root->path || !(begin = volume_prefix(root->path))) goto fail;
    length = wcslen(root->path);
    while (length > begin && root->path[length - 1] == L'\\') root->path[--length] = 0;
    for (i = begin; i <= length; ++i) {
        wchar_t saved;
        if (root->path[i] && root->path[i] != L'\\') continue;
        saved = root->path[i]; root->path[i] = 0;
        if (guard_directory(root->path, 1, &root->anchors)) { root->path[i] = saved; goto fail; }
        root->path[i] = saved;
    }
    *out = root; return 0;
fail:
    uha_fs_root_close(root); return -1;
}

void uha_fs_root_close(uha_fs_root *root)
{
    size_t i;
    if (!root) return;
    for (i = 0; i < root->name_count; ++i) free(root->names[i]);
    free(root->names);
    close_handles(&root->anchors); free(root->path); free(root);
}

/* Register every prefix during the CLI's preflight, including implicit
 * directories, so "Dir/a" and "dir/b" cannot alias on Windows. */
static int remember_name(uha_fs_root *root, const wchar_t *name)
{
    size_t low = 0, high = root->name_count, n;
    wchar_t *copy, **grown;
    while (low < high) {
        size_t middle = low + (high - low) / 2u;
        int order = CompareStringOrdinal(name, -1, root->names[middle], -1, TRUE);
        if (!order) return -1;
        if (order == CSTR_EQUAL) return wcscmp(name, root->names[middle]) ? -1 : 0;
        if (order == CSTR_LESS_THAN) high = middle;
        else low = middle + 1u;
    }
    if (root->name_count >= UHA_META_MAX_RECORDS * 64u) return -1;
    if (root->name_count == root->name_capacity) {
        size_t capacity = root->name_capacity ? root->name_capacity * 2u : 32u;
        grown = (wchar_t **)realloc(root->names, capacity * sizeof(*grown));
        if (!grown) return -1;
        root->names = grown; root->name_capacity = capacity;
    }
    n = wcslen(name) + 1u;
    copy = (wchar_t *)malloc(n * sizeof(*copy));
    if (!copy) return -1;
    memcpy(copy, name, n * sizeof(*copy));
    memmove(root->names + low + 1u, root->names + low,
             (root->name_count - low) * sizeof(*root->names));
    root->names[low] = copy; ++root->name_count;
    return 0;
}

static int remember_path(uha_fs_root *root, wchar_t *path)
{
    size_t i;
    for (i = 0;; ++i) {
        wchar_t saved;
        if (path[i] && path[i] != L'/') continue;
        saved = path[i]; path[i] = 0;
        if (remember_name(root, path)) { path[i] = saved; return -1; }
        path[i] = saved;
        if (!saved) return 0;
    }
}

static wchar_t *resolve(uha_fs_root *root, const char *relative, int create, handle_list *guards)
{
    wchar_t *tail, *path;
    size_t a, b, i;
    SetLastError(ERROR_INVALID_NAME);
    if (!root || !relative_safe(relative) || !(tail = to_wide(relative))) return NULL;
    if (remember_path(root, tail)) { free(tail); SetLastError(ERROR_INVALID_NAME); return NULL; }
    a = wcslen(root->path); b = wcslen(tail);
    if (a + b + 2u > 32767u) { free(tail); return NULL; }
    path = (wchar_t *)malloc((a + b + 2u) * sizeof(*path));
    if (!path) { free(tail); return NULL; }
    wcscpy(path, root->path); path[a] = L'\\'; wcscpy(path + a + 1u, tail); free(tail);
    for (i = a + 1u; path[i]; ++i) {
        if (path[i] != L'/' && path[i] != L'\\') continue;
        path[i] = 0;
        if (guard_directory(path, create, guards)) { free(path); return NULL; }
        path[i] = L'\\';
    }
    return path;
}

int uha_fs_exists(uha_fs_root *root, const char *relative)
{
    handle_list guards = {0};
    wchar_t *path = resolve(root, relative, 0, &guards);
    HANDLE handle;
    int result = -1;
    DWORD error;
    if (!path) {
        error = GetLastError();
        if (relative_safe(relative) && (error == ERROR_PATH_NOT_FOUND || error == ERROR_FILE_NOT_FOUND)) result = 0;
        goto done;
    }
    handle = open_nofollow(path, FILE_READ_ATTRIBUTES,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE);
    if (handle != INVALID_HANDLE_VALUE) {
        WIN32_FIND_DATAW found;
        HANDLE search = FindFirstFileW(path, &found);
        const wchar_t *leaf = wcsrchr(path, L'\\');
        /* An 8.3 alias must not target a different directory entry. */
        if (search != INVALID_HANDLE_VALUE) {
            result = leaf && !wcscmp(leaf + 1, found.cFileName) ? 1 : -1;
            FindClose(search);
        }
        CloseHandle(handle);
    }
    else { error = GetLastError(); if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) result = 0; }
done:
    free(path); close_handles(&guards); return result;
}

int uha_fs_mkdir(uha_fs_root *root, const char *relative)
{
    handle_list guards = {0};
    wchar_t *path = resolve(root, relative, 1, &guards);
    int result = path ? guard_directory(path, 1, &guards) : -1;
    free(path); close_handles(&guards); return result;
}

int uha_fs_mkdir_legacy(uha_fs_root *root, const char *relative)
{
    return uha_fs_mkdir(root, relative);
}

/* Prepare beside the destination, then publish the completed object by handle.
 * Failed writes, denied symlink creation and failed renames never delete the
 * old destination. Existing hardlinks retain their original inode and flags. */
static wchar_t *temporary_path(const wchar_t *path)
{
    static volatile LONG sequence;
    const wchar_t *leaf = wcsrchr(path, L'\\');
    wchar_t suffix[80], *temporary;
    size_t prefix, length;
    if (!leaf) return NULL;
    prefix = (size_t)(leaf - path) + 1u;
    swprintf(suffix, sizeof(suffix) / sizeof(*suffix), L".uha-tmp-%lu-%lu",
             (unsigned long)GetCurrentProcessId(), (unsigned long)InterlockedIncrement(&sequence));
    length = wcslen(suffix);
    temporary = (wchar_t *)malloc((prefix + length + 1u) * sizeof(*temporary));
    if (!temporary) return NULL;
    memcpy(temporary, path, prefix * sizeof(*temporary));
    wcscpy(temporary + prefix, suffix);
    return temporary;
}

static int publish(HANDLE handle, const wchar_t *path, int replace)
{
    FILE_RENAME_INFO *info;
    size_t name_size, total;
    int result;
    name_size = wcslen(path) * sizeof(*path);
    total = offsetof(FILE_RENAME_INFO, FileName) + name_size + sizeof(*path);
    if (total > MAXDWORD) return -1;
    info = (FILE_RENAME_INFO *)calloc(1, total);
    if (!info) return -1;
    info->ReplaceIfExists = replace ? TRUE : FALSE;
    info->FileNameLength = (DWORD)name_size;
    memcpy(info->FileName, path, name_size);
    result = SetFileInformationByHandle(handle, FileRenameInfo, info, (DWORD)total) ? 0 : -1;
    free(info); return result;
}

static void discard_temporary(HANDLE handle, const wchar_t *path)
{
    FILE_DISPOSITION_INFO disposition;
    DWORD saved = GetLastError();
    disposition.DeleteFile = TRUE;
    if (handle != INVALID_HANDLE_VALUE)
        SetFileInformationByHandle(handle, FileDispositionInfo, &disposition, sizeof(disposition));
    else if (path) {
        DWORD attributes = GetFileAttributesW(path);
        if (attributes != INVALID_FILE_ATTRIBUTES) {
            if (attributes & FILE_ATTRIBUTE_DIRECTORY) RemoveDirectoryW(path);
            else DeleteFileW(path);
        }
    }
    SetLastError(saved);
}

static int write_handle(HANDLE handle, const uint8_t *data, size_t size)
{
    size_t done = 0;
    while (done < size) {
        DWORD wrote, amount = (DWORD)((size - done) > (16u << 20) ? (16u << 20) : size - done);
        if (!WriteFile(handle, data + done, amount, &wrote, NULL) || !wrote) return -1;
        done += wrote;
    }
    return FlushFileBuffers(handle) ? 0 : -1;
}

int uha_fs_write(uha_fs_root *root, const char *relative, const uint8_t *data, size_t size, int replace)
{
    handle_list guards = {0};
    wchar_t *path = resolve(root, relative, 1, &guards);
    wchar_t *temporary = NULL;
    HANDLE handle = INVALID_HANDLE_VALUE;
    int result = -1, attempts;
    if (!path) goto done;
    for (attempts = 0; attempts < 128; ++attempts) {
        free(temporary); temporary = temporary_path(path);
        if (!temporary) goto done;
        handle = CreateFileW(temporary, GENERIC_WRITE | DELETE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (handle != INVALID_HANDLE_VALUE || GetLastError() != ERROR_FILE_EXISTS) break;
    }
    if (handle == INVALID_HANDLE_VALUE) goto done;
    result = write_handle(handle, data, size);
    if (!result) result = publish(handle, path, replace);
done:
    if (result && handle != INVALID_HANDLE_VALUE) discard_temporary(handle, temporary);
    if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
    free(temporary); free(path); close_handles(&guards); return result;
}

/* Link target validation is lexical and rooted at the link's parent. A link
 * never authorizes subsequent extraction through it. */
static int safe_link_target(const char *relative, const char *target)
{
    size_t depth = 0, n;
    const char *p, *start;
    if (!target || !*target || target[0] == '/' || target[0] == '\\') return 0;
    for (p = relative; *p; ++p) if (*p == '/') ++depth;
    p = target;
    while (*p) {
        start = p;
        while (*p && *p != '/' && *p != '\\') ++p;
        n = (size_t)(p - start);
        if (n == 2 && !memcmp(start, "..", 2)) { if (!depth) return 0; --depth; }
        else if (n == 1 && *start == '.') { /* no-op */ }
        else { if (!component_safe(start, n)) return 0; ++depth; }
        if (*p) ++p;
    }
    return 1;
}

int uha_fs_symlink(uha_fs_root *root, const char *relative, const char *target, int directory, int replace)
{
    handle_list guards = {0};
    wchar_t *path = NULL, *wide_target = NULL, *temporary = NULL;
    HANDLE handle = INVALID_HANDLE_VALUE;
    DWORD flags = directory ? SYMBOLIC_LINK_FLAG_DIRECTORY : 0;
    int result = -1, created = 0, attempts;
    size_t i;
    if (!relative_safe(relative) || !safe_link_target(relative, target)) goto done;
    path = resolve(root, relative, 1, &guards); wide_target = to_wide(target);
    if (!path || !wide_target) goto done;
    for (i = 0; wide_target[i]; ++i) if (wide_target[i] == L'/') wide_target[i] = L'\\';
    for (attempts = 0; attempts < 128; ++attempts) {
        free(temporary); temporary = temporary_path(path);
        if (!temporary) goto done;
        created = CreateSymbolicLinkW(temporary, wide_target, flags | SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE) != 0;
        if (!created && GetLastError() == ERROR_INVALID_PARAMETER)
            created = CreateSymbolicLinkW(temporary, wide_target, flags) != 0;
        if (created || (GetLastError() != ERROR_ALREADY_EXISTS && GetLastError() != ERROR_FILE_EXISTS)) break;
    }
    if (!created) goto done;
    handle = open_nofollow(temporary, DELETE | FILE_READ_ATTRIBUTES, FILE_SHARE_READ);
    if (handle != INVALID_HANDLE_VALUE && object_kind(handle) == UHA_META_SYMLINK) {
        char *observed = capture_link(handle), *expected = to_utf8(wide_target, -1);
        if (observed && expected && !strcmp(observed, expected)) result = publish(handle, path, replace);
        free(observed); free(expected);
    }
done:
    if (result && created) discard_temporary(handle, temporary);
    if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
    free(temporary); free(path); free(wide_target); close_handles(&guards); return result;
}

int uha_fs_hardlink(uha_fs_root *root, const char *relative, const char *target, int replace)
{
    handle_list guards = {0}, target_guards = {0};
    wchar_t *path = resolve(root, relative, 1, &guards);
    wchar_t *source = resolve(root, target, 0, &target_guards);
    wchar_t *temporary = NULL;
    HANDLE handle = INVALID_HANDLE_VALUE, link = INVALID_HANDLE_VALUE;
    uha_meta_record source_id, link_id;
    int result = -1, created = 0, attempts;
    if (!path || !source || !_wcsicmp(path, source)) goto done;
    handle = open_nofollow(source, FILE_READ_ATTRIBUTES, FILE_SHARE_READ);
    memset(&source_id, 0, sizeof(source_id)); memset(&link_id, 0, sizeof(link_id));
    if (handle == INVALID_HANDLE_VALUE || object_kind(handle) != UHA_META_FILE || identity(handle, &source_id)) goto done;
    for (attempts = 0; attempts < 128; ++attempts) {
        free(temporary); temporary = temporary_path(path);
        if (!temporary) goto done;
        created = CreateHardLinkW(temporary, source, NULL) != 0;
        if (created || (GetLastError() != ERROR_ALREADY_EXISTS && GetLastError() != ERROR_FILE_EXISTS)) break;
    }
    if (!created) goto done;
    CloseHandle(handle); handle = INVALID_HANDLE_VALUE;
    link = open_nofollow(temporary, DELETE | FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_DELETE);
    if (link != INVALID_HANDLE_VALUE && object_kind(link) == UHA_META_FILE && !identity(link, &link_id) &&
        source_id.device == link_id.device && source_id.inode == link_id.inode &&
        source_id.inode_high == link_id.inode_high) result = publish(link, path, replace);
done:
    if (result && created) discard_temporary(link, temporary);
    if (link != INVALID_HANDLE_VALUE) CloseHandle(link);
    if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
    free(temporary); free(path); free(source); close_handles(&guards); close_handles(&target_guards); return result;
}

/* Validate all offsets before calling Windows validators: those APIs receive
 * a pointer but not an allocation length. A self-relative SD header is 20 B. */
static int valid_sid_bytes(const uint8_t *data, size_t size)
{
    return size >= 8u && data[0] == SID_REVISION && data[1] <= SID_MAX_SUB_AUTHORITIES &&
           8u + (size_t)data[1] * 4u <= size;
}

static int valid_sid(const uint8_t *data, size_t size, uint32_t offset)
{
    if (!offset) return 1;
    if ((offset & 3u) || offset < 20u || offset > size || size - offset < 8u) return 0;
    return valid_sid_bytes(data + offset, size - offset);
}

static int valid_acl(const uint8_t *data, size_t size, uint32_t offset)
{
    size_t length, used = 8u, i, count;
    if (!offset) return 1;
    if ((offset & 3u) || offset < 20u || offset > size || size - offset < 8u) return 0;
    length = read16(data + offset + 2); count = read16(data + offset + 4);
    if (length < 8u || length > size - offset ||
        (data[offset] != ACL_REVISION && data[offset] != ACL_REVISION_DS)) return 0;
    for (i = 0; i < count; ++i) {
        size_t ace, sid = 8u;
        uint8_t type;
        const uint8_t *entry;
        if (used > length || length - used < 4u) return 0;
        entry = data + offset + used;
        ace = read16(entry + 2); type = entry[0];
        if (ace < 8u || (ace & 3u) || ace > length - used || type > 0x15u || type == 4u) return 0;
        if ((type >= 5u && type <= 8u) || type == 0x0Bu || type == 0x0Cu ||
             type == 0x0Fu || type == 0x10u) {
            uint32_t flags;
            if (ace < 12u) return 0;
            flags = read32(entry + 8);
            if (flags & ~3u) return 0;
            sid = 12u + ((flags & 1u) ? 16u : 0u) + ((flags & 2u) ? 16u : 0u);
        }
        if (sid > ace || !valid_sid_bytes(entry + sid, ace - sid)) return 0;
        used += ace;
    }
    return 1;
}

static int valid_descriptor(const uint8_t *data, size_t size)
{
    uint16_t control;
    if (!data || size < 20u || size > UHA_META_MAX_BYTES || data[0] != SECURITY_DESCRIPTOR_REVISION) return 0;
    control = read16(data + 2);
    if (!(control & SE_SELF_RELATIVE) || !valid_sid(data, size, read32(data + 4)) ||
        !valid_sid(data, size, read32(data + 8)) || !valid_acl(data, size, read32(data + 12)) ||
        !valid_acl(data, size, read32(data + 16))) return 0;
    if (!(control & SE_DACL_PRESENT) && read32(data + 16)) return 0;
    if (!(control & SE_SACL_PRESENT) && read32(data + 12)) return 0;
    return IsValidSecurityDescriptor((PSECURITY_DESCRIPTOR)(void *)data) != 0;
}

static int restore_security(HANDLE handle, const uha_meta_attribute *attribute,
                             const char *path, uha_meta_report *report)
{
    PSECURITY_DESCRIPTOR descriptor = (PSECURITY_DESCRIPTOR)(void *)attribute->data;
    PSECURITY_DESCRIPTOR current = NULL;
    PSID owner, group, current_owner = NULL, current_group = NULL;
    PACL dacl, current_dacl = NULL;
    BOOL present, defaulted;
    SECURITY_DESCRIPTOR_CONTROL control;
    DWORD revision, error, scope = 0;
    if (strcmp(attribute->name, SECURITY_NAME) || !valid_descriptor(attribute->data, attribute->size)) {
        uha_meta_problem(report, path, "security", "invalid or unsupported security descriptor", 0, 0); return -1;
    }
    if (!GetSecurityDescriptorOwner(descriptor, &owner, &defaulted) ||
        !GetSecurityDescriptorGroup(descriptor, &group, &defaulted) ||
        !GetSecurityDescriptorDacl(descriptor, &present, &dacl, &defaulted) ||
        !GetSecurityDescriptorControl(descriptor, &control, &revision)) {
        win_problem(report, path, "security", GetLastError()); return -1;
    }
    if (present) scope |= DACL_SECURITY_INFORMATION |
        (control & SE_DACL_PROTECTED ? PROTECTED_DACL_SECURITY_INFORMATION : UNPROTECTED_DACL_SECURITY_INFORMATION);
    error = GetSecurityInfo(handle, SE_FILE_OBJECT, SECURITY_SCOPE, &current_owner,
                            &current_group, &current_dacl, NULL, &current);
    if (error || (owner && (!current_owner || !EqualSid(owner, current_owner)))) scope |= OWNER_SECURITY_INFORMATION;
    if (error || (group && (!current_group || !EqualSid(group, current_group)))) scope |= GROUP_SECURITY_INFORMATION;
    if (!error && current && present) {
        SECURITY_DESCRIPTOR_CONTROL current_control;
        DWORD current_revision;
        int same_acl = (!dacl && !current_dacl) ||
            (dacl && current_dacl && dacl->AclSize == current_dacl->AclSize &&
             !memcmp(dacl, current_dacl, dacl->AclSize));
        if (same_acl && GetSecurityDescriptorControl(current, &current_control, &current_revision) &&
            (current_control & SE_DACL_PRESENT) && !((control ^ current_control) & SE_DACL_PROTECTED))
            scope &= ~(DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION | UNPROTECTED_DACL_SECURITY_INFORMATION);
    }
    if (current) LocalFree(current);
    if (!scope) return 0;
    error = SetSecurityInfo(handle, SE_FILE_OBJECT, scope, owner, group, dacl, NULL);
    if (error) { win_problem(report, path, "owner/group/DACL", error); return -1; }
    return 0;
}

static int restore_stream(const wchar_t *path, const uha_meta_attribute *attribute)
{
    wchar_t *name, *full;
    size_t a, b;
    HANDLE stream;
    int result;
    if (!valid_stream_name(attribute->name) || !(name = to_wide(attribute->name))) return -1;
    a = wcslen(path); b = wcslen(name);
    if (a + b + 8u > 32767u) { free(name); return -1; }
    full = (wchar_t *)malloc((a + b + 8u) * sizeof(*full));
    if (!full) { free(name); return -1; }
    wcscpy(full, path); full[a] = L':'; wcscpy(full + a + 1u, name); wcscpy(full + a + b + 1u, L":$DATA");
    free(name);
    stream = CreateFileW(full, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                          CREATE_ALWAYS, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, NULL);
    free(full);
    if (stream == INVALID_HANDLE_VALUE) return -1;
    result = write_handle(stream, attribute->data, attribute->size);
    CloseHandle(stream); return result;
}

int uha_fs_apply(uha_fs_root *root, const char *relative, const uha_meta_record *record, uha_meta_report *report)
{
    handle_list guards = {0};
    wchar_t *path = resolve(root, relative, 0, &guards);
    HANDLE handle = INVALID_HANDLE_VALUE;
    FILE_BASIC_INFO basic;
    FILETIME atime, mtime, btime, *ap = NULL, *mp = NULL, *bp = NULL;
    size_t i;
    int kind, result = 0;
    if (!path) { win_problem(report, relative, "path", GetLastError()); result = -1; goto done; }
    /* MAXIMUM_ALLOWED prevents SetSecurityInfo from propagating directory ACEs
     * into children already finalized by the common deepest-first traversal. */
    handle = open_nofollow(path, MAXIMUM_ALLOWED, FILE_SHARE_READ | FILE_SHARE_WRITE);
    if (handle == INVALID_HANDLE_VALUE) { win_problem(report, relative, "metadata", GetLastError()); result = -1; goto done; }
    kind = object_kind(handle);
    if (!kind || (kind != (int)record->kind && !(record->kind == UHA_META_HARDLINK && kind == UHA_META_FILE))) {
        uha_meta_problem(report, relative, "type", "object type changed before metadata restoration", 0, 0);
        result = -1; goto done;
    }
    if (record->present & (UHA_META_MODE | UHA_META_OWNER | UHA_META_FLAGS)) {
        uha_meta_problem(report, relative, "POSIX metadata", "POSIX mode, ownership and native flags are not representable by this backend", 1, 0);
    }
    for (i = 0; i < record->attribute_count; ++i) {
        const uha_meta_attribute *attribute = &record->attributes[i];
        if (attribute->platform != UHA_META_WINDOWS ||
            (attribute->kind != UHA_META_STREAM && attribute->kind != UHA_META_SECURITY)) {
            uha_meta_problem(report, relative, attribute->name, "unsupported native metadata namespace", 1, 0); continue;
        }
        if (attribute->kind == UHA_META_STREAM) {
            if (kind == UHA_META_SYMLINK) {
                uha_meta_problem(report, relative, "stream", "streams on symlinks are not supported", 1, 0); continue;
            }
            if (restore_stream(path, attribute)) { win_problem(report, relative, attribute->name, GetLastError()); result = -1; }
        }
    }
    if (record->present & UHA_META_WINATTR) {
        DWORD unsupported = record->windows_attributes & ~(ATTRIBUTE_MASK | FILE_ATTRIBUTE_DIRECTORY |
                                     FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_NORMAL);
        if (unsupported) uha_meta_problem(report, relative, "Windows attributes", "storage-specific attribute flags cannot be restored", 1, 0);
        memset(&basic, 0, sizeof(basic));
        basic.FileAttributes = record->windows_attributes & ATTRIBUTE_MASK;
        if (!basic.FileAttributes) basic.FileAttributes = FILE_ATTRIBUTE_NORMAL;
        if (!SetFileInformationByHandle(handle, FileBasicInfo, &basic, sizeof(basic))) {
            win_problem(report, relative, "Windows attributes", GetLastError()); result = -1;
        }
    }
    for (i = 0; i < record->attribute_count; ++i) {
        const uha_meta_attribute *attribute = &record->attributes[i];
        if (attribute->platform == UHA_META_WINDOWS && attribute->kind == UHA_META_SECURITY &&
            restore_security(handle, attribute, relative, report)) result = -1;
    }
#define SET_TIME(field, bit, destination, pointer) \
    if (record->present & bit) { \
        if (windows_time(record->field, &destination)) { \
            uha_meta_problem(report, relative, #field, "timestamp cannot be represented by SetFileTime", 1, 0); \
        } else { \
            pointer = &destination; \
            if (record->field.nsec % 100u) uha_meta_problem(report, relative, #field, "timestamp rounded to 100 ns", 0, 1); \
        } \
    }
    SET_TIME(atime, UHA_META_ATIME, atime, ap)
    SET_TIME(mtime, UHA_META_MTIME, mtime, mp)
    SET_TIME(btime, UHA_META_BTIME, btime, bp)
#undef SET_TIME
    if ((ap || mp || bp) && !SetFileTime(handle, bp, ap, mp)) {
        win_problem(report, relative, "timestamps", GetLastError()); result = -1;
    }
    /* Per-field permission/representation failures are recorded in report and
     * do not stop restoration of the rest of an otherwise valid tree. */
    if (report) ++report->restored;
    result = 0;
done:
    if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
    free(path); close_handles(&guards); return result;
}

static const uha_meta_attribute *find_attribute(const uha_meta_record *record,
                                               uint32_t kind, const char *name)
{
    size_t i;
    for (i = 0; i < record->attribute_count; ++i)
        if (record->attributes[i].platform == UHA_META_WINDOWS &&
            record->attributes[i].kind == kind && !strcmp(record->attributes[i].name, name))
            return &record->attributes[i];
    return NULL;
}

static int equal_security(const uha_meta_attribute *a, const uha_meta_attribute *b)
{
    uint16_t ac, bc;
    size_t i;
    if (!a || !b || !valid_descriptor(a->data, a->size) || !valid_descriptor(b->data, b->size)) return 0;
    ac = read16(a->data + 2); bc = read16(b->data + 2);
    if ((ac ^ bc) & (SE_DACL_PRESENT | SE_DACL_PROTECTED)) return 0;
    for (i = 4; i <= 8; i += 4) {
        uint32_t ao = read32(a->data + i), bo = read32(b->data + i);
        if (!ao || !bo) { if (ao != bo) return 0; }
        else if (!EqualSid((PSID)(void *)(a->data + ao), (PSID)(void *)(b->data + bo))) return 0;
    }
    if (ac & SE_DACL_PRESENT) {
        uint32_t ao = read32(a->data + 16), bo = read32(b->data + 16);
        if (!ao || !bo) { if (ao != bo) return 0; }
        else {
            size_t n = read16(a->data + ao + 2);
            if (n != read16(b->data + bo + 2) || memcmp(a->data + ao, b->data + bo, n)) return 0;
        }
    }
    return 1;
}

int uha_fs_verify(uha_fs_root *root, const char *relative, const uha_meta_record *record,
                   uha_meta_report *report)
{
    handle_list guards = {0};
    wchar_t *wide = resolve(root, relative, 0, &guards);
    char *path = NULL;
    uha_meta_record actual;
    size_t i;
    int result = -1;
    memset(&actual, 0, sizeof(actual));
    actual.path = (char *)malloc(strlen(relative) + 1u);
    if (!actual.path || !wide) goto done;
    strcpy(actual.path, relative);
    path = to_utf8(wide, -1);
    if (!path || capture_native(path, &actual, report, 1)) goto done;
    if (actual.kind != record->kind && !(record->kind == UHA_META_HARDLINK && actual.kind == UHA_META_FILE))
        uha_meta_problem(report, relative, "type", "object type differs after restoration", 0, 1);
    if ((record->present & UHA_META_WINATTR) &&
        ((record->windows_attributes ^ actual.windows_attributes) & ATTRIBUTE_MASK))
        uha_meta_problem(report, relative, "Windows attributes", "attributes differ after restoration", 0, 1);
#define VERIFY_TIME(field, bit) \
    if ((record->present & bit) && (record->field.sec != actual.field.sec || record->field.nsec != actual.field.nsec)) \
        uha_meta_problem(report, relative, #field, "timestamp differs after restoration", 0, 1);
    VERIFY_TIME(atime, UHA_META_ATIME)
    VERIFY_TIME(mtime, UHA_META_MTIME)
    VERIFY_TIME(btime, UHA_META_BTIME)
#undef VERIFY_TIME
    for (i = 0; i < record->attribute_count; ++i) {
        const uha_meta_attribute *expected = &record->attributes[i], *found;
        if (expected->platform != UHA_META_WINDOWS) continue;
        found = find_attribute(&actual, expected->kind, expected->name);
        if (expected->kind == UHA_META_SECURITY) {
            if (!equal_security(expected, found))
                uha_meta_problem(report, relative, "owner/group/DACL", "security descriptor differs after restoration", 0, 1);
        } else if (expected->kind == UHA_META_STREAM && (!found || expected->size != found->size ||
                    (expected->size && memcmp(expected->data, found->data, expected->size))))
            uha_meta_problem(report, relative, expected->name, "stream differs after restoration", 0, 1);
    }
    for (i = 0; i < actual.attribute_count; ++i) {
        const uha_meta_attribute *attribute = &actual.attributes[i];
        if (attribute->kind == UHA_META_STREAM && !find_attribute(record, UHA_META_STREAM, attribute->name))
            uha_meta_problem(report, relative, attribute->name, "extra named stream after restoration", 0, 1);
    }
    result = 0;
done:
    if (result) win_problem(report, relative, "metadata verification", GetLastError());
    uha_meta_record_free(&actual); free(path); free(wide); close_handles(&guards); return result;
}
#endif
