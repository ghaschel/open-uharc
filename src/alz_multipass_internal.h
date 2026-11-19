/* Internal interface: Literal-mask fixed-point passes and pass-state reset.
 * Shared process state has one definition in its owning module; no state is copied here. */
#ifndef UHA_ALZ_MULTIPASS_INTERNAL_H
#define UHA_ALZ_MULTIPASS_INTERNAL_H

#include <stdio.h>
#include "alz_priv.h"

extern uint8_t * g_a3_litmask;
extern int g_a3_pass;
extern int g_a3_twopass_ready;
extern int g_a3_class0_ready;
extern uint8_t * g_a3_mask_prev;
const uint8_t *alz_previous_pass_literal_mask(uint32_t usize);
void alz_record_emitted_token(uint32_t pos, int is_match, int token,
                           uint32_t dist, uint32_t count);
void alz_reset_internal_pass_state(void);
void alz_prepare_converged_literal_mask(const uint8_t *plain, uint32_t usize, int order,
                               const uint32_t *member_ends, int nmembers,
                               int escape_sel, int min_len, int tok2_min, int lazy);
void alz_prepare_class0_literal_mask(const uint8_t *plain, uint32_t usize, int order,
                              const uint32_t *member_ends, int nmembers, int escape_sel,
                              int min_len, int tok2_min, int lazy);

#endif
