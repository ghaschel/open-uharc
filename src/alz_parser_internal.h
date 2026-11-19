/* Internal interface: Candidate cost comparison, dynamic parsing, and scratch-coder measurement.
 * Shared process state has one definition in its owning module; no state is copied here. */
#ifndef UHA_ALZ_PARSER_INTERNAL_H
#define UHA_ALZ_PARSER_INTERNAL_H

#include <stdio.h>
#include "alz_priv.h"

int alz_cost_arbitration_enabled(void);
extern int s_adaptive;
int alz_adaptive_min_length_enabled(void);
extern int s_trueparse_margin;
int alz_true_cost_parse_enabled(void);
int alz_budget_parse_enabled(void);
int alz_minimum_cost_parse_enabled(void);
int alz_cost_comparison_trace_enabled(void);
int alz_floor_log2(uint32_t v);
int alz_match_cost_scale(void);
uint32_t alz_literal_cost(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                 uint32_t pos, uint32_t len);
int alz_find_match_cost(alz_dec *d, const uint8_t *plain, uint32_t usize,
                               uint32_t pos, const uint32_t *hashtab,
                               const uint32_t *chain, uint32_t hmask,
                               uint32_t cmask, int *token_out,
                               uint32_t *dist_out, uint32_t *count_out);
int alz_dynamic_parse_window(void);
void alz_dynamic_parse_first_move(alz_dec *d, const uint8_t *plain, uint32_t usize,
                              uint32_t base, int W, const uint32_t *hashtab,
                              const uint32_t *chain, uint32_t hmask, uint32_t cmask,
                              int *tok_out, uint32_t *dist_out, uint32_t *cnt_out);
void alz_measure_match_and_literal_bits(alz_dec *d, const uint8_t *plain, uint32_t usize,
                          uint32_t pos, int token, uint32_t dist, uint32_t count,
                          uint64_t *mbits_out, uint64_t *lbits_out);
uint64_t alz_measure_literal_prefix_bits(alz_dec *base, const uint8_t *plain,
                               uint32_t usize, uint32_t L, int *ok_out);
void alz_advance_literal_clone(alz_dec *e, const uint8_t *plain, uint32_t usize, uint32_t L);
void alz_trace_match_cost(alz_dec *d, const uint8_t *plain, uint32_t usize,
                             uint32_t pos, int token, uint32_t dist,
                             uint32_t count, const char *tag);
int alz_parse_budget_allows_match(alz_dec *d, uint64_t blkcost, uint32_t blklen, int cls);
uint64_t alz_delta2_span_cost(const uint8_t *plain, uint32_t usize,
                                uint32_t start, uint32_t end, int order);
int alz_find_match_budget(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                 uint32_t pos, const uint32_t *hashtab,
                                 const uint32_t *chain, uint32_t hmask,
                                 uint32_t cmask, int *token_out,
                                 uint32_t *dist_out, uint32_t *count_out);
int alz_find_match_argmin(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                 uint32_t pos, const uint32_t *hashtab,
                                 const uint32_t *chain, uint32_t hmask,
                                 uint32_t cmask, int *token_out,
                                 uint32_t *dist_out, uint32_t *count_out);
int alz_true_cost_argmin_enabled(void);
int alz_find_match_truecost(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                   uint32_t pos, const uint32_t *hashtab,
                                   const uint32_t *chain, uint32_t hmask,
                                   uint32_t cmask, int *token_out, uint32_t *dist_out,
                                   uint32_t *count_out);

#endif
