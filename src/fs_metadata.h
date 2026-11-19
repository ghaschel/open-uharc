#ifndef UHA_FS_METADATA_H
#define UHA_FS_METADATA_H

#include "metadata.h"
#include <stdio.h>

typedef struct uha_fs_root uha_fs_root;
/* Capture no-follow, before contents are read. Caller supplies record.path and
 * member_index; backend owns all other captured fields. Partial metadata errors
 * are reported, fatal object/read errors return -1. */
int uha_fs_capture(const char *source, uha_meta_record *, uha_meta_report *);
uint8_t *uha_fs_read_source(const char *source, const uha_meta_record *, size_t *size);
/* UTF-8 platform file I/O helpers, also used for archives and list files. */
FILE *uha_fs_fopen(const char *path, const char *mode);
int uha_fs_remove(const char *path);
/* No-follow classification and directory enumeration. Returns metadata kind,
 * 0 on missing/error. Callback receives base name, excluding '.' and '..'. */
int uha_fs_kind(const char *path);
int uha_fs_enumerate(const char *path, int (*visit)(void *, const char *), void *);
char *uha_fs_absolute(const char *path);

/* Operations rooted under an output directory, without following link parents.
 * Output root itself may be created; never follow an existing link as root.
 * Files are replaced via fresh inodes, so existing hardlink targets stay intact. */
int uha_fs_root_open(const char *path, uha_fs_root **);
void uha_fs_root_close(uha_fs_root *);
int uha_fs_exists(uha_fs_root *, const char *relative); /* 0 absent, 1 exists, -1 unsafe */
int uha_fs_mkdir(uha_fs_root *, const char *relative);
/* Legacy archives have no POSIX directory mode: use 0755 subject to umask. */
int uha_fs_mkdir_legacy(uha_fs_root *, const char *relative);
int uha_fs_write(uha_fs_root *, const char *relative, const uint8_t *, size_t, int replace);
int uha_fs_symlink(uha_fs_root *, const char *relative, const char *target, int directory, int replace);
int uha_fs_hardlink(uha_fs_root *, const char *relative, const char *target, int replace);
/* Apply owner/mode/attributes/times/flags to existing exact object. Report errors
 * explicitly. Caller applies directory records deepest-first after children. */
int uha_fs_apply(uha_fs_root *, const char *relative, const uha_meta_record *, uha_meta_report *);
/* Read back after the entire tree has been finalized; parent metadata can
 * otherwise change the observable metadata of previously processed children. */
int uha_fs_verify(uha_fs_root *, const char *relative, const uha_meta_record *, uha_meta_report *);

#ifdef _WIN32
int uha_windows_utf8_argv(int *argc, char ***argv);
void uha_windows_free_argv(int argc, char **argv);
uint8_t uha_windows_dos_attributes(const char *path);
int uha_windows_clear_archive_attribute(const char *path);
#endif

#endif
