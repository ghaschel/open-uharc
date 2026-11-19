/* Standalone filesystem backend regression test. On macOS:
 * clang -std=c99 -Wall -Wextra -Isrc tests/test_metadata_posix.c \
 *   src/fs_metadata_posix.c src/metadata.c -Wl,-dead_strip -o test_metadata_posix
 * Linux: add -ffunction-sections -fdata-sections, use -Wl,--gc-sections.
 * All fixtures live in a fresh private temporary directory. */
#define _GNU_SOURCE 1
#define _DARWIN_C_SOURCE 1
#define _POSIX_C_SOURCE 200809L
#include "fs_metadata.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <sys/acl.h>
#include <sys/attr.h>
#include <sys/xattr.h>
#include <membership.h>
#include <uuid/uuid.h>
#elif defined(__linux__)
#include <sys/xattr.h>
#endif

static char work[4096];
static unsigned checks;
#define CHECK(x) do { checks++; if (!(x)) { fprintf(stderr, "FAIL %s:%d: %s (errno=%d %s), fixtures %s\n", __FILE__, __LINE__, #x, errno, strerror(errno), work); exit(1); } } while (0)

static void path_for(char out[4096], const char *name)
{
    size_t a = strlen(work), b = strlen(name);
    CHECK(a + b + 2 < 4096);
    memcpy(out, work, a); out[a] = '/'; memcpy(out + a + 1, name, b + 1);
}

static void write_plain(const char *path, const void *data, size_t size)
{
    FILE *f = fopen(path, "wb");
    CHECK(f != NULL); CHECK(fwrite(data, 1, size, f) == size); CHECK(fclose(f) == 0);
}

static void expect_content(const char *path, const void *data, size_t size)
{
    char buffer[128];
    FILE *f = fopen(path, "rb");
    CHECK(f != NULL); CHECK(size < sizeof(buffer));
    CHECK(fread(buffer, 1, sizeof(buffer), f) == size);
    CHECK(!memcmp(buffer, data, size)); CHECK(fclose(f) == 0);
}

static void issue(void *context, const char *path, const char *field, const char *detail)
{
    (void)context;
    fprintf(stderr, "metadata issue: %s: %s: %s\n", path, field, detail);
}

static int attr_set(const char *path, const char *name, const void *data, size_t size, int link)
{
#if defined(__APPLE__)
    return setxattr(path, name, data, size, 0, link ? XATTR_NOFOLLOW : 0);
#else
    return link ? lsetxattr(path, name, data, size, 0) : setxattr(path, name, data, size, 0);
#endif
}

static const uha_meta_attribute *attribute(const uha_meta_record *r, const char *name)
{
    size_t i;
    for (i = 0; i < r->attribute_count; i++) if (!strcmp(r->attributes[i].name, name)) return &r->attributes[i];
    return NULL;
}

static void compare_records(const uha_meta_record *a, const uha_meta_record *b)
{
    size_t i;
    CHECK(a->kind == b->kind); CHECK(a->mode == b->mode);
    CHECK(a->uid == b->uid); CHECK(a->gid == b->gid);
    CHECK(a->mtime.sec == b->mtime.sec); CHECK(a->mtime.nsec == b->mtime.nsec);
    CHECK(a->atime.sec == b->atime.sec); CHECK(a->atime.nsec == b->atime.nsec);
#if defined(__APPLE__)
    CHECK(a->btime.sec == b->btime.sec); CHECK(a->btime.nsec == b->btime.nsec);
    CHECK(a->native_flags == b->native_flags);
#endif
    if (a->link_target) CHECK(b->link_target && !strcmp(a->link_target, b->link_target));
    for (i = 0; i < a->attribute_count; i++) {
        const uha_meta_attribute *found = attribute(b, a->attributes[i].name);
        CHECK(found != NULL); CHECK(found->size == a->attributes[i].size);
        CHECK(!memcmp(found->data, a->attributes[i].data, found->size));
    }
}

static void check_access_time(const char *path, const uha_meta_time *expected)
{
    struct stat st;
    CHECK(lstat(path, &st) == 0);
#if defined(__APPLE__)
    CHECK(st.st_atimespec.tv_sec == expected->sec);
    CHECK((uint32_t)st.st_atimespec.tv_nsec == expected->nsec);
#else
    CHECK(st.st_atim.tv_sec == expected->sec);
    CHECK((uint32_t)st.st_atim.tv_nsec == expected->nsec);
#endif
}

