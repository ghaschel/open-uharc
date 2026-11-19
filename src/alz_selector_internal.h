/* Internal interface: Initial selector derivation and block literal-class decisions.
 * Shared process state has one definition in its owning module; no state is copied here. */
#ifndef UHA_ALZ_SELECTOR_INTERNAL_H
#define UHA_ALZ_SELECTOR_INTERNAL_H

#include <stdio.h>
#include "alz_priv.h"

int alz_choose_block_literal_class(const uint8_t *plain, uint32_t pos, uint32_t blen, int cls_cur,
                             int *p_hint, unsigned long long *p_budget,
                             unsigned long long *p_cand);
unsigned alz_selector_order_shift(int order);
int alz_selector_pick_candidate(const uint8_t *plain, uint32_t usize, uint32_t pos, uint32_t blen, int best,
                       unsigned shift, const uint32_t *cold, unsigned long long tot);
int alz_derive_initial_selector(const uint8_t *plain, uint32_t usize, int order, int sel_forced);

#endif
