#ifndef UHA_METADATA_H
#define UHA_METADATA_H

#include "uha.h"

#define UHA_FLAG_METADATA 0x08u
#define UHA_META_NONE UINT32_MAX
#define UHA_META_MAX_BYTES (256u * 1024u * 1024u)
#define UHA_META_MAX_RECORDS 1000000u
#define UHA_META_MAX_PATH 65535u

enum { UHA_META_FILE=1, UHA_META_DIRECTORY=2, UHA_META_SYMLINK=3, UHA_META_HARDLINK=4 };
enum { UHA_META_POSIX=1, UHA_META_MACOS=2, UHA_META_LINUX=3, UHA_META_WINDOWS=4 };
enum { UHA_META_XATTR=1, UHA_META_ACL=2, UHA_META_SECURITY=3, UHA_META_STREAM=4 };
enum {
    UHA_META_MODE=1u, UHA_META_OWNER=2u, UHA_META_ATIME=4u,
    UHA_META_MTIME=8u, UHA_META_BTIME=16u, UHA_META_FLAGS=32u,
    UHA_META_WINATTR=64u, UHA_META_LINK_DIRECTORY=128u
};

typedef struct { int64_t sec; uint32_t nsec; } uha_meta_time;
typedef struct {
    uint32_t platform, kind;
    char *name;
    uint8_t *data;
    size_t size;
} uha_meta_attribute;
typedef struct {
    char *path;                   /* archive name; '/' separators */
    uint32_t kind, platform, present, member_index;
    uint32_t mode, uid, gid, windows_attributes;
    uint64_t native_flags;
    uha_meta_time atime, mtime, btime;
    char *link_target;            /* literal symlink target, or archive hardlink target */
    uha_meta_attribute *attributes;
    size_t attribute_count;
    /* Capture-only identity and length. Never serialized as filesystem identity. */
    uint64_t device, inode, inode_high, nlink, file_size;
} uha_meta_record;
typedef struct { uha_meta_record *records; size_t count; int present; } uha_metadata;

typedef struct {
    size_t restored, unsupported, failed, different;
    void (*issue)(void *context, const char *path, const char *field, const char *detail);
    void *context;
} uha_meta_report;

void uha_meta_problem(uha_meta_report *, const char *path, const char *field,
                      const char *detail, int unsupported, int different);
int uha_meta_add_attribute(uha_meta_record *, uint32_t platform, uint32_t kind,
                           const char *name, const void *data, size_t size);
void uha_meta_record_free(uha_meta_record *);
void uha_metadata_free(uha_metadata *);
/* Returns 0 on success; raw is realloc'd only on success. Takes serialized,
 * encrypted core bytes. Metadata has its own password stream. */
int uha_metadata_append(uint8_t **raw, size_t *rawlen, const uha_metadata *, const char *pw);
/* Call BEFORE uha_decrypt. Absent extension returns success with present=0.
 * Flagged missing/corrupt/unsupported trailers fail closed. */
int uha_metadata_read(const uint8_t *raw, size_t rawlen, const uha_header *,
                      const char *pw, uha_metadata *);
/* Validate coverage of core members, normalized paths, types and link references.
 * Call after core entry parsing, before any output filesystem changes. */
int uha_metadata_validate(const uha_metadata *, const uha_entrylist *);
/* Allocate a safe, normalized output-relative name. Absolute archive prefixes
 * are rebased beneath output root; '..' is always rejected. */
char *uha_meta_relative_path(const char *archive_path);
/* Minimal new-reader core for directories/symlinks-only archives. */
int uha_metadata_empty_core(uint8_t **raw, size_t *rawlen, const char *pw);

#endif