static void capture(const char *disk, const char *archive, uha_meta_record *r, uha_meta_report *report)
{
    memset(r, 0, sizeof(*r)); r->path = strdup(archive); CHECK(r->path != NULL);
    r->member_index = UHA_META_NONE;
    CHECK(uha_fs_capture(disk, r, report) == 0);
}

static int count_entry(void *context, const char *name)
{
    unsigned *count = (unsigned *)context;
    CHECK(strcmp(name, ".") && strcmp(name, "..")); (*count)++; return 0;
}

static void cleanup_tree(const char *path)
{
    struct stat st;
    if (lstat(path, &st) != 0) return;
#if defined(__APPLE__)
    lchflags(path, 0);
#endif
    if (S_ISDIR(st.st_mode)) {
        DIR *dir;
        struct dirent *entry;
        chmod(path, 0700);
        dir = opendir(path);
        if (!dir) return;
        while ((entry = readdir(dir))) {
            char child[4096];
            size_t a, b;
            if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
            a = strlen(path); b = strlen(entry->d_name);
            if (a + b + 2 >= sizeof(child)) continue;
            memcpy(child, path, a); child[a] = '/'; memcpy(child + a + 1, entry->d_name, b + 1);
            cleanup_tree(child);
        }
        closedir(dir); rmdir(path);
    } else unlink(path);
}

