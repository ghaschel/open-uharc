/* Internal interface: Cold and persistent literal-density prepasses and decision-block construction.
 * Shared process state has one definition in its owning module; no state is copied here. */
#ifndef UHA_ALZ_LITERAL_PREPASS_INTERNAL_H
#define UHA_ALZ_LITERAL_PREPASS_INTERNAL_H

#include <stdio.h>
#include "alz_priv.h"
#include "alz_arena2d.h"

void alz_density_trace_advance_arena(alz_arena2d_t *a, const uint32_t *ctx3, FILE *f,
                       uint32_t start, uint32_t n, uint32_t usize, int learn,
                       uint32_t reset_at, int *reset_done, uint32_t inc, uint32_t *out);
extern uint32_t * g_blkpos;
extern uint32_t * g_blklen;
extern int g_nblk;
extern uint32_t g_live_blk_base;
extern uint32_t g_live_blk_len;
extern uint32_t g_live_blk_end;
void alz_precompute_literal_density(const uint8_t *plain, uint32_t usize, int escape_sel);

#endif
