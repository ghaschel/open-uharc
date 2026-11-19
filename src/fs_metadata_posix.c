#if !defined(_WIN32)
#define _GNU_SOURCE 1
#define _DARWIN_C_SOURCE 1
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include "fs_metadata.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <sys/acl.h>
#include <sys/attr.h>
#include <sys/xattr.h>
#elif defined(__linux__)
#include <sys/ioctl.h>
#include <sys/xattr.h>
#include <linux/fs.h>
#endif

#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif

typedef struct {
    char *path;
    dev_t device;
    ino_t inode;
} rooted_entry;
struct uha_fs_root {
    int fd;
    unsigned long serial;
    rooted_entry *entries;
    size_t entry_count, entry_capacity;
};

/* Let the filesystem decide case/Unicode equivalence. A second spelling for an
 * already recorded object is rejected; explicitly created hardlinks register
 * their additional names through the allow_alias path. */
static int registered_collision(const uha_fs_root *root, const char *path, const struct stat *st)
{
    size_t i;
    for (i = 0; i < root->entry_count; i++)
        if (!strcmp(root->entries[i].path, path)) return 0;
    for (i = 0; i < root->entry_count; i++)
        if (root->entries[i].device == st->st_dev && root->entries[i].inode == st->st_ino) {
            errno = EEXIST; return -1;
        }
    return 0;
}

static int remember_entry(uha_fs_root *root, const char *path, const struct stat *st, int allow_alias)
{
    size_t i;
    rooted_entry *entry;
    if (!allow_alias && registered_collision(root, path, st) != 0) return -1;
    for (i = 0; i < root->entry_count; i++) {
        if (!strcmp(root->entries[i].path, path)) {
            root->entries[i].device = st->st_dev; root->entries[i].inode = st->st_ino; return 0;
        }
    }
    if (root->entry_count == root->entry_capacity) {
        size_t capacity = root->entry_capacity ? root->entry_capacity * 2 : 64;
        rooted_entry *grown;
        if (capacity > SIZE_MAX / sizeof(*grown)) { errno = ENOMEM; return -1; }
        grown = (rooted_entry *)realloc(root->entries, capacity * sizeof(*grown));
        if (!grown) return -1;
        root->entries = grown; root->entry_capacity = capacity;
    }
    entry = &root->entries[root->entry_count];
    entry->path = strdup(path);
    if (!entry->path) return -1;
    entry->device = st->st_dev; entry->inode = st->st_ino;
    root->entry_count++; return 0;
}

static int destination_collision(uha_fs_root *root, const char *relative, int parent, const char *leaf)
{
    struct stat st;
    if (fstatat(parent, leaf, &st, AT_SYMLINK_NOFOLLOW) != 0) return errno == ENOENT ? 0 : -1;
    return registered_collision(root, relative, &st);
}

static int remember_destination(uha_fs_root *root, const char *relative, int parent,
                                const char *leaf, int allow_alias)
{
    struct stat st;
    if (fstatat(parent, leaf, &st, AT_SYMLINK_NOFOLLOW) != 0) return -1;
    return remember_entry(root, relative, &st, allow_alias);
}

static uint32_t native_platform(void)
{
#if defined(__APPLE__)
    return UHA_META_MACOS;
#elif defined(__linux__)
    return UHA_META_LINUX;
#else
    return UHA_META_POSIX;
#endif
}

static int unsupported_errno(int e)
{
    return e == ENOTSUP || e == EOPNOTSUPP || e == ENOSYS || e == ENOTTY;
}

static void problem(uha_meta_report *report, const char *path,
                    const char *field, int error)
{
    uha_meta_problem(report, path, field, strerror(error), unsupported_errno(error), 0);
}

static void unsupported(uha_meta_report *report, const char *path,
                        const char *field, const char *detail)
{
    uha_meta_problem(report, path, field, detail, 1, 0);
}

static int stat_kind(mode_t mode)
{
    if (S_ISREG(mode)) return UHA_META_FILE;
    if (S_ISDIR(mode)) return UHA_META_DIRECTORY;
    if (S_ISLNK(mode)) return UHA_META_SYMLINK;
    return 0;
}

FILE *uha_fs_fopen(const char *path, const char *mode) { return fopen(path, mode); }
int uha_fs_remove(const char *path) { return remove(path); }

int uha_fs_kind(const char *path)
{
    struct stat st;
    return lstat(path, &st) == 0 ? stat_kind(st.st_mode) : 0;
}

int uha_fs_enumerate(const char *path, int (*visit)(void *, const char *), void *ctx)
{
    int fd, rc = 0, saved;
    DIR *dir;
    struct dirent *entry;
    if (!path || !visit) { errno = EINVAL; return -1; }
    fd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return -1;
    dir = fdopendir(fd);
    if (!dir) { saved = errno; close(fd); errno = saved; return -1; }
    for (;;) {
        errno = 0;
        entry = readdir(dir);
        if (!entry) { if (errno) rc = -1; break; }
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        rc = visit(ctx, entry->d_name);
        if (rc) break;
    }
    saved = errno;
    closedir(dir);
    errno = saved;
    return rc;
}

char *uha_fs_absolute(const char *path)
{
    char *cwd, *out;
    size_t a, b, capacity = 256;
    if (!path || !*path) { errno = EINVAL; return NULL; }
    if (path[0] == '/') return strdup(path);
    for (;;) {
        cwd = (char *)malloc(capacity);
        if (!cwd) return NULL;
        if (getcwd(cwd, capacity)) break;
        { int e = errno; free(cwd); if (e != ERANGE) { errno = e; return NULL; } }
        if (capacity > SIZE_MAX / 2) { errno = ENAMETOOLONG; return NULL; }
        capacity *= 2;
    }
    a = strlen(cwd); b = strlen(path);
    if (a > SIZE_MAX - b - 2) { free(cwd); errno = ENAMETOOLONG; return NULL; }
    out = (char *)malloc(a + b + 2);
    if (out) { memcpy(out, cwd, a); out[a] = '/'; memcpy(out + a + 1, path, b + 1); }
    free(cwd);
    /* Deliberately do not use realpath: the final object may be a symlink. */
    return out;
}

static int same_identity(const struct stat *a, const struct stat *b)
{
    return a->st_dev == b->st_dev && a->st_ino == b->st_ino &&
           (a->st_mode & S_IFMT) == (b->st_mode & S_IFMT);
}