int main(void)
{
    char source[4096], source_hard[4096], source_dir[4096], source_link[4096];
    char output[4096], output_file[4096], output_hard[4096], output_dir[4096], output_link[4096];
    char outside[4096], attack[4096], target[4096], root_link[4096];
    char template[] = "/tmp/uha_metadata_backend_XXXXXX";
    const uint8_t contents[] = { 'e', 'x', 'e', 'c', 0, 1, 255, '\n' };
    const uint8_t binary_attr[] = { 0, 255, 1, 0, 42 };
#if defined(__APPLE__)
    const char *attr_name = "com.example.uharc.test", *empty_name = "com.example.uharc.empty";
#else
    const char *attr_name = "user.uharc.test", *empty_name = "user.uharc.empty";
#endif
    struct timespec times[2] = {{1700000001, 123456789}, {1700000002, 987654321}};
    uha_meta_record file, hard, directory, symlink_record, restored;
    uha_meta_report report = {0};
    uha_fs_root *root = NULL, *bad_root = NULL;
    struct stat st, other;
    uint8_t *data;
    size_t size;
    unsigned count = 0;
    char *tmp = mkdtemp(template), *absolute;
    CHECK(tmp != NULL); CHECK(strlen(tmp) < sizeof(work)); strcpy(work, tmp);
    report.issue = issue;
    path_for(source, "source"); path_for(source_hard, "source-hard");
    path_for(source_dir, "source-dir"); path_for(source_link, "source-link");
    path_for(output, "output"); path_for(output_file, "output/nested/run");
    path_for(output_hard, "output/hard"); path_for(output_dir, "output/empty");
    path_for(output_link, "output/alias");
    write_plain(source, contents, sizeof(contents)); CHECK(chmod(source, 0751) == 0);
    CHECK(link(source, source_hard) == 0); CHECK(mkdir(source_dir, 0700) == 0);
    CHECK(symlink("../missing/target", source_link) == 0);
    CHECK(attr_set(source, attr_name, binary_attr, sizeof(binary_attr), 0) == 0);
    CHECK(attr_set(source, empty_name, "", 0, 0) == 0);
    CHECK(attr_set(source_dir, attr_name, binary_attr, sizeof(binary_attr), 0) == 0);
#if defined(__APPLE__)
    {
        uuid_t owner;
        acl_t acl = acl_init(1);
        acl_entry_t entry;
        acl_permset_t permissions;
        CHECK(acl != NULL); CHECK(mbr_uid_to_uuid(getuid(), owner) == 0);
        CHECK(acl_create_entry(&acl, &entry) == 0);
        CHECK(acl_set_tag_type(entry, ACL_EXTENDED_ALLOW) == 0);
        CHECK(acl_set_qualifier(entry, owner) == 0);
        CHECK(acl_get_permset(entry, &permissions) == 0);
        CHECK(acl_add_perm(permissions, ACL_READ_DATA) == 0);
        CHECK(acl_set_permset(entry, permissions) == 0);
        CHECK(acl_set_file(source, ACL_TYPE_EXTENDED, acl) == 0);
        acl_free(acl);
    }
    CHECK(attr_set(source, "com.apple.ResourceFork", "resource fork", 13, 0) == 0);
    CHECK(attr_set(source, "com.apple.quarantine", "0081;00000000;UHARC;00000000-0000-0000-0000-000000000001", 55, 0) == 0);
    CHECK(attr_set(source_link, attr_name, binary_attr, sizeof(binary_attr), 1) == 0);
    CHECK(lchmod(source_link, 0703) == 0);
    CHECK(chflags(source, UF_HIDDEN | UF_NODUMP) == 0);
#elif defined(__linux__)
    /* Linux's stable little-endian POSIX ACL xattr ABI: named uid, mask.
     * No libacl dependency is needed by the backend or test. */
    {
        uint8_t acl[] = {2,0,0,0,
            1,0,7,0,255,255,255,255,
            2,0,4,0,0,0,0,0,
            4,0,5,0,255,255,255,255,
            16,0,5,0,255,255,255,255,
            32,0,1,0,255,255,255,255};
        uint32_t uid = (uint32_t)getuid() + 1;
        acl[16]=(uint8_t)uid; acl[17]=(uint8_t)(uid>>8); acl[18]=(uint8_t)(uid>>16); acl[19]=(uint8_t)(uid>>24);
        CHECK(attr_set(source, "system.posix_acl_access", acl, sizeof(acl), 0) == 0);
        CHECK(attr_set(source_dir, "system.posix_acl_default", acl, sizeof(acl), 0) == 0);
    }
#endif
    CHECK(chmod(source_dir, 0500) == 0);
    CHECK(utimensat(AT_FDCWD, source, times, 0) == 0);
    CHECK(utimensat(AT_FDCWD, source_dir, times, 0) == 0);
    CHECK(utimensat(AT_FDCWD, source_link, times, AT_SYMLINK_NOFOLLOW) == 0);
    capture(source, "nested/run", &file, &report);
    capture(source_hard, "hard", &hard, &report);
    capture(source_dir, "empty", &directory, &report);
    capture(source_link, "alias", &symlink_record, &report);
    CHECK(file.kind == UHA_META_FILE && symlink_record.kind == UHA_META_SYMLINK);
    CHECK(file.inode == hard.inode && file.device == hard.device && file.nlink == 2);
    CHECK(directory.kind == UHA_META_DIRECTORY && directory.mode == 0500);
    CHECK(attribute(&file, empty_name) != NULL && attribute(&file, empty_name)->size == 0);
    CHECK(uha_fs_kind(source_link) == UHA_META_SYMLINK);
    CHECK(uha_fs_enumerate(source_link, count_entry, &count) == -1);
    CHECK(uha_fs_enumerate(source_dir, count_entry, &count) == 0 && count == 0);
    absolute = uha_fs_absolute(source_link); CHECK(absolute && !strcmp(absolute, source_link)); free(absolute);
    data = uha_fs_read_source(source, &file, &size);
    CHECK(data != NULL && size == sizeof(contents) && !memcmp(data, contents, size));
    CHECK(uha_fs_root_open(output, &root) == 0);
    CHECK(uha_fs_write(root, "nested/run", data, size, 0) == 0);
    free(data);
    CHECK(uha_fs_write(root, "nested/run", contents, sizeof(contents), 0) == -1);
    CHECK(uha_fs_hardlink(root, "hard", "nested/run", 0) == 0);
    CHECK(uha_fs_mkdir(root, "empty") == 0);
    CHECK(uha_fs_symlink(root, "alias", symlink_record.link_target, 0, 0) == 0);
    CHECK(uha_fs_apply(root, "nested/run", &file, &report) == 0);
    CHECK(uha_fs_apply(root, "alias", &symlink_record, &report) == 0);
    CHECK(uha_fs_apply(root, "empty", &directory, &report) == 0);
    CHECK(uha_fs_verify(root, "nested/run", &file, &report) == 0);
    CHECK(uha_fs_verify(root, "hard", &hard, &report) == 0);
    CHECK(uha_fs_verify(root, "alias", &symlink_record, &report) == 0);
    CHECK(uha_fs_verify(root, "empty", &directory, &report) == 0);
    /* readlink and resource-fork verification must leave archived atime intact. */
    check_access_time(output_link, &symlink_record.atime);
    check_access_time(output_file, &file.atime);
    CHECK(stat(output_file, &st) == 0 && stat(output_hard, &other) == 0);
    CHECK(st.st_ino == other.st_ino && st.st_dev == other.st_dev);
    capture(output_file, "restored", &restored, &report); compare_records(&file, &restored); uha_meta_record_free(&restored);
    capture(output_link, "restored", &restored, &report); compare_records(&symlink_record, &restored); uha_meta_record_free(&restored);
    capture(output_dir, "restored", &restored, &report); compare_records(&directory, &restored); uha_meta_record_free(&restored);
    CHECK(report.failed == 0 && report.different == 0);
#if defined(__APPLE__)
    CHECK(report.unsupported == 0);
#endif
    expect_content(output_file, contents, sizeof(contents));

    /* Verification must report initial drift, never silently correct it. */
    {
        uha_meta_report drift = {0};
        struct timespec altered[2] = {{symlink_record.atime.sec - 10, 123456789}, {0, UTIME_OMIT}};
        CHECK(utimensat(AT_FDCWD, output_link, altered, AT_SYMLINK_NOFOLLOW) == 0);
        CHECK(uha_fs_verify(root, "alias", &symlink_record, &drift) == 0);
        CHECK(drift.different > 0);
        CHECK(lstat(output_link, &st) == 0);
#if defined(__APPLE__)
        CHECK(st.st_atimespec.tv_sec != symlink_record.atime.sec ||
              (uint32_t)st.st_atimespec.tv_nsec != symlink_record.atime.nsec);
#else
        CHECK(st.st_atim.tv_sec != symlink_record.atime.sec ||
              (uint32_t)st.st_atim.tv_nsec != symlink_record.atime.nsec);
#endif
        CHECK(uha_fs_apply(root, "alias", &symlink_record, &report) == 0);
    }

    /* Fresh-inode replacement must not truncate a destination's old hardlink. */
    path_for(outside, "outside"); write_plain(outside, "SENTINEL", 8);
    path_for(attack, "output/preexisting-hard"); CHECK(link(outside, attack) == 0);
    CHECK(uha_fs_write(root, "preexisting-hard", contents, sizeof(contents), 1) == 0);
    expect_content(outside, "SENTINEL", 8); expect_content(attack, contents, sizeof(contents));
    path_for(attack, "output/preexisting-link"); CHECK(symlink(outside, attack) == 0);
    CHECK(uha_fs_write(root, "preexisting-link", contents, sizeof(contents), 1) == 0);
    expect_content(outside, "SENTINEL", 8); CHECK(lstat(attack, &st) == 0 && S_ISREG(st.st_mode));
    path_for(target, "outside-dir"); CHECK(mkdir(target, 0700) == 0);
    path_for(attack, "output/escape"); CHECK(symlink(target, attack) == 0);
    CHECK(uha_fs_write(root, "escape/escaped", contents, sizeof(contents), 1) == -1);
    CHECK(uha_fs_mkdir(root, "escape/dir") == -1);
    CHECK(uha_fs_exists(root, "escape/escaped") == -1);
    CHECK(uha_fs_hardlink(root, "escape/hard", "nested/run", 1) == -1);
    CHECK(uha_fs_hardlink(root, "malicious-hard", "escape/escaped", 1) == -1);
    CHECK(uha_fs_hardlink(root, "alias-hard", "alias", 1) == -1);
    CHECK(uha_fs_write(root, "../escaped", contents, sizeof(contents), 1) == -1);
    CHECK(uha_fs_write(root, "/escaped", contents, sizeof(contents), 1) == -1);
    CHECK(uha_fs_write(root, "nested/../escaped", contents, sizeof(contents), 1) == -1);
    path_for(root_link, "root-link"); CHECK(symlink(output, root_link) == 0);
    CHECK(uha_fs_root_open(root_link, &bad_root) == -1);
    CHECK(strlen(root_link) + 2 < sizeof(root_link)); strcat(root_link, "/");
    CHECK(uha_fs_root_open(root_link, &bad_root) == -1);

    /* The volume decides whether two spellings alias one entry. Reject those
     * collisions without rejecting explicit hardlinks or distinct names. */
    CHECK(uha_fs_write(root, "CaseName", contents, sizeof(contents), 0) == 0);
    path_for(target, "output/casename");
    if (lstat(target, &st) == 0) {
        CHECK(uha_fs_write(root, "casename", (const uint8_t *)"BAD", 3, 1) == -1);
        path_for(target, "output/CaseName"); expect_content(target, contents, sizeof(contents));
    } else CHECK(uha_fs_write(root, "casename", contents, sizeof(contents), 0) == 0);
    CHECK(uha_fs_hardlink(root, "explicit-hardlink", "CaseName", 0) == 0);
    CHECK(uha_fs_exists(root, "explicit-hardlink") == 1);
    CHECK(uha_fs_write(root, "DirCase/one", contents, sizeof(contents), 0) == 0);
    path_for(target, "output/dircase");
    if (lstat(target, &st) == 0)
        CHECK(uha_fs_write(root, "dircase/two", contents, sizeof(contents), 0) == -1);
    else CHECK(uha_fs_write(root, "dircase/two", contents, sizeof(contents), 0) == 0);
    CHECK(uha_fs_write(root, "Caf\xc3\xa9", contents, sizeof(contents), 0) == 0);
    path_for(target, "output/Cafe\xcc\x81");
    if (lstat(target, &st) == 0)
        CHECK(uha_fs_write(root, "Cafe\xcc\x81", contents, sizeof(contents), 1) == -1);
    else CHECK(uha_fs_write(root, "Cafe\xcc\x81", contents, sizeof(contents), 0) == 0);

    /* Verify catches metadata changed after application, including late xattrs
     * introduced while parent-directory metadata is finalized. */
    {
        uha_meta_report changed = {0};
        struct timespec altered[2] = {{1700000001,123456789},{1700000002,987654320}};
        CHECK(chmod(output_file, 0700) == 0);
        CHECK(utimensat(AT_FDCWD, output_file, altered, 0) == 0);
        CHECK(attr_set(output_file,
#if defined(__APPLE__)
                       "com.example.uharc.late",
#else
                       "user.uharc.late",
#endif
                       binary_attr, sizeof(binary_attr), 0) == 0);
        CHECK(uha_fs_verify(root, "nested/run", &file, &changed) == 0);
        CHECK(changed.failed == 0 && changed.different >= 3);
    }

    /* Read-only modes must be installed after ordinary xattrs on Linux. */
    path_for(target, "readonly-source"); write_plain(target, contents, sizeof(contents));
    CHECK(attr_set(target, attr_name, binary_attr, sizeof(binary_attr), 0) == 0);
    CHECK(chmod(target, 0444) == 0);
    capture(target, "readonly", &restored, &report);
    CHECK(uha_fs_write(root, "readonly", contents, sizeof(contents), 0) == 0);
    CHECK(uha_fs_apply(root, "readonly", &restored, &report) == 0);
    CHECK(uha_fs_verify(root, "readonly", &restored, &report) == 0);
    CHECK(report.failed == 0 && report.different == 0);
    uha_meta_record_free(&restored);

    /* Capture rejects special objects. Replaced sources cannot be read through links. */
    path_for(target, "fifo"); CHECK(mkfifo(target, 0600) == 0);
    memset(&restored, 0, sizeof(restored)); restored.path = strdup("fifo");
    CHECK(uha_fs_capture(target, &restored, &report) == -1); uha_meta_record_free(&restored);
    path_for(target, "replaced"); write_plain(target, contents, sizeof(contents));
    capture(target, "replaced", &restored, &report);
    CHECK(unlink(target) == 0 && symlink(source, target) == 0);
    CHECK(uha_fs_read_source(target, &restored, &size) == NULL); uha_meta_record_free(&restored);

#if defined(__APPLE__)
    /* A successful protected-xattr call can still fail to restore its value. */
    {
        uint8_t fake_provenance[11] = {1,2,0,'a','b','c','d','e','f','g','h'};
        uint8_t actual[64];
        ssize_t actual_size;
        uha_meta_report protected_report = {0};
        uha_meta_record protected_record;
        memset(&protected_record, 0, sizeof(protected_record));
        protected_record.path = strdup("protected"); protected_record.kind = UHA_META_FILE;
        protected_record.platform = UHA_META_MACOS;
        CHECK(uha_meta_add_attribute(&protected_record, UHA_META_MACOS, UHA_META_XATTR,
                                    "com.apple.provenance", fake_provenance, sizeof(fake_provenance)) == 0);
        CHECK(uha_fs_write(root, "protected", contents, sizeof(contents), 0) == 0);
        CHECK(uha_fs_apply(root, "protected", &protected_record, &protected_report) == 0);
        path_for(target, "output/protected");
        actual_size = getxattr(target, "com.apple.provenance", actual, sizeof(actual), 0, XATTR_NOFOLLOW);
        if (actual_size != 11 || memcmp(actual, fake_provenance, 11))
            CHECK(protected_report.failed + protected_report.unsupported + protected_report.different > 0);
        uha_meta_record_free(&protected_record);
    }
#endif
    uha_meta_record_free(&file); uha_meta_record_free(&hard);
    uha_meta_record_free(&directory); uha_meta_record_free(&symlink_record);
    uha_fs_root_close(root);
    cleanup_tree(work);
    printf("POSIX metadata backend: %u checks passed (metadata, links, timestamps, ACLs, rooted extraction attacks)\n", checks);
    return 0;
}
