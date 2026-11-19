#ifndef UHA_PROGRESS_H
#define UHA_PROGRESS_H

#include <stdint.h>

#define UHA_PROGRESS_SIZE_UNKNOWN UINT64_MAX

/* Progress is optional and process-wide, like the codec settings. The caller
 * owns context and consumes stage during the callback; stage may be temporary.
 * completed/total describe the named phase, not completion of the archive.
 * packed counts bytes emitted so far, or UHA_PROGRESS_SIZE_UNKNOWN for analysis.
 * Callbacks must not reenter a codec or change callback registration. */
typedef void (*uha_progress_callback)(const char *stage, uint64_t completed,
                                      uint64_t total, uint64_t packed, void *context);

void uha_progress_set_callback(uha_progress_callback callback, void *context);
void uha_progress_report(const char *stage, uint64_t completed,
                         uint64_t total, uint64_t packed);
void uha_progress_pause(void);
void uha_progress_resume(void);

#endif
