/* Internal interface: Live literal event scoring, byte-model contexts, and literal budget state.
 * Shared process state has one definition in its owning module; no state is copied here. */
#ifndef UHA_ALZ_LITERAL_LIVE_INTERNAL_H
#define UHA_ALZ_LITERAL_LIVE_INTERNAL_H

#include <stdio.h>
#include "alz_priv.h"
#include "alz_arena_c4.h"
#include "alz_arena2d.h"

#define ACL_DONE_NONE 0xFFFFFFFFu
typedef struct {
    alz_arena_c4_t *ar;
    alz_arena2d_t  *ar2;          /* [GATED UHA_CM_CTXROLL] arène d'émission arena2d (moteur M10‑validé) */
    uint32_t done;        /* dernier octet émis traité par la cascade */
    uint32_t kprev;       /* K[done] */
    uint32_t rawidx;      /* index `raw` de l'escape en attente */
    int      sg;          /* état de signe de la cascade */
    int      esc_wait;    /* 1 = le prochain événement littéral porte l'escape */
    /* [GATED UHA_CM_EMISS, défaut-OFF, §13.898] émetteur fidèle : ctx roulant + arena2d M. */
    uint32_t ctx;
    alz_arena2d_t *mem;
    int       emiss;
} alz_acclive_st;
extern uint32_t s_cl_ring[256];
extern uint32_t s_cl_head;
extern uint64_t s_cl_sum;
extern int s_costlive;
extern uint32_t s_cl_ready;
extern uint32_t s_cl_mixlag;
extern uint32_t s_cl_mixlag_prev;
uint32_t alz_literal_budget_seed(void);
extern int s_acclive;
extern int s_cmwire;
extern int s_accring_c4;
extern uint32_t s_acl_ev_pos;
extern uint32_t s_acl_ev_cost;
extern alz_acclive_st s_acl;
extern FILE * s_c4df;
extern int g_bm_sel;
extern uint16_t (*g_bm_freq)[256];
extern uint16_t (*g_bm_tree)[256];
uint32_t alz_literal_live_score_once(const uint8_t *plain, uint32_t usize, uint32_t pos);
void alz_literal_byte_model_context(alz_dec *d, const uint8_t *plain, int *octx, int *octx2,
                       int *osym);
uint32_t alz_literal_byte_model_predict_cost(alz_dec *d, const uint8_t *plain);

#endif
