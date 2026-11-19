#include "progress.h"

#include <limits.h>
#include <stddef.h>

static uha_progress_callback progress_callback;
static void *progress_context;
static unsigned progress_pause_depth;

void uha_progress_set_callback(uha_progress_callback callback, void *context)
{
    progress_callback = callback;
    progress_context = callback ? context : NULL;
}

void uha_progress_report(const char *stage, uint64_t completed,
                         uint64_t total, uint64_t packed)
{
    if (progress_callback && progress_pause_depth == 0)
        progress_callback(stage, completed, total, packed, progress_context);
}

void uha_progress_pause(void)
{
    if (progress_pause_depth < UINT_MAX)
        progress_pause_depth++;
}

void uha_progress_resume(void)
{
    if (progress_pause_depth)
        progress_pause_depth--;
}
