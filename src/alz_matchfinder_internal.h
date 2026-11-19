/* Internal interface: Hash-chain and binary-tree match search, distance refinement, and visit tracking.
 * Shared process state has one definition in its owning module; no state is copied here. */
#ifndef UHA_ALZ_MATCHFINDER_INTERNAL_H
#define UHA_ALZ_MATCHFINDER_INTERNAL_H

#include <stdio.h>
#include "alz_priv.h"

uint32_t alz_plain_match_len(alz_dec *d, const uint8_t *plain,
                                    uint32_t usize, uint32_t pos,
                                    uint32_t dist);
int alz_best_encodable_len(alz_dec *d, int token, uint32_t dist,
                                  uint32_t n);
int alz_exclude_position_zero_enabled(void);
void alz_chain_insert(uint32_t *hashtab, uint32_t *chain,
                             const uint8_t *plain, uint32_t pos,
                             uint32_t usize, uint32_t hmask, uint32_t cmask);
uint32_t alz_chain_find_longest(alz_dec *d, const uint8_t *plain, uint32_t usize,
                               uint32_t pos,
                               const uint32_t *hashtab, const uint32_t *chain,
                               uint32_t hmask, uint32_t cmask,
                               uint32_t *dist_out);
uint32_t alz_recent_slot_bucket(int slot);
int alz_lazy_match_gate(int dl, int bl, int dh, int slot, int cls,
                             uint32_t s6c, uint32_t s8c, int prevslot);
extern int a3v_bb;
extern int a3v_bl;
extern int a3v_dl;
extern uint32_t a3v_prev;
extern int a3v_legscan;
extern int a3v_recf;
extern int a3v_arb;
extern int a3v_trig;
extern int a3v_ft;
extern int a3v_track;
int alz_visit_trace_enabled(void);
int alz_visit_tracking_enabled(void);
void alz_record_match_visit(alz_dec *d, const uint8_t *plain, uint32_t usize,
                      uint32_t pos, int dh, int sel, int b3, uint32_t cur);
void alz_clear_committed_visit_length(void);
void alz_scan_match_visit(alz_dec *d, const uint8_t *plain, uint32_t usize, uint32_t p,
                     int min_len, int tok2_min, const uint32_t *hashtab,
                     const uint32_t *chain, uint32_t hmask, uint32_t cmask,
                     int *cls_out, int *slot_out, uint32_t *dist_out, int *cnt_out);
int alz_lazy_match_gate_enabled(void);
int alz_lazy_state_bucket_enabled(void);
int alz_pending_refinement_enabled(void);
int alz_previous_distance_gate_enabled(void);
extern const uint32_t AlzA3RefineThr[24];
extern int g_lvlwalk_adopt;
int alz_find_match(alz_dec *d, const uint8_t *plain, uint32_t usize,
                          uint32_t pos, int min_len, int tok2_min,
                          const uint32_t *hashtab, const uint32_t *chain,
                          uint32_t hmask, uint32_t cmask,
                          int *token_out,
                          uint32_t *dist_out, uint32_t *count_out);

#endif