static int open_source(const char *path, const struct stat *expected)
{
    int flags = O_RDONLY | O_NOFOLLOW | O_CLOEXEC, fd, saved;
    struct stat got;
    if (S_ISDIR(expected->st_mode)) flags |= O_DIRECTORY;
#if defined(__APPLE__)
    if (S_ISLNK(expected->st_mode)) flags = O_RDONLY | O_SYMLINK | O_CLOEXEC;
#elif defined(__linux__) && defined(O_PATH)
    if (S_ISLNK(expected->st_mode)) flags = O_PATH | O_NOFOLLOW | O_CLOEXEC;
#endif
    fd = open(path, flags);
    if (fd < 0) return -1;
    if (fstat(fd, &got) != 0) { saved = errno; close(fd); errno = saved; return -1; }
    if (!same_identity(expected, &got)) { close(fd); errno = EAGAIN; return -1; }
    return fd;
}

static char *read_link(const char *path)
{
    size_t capacity = 256;
    for (;;) {
        char *s = (char *)malloc(capacity + 1);
        ssize_t n;
        if (!s) return NULL;
        n = readlink(path, s, capacity);
        if (n < 0) { int e = errno; free(s); errno = e; return NULL; }
        if ((size_t)n < capacity) { s[n] = 0; return s; }
        free(s);
        if (capacity >= UHA_META_MAX_PATH) { errno = ENAMETOOLONG; return NULL; }
        capacity = capacity > UHA_META_MAX_PATH / 2 ? UHA_META_MAX_PATH : capacity * 2;
    }
}

#if defined(__APPLE__) || defined(__linux__)
static ssize_t list_attributes(int fd, const char *path, char *buf, size_t size)
{
#if defined(__APPLE__)
    return fd >= 0 ? flistxattr(fd, buf, size, 0) : listxattr(path, buf, size, XATTR_NOFOLLOW);
#else
    return fd >= 0 ? flistxattr(fd, buf, size) : llistxattr(path, buf, size);
#endif
}

static ssize_t get_attribute(int fd, const char *path, const char *name, void *buf, size_t size)
{
#if defined(__APPLE__)
    return fd >= 0 ? fgetxattr(fd, name, buf, size, 0, 0) :
                     getxattr(path, name, buf, size, 0, XATTR_NOFOLLOW);
#else
    return fd >= 0 ? fgetxattr(fd, name, buf, size) : lgetxattr(path, name, buf, size);
#endif
}

/* Null path is permitted only with a usable fd. Every allocation is bounded. */
static uint8_t *read_attribute(int fd, const char *path, const char *name, size_t *size)
{
    unsigned attempt;
    for (attempt = 0; attempt < 4; attempt++) {
        ssize_t n = get_attribute(fd, path, name, NULL, 0), got;
        uint8_t *data;
        if (n < 0) return NULL;
        if ((uint64_t)n > UHA_META_MAX_BYTES) { errno = EFBIG; return NULL; }
        data = (uint8_t *)malloc(n ? (size_t)n : 1);
        if (!data) return NULL;
        got = get_attribute(fd, path, name, data, (size_t)n);
        if (got >= 0 && got <= n) { *size = (size_t)got; return data; }
        { int e = errno; free(data); if (e != ERANGE) { errno = e; return NULL; } }
    }
    errno = EAGAIN; return NULL;
}

static int capture_attributes(int fd, const char *path, uha_meta_record *r, uha_meta_report *report)
{
    unsigned attempt;
    char *names = NULL;
    ssize_t count = -1;
    size_t off;
    for (attempt = 0; attempt < 4; attempt++) {
        ssize_t capacity = list_attributes(fd, path, NULL, 0);
        if (capacity < 0) { problem(report, r->path, "extended attributes", errno); return 0; }
        if ((uint64_t)capacity > UHA_META_MAX_BYTES) { errno = EFBIG; return -1; }
        names = (char *)malloc(capacity ? (size_t)capacity : 1);
        if (!names) return -1;
        count = list_attributes(fd, path, names, (size_t)capacity);
        if (count >= 0 && count <= capacity) break;
        { int e = errno; free(names); names = NULL;
          if (e != ERANGE) { problem(report, r->path, "extended attributes", e); return 0; } }
    }
    if (!names || count < 0) { problem(report, r->path, "extended attributes", EAGAIN); return 0; }
    for (off = 0; off < (size_t)count;) {
        const char *name = names + off;
        const char *end = (const char *)memchr(name, 0, (size_t)count - off);
        uint8_t *value;
        size_t size;
        if (!end || end == name) { free(names); errno = EIO; return -1; }
        off = (size_t)(end - names) + 1;
#if defined(__APPLE__)
        if (!strcmp(name, "com.apple.decmpfs")) {
            unsupported(report, r->path, name, "filesystem compression representation is not replayed");
            continue;
        }
#endif
        value = read_attribute(fd, path, name, &size);
        if (!value) { problem(report, r->path, name, errno); continue; }
        if (uha_meta_add_attribute(r, native_platform(), UHA_META_XATTR, name, value, size) != 0) {
            free(value); free(names); return -1;
        }
        free(value);
    }
    free(names);
    return 0;
}
#endif

