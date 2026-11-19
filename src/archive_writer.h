#ifndef UHA_ARCHIVE_WRITER_H
#define UHA_ARCHIVE_WRITER_H

#include "encode.h"

/* Optional source-search layout, borrowed until reset. member_directories is
 * indexed by uha_member.cmd_rank, before codec/member sorting. */
typedef struct {
    const char *const *directories;
    uint32_t directory_count;
    const uint32_t *member_directories;
    size_t member_count;
} uha_directory_layout;

void uha_set_directory_layout(const uha_directory_layout *layout);

/* Internal container writer. Payload is borrowed for the duration of the call;
 * on success, *out owns the completed archive and must be freed by the caller. */
int uha_archive_wrap_payload(const uha_member *members, int count,
                            uint8_t family, uint8_t order,
                            const uint8_t *payload, uint32_t payload_size,
                            uint8_t **out, size_t *outlen);

#endif
