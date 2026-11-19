/* Internal interface: Literal cost snapshots, reference-block budgets, and arena scan diagnostics.
 * Shared process state has one definition in its owning module; no state is copied here. */
#ifndef UHA_ALZ_LITERAL_COST_INTERNAL_H
#define UHA_ALZ_LITERAL_COST_INTERNAL_H

#include <stdio.h>
#include "alz_priv.h"
#include "alz_arena2d.h"

extern int p1g_ready;
void alz_precompute_reference_block_costs(const uint8_t *plain, uint32_t usize);
int alz_reference_block_cost_at(uint32_t pos, uint64_t *sig, uint32_t *len);
extern uint32_t * g_lmin_dens;
extern uint32_t g_lmin_dens_cap;
extern int g_lmin_dens_ready;
extern uint32_t * g_lmin_live;
extern int g_lmin_live_ready;
int alz_live_master_cost_enabled(void);
uint32_t alz_live_master_literal_cost_at(const uint8_t *plain, uint32_t usize, uint32_t p);
int alz_dynamic_parse_snapshot_enabled(void);
uint32_t alz_dynamic_parse_literal_cost(alz_dec *d, const uint8_t *plain, uint32_t usize,
                           uint32_t p);
extern uint8_t * g_lmgov_vtab;
void alz_dump_literal_density(uint32_t usize);
uint64_t alz_literal_density_span_cost(uint32_t usize, uint32_t pos, uint32_t count);
extern const uint8_t * g_plain_as;
void alz_arena_scan_ensure(const uint8_t *plain, uint32_t usize);
void alz_arena_scan_advance(uint32_t usize, uint32_t pos);
long long alz_arena_scan_match_cover_cost(uint32_t usize, uint32_t pos, uint32_t dist, uint32_t span);

#endif