int uha_fs_capture(const char *source, uha_meta_record *r, uha_meta_report *report)
{
    struct stat st, after;
    int fd = -1, kind, saved, rc = -1;
    char *path;
    uint32_t member_index;
    if (!source || !r) { errno = EINVAL; return -1; }
    if (lstat(source, &st) != 0) return -1;
    kind = stat_kind(st.st_mode);
    if (!kind) { errno = ENOTSUP; return -1; }
    path = r->path; member_index = r->member_index;
    memset(r, 0, sizeof(*r)); r->path = path; r->member_index = member_index;
    r->kind = (uint32_t)kind; r->platform = native_platform();
    r->mode = (uint32_t)(st.st_mode & 07777); r->uid = (uint32_t)st.st_uid; r->gid = (uint32_t)st.st_gid;
    r->device = (uint64_t)st.st_dev; r->inode = (uint64_t)st.st_ino; r->nlink = (uint64_t)st.st_nlink;
    r->file_size = S_ISREG(st.st_mode) && st.st_size > 0 ? (uint64_t)st.st_size : 0;
    r->present = UHA_META_MODE | UHA_META_OWNER | UHA_META_ATIME | UHA_META_MTIME;
#if defined(__APPLE__)
    r->atime.sec = st.st_atimespec.tv_sec; r->atime.nsec = (uint32_t)st.st_atimespec.tv_nsec;
    r->mtime.sec = st.st_mtimespec.tv_sec; r->mtime.nsec = (uint32_t)st.st_mtimespec.tv_nsec;
    r->btime.sec = st.st_birthtimespec.tv_sec; r->btime.nsec = (uint32_t)st.st_birthtimespec.tv_nsec;
    r->native_flags = st.st_flags; r->present |= UHA_META_BTIME | UHA_META_FLAGS;
#else
    r->atime.sec = st.st_atim.tv_sec; r->atime.nsec = (uint32_t)st.st_atim.tv_nsec;
    r->mtime.sec = st.st_mtim.tv_sec; r->mtime.nsec = (uint32_t)st.st_mtim.tv_nsec;
#endif
    if (kind == UHA_META_SYMLINK) {
        struct stat target;
        if (!(r->link_target = read_link(source))) goto done;
        /* Type hint for Windows restoration only; traversal still uses lstat
         * and never archives a symbolic link's target contents. */
        if (stat(source, &target) == 0 && S_ISDIR(target.st_mode)) r->present |= UHA_META_LINK_DIRECTORY;
    }
    fd = open_source(source, &st);
    if (fd < 0) goto done;
#if defined(__APPLE__)
    if (capture_attributes(fd, source, r, report) != 0) goto done;
    if (kind != UHA_META_SYMLINK) {
        acl_t acl = acl_get_fd_np(fd, ACL_TYPE_EXTENDED);
        if (!acl) {
            if (errno == ENOENT) acl = acl_init(0);
            else problem(report, r->path, "ACL", errno);
        }
        if (acl) {
            ssize_t length = 0;
            char *text = acl_to_text(acl, &length);
            if (!text) problem(report, r->path, "ACL", errno);
            else if (length < 0 || (uint64_t)length > UHA_META_MAX_BYTES ||
                     uha_meta_add_attribute(r, UHA_META_MACOS, UHA_META_ACL,
                                            "darwin.acl.text", text, (size_t)length) != 0) {
                acl_free(text); acl_free(acl); goto done;
            }
            if (text) acl_free(text);
            acl_free(acl);
        }
    }
#elif defined(__linux__)
    if (capture_attributes(kind == UHA_META_SYMLINK ? -1 : fd, source, r, report) != 0) goto done;
    if (kind != UHA_META_SYMLINK) {
        int flags;
        if (ioctl(fd, FS_IOC_GETFLAGS, &flags) == 0) {
            r->native_flags = (uint32_t)flags; r->present |= UHA_META_FLAGS;
        } else if (!unsupported_errno(errno) && errno != EINVAL) problem(report, r->path, "flags", errno);
    }
#if defined(STATX_BTIME) && defined(AT_EMPTY_PATH)
    { struct statx sx;
      if (statx(fd, "", AT_EMPTY_PATH | AT_SYMLINK_NOFOLLOW, STATX_BTIME, &sx) == 0 &&
          (sx.stx_mask & STATX_BTIME)) {
          r->btime.sec = sx.stx_btime.tv_sec; r->btime.nsec = sx.stx_btime.tv_nsec;
          r->present |= UHA_META_BTIME;
      } }
#endif
#else
    unsupported(report, r->path, "extended attributes", "platform backend unavailable");
#endif
    if (lstat(source, &after) != 0) goto done;
    if (!same_identity(&st, &after) || st.st_size != after.st_size || st.st_mode != after.st_mode) {
        errno = EAGAIN; goto done;
    }
    rc = 0;
done:
    saved = errno;
    if (fd >= 0) close(fd);
    errno = saved;
    return rc;
}

