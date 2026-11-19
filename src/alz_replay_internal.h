/* Internal interface: Load and release legacy token traces for optional encoder replay.
 * Shared process state has one definition in its owning module; no state is copied here. */
#ifndef UHA_ALZ_REPLAY_INTERNAL_H
#define UHA_ALZ_REPLAY_INTERNAL_H

#include <stdio.h>
#include "alz_priv.h"

typedef struct {
    uint32_t n;
    uint8_t *kind;   /* 0 = LIT, 1 = match */
    int8_t  *tok;
    uint32_t *dist;
    uint32_t *cnt;
} alz_oracle;
extern alz_oracle * g_oracle;
void alz_replay_trace_free(alz_oracle *o);
alz_oracle *alz_replay_trace_load(const char *path, uint32_t usize);

#endif