uint8_t *uha_fs_read_source(const char *source, const uha_meta_record *r, size_t *size)
{
    struct stat st, end;
    uint8_t *data = NULL;
    size_t done = 0, total;
    int fd, saved;
    if (!source || !r || !size || r->kind != UHA_META_FILE || r->file_size > SIZE_MAX) {
        errno = EINVAL; return NULL;
    }
    fd = open(source, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return NULL;
    if (fstat(fd, &st) != 0) goto fail;
    if (!S_ISREG(st.st_mode) || (uint64_t)st.st_dev != r->device ||
        (uint64_t)st.st_ino != r->inode || st.st_size < 0 || (uint64_t)st.st_size != r->file_size) {
        errno = EAGAIN; goto fail;
    }
#if defined(__APPLE__)
    if ((r->present & UHA_META_MTIME) &&
        (st.st_mtimespec.tv_sec != r->mtime.sec || (uint32_t)st.st_mtimespec.tv_nsec != r->mtime.nsec)) {
#else
    if ((r->present & UHA_META_MTIME) &&
        (st.st_mtim.tv_sec != r->mtime.sec || (uint32_t)st.st_mtim.tv_nsec != r->mtime.nsec)) {
#endif
        errno = EAGAIN; goto fail;
    }
    total = (size_t)r->file_size;
    data = (uint8_t *)malloc(total ? total : 1);
    if (!data) goto fail;
    while (done < total) {
        size_t chunk = total - done;
        ssize_t got;
        if (chunk > 16u * 1024u * 1024u) chunk = 16u * 1024u * 1024u;
        got = read(fd, data + done, chunk);
        if (got < 0 && errno == EINTR) continue;
        if (got <= 0) { if (!got) errno = EIO; goto fail; }
        done += (size_t)got;
    }
    if (fstat(fd, &end) != 0) goto fail;
#if defined(__APPLE__)
    if (end.st_size != st.st_size || end.st_mtimespec.tv_sec != st.st_mtimespec.tv_sec ||
        end.st_mtimespec.tv_nsec != st.st_mtimespec.tv_nsec ||
        end.st_ctimespec.tv_sec != st.st_ctimespec.tv_sec || end.st_ctimespec.tv_nsec != st.st_ctimespec.tv_nsec) {
#else
    if (end.st_size != st.st_size || end.st_mtim.tv_sec != st.st_mtim.tv_sec ||
        end.st_mtim.tv_nsec != st.st_mtim.tv_nsec ||
        end.st_ctim.tv_sec != st.st_ctim.tv_sec || end.st_ctim.tv_nsec != st.st_ctim.tv_nsec) {
#endif
        errno = EAGAIN; goto fail;
    }
    if (close(fd) != 0) { free(data); return NULL; }
    *size = total; return data;
fail:
    saved = errno; free(data); close(fd); errno = saved; return NULL;
}

int uha_fs_root_open(const char *path, uha_fs_root **out)
{
    int fd, created = 0, saved;
    uha_fs_root *root;
    char *clean;
    size_t length;
    if (!path || !*path || !out) { errno = EINVAL; return -1; }
    *out = NULL;
    clean = strdup(path);
    if (!clean) return -1;
    length = strlen(clean);
    while (length > 1 && clean[length - 1] == '/') clean[--length] = 0;
    fd = open(clean, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0 && errno == ENOENT) {
        if (mkdir(clean, 0700) == 0) created = 1;
        else if (errno != EEXIST) { saved = errno; free(clean); errno = saved; return -1; }
        fd = open(clean, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    }
    saved = errno; free(clean); errno = saved;
    if (fd < 0) return -1;
    if (created && fchmod(fd, 0700) != 0) { saved = errno; close(fd); errno = saved; return -1; }
    root = (uha_fs_root *)calloc(1, sizeof(*root));
    if (!root) { close(fd); return -1; }
    root->fd = fd; *out = root; return 0;
}

void uha_fs_root_close(uha_fs_root *root)
{
    if (root) {
        size_t i;
        for (i = 0; i < root->entry_count; i++) free(root->entries[i].path);
        free(root->entries); close(root->fd); free(root);
    }
}

/* Every archive-controlled component is resolved against a directory fd.
 * Absolute paths and dot components are rejected even if lexically in-bounds. */
static int parent_for(uha_fs_root *root, const char *relative, int create, int *parent, char **leaf)
{
    char *copy, *part, *slash;
    int fd, next, saved;
    if (!root || !relative || !*relative || *relative == '/' || strlen(relative) > UHA_META_MAX_PATH) {
        errno = EINVAL; return -1;
    }
    copy = strdup(relative);
    if (!copy) return -1;
    fd = dup(root->fd);
    if (fd < 0) { free(copy); return -1; }
    part = copy;
    for (;;) {
        slash = strchr(part, '/');
        if (slash) *slash = 0;
        if (!*part || !strcmp(part, ".") || !strcmp(part, "..")) { errno = EINVAL; goto fail; }
        if (!slash) {
            *leaf = strdup(part);
            if (!*leaf) goto fail;
            *parent = fd; free(copy); return 0;
        }
        next = openat(fd, part, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        if (next < 0 && errno == ENOENT && create) {
            int made = mkdirat(fd, part, create == 2 ? 0755 : 0700) == 0;
            if (!made && errno != EEXIST) goto fail;
            next = openat(fd, part, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
            if (next >= 0 && made && create != 2 && fchmod(next, 0700) != 0) {
                saved = errno; close(next); errno = saved; goto fail;
            }
        }
        if (next < 0) goto fail;
        {
            struct stat st;
            size_t prefix_length = (size_t)(slash - copy);
            char *prefix = (char *)malloc(prefix_length + 1);
            int recorded;
            if (!prefix) { close(next); goto fail; }
            memcpy(prefix, relative, prefix_length); prefix[prefix_length] = 0;
            recorded = fstat(next, &st) == 0 ? remember_entry(root, prefix, &st, 0) : -1;
            saved = errno; free(prefix);
            if (recorded != 0) { close(next); errno = saved; goto fail; }
        }
        close(fd); fd = next; part = slash + 1;
    }
fail:
    saved = errno; close(fd); free(copy); errno = saved; return -1;
}

int uha_fs_exists(uha_fs_root *root, const char *relative)
{
    int parent, rc, saved;
    char *leaf;
    struct stat st;
    if (relative && !strcmp(relative, ".")) return root ? 1 : -1;
    if (parent_for(root, relative, 0, &parent, &leaf) != 0) return errno == ENOENT ? 0 : -1;
    rc = fstatat(parent, leaf, &st, AT_SYMLINK_NOFOLLOW);
    if (rc == 0 && registered_collision(root, relative, &st) != 0) rc = -1;
    saved = errno; close(parent); free(leaf); errno = saved;
    return rc == 0 ? 1 : (saved == ENOENT ? 0 : -1);
}

static int mkdir_rooted(uha_fs_root *root, const char *relative, int legacy)
{
    int parent, fd = -1, made, rc = -1, saved;
    char *leaf;
    if (relative && !strcmp(relative, ".")) return root ? 0 : -1;
    if (parent_for(root, relative, legacy ? 2 : 1, &parent, &leaf) != 0) return -1;
    if (destination_collision(root, relative, parent, leaf) != 0) goto done;
    made = mkdirat(parent, leaf, legacy ? 0755 : 0700) == 0;
    if (!made && errno != EEXIST) goto done;
    fd = openat(parent, leaf, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) goto done;
    if (made && !legacy && fchmod(fd, 0700) != 0) goto done;
    if (remember_destination(root, relative, parent, leaf, 0) != 0) goto done;
    rc = 0;
done:
    saved = errno; if (fd >= 0) close(fd); close(parent); free(leaf); errno = saved; return rc;
}

int uha_fs_mkdir(uha_fs_root *root, const char *relative)
{
    return mkdir_rooted(root, relative, 0);
}

int uha_fs_mkdir_legacy(uha_fs_root *root, const char *relative)
{
    return mkdir_rooted(root, relative, 1);
}

static void temporary_name(uha_fs_root *root, char name[96])
{
    snprintf(name, 96, ".uha-%ld-%lu", (long)getpid(), ++root->serial);
}

static int publish(int parent, const char *temporary, const char *leaf, int replace)
{
    if (replace) return renameat(parent, temporary, parent, leaf);
    /* linkat with flags=0 links a symlink inode itself, never its target. */
    if (linkat(parent, temporary, parent, leaf, 0) != 0) return -1;
    if (unlinkat(parent, temporary, 0) != 0) return -1;
    return 0;
}

int uha_fs_write(uha_fs_root *root, const char *relative, const uint8_t *data, size_t size, int replace)
{
    int parent, fd = -1, rc = -1, saved, attempt;
    char *leaf, temporary[96] = {0};
    size_t done = 0;
    if (size && !data) { errno = EINVAL; return -1; }
    if (parent_for(root, relative, 1, &parent, &leaf) != 0) return -1;
    if (destination_collision(root, relative, parent, leaf) != 0) goto done;
    for (attempt = 0; attempt < 128; attempt++) {
        temporary_name(root, temporary);
        fd = openat(parent, temporary, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
        if (fd >= 0 || errno != EEXIST) break;
    }
    if (fd < 0) { temporary[0] = 0; goto done; }
    while (done < size) {
        size_t chunk = size - done;
        ssize_t n;
        if (chunk > 16u * 1024u * 1024u) chunk = 16u * 1024u * 1024u;
        n = write(fd, data + done, chunk);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) { if (!n) errno = EIO; goto done; }
        done += (size_t)n;
    }
    if (close(fd) != 0) { fd = -1; goto done; }
    fd = -1;
    if (publish(parent, temporary, leaf, replace) != 0) goto done;
    temporary[0] = 0; rc = remember_destination(root, relative, parent, leaf, 0);
done:
    saved = errno;
    if (fd >= 0) close(fd);
    if (temporary[0]) unlinkat(parent, temporary, 0);
    close(parent); free(leaf); errno = saved; return rc;
}

int uha_fs_symlink(uha_fs_root *root, const char *relative, const char *target, int directory, int replace)
{
    int parent, rc = -1, saved, attempt;
    char *leaf, temporary[96] = {0};
    (void)directory;
    if (!target || !*target || strlen(target) > UHA_META_MAX_PATH) { errno = EINVAL; return -1; }
    if (parent_for(root, relative, 1, &parent, &leaf) != 0) return -1;
    if (destination_collision(root, relative, parent, leaf) != 0) goto done;
    for (attempt = 0; attempt < 128; attempt++) {
        temporary_name(root, temporary);
        if (symlinkat(target, parent, temporary) == 0) break;
        if (errno != EEXIST) { temporary[0] = 0; goto done; }
    }
    if (attempt == 128) { temporary[0] = 0; goto done; }
    if (publish(parent, temporary, leaf, replace) != 0) goto done;
    temporary[0] = 0; rc = remember_destination(root, relative, parent, leaf, 0);
done:
    saved = errno;
    if (temporary[0]) unlinkat(parent, temporary, 0);
    close(parent); free(leaf); errno = saved; return rc;
}

int uha_fs_hardlink(uha_fs_root *root, const char *relative, const char *target, int replace)
{
    int parent = -1, source = -1, rc = -1, saved, attempt;
    char *leaf = NULL, *source_leaf = NULL, temporary[96] = {0};
    struct stat before, after;
    if (parent_for(root, target, 0, &source, &source_leaf) != 0) return -1;
    if (fstatat(source, source_leaf, &before, AT_SYMLINK_NOFOLLOW) != 0) goto done;
    if (!S_ISREG(before.st_mode)) { errno = EINVAL; goto done; }
    if (parent_for(root, relative, 1, &parent, &leaf) != 0) goto done;
    if (destination_collision(root, relative, parent, leaf) != 0) goto done;
    for (attempt = 0; attempt < 128; attempt++) {
        temporary_name(root, temporary);
        if (linkat(source, source_leaf, parent, temporary, 0) == 0) break;
        if (errno != EEXIST) { temporary[0] = 0; goto done; }
    }
    if (attempt == 128) { temporary[0] = 0; goto done; }
    if (fstatat(parent, temporary, &after, AT_SYMLINK_NOFOLLOW) != 0) goto done;
    if (!same_identity(&before, &after) || !S_ISREG(after.st_mode)) { errno = EAGAIN; goto done; }
    if (publish(parent, temporary, leaf, replace) != 0) goto done;
    temporary[0] = 0; rc = remember_destination(root, relative, parent, leaf, 1);
done:
    saved = errno;
    if (parent >= 0) { if (temporary[0]) unlinkat(parent, temporary, 0); close(parent); }
    close(source); free(leaf); free(source_leaf); errno = saved; return rc;
}

#if defined(__linux__)
/* Linux has no fd xattr operations for O_PATH symlink descriptors. A procfs
 * parent reference anchors the traversal to our already-open directory. */
static char *linux_link_path(int parent, const char *leaf)
{
    size_t length = strlen(leaf) + 64;
    char *path = (char *)malloc(length);
    if (path) snprintf(path, length, "/proc/self/fd/%d/%s", parent, leaf);
    return path;
}
#endif

static void apply_attributes(int fd, int parent, const char *leaf, const char *relative,
                             const uha_meta_record *r, uha_meta_report *report, int acl_phase)
{
    size_t i;
#if defined(__linux__)
    char *link_path = fd < 0 ? linux_link_path(parent, leaf) : NULL;
#else
    (void)parent; (void)leaf;
#endif
    for (i = 0; i < r->attribute_count; i++) {
        const uha_meta_attribute *a = &r->attributes[i];
        int is_acl = a->kind == UHA_META_ACL ||
                     (a->platform == UHA_META_LINUX && a->kind == UHA_META_XATTR &&
                      (!strcmp(a->name, "system.posix_acl_access") || !strcmp(a->name, "system.posix_acl_default")));
        if (!!is_acl != !!acl_phase) continue;
        if (a->platform != native_platform() && a->platform != UHA_META_POSIX) {
            unsupported(report, relative, a->name, "attribute belongs to another operating system");
            continue;
        }
#if defined(__APPLE__)
        if (a->kind == UHA_META_ACL && !strcmp(a->name, "darwin.acl.text")) {
            char *text;
            acl_t acl;
            if (r->kind == UHA_META_SYMLINK) { unsupported(report, relative, "ACL", "symlink ACLs are unsupported"); continue; }
            if (a->size > UHA_META_MAX_BYTES || memchr(a->data, 0, a->size)) {
                problem(report, relative, "ACL", EINVAL); continue;
            }
            text = (char *)malloc(a->size + 1);
            if (!text) { problem(report, relative, "ACL", ENOMEM); continue; }
            memcpy(text, a->data, a->size); text[a->size] = 0;
            acl = acl_from_text(text); free(text);
            if (!acl) { problem(report, relative, "ACL", errno); continue; }
            if (acl_valid(acl) != 0 || acl_set_fd_np(fd, acl, ACL_TYPE_EXTENDED) != 0)
                problem(report, relative, "ACL", errno);
            acl_free(acl); continue;
        }
#endif
#if defined(__APPLE__) || defined(__linux__)
        if (a->kind == UHA_META_XATTR) {
            int rc;
            uint8_t *got;
            size_t size;
#if defined(__APPLE__)
            if (!strcmp(a->name, "com.apple.decmpfs")) {
                unsupported(report, relative, a->name, "filesystem compression representation is not replayed"); continue;
            }
            rc = fsetxattr(fd, a->name, a->data, a->size, 0, 0);
#else
            if (fd < 0 && !link_path) { problem(report, relative, a->name, ENOMEM); continue; }
            rc = fd >= 0 ? fsetxattr(fd, a->name, a->data, a->size, 0) :
                           lsetxattr(link_path, a->name, a->data, a->size, 0);
#endif
            if (rc != 0) { problem(report, relative, a->name, errno); continue; }
#if defined(__APPLE__)
            got = read_attribute(fd, NULL, a->name, &size);
#else
            got = read_attribute(fd, link_path, a->name, &size);
#endif
            if (!got) { problem(report, relative, a->name, errno); continue; }
            if (size != a->size || (size && memcmp(got, a->data, size)))
                uha_meta_problem(report, relative, a->name, "operating system changed the restored attribute", 0, 1);
            free(got); continue;
        }
#endif
        unsupported(report, relative, a->name, "attribute type is unsupported by this backend");
    }
#if defined(__linux__)
    free(link_path);
#endif
    /* Added attributes are counted by the completed-tree verifier. Checking
     * here as well would report the same OS-managed addition twice. */

}

static void apply_flags(int fd, const char *relative, const uha_meta_record *r, uha_meta_report *report)
{
    if (!(r->present & UHA_META_FLAGS)) return;
    if (r->platform != native_platform()) {
        if (r->native_flags) unsupported(report, relative, "flags", "flags belong to another operating system");
        return;
    }
#if defined(__APPLE__)
    {
        uint32_t allowed = UF_NODUMP | UF_IMMUTABLE | UF_APPEND | UF_HIDDEN |
                           SF_ARCHIVED | SF_IMMUTABLE | SF_APPEND;
        uint32_t flags = (uint32_t)r->native_flags & allowed;
        struct stat st;
        if (r->native_flags & ~(uint64_t)allowed)
            unsupported(report, relative, "flags", "filesystem representation or protected flags cannot be replayed");
        if (fstat(fd, &st) != 0) { problem(report, relative, "flags", errno); return; }
        /* Preserve unrelated OS-managed flags on the new object. */
        flags |= st.st_flags & ~allowed;
        if (flags != st.st_flags && fchflags(fd, flags) != 0) problem(report, relative, "flags", errno);
    }
#elif defined(__linux__)
    {
        int current, desired;
        uint32_t allowed = FS_NODUMP_FL | FS_NOATIME_FL | FS_SYNC_FL | FS_DIRSYNC_FL |
                           FS_APPEND_FL | FS_IMMUTABLE_FL;
        uint32_t administrative = (uint32_t)r->native_flags & FS_FL_USER_MODIFIABLE & ~allowed;
        if (administrative) unsupported(report, relative, "flags", "filesystem policy flags cannot be replayed after data creation");
        if (fd < 0) { if (r->native_flags) unsupported(report, relative, "flags", "symlink flags are unsupported"); return; }
        if (ioctl(fd, FS_IOC_GETFLAGS, &current) != 0) { problem(report, relative, "flags", errno); return; }
        desired = (current & ~(int)allowed) | ((int)r->native_flags & (int)allowed);
        if (desired != current && ioctl(fd, FS_IOC_SETFLAGS, &desired) != 0)
            problem(report, relative, "flags", errno);
    }
#else
    (void)fd;
    if (r->native_flags) unsupported(report, relative, "flags", "platform flags backend unavailable");
#endif
}

int uha_fs_apply(uha_fs_root *root, const char *relative, const uha_meta_record *r, uha_meta_report *report)
{
    int parent = -1, fd = -1, saved, rc = -1, expected;
    char *leaf = NULL;
    struct stat st;
    struct timespec times[2];
    if (!root || !relative || !r) { errno = EINVAL; return -1; }
    expected = r->kind == UHA_META_HARDLINK ? UHA_META_FILE : (int)r->kind;
    if (!strcmp(relative, ".")) {
        if (expected != UHA_META_DIRECTORY) { errno = EINVAL; return -1; }
        fd = dup(root->fd);
        if (fd < 0 || fstat(fd, &st) != 0) goto done;
    } else {
        if (parent_for(root, relative, 0, &parent, &leaf) != 0) return -1;
        if (fstatat(parent, leaf, &st, AT_SYMLINK_NOFOLLOW) != 0) goto done;
        if (registered_collision(root, relative, &st) != 0) goto done;
        if (stat_kind(st.st_mode) != expected) { errno = EINVAL; goto done; }
        if (expected != UHA_META_SYMLINK) {
            int flags = O_RDONLY | O_NOFOLLOW | O_CLOEXEC;
            if (expected == UHA_META_DIRECTORY) flags |= O_DIRECTORY;
            fd = openat(parent, leaf, flags);
            if (fd < 0) goto done;
        }
#if defined(__APPLE__)
        else { fd = openat(parent, leaf, O_RDONLY | O_SYMLINK | O_CLOEXEC); if (fd < 0) goto done; }
#endif
        if (fd >= 0) {
            struct stat opened;
            if (fstat(fd, &opened) != 0) goto done;
            if (!same_identity(&st, &opened)) { errno = EAGAIN; goto done; }
            st = opened;
        }
    }
    if ((r->present & UHA_META_OWNER) && (st.st_uid != (uid_t)r->uid || st.st_gid != (gid_t)r->gid)) {
        int changed = fd >= 0 ? fchown(fd, (uid_t)r->uid, (gid_t)r->gid) :
                       fchownat(parent, leaf, (uid_t)r->uid, (gid_t)r->gid, AT_SYMLINK_NOFOLLOW);
        if (changed != 0) problem(report, relative, "ownership", errno);
    }
    /* Ordinary Linux xattrs require write permission. Restore them while the
     * fresh inode is still writable, then its mode, then access ACLs (chmod
     * otherwise changes the ACL mask). */
    apply_attributes(fd, parent, leaf, relative, r, report, 0);
#if defined(__linux__)
    if (fd >= 0 && (r->platform == UHA_META_LINUX || r->platform == UHA_META_POSIX)) {
        const char *names[2] = { "system.posix_acl_access", "system.posix_acl_default" };
        size_t j;
        for (j = 0; j < (expected == UHA_META_DIRECTORY ? 2u : 1u); j++) {
            if (fremovexattr(fd, names[j]) != 0 && errno != ENODATA && !unsupported_errno(errno))
                problem(report, relative, names[j], errno);
        }
    }
#endif
    if (r->present & UHA_META_MODE) {
        if (fd >= 0) { if (fchmod(fd, (mode_t)(r->mode & 07777)) != 0) problem(report, relative, "mode", errno); }
        else if ((r->mode & 07777) != (uint32_t)(st.st_mode & 07777))
            unsupported(report, relative, "mode", "symlink modes are not settable on this platform");
    }
    apply_attributes(fd, parent, leaf, relative, r, report, 1);
    times[0].tv_sec = (time_t)r->atime.sec; times[0].tv_nsec = (long)r->atime.nsec;
    times[1].tv_sec = (time_t)r->mtime.sec; times[1].tv_nsec = (long)r->mtime.nsec;
    if (!(r->present & UHA_META_ATIME)) times[0].tv_nsec = UTIME_OMIT;
    if (!(r->present & UHA_META_MTIME)) times[1].tv_nsec = UTIME_OMIT;
    if (r->present & (UHA_META_ATIME | UHA_META_MTIME)) {
        int changed;
        if (((r->present & UHA_META_ATIME) && ((int64_t)times[0].tv_sec != r->atime.sec || r->atime.nsec > 999999999u)) ||
            ((r->present & UHA_META_MTIME) && ((int64_t)times[1].tv_sec != r->mtime.sec || r->mtime.nsec > 999999999u))) {
            problem(report, relative, "timestamps", EINVAL);
        } else {
            changed = fd >= 0 ? futimens(fd, times) : utimensat(parent, leaf, times, AT_SYMLINK_NOFOLLOW);
            if (changed != 0) problem(report, relative, "timestamps", errno);
        }
    }
    if (r->present & UHA_META_BTIME) {
#if defined(__APPLE__)
        struct attrlist attrs;
        struct timespec birth;
        memset(&attrs, 0, sizeof(attrs)); attrs.bitmapcount = ATTR_BIT_MAP_COUNT;
        attrs.commonattr = ATTR_CMN_CRTIME;
        birth.tv_sec = (time_t)r->btime.sec; birth.tv_nsec = r->btime.nsec;
        if ((int64_t)birth.tv_sec != r->btime.sec || r->btime.nsec > 999999999u)
            problem(report, relative, "birthtime", EINVAL);
        else if (fsetattrlist(fd, &attrs, &birth, sizeof(birth), 0) != 0)
            problem(report, relative, "birthtime", errno);
#else
        unsupported(report, relative, "birthtime", "creation time cannot be restored by this platform");
#endif
    }
    if (r->present & UHA_META_WINATTR)
        unsupported(report, relative, "Windows attributes", "Windows attributes have no exact POSIX representation");
    apply_flags(fd, relative, r, report);
    if (report) report->restored++;
    rc = 0;
done:
    saved = errno;
    if (fd >= 0) close(fd);
    if (parent >= 0) close(parent);
    free(leaf); errno = saved; return rc;
}

static void different(uha_meta_report *report, const char *path, const char *field)
{
    uha_meta_problem(report, path, field, "restored metadata differs from the archive", 0, 1);
}

static struct timespec stat_access_time(const struct stat *st)
{
#if defined(__APPLE__)
    return st->st_atimespec;
#else
    return st->st_atim;
#endif
}

/* Reading a link target (and resource-fork data on some filesystems) can update
 * atime. Undo only changes caused after a correct initial snapshot: a mismatch
 * already observed on entry must remain visible to the caller. */
static void preserve_verified_atime(int fd, int parent, const char *leaf,
                                   const char *relative, const struct stat *initial,
                                   const uha_meta_record *r, uha_meta_report *report)
{
    struct stat after;
    struct timespec original = stat_access_time(initial), actual, times[2];
    int rc;
    if (!(r->present & UHA_META_ATIME) || original.tv_sec != r->atime.sec ||
        (uint32_t)original.tv_nsec != r->atime.nsec) return;
    rc = fd >= 0 ? fstat(fd, &after) : fstatat(parent, leaf, &after, AT_SYMLINK_NOFOLLOW);
    if (rc != 0) { problem(report, relative, "access time verification", errno); return; }
    if (!same_identity(initial, &after)) { problem(report, relative, "access time verification", EAGAIN); return; }
    actual = stat_access_time(&after);
    if (actual.tv_sec == original.tv_sec && actual.tv_nsec == original.tv_nsec) return;
    times[0] = original;
    times[1].tv_sec = 0; times[1].tv_nsec = UTIME_OMIT;
    rc = fd >= 0 ? futimens(fd, times) : utimensat(parent, leaf, times, AT_SYMLINK_NOFOLLOW);
    if (rc != 0) { problem(report, relative, "access time restoration after verification", errno); return; }
    rc = fd >= 0 ? fstat(fd, &after) : fstatat(parent, leaf, &after, AT_SYMLINK_NOFOLLOW);
    if (rc != 0) { problem(report, relative, "access time readback", errno); return; }
    if (!same_identity(initial, &after)) { problem(report, relative, "access time readback", EAGAIN); return; }
    actual = stat_access_time(&after);
    if (actual.tv_sec != original.tv_sec || actual.tv_nsec != original.tv_nsec)
        different(report, relative, "access time after verification");
}

#if defined(__APPLE__)
static void verify_acl(int fd, const char *relative, const uha_meta_attribute *a, uha_meta_report *report)
{
    char *text = NULL;
    acl_t expected = NULL, actual = NULL;
    ssize_t expected_size, actual_size;
    uint8_t *expected_bytes = NULL, *actual_bytes = NULL;
    if (a->size > UHA_META_MAX_BYTES || (a->size && memchr(a->data, 0, a->size))) {
        problem(report, relative, "ACL", EINVAL); return;
    }
    text = (char *)malloc(a->size + 1);
    if (!text) { problem(report, relative, "ACL", ENOMEM); return; }
    if (a->size) memcpy(text, a->data, a->size);
    text[a->size] = 0;
    expected = acl_from_text(text);
    if (!expected) { problem(report, relative, "ACL", errno); goto done; }
    actual = acl_get_fd_np(fd, ACL_TYPE_EXTENDED);
    if (!actual && errno == ENOENT) actual = acl_init(0);
    if (!actual) { problem(report, relative, "ACL", errno); goto done; }
    expected_size = acl_size(expected); actual_size = acl_size(actual);
    if (expected_size < 0 || actual_size < 0) { problem(report, relative, "ACL", errno); goto done; }
    if (expected_size != actual_size) { different(report, relative, "ACL"); goto done; }
    if ((uint64_t)expected_size > UHA_META_MAX_BYTES) { problem(report, relative, "ACL", EFBIG); goto done; }
    expected_bytes = (uint8_t *)malloc(expected_size ? (size_t)expected_size : 1);
    actual_bytes = (uint8_t *)malloc(actual_size ? (size_t)actual_size : 1);
    if (!expected_bytes || !actual_bytes) { problem(report, relative, "ACL", ENOMEM); goto done; }
    if (acl_copy_ext(expected_bytes, expected, expected_size) != expected_size ||
        acl_copy_ext(actual_bytes, actual, actual_size) != actual_size) {
        problem(report, relative, "ACL", errno); goto done;
    }
    if (memcmp(expected_bytes, actual_bytes, (size_t)expected_size)) different(report, relative, "ACL");
done:
    free(text); free(expected_bytes); free(actual_bytes);
    if (expected) acl_free(expected);
    if (actual) acl_free(actual);
}
#endif

int uha_fs_verify(uha_fs_root *root, const char *relative, const uha_meta_record *r, uha_meta_report *report)
{
    int parent = -1, fd = -1, expected, flags, saved, rc = 0, have_snapshot = 0;
    char *leaf = NULL;
    struct stat st, opened;
    size_t i, j;
    uha_meta_record current;
#if defined(__linux__)
    char *link_path = NULL;
#endif
    memset(&current, 0, sizeof(current));
    if (!root || !relative || !r) { errno = EINVAL; return -1; }
    expected = r->kind == UHA_META_HARDLINK ? UHA_META_FILE : (int)r->kind;
    if (!strcmp(relative, ".")) {
        fd = dup(root->fd);
        if (fd < 0 || fstat(fd, &st) != 0) goto failed_open;
    } else {
        if (parent_for(root, relative, 0, &parent, &leaf) != 0) goto failed_open;
        if (fstatat(parent, leaf, &st, AT_SYMLINK_NOFOLLOW) != 0) goto failed_open;
        if (registered_collision(root, relative, &st) != 0) goto failed_open;
        if (stat_kind(st.st_mode) != expected) { different(report, relative, "object type"); goto done; }
        flags = O_RDONLY | O_NOFOLLOW | O_CLOEXEC;
        if (expected == UHA_META_DIRECTORY) flags |= O_DIRECTORY;
        if (expected != UHA_META_SYMLINK) {
            fd = openat(parent, leaf, flags);
            if (fd < 0) goto failed_open;
        }
#if defined(__APPLE__)
        else {
            fd = openat(parent, leaf, O_RDONLY | O_SYMLINK | O_CLOEXEC);
            if (fd < 0) goto failed_open;
        }
#elif defined(__linux__)
        else {
            link_path = linux_link_path(parent, leaf);
            if (!link_path) goto failed_open;
        }
#endif
        if (fd >= 0) {
            if (fstat(fd, &opened) != 0) goto failed_open;
            if (!same_identity(&st, &opened)) { errno = EAGAIN; goto failed_open; }
            st = opened;
        }
    }
    if (stat_kind(st.st_mode) != expected) { different(report, relative, "object type"); goto done; }
    have_snapshot = 1;
    if ((r->present & UHA_META_MODE) && (uint32_t)(st.st_mode & 07777) != r->mode)
        different(report, relative, "mode");
    if ((r->present & UHA_META_OWNER) && ((uint32_t)st.st_uid != r->uid || (uint32_t)st.st_gid != r->gid))
        different(report, relative, "ownership");
#if defined(__APPLE__)
    if ((r->present & UHA_META_ATIME) && (st.st_atimespec.tv_sec != r->atime.sec || (uint32_t)st.st_atimespec.tv_nsec != r->atime.nsec))
        different(report, relative, "access time");
    if ((r->present & UHA_META_MTIME) && (st.st_mtimespec.tv_sec != r->mtime.sec || (uint32_t)st.st_mtimespec.tv_nsec != r->mtime.nsec))
        different(report, relative, "modification time");
    if ((r->present & UHA_META_BTIME) && (st.st_birthtimespec.tv_sec != r->btime.sec || (uint32_t)st.st_birthtimespec.tv_nsec != r->btime.nsec))
        different(report, relative, "birthtime");
    if ((r->present & UHA_META_FLAGS) && r->platform == UHA_META_MACOS) {
        uint32_t mask = UF_NODUMP | UF_IMMUTABLE | UF_APPEND | UF_HIDDEN | SF_ARCHIVED | SF_IMMUTABLE | SF_APPEND;
        if ((st.st_flags & mask) != ((uint32_t)r->native_flags & mask)) different(report, relative, "flags");
    }
#else
    if ((r->present & UHA_META_ATIME) && (st.st_atim.tv_sec != r->atime.sec || (uint32_t)st.st_atim.tv_nsec != r->atime.nsec))
        different(report, relative, "access time");
    if ((r->present & UHA_META_MTIME) && (st.st_mtim.tv_sec != r->mtime.sec || (uint32_t)st.st_mtim.tv_nsec != r->mtime.nsec))
        different(report, relative, "modification time");
#if defined(__linux__)
    if ((r->present & UHA_META_FLAGS) && r->platform == UHA_META_LINUX && fd >= 0) {
        int got;
        uint32_t mask = FS_NODUMP_FL | FS_NOATIME_FL | FS_SYNC_FL | FS_DIRSYNC_FL | FS_APPEND_FL | FS_IMMUTABLE_FL;
        if (ioctl(fd, FS_IOC_GETFLAGS, &got) != 0) problem(report, relative, "flags verification", errno);
        else if (((uint32_t)got & mask) != ((uint32_t)r->native_flags & mask)) different(report, relative, "flags");
    }
#endif
#endif
    if (expected == UHA_META_SYMLINK) {
        char *target = (char *)malloc(UHA_META_MAX_PATH + 1u);
        ssize_t n;
        if (!target) { problem(report, relative, "symlink target", ENOMEM); goto done; }
        n = readlinkat(parent, leaf, target, UHA_META_MAX_PATH);
        if (n < 0) problem(report, relative, "symlink target", errno);
        else {
            target[n] = 0;
            if (!r->link_target || strcmp(target, r->link_target)) different(report, relative, "symlink target");
        }
        free(target);
    }
    current.path = strdup(relative);
    if (!current.path) { problem(report, relative, "metadata verification", ENOMEM); goto done; }
#if defined(__APPLE__) || defined(__linux__)
#if defined(__APPLE__)
    if (capture_attributes(fd, NULL, &current, report) != 0) {
#else
    if (capture_attributes(fd, link_path, &current, report) != 0) {
#endif
        problem(report, relative, "extended attribute verification", errno); goto done;
    }
    for (i = 0; i < r->attribute_count; i++) {
        const uha_meta_attribute *a = &r->attributes[i];
        const uha_meta_attribute *found = NULL;
        if (a->platform != native_platform() && a->platform != UHA_META_POSIX) continue;
#if defined(__APPLE__)
        if (a->kind == UHA_META_ACL && !strcmp(a->name, "darwin.acl.text")) {
            if (fd >= 0 && expected != UHA_META_SYMLINK) verify_acl(fd, relative, a, report);
            continue;
        }
        if (!strcmp(a->name, "com.apple.decmpfs")) continue;
#endif
        if (a->kind != UHA_META_XATTR) continue;
        for (j = 0; j < current.attribute_count; j++)
            if (!strcmp(current.attributes[j].name, a->name)) { found = &current.attributes[j]; break; }
        if (!found || found->size != a->size || (a->size && memcmp(found->data, a->data, a->size)))
            different(report, relative, a->name);
    }
    if (r->platform == native_platform() || r->platform == UHA_META_POSIX) {
        for (i = 0; i < current.attribute_count; i++) {
            int recorded = 0;
            for (j = 0; j < r->attribute_count; j++)
                if (r->attributes[j].kind == UHA_META_XATTR &&
                    !strcmp(r->attributes[j].name, current.attributes[i].name)) { recorded = 1; break; }
            if (!recorded)
                uha_meta_problem(report, relative, current.attributes[i].name,
                                 "restored object has an attribute absent from the archive", 0, 1);
        }
    }
#else
    (void)i; (void)j;
#endif
    goto done;
failed_open:
    saved = errno;
    problem(report, relative, "metadata verification", saved);
    errno = saved;
    rc = -1;
done:
    saved = errno;
    if (have_snapshot) preserve_verified_atime(fd, parent, leaf, relative, &st, r, report);
    uha_meta_record_free(&current);
    if (fd >= 0) close(fd);
    if (parent >= 0) close(parent);
    free(leaf);
#if defined(__linux__)
    free(link_path);
#endif
    errno = saved; return rc;
}
#endif
