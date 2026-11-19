/* Public ALZ encoding orchestration, workspace reuse, token emission, and feature policy.
 * Extracted from alz.c; experiment paths and state lifetimes are preserved. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "alz.h"
#include "encode.h"
#include "progress.h"
#include "simd.h"
#include "alz_priv.h"
#include "alz_parse_score.h"
#include "alz_score.h"
#include "alz_lm.h"
#include "alz_bound.h"
#include "alz_arena_c4.h"
#include "alz_arena2d.h"
#include "alz_est414630.h"
#include "alz_esc_line.h"
#include "alz_encode_internal.h"
#include "alz_literal_cost_internal.h"
#include "alz_literal_live_internal.h"
#include "alz_literal_prepass_internal.h"
#include "alz_matchfinder_internal.h"
#include "alz_multipass_internal.h"
#include "alz_parser_internal.h"
#include "alz_replay_internal.h"
#include "alz_selector_internal.h"


/* [PROMO_ALZ‑1, tour 138] Motif de bascule « défaut‑ON avec échappatoire `=0` », pour les gates
 * du chemin byte‑exact qui ne sont lues qu'en PRÉSENCE (pas en valeur). Sémantique exacte :
 *   ABSENTE ou VIDE -> ON (c'est le nouveau défaut, la promotion)
 *   "0"             -> OFF (l'ancien chemin, celui d'avant la promotion — preuve exigée)
 *   toute autre valeur -> ON (les juges qui posent encore `=1` sont donc inchangés)
 * Aucune grandeur n'est codée en dur : la branche promue est exactement celle déjà jugée 12/12.
 * Les gates À VALEUR (TRIGDIST, VISIT_TRIGN) et à polarité INVERSÉE (SEL_AUTO) lisent leur env à
 * leur site et n'utilisent PAS ce motif — directive PROMO_ALZ‑1 protocole 1 : « lire chaque site,
 * ne pas appliquer un motif unique ». Déclaré `extern` chez les consommateurs (encode.c,
 * alz_parse_score.c) : aucun `.h` touché, `make` incrémental reste valide (charte §2). */
long long alz_parse_debug_position(void)
{
    static int init = 0;
    static long long pos = -1;
    if (!init) {
        const char *e = ((const char *)0);
        pos = e ? atoll(e) : -1;
        init = 1;
    }
    return pos;
}

int alz_selector_debug_enabled(void)
{
    static int s = -1;
    if (s < 0)
        s = ((const char *)0) ? 1 : 0;
    return s;
}

int alz_promoted_feature_enabled(const char *name)
{
    (void)name;
    return 1;
}

/* [A3 ESCSCHED, GATED UHA_A3_ESCSCHED, defaut-OFF] Ordonnanceur d'echappements
 * EN BANDE pour mesurer si la politique de selecteur est la SEULE difference
 * restante : "pos:sel,pos:sel,...". Emet token 0 + uniform(11) a la position
 * demandee, avant le token de cette position (meme ordre que le legacy :
 * 0x414281 emet l'escape puis la boucle code le token suivant). Aucun effet
 * si l'env est absent. */
static int alz_escape_schedule_lookup(uint32_t pos, int *sel)
{
    static int s_init = 0;
    static const char *s_e = NULL;
    const char *e;
    unsigned p;
    int s;

    if (!s_init) {
        s_e = ((const char *)0);
        s_init = 1;
    }
    e = s_e;
    if (!e || !*e)
        return 0;
    while (*e) {
        if (sscanf(e, "%u:%d", &p, &s) != 2)
            break;
        if (p == pos) {
            *sel = s;
            return 1;
        }
        while (*e && *e != ',')
            e++;
        if (*e == ',')
            e++;
    }
    return 0;
}

static uint32_t alz_next_boundary(uint32_t usize, uint32_t next_boundary,
                                  const uint32_t *member_ends, int nmembers,
                                  int *member)
{
    uint32_t target;

    if (usize - next_boundary > 0x20000)
        target = next_boundary + 0x20000;
    else
        target = usize;
    while (*member < nmembers && member_ends[*member] < target)
        (*member)++;
    if (*member < nmembers)
        return member_ends[*member];
    return usize;
}

/* [pending-law GATED UHA_PENDLAW=<C>, DEFAUT-OFF, NON-EMISSIF sans env] Loi
 * exacte du pending-carry du pilote legacy 0x412f70 (ASM l.22353-22368) : quand
 * le decideur 0x412c30 REJETTE un match de longueur L (al==0) et que la classe de
 * shift run C=[0x45ecbc] < 3, le walker pose un compteur de lookahead
 * `[0x45ecb7] = (L-2) >> C` ; tant qu'il est > 0 il LITTÉRALISE les octets
 * suivants SANS relancer le finder 0x4136a0 (drain l.22238-22243). Ici C est la
 * valeur de UHA_PENDLAW (constante par run, cf classification 0x40f2c0 sur edx).
 * s_pendlaw<0 = porte OFF (comportement actuel strict). s_pend_ctr = drain restant. */
static int s_pendlaw = -1;
static uint32_t s_pend_ctr = 0u;

/* [GATED UHA_A3_PENDC, DEFAUT-OFF, M19] Drain a decalage VARIABLE : le legacy
 * 0x4131a3..0x4131b5 pose `[0x45ecb7] = (DL-2) >> cl` avec `cl = [0x45ecbc]`
 * = bb du candidat REJETE (et non une constante de run), seulement si bb < 3
 * (`cmp byte[0x45ecbc],3 / jae 0x412fde`). Consommation identique a PENDLAW
 * (0x412f70 : literal, sans relancer le finder). */
static int alz_variable_pending_drain_enabled(void)
{
    static int s_pendc = -1;
    if (s_pendc < 0)
        s_pendc = ((const char *)0) ? 1 : 0;
    return s_pendc;
}

/* [A3 CLSPICK_TRIG, GATED `UHA_A3_CLSPICK_TRIG=<C>`, DÉFAUT-OFF, LECTURE SEULE, lane -m3]
 * Reproduit le DÉCLENCHEUR mesuré par la capture n°14 (OUT/A3_capture14_resultats.md) :
 * le legacy ouvre un bloc — et donc décide la classe — au premier pas de DRAIN dont la
 * position a atteint la fin du bloc courant (`0x412fde..0x412fef`) :
 *
 *     si ([0x45ecb7]) { [0x45ecb7]-- ; call 0x413c80 ;
 *                       if (pos >= [0x45cc84]) call 0x413ea0 }
 *
 * Le compteur de drain est posé quand le DÉCIDEUR rejette un candidat (`0x412c30` rend 0,
 * candidat `count >= 2`) : `[0x45ecb7] = (count - 2) >> C`, C = `[0x45ecbc]` (0..3, dérivé du
 * mode). Cette porte NE FORCE RIEN : elle tient un compteur séparé (`s_trig_ctr`) pour ne pas
 * toucher au parse (contrairement à `UHA_PENDLAW`, qui force le littéral). Elle ne sert qu'à
 * VÉRIFIER que les positions d'entrée obtenues sont celles mesurées {0, 30003, 34747} (mixed). */
static uint32_t s_trig_ctr = 0u;
static uint32_t s_trig_cc84 = 0u;
static int      s_trig_started = 0;
static int      s_trig_c = -1;      /* <0 = porte OFF */

static int alz_commit_encoded_match(alz_dec *d, uint32_t dist, uint32_t count)
{
    uint32_t win_before;
    uint8_t tail;

    win_before = d->st.window_pos;
    alz_copy_match(d, dist, count);
    if (count != 255)
        tail = alz_src_after_match(d, dist, count, win_before);
    else
        tail = 0;
    if (count != 255) {
        d->st.match_flag_byte = 1;
        d->st.last_match_tail = tail;
    } else {
        d->st.match_flag_byte = 0;
    }
    d->bm_flag = d->st.match_flag_byte;
    if (d->st.match_flag_byte != 0)
        d->bm_predb = d->st.last_match_tail;
    if (count == 255)
        d->st.repeat_run++;
    else
        d->st.repeat_run = 0;
    return 0;
}

static int alz_match_governor_enabled(void)
{
    static int s = -1;
    if (s < 0) s = alz_promoted_feature_enabled("UHA_LMGovern");
    return s;
}

static int alz_match_governor_oracle_enabled(void)
{
    static int s = -1;
    if (s < 0) s = (((const char *)0) != NULL) ? 1 : 0;
    return s;
}

static int alz_literal_density_enabled(void)
{
    static int s = -1;
    if (s < 0) s = alz_promoted_feature_enabled("UHA_LMINLIVE");
    return s;
}

static int alz_deferred_match_enabled(void)
{
    static int s = -1;
    if (s < 0) s = alz_promoted_feature_enabled("UHA_DEFER13");
    return s;
}

static int alz_matchfinder_gate_enabled(void)
{
    static int s = -1;
    if (s < 0) s = alz_promoted_feature_enabled("UHA_A3_FINDER_GATE");
    return s;
}

static int alz_lazy_gate_experiment_enabled(void)
{
    static int s = -1;
    if (s < 0) s = (((const char *)0) != NULL) ? 1 : 0;
    return s;
}

static int alz_lazy_gate_trace_enabled(void)
{
    static int s = -1;
    if (s < 0) s = (((const char *)0) != NULL) ? 1 : 0;
    return s;
}

static int alz_stop_match_insertion_enabled(void)
{
    static int s = -1;
    if (s < 0) s = ((const char *)0) ? 1 : 0;
    return s;
}

/* [PROMOTION TOUR 120 : NON FAITE — mesure négative, ne pas réessayer à l'identique]
 * Poser les gates de la voie en défauts d'environnement (`setenv` dans uha_alz_encode)
 * DÉGRADE le défaut du binaire : `uha_c -m3` sur `image.raw` passe de 7 049 o
 * (historique) à 9 930 o, et sans `UHA_FORCESCFG` le chemin BEST devient
 * pathologique (> 24 min CPU pour 65 Ko). Cause : la voie suppose la config de
 * recherche BEST (`UHA_FORCESCFG=<sel>:2:2:1`) que uha_c ne choisit pas par défaut, et
 * le sel legacy n'est pas dérivable ici. La clôture de lane se juge donc avec
 * `work/a3_corpus_plein.sh` (gates explicites) : 12/12 md5 OUI, aucune divergence. */

typedef struct {
    uint32_t K[5];
    uint32_t K_mir[5];
    uint8_t  prev_b;
} a3_live_k_state;

int  alz_live_block_selection_enabled(void);
void alz_live_select_block(const alz_dec *d, const uint8_t *plain,
                        uint32_t usize, uint32_t pos, int order,
                        int nomm, a3_live_k_state *ks,
                        int *out_sel, uint32_t *out_blen,
                        uint32_t **p_dens, uint32_t *p_dens_cap, int *p_dens_ready);

int uha_alz_encode(const uint8_t *plain, uint32_t usize,
                   int order,
                   const uint32_t *member_ends, int nmembers,
                   int escape_sel, int min_len, int tok2_min, int lazy,
                   uint8_t **out, size_t *outlen)
{
    static alz_dec  *s_ws_d = NULL;
    static uint8_t  *s_ws_window = NULL;
    static size_t    s_ws_win_cap = 0u;
    static uint8_t  *s_ws_in_chain = NULL;
    static size_t    s_ws_inc_cap = 0u;
    static uint32_t *s_ws_bst_head = NULL;
    static uint32_t *s_ws_bst_tree = NULL;
    static size_t    s_ws_bst_cap = 0u;
    static uint32_t *s_ws_hashtab = NULL;
    static uint32_t *s_ws_chain = NULL;
    static uint32_t  s_ws_chain_cap = 0u;
    static uint8_t  *s_pass_rc_buf = NULL;
    static size_t    s_pass_rc_cap = 0u;
    static unsigned progress_pass;
    char progress_stage[64];
    uint64_t progress_next = 65536u;
    alz_dec *d;
    uha_rcw w;
    /* [A3 CLSPICK_TRIG] état par appel + lecture de la porte ICI (sinon le premier pas,
     * avant toute évaluation du décideur, la verrait encore à -1). */
    s_trig_ctr = 0u; s_trig_cc84 = 0u; s_trig_started = 0;
    {
        static int s_tc_init = 0;
        static int s_tc_val = -1;
        if (!s_tc_init) {
            const char *t = ((const char *)0);
            s_tc_val = (t && *t) ? atoi(t) : -1;
            if (s_tc_val > 3) s_tc_val = 3;
            s_tc_init = 1;
        }
        s_trig_c = s_tc_val;
    }
    int rc, member;
    int need_chain = 1;
    uint32_t *hashtab = NULL;
    uint32_t *chain = NULL;
    uint32_t hmask = (1u << 22) - 1;
    uint32_t cmask = 0, chain_size;
    uint32_t ins = 0;

    /* t15d : min_len = seuil des candidats TOK1 (voir alz_find_match) ;
     * la politique de choix (sel x min_len) est faite ailleurs dans
     * uha_encode_alz. */
    if (min_len < 2)
        min_len = 2;
    if (tok2_min < 2)
        tok2_min = 2;
    /* lazy = marge minimale de longueur du match en pos+1 pour qu'un
     * litteral en pos soit prefere (lazy matching). lazy=1 = comportement
     * historique (le moindre +1 gagne) ; une marge plus grande evite les
     * litteraux parasites (records.bin : -4775 o). Choisi par la grille. */
    if (lazy < 1)
        lazy = 1;

    if (!(order >= 40 && order <= 87))
        return 1;
    if (!plain || !out || !outlen)
        return 2;

    if (g_a3_pass == 0 || g_a3_pass == 1)
        progress_pass = 0;
    if (g_a3_pass != 0)
        snprintf(progress_stage, sizeof(progress_stage), "Analyzing ALZ pass %u",
                 ++progress_pass);
    else
        strcpy(progress_stage, "Compressing ALZ");

    *out = NULL;
    *outlen = 0;
    a3_live_k_state k_state;
    uint32_t live_cc84 = 0u;
    int live_nomm = uha_get_nomm();
    int no_match = (uha_get_dict_kb() < 0);
    int live_sel_mode = alz_live_block_selection_enabled();

    memset(&k_state, 0, sizeof(k_state));
    uha_alz_gen_tables();
    a3v_dl = 0; a3v_bl = 1; a3v_bb = 0xff; a3v_prev = 0xffffffffu;
    if (g_a3_pass == 0) {
        alz_reset_internal_pass_state();
        g_a3_twopass_ready = 0;
        g_a3_class0_ready = 0;
    }
    if (!live_sel_mode) {
        if (g_a3_pass == 0)
            escape_sel = alz_derive_initial_selector(plain, usize, order, escape_sel);
        if ((order >= 72 || (escape_sel != 0 && escape_sel != 10)) &&
            g_a3_pass == 0 && plain && usize > 2u && alz_promoted_feature_enabled("UHA_A3_TWOPASS"))
            alz_prepare_converged_literal_mask(plain, usize, order, member_ends, nmembers, escape_sel,
                               min_len, tok2_min, lazy);
        if (g_a3_pass == 0)
            g_a3_class0_ready = 0;
        if (alz_promoted_feature_enabled("UHA_A3_CLASS0") && order < 72 &&
            (escape_sel == 0 || escape_sel == 10) &&
            g_a3_pass == 0 && plain && usize > 2u)
            alz_prepare_class0_literal_mask(plain, usize, order, member_ends, nmembers, escape_sel,
                              min_len, tok2_min, lazy);
    }

    if (!s_ws_d) {
        s_ws_d = malloc(sizeof(*s_ws_d));
        if (!s_ws_d)
            return 4;
    }
    d = s_ws_d;
    memset(d, 0, sizeof(*d));

    if (order >= 40 && order <= 55)
        d->mode.method_class = ALZ_FAST;
    else if (order >= 56 && order <= 71)
        d->mode.method_class = ALZ_NORMAL;
    else
        d->mode.method_class = ALZ_BEST;

    d->mode.dict_size = 1u << (((order - 40) % 16) + 10);
    if (d->mode.dict_size < 1024)
        d->mode.dict_size = 1024;
    d->mode.dict_mask = d->mode.dict_size - 1;
    d->mode.rebuild_period = usize;

    {
        size_t win_bytes = (size_t)d->mode.dict_size + 4096u;
        if (s_ws_win_cap < win_bytes) {
            uint8_t *nw = realloc(s_ws_window, win_bytes);
            if (!nw)
                return 4;
            s_ws_window = nw;
            s_ws_win_cap = win_bytes;
        }
        d->window = s_ws_window;
        memset(d->window, 0, win_bytes);
    }
    d->trign = (d->mode.method_class == ALZ_FAST) ? 17
             : ((d->mode.method_class == ALZ_NORMAL) ? 28 : 100000);
    {
        size_t bst_bytes = (size_t)d->mode.dict_size * 2u * sizeof(uint32_t);
        if (!s_ws_bst_head) {
            s_ws_bst_head = malloc((size_t)0x40000u * sizeof(uint32_t));
            if (!s_ws_bst_head)
                return 4;
        }
        if (s_ws_bst_cap < bst_bytes) {
            uint32_t *nt = realloc(s_ws_bst_tree, bst_bytes);
            if (!nt)
                return 4;
            s_ws_bst_tree = nt;
            s_ws_bst_cap = bst_bytes;
        }
        d->bst_head = s_ws_bst_head;
        d->bst_tree = s_ws_bst_tree;
        memset(d->bst_head, 0xFF, (size_t)0x40000u * sizeof(uint32_t));
        memset(d->bst_tree, 0xFF, bst_bytes);
    }
    d->bst_fed = 1u;
    d->bst_max_dist = d->mode.dict_size - 0xffu;
    d->bst_depth_limit = (d->mode.method_class == ALZ_FAST) ? 17
                       : ((d->mode.method_class == ALZ_NORMAL) ? 28 : 99);
    d->bst_last_p = 0xFFFFFFFFu;
    d->bst_last_b8 = 2u;
    if (uha_rcw_init(&w) != 0)
        return 4;
    if (s_pass_rc_buf) {
        w.buf = s_pass_rc_buf;
        w.cap = s_pass_rc_cap;
        s_pass_rc_buf = NULL;
        s_pass_rc_cap = 0u;
    }
    d->w = &w;

    alz_state_reset(&d->st);
    d->st.side_primary = 1;
    d->st.side_secondary = 0;
    alz_reset_models(d);
    /* Matcher fort (t14b) : table de hachage 3 octets (2^22) + chaines
     * indexees par position (taille = puissance de 2 >= usize). */
    chain_size = 1024;
    while (chain_size < usize)
        chain_size <<= 1;
    cmask = chain_size - 1;

    member = 0;
    {
        uint32_t next_boundary = alz_next_boundary(usize, 0, member_ends,
                                                   nmembers, &member);
    if (live_sel_mode) {
        uint32_t need_d = usize ? usize : 1u;
        uint32_t blen0 = 0u;
        if (g_lmin_dens_cap < need_d) {
            uint32_t *nd = (uint32_t *)realloc(g_lmin_dens, (size_t)need_d * sizeof(uint32_t));
            if (nd) {
                g_lmin_dens = nd;
                g_lmin_dens_cap = need_d;
            }
        }
        if (g_lmin_dens) {
            memset(g_lmin_dens, 0, (size_t)need_d * sizeof(uint32_t));
            g_lmin_dens_ready = 1;
        }
        if (!((const char *)0) && next_boundary > 0u) {
            alz_live_select_block(d, plain, next_boundary, 0u, order, live_nomm,
                               &k_state, &escape_sel, &blen0,
                               &g_lmin_dens, &g_lmin_dens_cap, &g_lmin_dens_ready);
        } else {
            blen0 = (next_boundary >= 0x4b00u) ? 0x3100u : ((next_boundary > 0x100u) ? (next_boundary - 0x100u) : next_boundary);
        }
        live_cc84 = blen0;
        g_live_blk_base = 0u;
        g_live_blk_len = blen0;
        g_live_blk_end = blen0;
    }

    if (alz_encode_escape(d, escape_sel) != 0) {
        if (g_a3_pass != 0 && w.buf) {
            s_pass_rc_buf = w.buf;
            s_pass_rc_cap = w.cap;
            w.buf = NULL;
            w.cap = 0u;
        }
        uha_rcw_free(&w);
        return 3;
    }

    if (!live_sel_mode) {
        g_live_blk_base = 0u;
        {
            uint32_t r0 = next_boundary;
            g_live_blk_len = (r0 >= 0x4b00u) ? 0x3100u : ((r0 > 0x100u) ? (r0 - 0x100u) : r0);
            g_live_blk_end = g_live_blk_base + g_live_blk_len;
        }
    }
        /* [RE b3 sonde] cumul de cout SSE litteral par bloc pour q=(cout/len)/585
         * du gate de budget (b). READ-ONLY, gated UHA_PARSE3DBG ; ne touche PAS
         * l'emission (defaut = 6977 intact). */
        uint64_t p3_cost = 0;
        uint32_t p3_len = 0, p3_blocks = 0;
        const char *p3e = ((const char *)0);
        uint32_t p3tgt = p3e ? (uint32_t)atoi(p3e) : 0xFFFFFFFFu;
        /* [a5-e3 PROBE graine, GATED UHA_SEEDDBG, LECTURE SEULE] Miroir du
         * modele 2-arenes §13.149 : le clone tient une arène delta-2D CONTINUE
         * de la machine cls3 (§13.132), entrainee inc=16 UNIQUEMENT sur les
         * positions emises en LITTERAL, pour reproduire la graine persistee du
         * bloc suivant. A la frontiere bloc1->bloc2, dump de row5 + compte des
         * coups litteral delta4/deltafc/deltafd, confronte a l'oracle legacy
         * {4:4272, fc:112, fd:0}/total 4413 (§13.147/148). N'affecte NI
         * l'emission NI d (arene locale). Ferme aussi a5e2b (267=coups-literal). */
        const char *seede = ((const char *)0);
        uint32_t *seed_ctx3 = NULL;
        alz_arena2d_t *seed_arena = NULL;
        uint32_t seed_n4 = 0, seed_nfc = 0, seed_nfd = 0, seed_nlit = 0;
        if (seede && usize > 0) {
            seed_ctx3 = (uint32_t *)malloc(sizeof(uint32_t) * (size_t)usize);
            seed_arena = (alz_arena2d_t *)malloc(sizeof(alz_arena2d_t));
            if (seed_ctx3 && seed_arena) {
                alz_ps_gen_ctxs(3u, plain, usize, seed_ctx3);
                alz_arena2d_init(seed_arena, 16u);
            } else {
                free(seed_ctx3); seed_ctx3 = NULL;
                free(seed_arena); seed_arena = NULL;
            }
        }
        /* [live-cls3-dens GATED UHA_LIVDENS=chemin UHA_LVDLEARNM=<0|1>, DEFAUT-OFF,
         * LECTURE SEULE, NON-EMISSIF] Arène LIVE delta-2D machine cls3 avançant
         * octet-par-octet en ordre d'émission (score toute position sans muter +
         * apprend chaque littéral émis inc=16). Voir `alz_density_trace_advance_arena`. Ne mute NI d NI
         * l'emission ; ne nourrit PAS encore gin.sm/g_lmin_dens (DIAGNOSTIC pur). */
        uint32_t      *ld_ctx3   = NULL;
        alz_arena2d_t *ld_ar     = NULL;
        FILE          *ld_f      = NULL;
        uint32_t       ld_learnm = 0;
        uint32_t       ld_inc    = 16;    /* UHA_LVDINC : inc d'apprentissage (défaut 16) */
        uint32_t       ld_reset_at = 0;   /* UHA_LVDRESET=<pos> : cold-start arène à ce pos */
        int            ld_reset_done = 0;
        uint32_t       ld_cls      = 3;   /* UHA_LVDCLS : classe machine de contexte (défaut 3) */
        {
            const char *lvp = ((const char *)0);
            if (lvp && usize > 0) {
                const char *lm = ((const char *)0);
                const char *lr = ((const char *)0);
                const char *li = ((const char *)0);
                const char *lc = ((const char *)0);
                ld_learnm = lm ? (uint32_t) strtoul(lm, NULL, 10) : 0u;
                ld_inc    = li ? (uint32_t) strtoul(li, NULL, 10) : 16u;
                ld_reset_at = lr ? (uint32_t) strtoul(lr, NULL, 10) : 0u;
                ld_cls    = lc ? (uint32_t) strtoul(lc, NULL, 10) : 3u;
                ld_ctx3 = (uint32_t *) malloc(sizeof(uint32_t) * (size_t) usize);
                ld_ar   = (alz_arena2d_t *) malloc(sizeof(alz_arena2d_t));
                if (ld_ctx3 && ld_ar) {
                    alz_ps_gen_ctxs(ld_cls, plain, usize, ld_ctx3);
                    alz_arena2d_init(ld_ar, ld_inc ? ld_inc : 16u);
                    ld_f = fopen(lvp, "w");
                    if (ld_f)
                        fprintf(ld_f, "pos\trow\tdelta\tcost\n");
                } else {
                    free(ld_ctx3); ld_ctx3 = NULL;
                    free(ld_ar);   ld_ar = NULL;
                }
            }
        }
        /* [a5-e PRE-PAS scratch, GATED UHA_GATESTAT, LECTURE SEULE] Compare le
         * verdict de la porte de budget alz_parse_budget_allows_match(cls3 = gagnant
         * argmin §13.150) à la DECISION REELLE du clone (match vs litteral).
         * Ne mute NI d NI l'emission : tally des flips + direction d'impact.
         * Flip CIBLE (ramene 7052->7005) = clone LITTERALISE mais porte ALLOW
         * match (= legacy couvre par un match ; cf. §13.150 « ≈23 events »). */
        const char *gse = ((const char *)0);
        /* [a5-c GATED UHA_BUDGETGATE] decision lit-vs-match par BUDGET/AGING BLOC
         * (alz_parse_budget_allows_match sur gs_cost/gs_len ecoules) plutot que veto cout
         * local (§13.227 falsifie). Defaut OFF. */
        const int bgate = ((const char *)0) ? 1 : 0;
        uint64_t gs_cost = 0;
        uint32_t gs_len = 0, gs_blk = 0;
        uint32_t gs_flip_match = 0, gs_flip_lit = 0, gs_agree = 0, gs_nomatch = 0;
        uint32_t gs_flip_match_b1 = 0, gs_flip_lit_b1 = 0;
        /* [A5.2 UHA_P1GATE, LECTURE SEULE, non-wired] Porte budget alimentée par le
         * VRAI Σ du vainqueur (persistance P1) au lieu du proxy gs_cost. Mesure :
         * (a) dominance allow/deny, (b) accord porte-vraie vs décision LEGACY sous
         * forcing (g_oracle->kind==1 sur les positions candidats = matchs legacy).
         * Teste directement le garde-fou mémoire 847098a9 (fixer l'entrée Σ). */
        int p1_on = (((const char *)0) != NULL);
        uint32_t p1_cand = 0, p1_true_allow = 0, p1_true_deny = 0;
        uint32_t p1_vs_proxy_flip = 0, p1_legacy_agree = 0, p1_legacy_diff = 0;
        if (p1_on && !p1g_ready && plain && usize > 2u)
            alz_precompute_reference_block_costs(plain, usize);
        /* [a5c2f-c-lmin-asm GATED UHA_LMINLIVE] pré-pass dens[] (source sm/bud du
         * feeder LIVE), lecture seule, non-émissif. Activé pour alimenter le dump
         * sm_live/bud_live du bloc UHA_LMINDUMP. */
        if (!live_sel_mode && alz_literal_density_enabled() && plain && usize > 2u)
            alz_precompute_literal_density(plain, usize, escape_sel);
        /* [cost-literal-live GATED UHA_DENSFORCE=chemin, DEFAUT-OFF] Remplace le
         * champ de coût g_lmin_dens (coût de la CLASSE GAGNANTE, issue d'
         * alz_ps_class_sigma) par le vrai coût-LITTÉRAL legacy `acc` (source
         * multiple de ~4680, cf §13.347) pos-par-pos, pour TESTER CAUSALEMENT si
         * la source de coût de mean/esi est le levier du gap 7024→7002. Format
         * `<pos>\t<cost>`. Aucun effet si absent (g_lmin_dens garde le dens). */
        {
            static int s_df = -1;
            if (s_df < 0) {
                const char *dp = ((const char *)0);
                s_df = (dp && g_lmin_dens_ready && g_lmin_dens) ? 1 : 0;
                if (s_df && dp) {
                    FILE *df = fopen(dp, "r");
                    if (df) {
                        char ln[128];
                        unsigned p, v;
                        while (fgets(ln, sizeof ln, df))
                            if (sscanf(ln, "%u\t%u", &p, &v) == 2 && p < usize)
                                g_lmin_dens[p] = (uint32_t) v;
                        fclose(df);
                    }
                }
            }
        }
        /* [C3' GATED UHA_CMCOST, LECTURE SEULE, non-wired] Comparateur du VRAI
         * cout side-aware (alz_measure_match_and_literal_bits) vs proxy ordre-1 (gs_cost) sur la MEME
         * porte alz_parse_budget_allows_match(cls3). Premier encodage seulement (cm_pass). */
        const char *cme = ((const char *)0);
        int cm_on = 0;
        uint64_t cm_lb_blk = 0, cm_units_blk = 0;
        uint32_t cm_blklen = 0, cm_q_true_const = 0;
        uint32_t cm_cand = 0, cm_flip_allow = 0;
        uint32_t cm_flip_match = 0, cm_flip_lit = 0, cm_agree = 0;
        uint32_t cm_q_proxy10 = 0, cm_q_true10 = 0;
        /* [P1.1 GATED UHA_ARGMIN=path-trace, LECTURE SEULE, non-wired] Teste la
         * REGLE H1 d'argmin (coût_token < Σlittéraux du run) sur les DÉPARTS de
         * match LEGACY que le clone visite. Réutilise alz_replay_trace_load mais NE
         * force PAS l'émission (g_oracle reste NULL si UHA_ORACLE non posé).
         * Premier encodage seulement (am_pass). Ne mute NI d NI l'émission. */
        const char *ame = ((const char *)0);
        int am_on = 0;
        alz_oracle *g_amref = NULL;
        uint32_t am_eval = 0, am_accept = 0, am_miss = 0, am_cantcode = 0;
        uint32_t am_accept_b1 = 0, am_miss_b1 = 0;
        /* [A1 — regle de LONGUEUR (piece (c))] histogramme brut-vs-codable-vs-legacy. */
        uint32_t am_raw_eq = 0, am_enc_eq = 0, am_shorter = 0, am_longer = 0;
        uint64_t am_raw_sum = 0, am_cnt_sum = 0;
        uint32_t am_hist[8] = {0, 0, 0, 0, 0, 0, 0, 0};   /* delta=min(7,raw-ocnt) */
        /* [A2 — choix de CLASSE sous état legacy]. */
        uint32_t am_cls_match = 0, am_cls_wrong = 0, am_cls_nocand = 0;
        uint32_t am_cls_match_len = 0;   /* règle priorité-longueur + tie-break coût */
        uint32_t am_otok_h[4] = {0, 0, 0, 0}, am_wtok_h[4] = {0, 0, 0, 0};
        /* [A2 diag] quand DIFF & oracle=TOK3 : odist == recent[1] ? recent[0] ? autre ? */
        uint32_t am_t3_eqr1 = 0, am_t3_eqr0 = 0, am_t3_other = 0, am_t3_nocand = 0;
        /* [A4 sonde coût] vrais bits sur divergences (oracle vs notre choix). */
        int cf_on = alz_cost_comparison_trace_enabled();
        uint32_t cf_div = 0, cf_oracle_lower = 0, cf_ours_lower = 0, cf_tie = 0;
        uint32_t cf_oracle_longer = 0, cf_same_len = 0;   /* longueur coverante */
        uint64_t cf_sum_o = 0, cf_sum_w = 0;              /* bits somme (moy.) */
        {
            const char *oce = ((const char *)0);
            if (oce && !g_oracle)
                g_oracle = alz_replay_trace_load(oce, usize);
        }
        /* [A5.3-i COSTTALLY, GATED UHA_COSTTALLY (+ UHA_ORACLE), LECTURE SEULE, non-émissif]
         * Sur l'état CHAUD forcé-par-oracle, compare la RÈGLE DE COÛT fidèle
         * (alz_measure_match_and_literal_bits : mbits_match < lbits_littéraux-du-run) à la DÉCISION legacy
         * (g_oracle->kind[pos]). Matrice TP/FN/FP/TN sur le bloc1. FP = le coût autorise
         * un match que le legacy REFUSE (sur-match VALIDÉ par le coût seul) : si FP est
         * élevé, la retenue legacy N'EST PAS le coût (c'est le budget de récence MRU)
         * → levier « greffe du coût » mort (reproduit a52/C3'). Ne mute NI d NI l'émission. */
        int ct_on = (((const char *)0) != NULL);
        uint32_t ct_tp = 0, ct_fn = 0, ct_fp = 0, ct_tn = 0;
        uint64_t ct_fp_save = 0, ct_tn_save = 0;   /* bits : FP=(lb-mb) match moins cher ; TN=(mb-lb) veto économie */
        uint64_t ct_fn_over = 0, ct_tp_under = 0;  /* bits : FN surcoût du match-investissement (mb-lb) ; TP économie (lb-mb) */
        /* [A5.3-j] histogrammes FP vs TP : classe token, slot de récence de `dist`, longueur. */
        uint32_t ct_fp_tok[4] = {0, 0, 0, 0}, ct_tp_tok[4] = {0, 0, 0, 0};
        uint32_t ct_fp_slot[ALZ_MAX_RECENT + 1] = {0}, ct_tp_slot[ALZ_MAX_RECENT + 1] = {0};  /* idx slot ; [12]=absent */
        uint32_t ct_fp_len[4] = {0, 0, 0, 0}, ct_tp_len[4] = {0, 0, 0, 0};   /* 2-3, 4-7, 8-15, 16+ */
        /* [A5.3-j] croisée jointe : (nouvelle distance = absent) × (court len<=7). */
        uint32_t ct_tp_ns = 0, ct_tp_nl = 0, ct_tp_es = 0, ct_tp_el = 0;   /* TP new/exist × short/long */
        uint32_t ct_fp_ns = 0, ct_fp_nl = 0, ct_fp_es = 0, ct_fp_el = 0;   /* FP idem */
        /* [A5.3-k a] ÉTAT LEGACY (mode forcé) : slot×longueur des vrais matchs → calibrer K/L. */
        uint32_t lg_slot[ALZ_MAX_RECENT + 1];
        uint32_t lg_len[4];
        /* [A5.3-k b] ÉTAT CLONE (mode non-forcé) : table candidats slot×len×legacykind (1=match). */
        static uint32_t rg_tbl[ALZ_MAX_RECENT + 1][4][2];
        static int rg_ran = 0;
        memset(lg_slot, 0, sizeof lg_slot);
        memset(lg_len, 0, sizeof lg_len);
        if (!rg_ran) { memset(rg_tbl, 0, sizeof rg_tbl); rg_ran = 1; }
        /* [A5.3-l, GATED UHA_RECENCYGATE + UHA_ORACLE] ÉTAT LEGACY PROPRE : table JOINTES
         * slot×len×kind. kind=1 : match legacy (oracle) ; kind=0 : LIT legacy MAIS le
         * finder de base PROPOSE un match (cible de veto). Le tout mesuré sur le recent[]
         * legacy non pollué (rejeu forcé). Balayage (K,L) hors-ligne = A5.3-k(b) propre. */
        int rgprobe_on = (((const char *)0) != NULL);
        static uint32_t lt_tbl[ALZ_MAX_RECENT + 1][4][2];
        static int lt_init = 0, lt_dumped = 0;
        if (!lt_init) { memset(lt_tbl, 0, sizeof lt_tbl); lt_init = 1; }
        /* [A5.3-m FINDERDBG, GATED UHA_FINDERDBG + UHA_ORACLE, non-émissif] Le finder de base
         * (chemin défaut, lecture pure de d) reproduit-il les vrais matchs legacy ? classes des
         * cibles de veto (kind=0 où finder propose). Décide réglage local du finder vs sélection globale. */
        int fd_on = (((const char *)0) != NULL);
        /* [A5.3-t FINDERDUMP, GATED UHA_FINDERDUMP=chemin, NON-ÉMISSIF] dump (dist,len,inrec)
         * par cible de veto + par DIFF legacy-match, pour en déduire le seuil d'acceptation exact
         * du matcher legacy. NULL (env absent) => aucun effet, baseline intacte. */
        const char *fde = ((const char *)0);
        FILE *fdump = (fd_on && fde) ? fopen(fde, "w") : NULL;
        /* [a5c2e COSTFLUSH, GATED UHA_COSTFLUSH=chemin + UHA_ORACLE, NON-émissif]
         * Test décisif : le FLUSH legacy est-il prédit par le COÛT modèle
         * (match_cost < Σ literals) plutôt que par la porte à registres ?
         * §13.235 : 2 vecteurs de registres IDENTIQUES (57 vs 183) donnent des
         * issues différentes => le flush est coût-bound. On dump pour chaque
         * position scannée : pos, kind_legacy (flush?), clone-finder (tok,dist,
         * count), mc=alz_match_model_cost, lc=Σ literals warm. Lecture seule. */
        const char *cfe = ((const char *)0);
        FILE *cfdump = (cfe && g_oracle) ? fopen(cfe, "w") : NULL;
        uint32_t fd_lmatch = 0;                     /* vrais matchs legacy visités (kind=1) */
        uint32_t fd_miss = 0, fd_same_eq = 0, fd_same_long = 0, fd_same_short = 0;
        uint32_t fd_diff = 0, fd_diff_long = 0, fd_diff_short = 0, fd_diff_eqlen = 0, fd_diff_new = 0;
        uint32_t fd_tokmatch = 0;
        uint32_t fb_veto = 0, fb_new = 0, fb_exist_short = 0, fb_exist_long = 0;
        /* [A5.3-n LOOK-AHEAD borné] pour chaque cible veto (legacy LIT en pos, finder propose) :
         * distance au prochain départ-de-match legacy après pos. Si petits deltas dominent →
         * lazy/lookahead borné (local câblable) ; sinon deltas grands → vrai DP global. */
        uint32_t la_d1 = 0, la_d2_4 = 0, la_d5_8 = 0, la_d9_16 = 0, la_d17_64 = 0, la_d65p = 0, la_none = 0;
        uint32_t la_steal = 0;   /* le match du finder couvrirait le prochain départ legacy */
        static int32_t *la_next = NULL;
        static int la_built = 0;
        /* [C2' FIDELITE alz_measure_match_and_literal_bits, GATED UHA_TRUEBITS, LECTURE SEULE de d]
         * Marche un CLON chaud E sur le bloc1 (image.raw : [0,12544)) par runs de
         * littéraux ; a chaque position P (== E->output_pos, contrat reel) compare
         * lbits d'alz_measure_match_and_literal_bits au miroir d'emission alz_measure_literal_prefix_bits (transcription
         * INDEPENDENTE l.1653..1680). Exige diff==0 (bits) + non-mutation de E par
         * l'helper (memcmp struct). Ne touche JAMAIS d/emission ; baseline intacte.
         * Un seul run (statique) ; cap cas + cap octets pour borner le temps. */
        {
            static int tb_ran = 0;
            const char *tbe = ((const char *)0);
            if (tbe && !tb_ran && plain && usize > 2u) {
                size_t wbytes = (size_t)d->mode.dict_size + 4096;
                uint32_t lim = (usize < 12544u) ? usize : 12544u;
                uint32_t cases = 0, fidok = 0, fidfail = 0, leaks = 0, hardfail = 0;
                uint64_t maxdiff = 0;
                uint32_t li = 0;
                static const uint32_t LSEQ[] = {1,2,3,5,8,4,1,2,7,3,6,2,4,10,1,5};
                const uint32_t LSEQN = (uint32_t)(sizeof LSEQ / sizeof LSEQ[0]);
                const uint32_t TB_MAXCASE = 512;
                alz_dec *E = (alz_dec *)malloc(sizeof *E);
                alz_dec *snap = (alz_dec *)malloc(sizeof *snap);
                uint8_t *Ewin = (uint8_t *)malloc(wbytes);
                uint8_t *Eout = (uint8_t *)malloc((size_t)usize + 1u);
                uha_rcw ew;
                tb_ran = 1;
                if (E && snap && Ewin && Eout && uha_rcw_init(&ew) == 0) {
                    memcpy(E, d, sizeof *E);
                    memcpy(Ewin, d->window, wbytes);
                    E->window = Ewin; E->out = Eout; E->outlen = (size_t)usize; E->w = &ew;
                    while (E->st.output_pos < lim && cases < TB_MAXCASE) {
                        uint32_t P = E->st.output_pos;
                        uint32_t L = LSEQ[li % LSEQN];
                        uint64_t mb = 0, lh = 0, lm = 0;
                        int okm = 1;
                        if (P + L > lim) L = lim - P;
                        li++;
                        if (L == 0) break;
                        memcpy(snap, E, sizeof *E);
                        alz_measure_match_and_literal_bits(E, plain, usize, P, 1, 1, L, &mb, &lh);
                        if (memcmp(snap, E, sizeof *E) != 0) leaks++;
                        lm = alz_measure_literal_prefix_bits(E, plain, usize, L, &okm);
                        cases++;
                        if (!okm) { hardfail++; }
                        else if (lh == lm) { fidok++; }
                        else { fidfail++; if (lh > lm ? (lh - lm) > maxdiff : (lm - lh) > maxdiff) maxdiff = (lh > lm) ? (lh - lm) : (lm - lh); }
                        alz_advance_literal_clone(E, plain, usize, L);
                    }
                    fprintf(stderr,
                        "[CMTEST-TRUEBITS] blk1 lim=%u cases=%u | fidOK=%u fidFAIL=%u "
                        "maxdiff=%llu bits | stateLeak=%u hard=%u | esc_sel=%u => %s\n",
                        lim, cases, fidok, fidfail, (unsigned long long)maxdiff,
                        leaks, hardfail, (unsigned)d->st.escape_selector,
                        (fidfail == 0 && leaks == 0 && hardfail == 0 && cases > 0) ? "PASS" : "FAIL");
                    fflush(stderr);
                    uha_rcw_free(&ew);
                } else {
                    fprintf(stderr, "[CMTEST-TRUEBITS] SETUP FAIL (alloc)\n");
                    fflush(stderr);
                }
                free(E); free(snap); free(Ewin); free(Eout);
            }
        }
        /* [C3' SCORER GLOBAL, GATED UHA_CMCOST, LECTURE SEULE — non-wired]
         * Remplace le proxy ordre-1 (gs_cost = alz_literal_cost) par le VRAI cout
         * du modele side-aware (alz_measure_match_and_literal_bits, fidele : verifie C2'/13.154) pour
         * alimenter alz_parse_budget_allows_match(cls3). Sigma GLOBAL par bloc : le bloc1
         * (image.raw = [0,12544)) code ENTIERENCEMENT en litteraux depuis l'etat
         * froid de d -> vrais bits. Un SEUL appel alz_measure_match_and_literal_bits (premier pass) =>
         * cout borne (1 copie fenetre). Ne mute NI d NI l'emission. */
        {
            static int cm_pass = 0;
            if (cme) {
                cm_pass++;
                if (cm_pass == 1 && plain && usize > 2u) {
                    uint64_t mb = 0;
                    cm_on = 1;
                    cm_blklen = (usize < 12544u) ? usize : 12544u;
                    alz_measure_match_and_literal_bits(d, plain, usize, 0, 1, 1, cm_blklen, &mb, &cm_lb_blk);
                    cm_units_blk = cm_lb_blk * 4680ull;
                    cm_q_true_const = cm_blklen ?
                        (uint32_t)((cm_units_blk / cm_blklen) / 585ull) : 0u;
                    if (cm_q_true_const > 10u)
                        cm_q_true_const = 10u;
                    fprintf(stderr,
                        "[CMCOST] blk1 len=%u | true_lit_bits=%llu avg=%.4f bits/oct | "
                        "q_true=%u (clamp10) | esc_sel=%u\n",
                        cm_blklen, (unsigned long long)cm_lb_blk,
                        cm_blklen ? (double)cm_lb_blk / cm_blklen : 0.0,
                        cm_q_true_const, (unsigned)d->st.escape_selector);
                    fflush(stderr);
                }
            }
        }
        /* [P1.1 setup] charge la trace-oracle de REFERENCE (UHA_ARGMIN=path),
         * premier pass seulement, SANS forcer l'émission. */
        {
            static int am_pass = 0;
            if (ame) {
                am_pass++;
                if (am_pass == 1 && plain && usize > 2u) {
                    g_amref = alz_replay_trace_load(ame, usize);
                    if (g_amref)
                        am_on = 1;
                    else
                        fprintf(stderr, "[ARGMIN] setup FAIL (load %s)\n", ame);
                }
            }
        }
        /* [A5.3-t5 GATED UHA_MRUDBG, LECTURE SEULE, non-émissif] Dump de l'etat
         * MRU du clone (recent_distance[0..11]) PAR POSITION d'emission, avant la
         * mise a jour, pour diff position-par-position contre le rejeu legacy
         * (research/gt_scorer/mru_replay_validate.py). Ne mute RIEN. */
        static int s_mrudbg = -2;
        if (s_mrudbg == -2)
            s_mrudbg = ((const char *)0) ? 1 : 0;
        /* [A5.3-t8] etat croise du wrapper legacy 0x4136a0 (init = 1er appel :
         * dl=0, bl=cls=1, slot=0xff, Sigma8c=INF -> dl<2 -> rejet -> litteral). */
        int lm_dl = 0, lm_bl = 1, lm_prevslot = 0xff, lm_sl;
        uint32_t lm_s8c = 0xffffffffu;
        /* [§13.518 GATED commit-carry differe] valeurs du courant portees vers la
         * position suivante apres qu'on sait si emission il y a eu (reset dl=0). */
        int lm_cur_dh = 0, lm_cur_cls = 1, lm_cur_slot = 0xff, lm_cur_set = 0;
        uint32_t lm_cur_s6c = 0xffffffffu;
        int lm_on = alz_lazy_match_gate_enabled();
        /* [A3 ECBB] miroir de l'octet d'état legacy [0x45ecbb] : 0xFF à l'init,
         * 0 après un LITTÉRAL, classe (1/2/3) après un MATCH. Lu par la porte
         * 0x413530 quand UHA_LAZY413530_ECBB est posé. */
        uint8_t s_ecbb = 0xFFu;
        /* [a5c2c GATED UHA_TRAJDUMP=chemin, NON-emissif] dump du best-match du
         * finder PAR OCTET (pos count dist tok) pour diff direct contre la
         * trajectoire legacy (_scratch/a5c_traj.csv : DH(p),S6C(p)). Utilise des
         * tableaux temporaires separes ; ne touche PAS l'etat de la boucle
         * d'emission. min_len=2 => longueur brute (sans filtre tok2). */
        {
            const char *tjp = ((const char *)0);
            static int tj_done = 0;
            if (tjp && plain && usize > 2u && !tj_done) {
                tj_done = 1;
                uint32_t *th = malloc(((size_t)hmask + 1u) * sizeof(uint32_t));
                uint32_t *tc = malloc((size_t)chain_size * sizeof(uint32_t));
                FILE *tf = fopen(tjp, "w");
                if (th && tc && tf) {
                    uint32_t q;
                    int hv; int tk; uint32_t dd, cnt;
                    uint32_t save_wp = d->st.window_pos;
                    uint32_t save_op = d->st.output_pos;
                    for (q = 0; q <= hmask; q++) th[q] = 0xFFFFFFFFu;
                    for (q = 0; q < chain_size; q++) tc[q] = 0xFFFFFFFFu;
                    /* Le finder lit la source du match dans d->window sur la
                     * zone de recouvrement (n<dist, alz_plain_match_len) : on
                     * miroir plain[] dans window (usize<=dict_size, pas de wrap)
                     * puis on RESTAURE l'etat (zeros + window_pos) apres le dump
                     * pour ne pas corrompre la boucle d'emission. */
                    memcpy(d->window, plain, usize);
                    for (q = 0; q + 1 < usize; q++) {
                        d->st.window_pos = q;
                        d->st.output_pos = q;
                        alz_chain_insert(th, tc, plain, q, usize, hmask, cmask);
                        tk = 0; dd = 0; cnt = 0;
                        hv = alz_find_match(d, plain, usize, q, 2, 2, th, tc,
                                            hmask, cmask, &tk, &dd, &cnt);
                        fprintf(tf, "%u %u %u %d\n", q,
                                hv ? (unsigned)cnt : 0u,
                                hv ? (unsigned)dd : 0u, hv ? tk : 0);
                    }
                    memset(d->window, 0, usize);
                    d->st.window_pos = save_wp;
                    d->st.output_pos = save_op;
                    fclose(tf);
                    fprintf(stderr, "[TRAJDUMP] wrote %s (%u pos)\n", tjp, usize);
                    fprintf(stderr, "[TRAJDUMP] dict_mask=%u dict_size=%u hmask=%u cmask=%u chain_size=%u\n",
                            (unsigned)d->mode.dict_mask, (unsigned)d->mode.dict_size,
                            (unsigned)hmask, (unsigned)cmask, (unsigned)chain_size);
                }
                free(th); free(tc);
            }
        }
        rc = 0;
        if (a3v_ft < 0)
            a3v_ft = alz_promoted_feature_enabled("UHA_A3_FINDER_TRIG");
        if (a3v_arb < 0)
            a3v_arb = alz_promoted_feature_enabled("UHA_A3_VISIT_ARB");
        if (a3v_trig < 0)
            a3v_trig = alz_promoted_feature_enabled("UHA_A3_VISIT_TRIG");
        {
            static int s_diag_chain = -1;
            if (s_diag_chain < 0) {
                s_diag_chain = (
                    ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                    || ((const char *)0) != NULL
                ) ? 1 : 0;
            }
            need_chain = (g_oracle != NULL || alz_dynamic_parse_window() || alz_true_cost_parse_enabled()
                          || alz_minimum_cost_parse_enabled() || alz_true_cost_argmin_enabled()
                          || alz_lazy_match_gate_enabled() || alz_lazy_gate_experiment_enabled()
                          || alz_lazy_gate_trace_enabled() || alz_match_governor_oracle_enabled()
                          || !a3v_ft || !alz_visit_tracking_enabled() || !a3v_arb || !a3v_trig
                          || !alz_matchfinder_gate_enabled() || !alz_match_governor_enabled()
                          || !alz_deferred_match_enabled() || !g_lmin_dens_ready
                          || alz_stop_match_insertion_enabled() || ct_on || rgprobe_on || fd_on
                          || cfdump != NULL || am_on || s_diag_chain);
            if (no_match)
                need_chain = 0;
        }
        if (need_chain || d->mode.method_class < ALZ_BEST) {
            size_t inc_bytes = (size_t)usize + 16u;
            if (s_ws_inc_cap < inc_bytes) {
                uint8_t *ni = realloc(s_ws_in_chain, inc_bytes);
                if (!ni) {
                    rc = 4;
                } else {
                    s_ws_in_chain = ni;
                    s_ws_inc_cap = inc_bytes;
                }
            }
            if (rc == 0) {
                d->in_chain = s_ws_in_chain;
                memset(d->in_chain, 0, inc_bytes);
            }
        }
        if (rc == 0 && need_chain) {
            if (!s_ws_hashtab) {
                s_ws_hashtab = malloc(((size_t)hmask + 1u) * sizeof(uint32_t));
                if (!s_ws_hashtab)
                    rc = 4;
            }
            if (rc == 0 && s_ws_chain_cap < chain_size) {
                uint32_t *nc = realloc(s_ws_chain, (size_t)chain_size * sizeof(uint32_t));
                if (!nc) {
                    rc = 4;
                } else {
                    s_ws_chain = nc;
                    s_ws_chain_cap = chain_size;
                }
            }
            if (rc == 0) {
                hashtab = s_ws_hashtab;
                chain = s_ws_chain;
                memset(hashtab, 0xFF, ((size_t)hmask + 1u) * sizeof(uint32_t));
                memset(chain, 0xFF, (size_t)chain_size * sizeof(uint32_t));
            }
        }
        uint32_t last_token_pos = 0;
        (void)last_token_pos;
        s_pend_ctr = 0u;
        {
            static int s_pl_init = 0;
            static int s_pl_set = 0;
            static int s_pl_val = 0;
            if (!s_pl_init) {
                const char *e = ((const char *)0);
                if (e) { s_pl_set = 1; s_pl_val = atoi(e); }
                s_pl_init = 1;
            }
            s_pendlaw = s_pl_set ? s_pl_val : ((d->mode.method_class < 3) ? (int)d->mode.method_class : 99);
        }
        uha_progress_report(progress_stage, 0, usize,
                            g_a3_pass ? UHA_PROGRESS_SIZE_UNKNOWN : 0);
        while (rc == 0 && d->st.output_pos < usize) {
            int token;
            uint32_t dist, count, pos;
            int have2, emit_lit = 0, lazy_def = 0, descent_adopt = 0, in_pend_drain = 0;
            uint8_t lb;
            token = 0; dist = 0; count = 0;

            if ((uint64_t)d->st.output_pos >= progress_next) {
                uha_progress_report(progress_stage, d->st.output_pos, usize,
                                    g_a3_pass ? UHA_PROGRESS_SIZE_UNKNOWN : w.pos);
                progress_next = (uint64_t)d->st.output_pos + 65536u;
            }

            /* Insere dans les chaines toutes les positions strictement
             * avant la position courante (y compris celles couvertes par
             * le match precedent). */
            /* [A3 GATED UHA_A3_INSSTOP, DEFAUT-OFF] Le commit legacy 0x4136a0
             * n'insère QU'UNE position dans la chaîne (celle du bord de token,
             * 0x413713..0x41373e) : l'intérieur d'un match n'est jamais un nœud
             * de chaîne. Les sources intérieures que le legacy atteint quand
             * même (42-57 % de ses matches, mesuré) le sont par l'extension
             * des 12 distances récentes (0x413920), pas par la chaîne.
             * Ici : n'insérer que la position courante quand la gate est posée. */
            if (need_chain) {
                static uint32_t s_ins_prev = 0xFFFFFFFFu;
                if (alz_stop_match_insertion_enabled()) {
                    /* Un nœud par token, inséré à l'itération SUIVANTE (donc
                     * strictement avant la position courante : pas d'auto-match). */
                    if (s_ins_prev != 0xFFFFFFFFu && s_ins_prev < d->st.output_pos)
                        alz_chain_insert(hashtab, chain, plain, s_ins_prev,
                                         usize, hmask, cmask);
                    s_ins_prev = d->st.output_pos;
                    ins = d->st.output_pos;
                } else {
                    while (ins < d->st.output_pos) {
                        if (!d->in_chain || d->in_chain[ins]) {
                            alz_chain_insert(hashtab, chain, plain, ins, usize,
                                             hmask, cmask);
                        }
                        ins++;
                    }
                }
            }
            pos = d->st.output_pos;
            if (d->in_chain)
                d->in_chain[pos] = 1;
            {   /* [A3 CLSPICK_TRIG, GATED UHA_A3_CLSPICK_TRIG=<C>, DIAGNOSTIC LECTURE SEULE]
                 * Reproduit le DÉCLENCHEUR de la capture n°14 : bloc ouvert au premier pas de
                 * drain avec `pos >= [0x45cc84]`, plus l'entrée initiale à `pos 0`. Journalise la
                 * décision et l'avance ; N'ÉMET RIEN et ne change pas le parse. */
                if (s_trig_c >= 0) {
                    int fire = 0;
                    uint32_t ctr_now = s_trig_ctr;
                    if (!s_trig_started) { fire = 1; s_trig_started = 1; }
                    else if (s_trig_ctr > 0u) {
                        s_trig_ctr--;
                        if (pos >= s_trig_cc84) fire = 1;
                    }
                    if (fire && pos < usize) {
                        uint32_t rest = usize - pos;
                        uint32_t ebp  = (rest >= 0x4b00u) ? 0x3200u : rest;
                        uint32_t blen = (ebp > 0x100u) ? ebp - 0x100u : ebp;
                        uint32_t ret  = (ebp > 0x100u) ? (pos + blen) : usize;
                        unsigned long long bud = 0ull, cd = 0ull;
                        int hnt = 0;
                        int dec = alz_choose_block_literal_class(plain, pos, blen,
                                                    (int) d->st.escape_selector,
                                                    &hnt, &bud, &cd);
                        fprintf(stderr, "[CLSPICKTRIG] pos=%u rest=%u blen=%u ret=%u ctr=%u "
                                "cc84=%u cls=%u hint=%d budget=%llu cand=%llu -> %d\n",
                                (unsigned) pos, (unsigned) rest, (unsigned) blen, (unsigned) ret,
                                (unsigned) ctr_now, (unsigned) s_trig_cc84,
                                (unsigned) d->st.escape_selector, hnt, bud, cd, dec);
                        s_trig_cc84 = ret;
                    }
                }
            }
            {   /* [A3 CLSPICK, GATED UHA_A3_CLSPICK_AT=<pos[,pos...]>, DIAGNOSTIC LECTURE SEULE]
                 * Exécute la décision de classe `0x415100` portée (`alz_choose_block_literal_class`) aux
                 * positions demandées et la journalise. N'ÉMET RIEN : le flux est intact, ce
                 * mode sert à confronter le port du produit aux mesures de la capture n°12
                 * (image@0 : budget 74 061 916 / candidat 74 069 398 / refus ; mixed@30003 :
                 * accepte ; mixed@34747 : refuse). */
                static const char *s_cpat = NULL;
                static int s_cpat_init = 0;
                if (!s_cpat_init) { s_cpat = ((const char *)0); s_cpat_init = 1; }
                if (s_cpat && *s_cpat) {
                    const char *e = s_cpat;
                    unsigned p2 = 0;
                    while (sscanf(e, "%u", &p2) == 1) {
                        if (p2 == pos && pos < usize) {
                            uint32_t rest = usize - pos;
                            uint32_t bloc = (rest < 0x3200u) ? rest : 0x3200u;
                            uint32_t blen = (bloc > 0x100u) ? bloc - 0x100u : bloc;
                            unsigned long long bud = 0ull, cd = 0ull;
                            int hnt = 0;
                            int dec = alz_choose_block_literal_class(plain, pos, blen,
                                                        (int) d->st.escape_selector,
                                                        &hnt, &bud, &cd);
                            fprintf(stderr, "[CLSPICK] pos=%u blen=%u cls=%u hint=%d "
                                    "budget=%llu cand=%llu -> %d\n",
                                    (unsigned) pos, (unsigned) blen,
                                    (unsigned) d->st.escape_selector, hnt,
                                    bud, cd, dec);
                        }
                        while (*e && *e != ',') e++;
                        if (*e == ',') e++; else break;
                    }
                }
            }
            {   /* [A3 ESCSCHED] escape en bande programme (diagnostic) */
                int esel = 0;
                if (alz_escape_schedule_lookup(pos, &esel)) {
                    if (alz_encode_token_class(d, 0) != 0 ||
                        alz_encode_escape(d, esel) != 0) {
                        rc = 3;
                        break;
                    }
                }
            }
            /* [A3 CLSBLK, GATED UHA_A3_CLSBLK, defaut-OFF] CLASSE PAR BLOC des
             * classes STORE (>= 5). Mesure (capture 2026-10-28) : pour `random.bin`
             * le legacy redecide la classe a chaque bloc de 0x3200 et n'emet un
             * escape que si elle change ; la classe vaut 5 + (score > 0) avec
             * score = #{b<0x40} + #{b>=0xC0} - #{0x40..0xBF} calcule sur les OCTETS
             * DU BLOC (10 blocs/11 reproduits, dont les deux bascules 5->6 et
             * 6->0), et 0 quand le bloc <= 0x800 (pas de classificateur).
             * La geometrie du bloc est celle du legacy (0x413ea0) :
             *   bloc = min(0x3200, restant) ; len = bloc - 0x100 si bloc > 0x100.
             * Ce gate ne touche PAS `alz_next_boundary()` (frontieres 0x20000 du
             * clone, dont dependent les entrees deja bit-exactes). */
            {
                static int s_clsblk = -1;
                static uint32_t s_cls_next = 0;
                if (s_clsblk < 0) s_clsblk = ((const char *)0) ? 1 : 0;
                if (s_clsblk && d->st.escape_selector >= 5) {
                    if (pos == 0)
                        s_cls_next = 0;
                    if (pos == s_cls_next) {
                        uint32_t rest = usize - pos;
                        uint32_t bloc = (rest < 0x3200u) ? rest : 0x3200u;
                        uint32_t blen = (bloc > 0x100u) ? bloc - 0x100u : bloc;
                        int cls;
                        if (blen > 0x800u) {
                            uint32_t bi;
                            long sc = 0;
                            for (bi = 0; bi < blen; bi++) {
                                uint8_t b = plain[pos + bi];
                                sc += (b < 0x40u || b >= 0xC0u) ? 1 : -1;
                            }
                            cls = 5 + (sc > 0);
                        } else {
                            cls = 0;   /* bloc court : pas de classificateur */
                        }
                        if (cls != (int)d->st.escape_selector || (pos != 0u && d->st.escape_changed)) {
                            if (alz_encode_token_class(d, 0) != 0 ||
                                alz_encode_escape(d, cls) != 0) {
                                rc = 3;
                                break;
                            }
                        }
                        s_cls_next = pos + blen;
                    }
                }
            }
            /* [DIAGNOSTIC STALL GATED UHA_STALLDBG=N + UHA_MAXITER=M, DEFAUT-OFF,
             * NON-EMISSIF] trace pos tous les N itérés + break dur après M itérés :
             * localise si la boucle pilote FIGE (pos constant) ou avance lentement.
             * Aucun effet sans env (s_maxiter<=0 = pas de borne). */
            {
                static uint64_t s_iter = 0;
                static long s_stallk = -1, s_maxiter = -1;
                if (s_stallk < 0) {
                    const char *e = ((const char *)0);
                    const char *m = ((const char *)0);
                    s_stallk = e ? atol(e) : 0;
                    s_maxiter = m ? atol(m) : 0;
                }
                if (s_stallk > 0 || s_maxiter > 0) {
                    s_iter++;
                    if (s_stallk > 0 && (s_iter % (uint64_t)s_stallk) == 0)
                        fprintf(stderr, "[STALL] iter=%llu pos=%u\n",
                                (unsigned long long)s_iter, (unsigned)pos);
                    if (s_maxiter > 0 && (long)s_iter > s_maxiter) {
                        fprintf(stderr, "[STALL] MAXITER hit iter=%llu pos=%u usize=%u\n",
                                (unsigned long long)s_iter, (unsigned)pos, (unsigned)usize);
                        break;
                    }
                }
            }
            /* [a5-e3 sonde] fin du bloc-scoreur 1 (image.raw blk0=0x3100=12544,
             * geometrie §13.140) : dump de la graine row5 accumulee par le clone
             * sur ses LITTERAUX emis (pos<12544). Si le parse bloc1 du clone ==
             * legacy, on retrouve {d4:4272(267), dfc:112(7)} / total 4413. */
            if (seed_arena && pos >= 12544u) {
                uint32_t b5 = 5u << 8;
                fprintf(stderr,
                    "[SEED] blk1->2 pos=%u lit=%u | row5: d4 freq=%u(n=%u) "
                    "dfc freq=%u(n=%u) dfd freq=%u(n=%u) | total[5]=%u "
                    "counter[5]=%u\n[SEED] attendu legacy d4=4272(267) "
                    "dfc=112(7) dfd=0(0) total=4413\n",
                    pos, seed_nlit,
                    seed_arena->freq[b5 + 4u], seed_n4,
                    seed_arena->freq[b5 + 0xfcu], seed_nfc,
                    seed_arena->freq[b5 + 0xfdu], seed_nfd,
                    seed_arena->total[5], seed_arena->counter[5]);
                fflush(stderr);
                free(seed_arena); seed_arena = NULL;   /* dump unique */
            }
            if (d->st.output_pos >= next_boundary) {
                p3_cost = 0; p3_len = 0; p3_blocks++;
                if (gse) { gs_cost = 0; gs_len = 0; gs_blk++; }
                alz_rebuild_block_model_core(d);
                next_boundary = alz_next_boundary(usize, next_boundary,
                                                  member_ends, nmembers, &member);
                if (live_sel_mode && !((const char *)0) && pos < next_boundary) {
                    int new_sel = (int)d->st.escape_selector;
                    uint32_t blen = 0u;
                    alz_live_select_block(d, plain, next_boundary, pos, order, live_nomm,
                                       &k_state, &new_sel, &blen,
                                       &g_lmin_dens, &g_lmin_dens_cap, &g_lmin_dens_ready);
                    if (alz_encode_escape(d, new_sel) != 0) {
                        rc = 3;
                        break;
                    }
                    live_cc84 = pos + (blen ? blen : 1u);
                    g_live_blk_base = pos;
                    g_live_blk_len = blen ? blen : 1u;
                    g_live_blk_end = pos + g_live_blk_len;
                } else {
                    if (alz_encode_escape(d, (int)d->st.escape_selector) != 0) {
                        rc = 3;
                        break;
                    }
                }
            }
            if (g_oracle && pos < g_oracle->n) {
                /* [oracle-replay] force la decision match/litteral du legacy. */
                have2 = (g_oracle->kind[pos] == 1 &&
                         pos + g_oracle->cnt[pos] <= usize);
                if (have2) {
                    token = g_oracle->tok[pos];
                    dist  = g_oracle->dist[pos];
                    count = g_oracle->cnt[pos];
                }
            } else if (alz_dynamic_parse_window()) {
                /* [RE DP] decision par argmin de cout GLOBAL fenetre. tok=0
                 * => litteral. Garde la longueur entiere (adjacency-safe). */
                int dtok = 0;
                uint32_t ddist = 0, dcnt = 0;
                alz_dynamic_parse_first_move(d, plain, usize, pos, alz_dynamic_parse_window(), hashtab, chain,
                                  hmask, cmask, &dtok, &ddist, &dcnt);
                if (dtok != 0 && dcnt >= 2 && pos + dcnt <= usize) {
                    have2 = 1; token = dtok; dist = ddist; count = dcnt;
                } else {
                    have2 = 0;
                }
            } else {
                /* [pending-law UHA_PENDLAW] si un drain est en cours (s_pend_ctr>0)
                 * on FORCE have2=0 (litteral) SANS relancer le finder. */
                if (((s_pendlaw >= 0 && s_pendlaw < 3) || alz_variable_pending_drain_enabled())
                    && s_pend_ctr > 0u) {
                    s_pend_ctr--;
                    have2 = 0;
                    in_pend_drain = 1;
                } else {
                have2 = need_chain ? alz_find_match(d, plain, usize, pos, min_len, tok2_min,
                                                    hashtab, chain, hmask, cmask,
                                                    &token, &dist, &count) : 0;
                /* [GATED UHA_A3_FINDER_TRIG, DÉFAUT-OFF, TOUR 97 → INCRÉMENT 2 TOUR 98]
                 * Le candidat présenté à `pos` est l'ÉTAT DE REPORT de la porte
                 * (classe = bl, dist = prev, count = dl) - PAS le scan frais de `pos+1`.
                 * LOI MESURÉE tour 98 hors ligne sur les bruts legacy SEULS (aucune GT
                 * injectée, aucun état du clone ; jointure PAR NOM - work/a3_emit_law.py) :
                 *   eng     1 875 / 1 875 émissions = (bl, prev, dl), et al=1 sur 100 %
                 *   image     914 /   914 émissions = (bl, prev, dl), et al=1 sur 100 %
                 *   R' (dl+1) : 0 / 2 789 - scan frais (sel,cur,dh) : 0 / 2 789 -
                 *   (sel,cur,dh+1) : 2 727 / 2 789 = le port du tour 97, qui rendait le
                 *   candidat de la position SUIVANTE (eng 502 : legacy TOK3 (431,2) = le
                 *   report, le port rendait TOK2 (59,2) = le scan frais).
                 * Le report est porté par la machine de visite (a3v_*), alimentée au bon
                 * instant : visite en fin d'itération (l. 8223+) et visite n°2 après le
                 * commit sur le DERNIER OCTET COUVERT (l. 9267+), dl remis à 0 par le
                 * commit - la séquence exacte du brut (eng 497→500→501→502).
                 * La machine du clone reste entière : garde d'encodabilité, lazy_def,
                 * décideur 0x412c30 et commit d'arène (N-43 : la substitution AVAL casse).
                 * Exige ARB+TRIG (le feed fidèle). Sans env : RIEN ne change. */
                if (a3v_ft < 0)
                    a3v_ft = alz_promoted_feature_enabled("UHA_A3_FINDER_TRIG");   /* [PROMUE t138 — défaut‑ON, `=0` = l'ancien chemin] */
                if (a3v_ft && alz_visit_tracking_enabled()) {
                    if (a3v_arb < 0)
                        a3v_arb = alz_promoted_feature_enabled("UHA_A3_VISIT_ARB");   /* [PROMUE t138 — défaut‑ON, `=0` = l'ancien chemin; 5 sites cohérents] */
                    if (a3v_trig < 0)
                        a3v_trig = alz_promoted_feature_enabled("UHA_A3_VISIT_TRIG");   /* [PROMUE t138 — défaut‑ON, `=0` = l'ancien chemin] */
                    if (a3v_arb && a3v_trig) {
                        have2 = 0;
                        if (a3v_dl >= 1 && a3v_prev != 0xffffffffu && a3v_prev > 0u
                            && (uint64_t) pos + (uint64_t) a3v_dl <= (uint64_t) usize
                            && alz_m_can_encode_match(d, a3v_bl, a3v_prev,
                                                      (uint32_t) a3v_dl)) {
                            have2 = 1;
                            token = a3v_bl;
                            dist  = a3v_prev;
                            count = (uint32_t) a3v_dl;
                        }
                    }
                }
                /* [A3 NOPOS0] source = position 0 → candidat inexistant. */
                if (have2 && alz_exclude_position_zero_enabled() && dist == pos)
                    have2 = 0;
                {   /* [FALSIFIE §13.498] bypass proxy-lazy sur accept descente.
                     * Mesure : plonge la fidelite (fd 5120->256, 7002->7024) car
                     * la descente ne fait que SELECTIONNER le candidat ; la PORTE
                     * D'EMISSION est le comparateur de cout 0x412c30 (alz_lm_decide),
                     * que COSTLAZY proxyfie. Garde le signal sous UHA_LVLWALK_EMIT=1
                     * (defaut-OFF) pour reproduire la falsification. */
                    static int s_lvlemit = -1;
                    if (s_lvlemit < 0)
                        s_lvlemit = ((const char *)0) ? 1 : 0;
                    descent_adopt = s_lvlemit ? g_lvlwalk_adopt : 0;
                }
                }
                {
                    long long dbg = alz_parse_debug_position();
                    if (dbg >= 0 && (long long)pos == dbg)
                        fprintf(stderr, "[FIND] pos=%u have2=%d tok=%d dist=%u cnt=%u (min_len=%d t2=%d)\n",
                                pos, have2, token, dist, count, min_len, tok2_min);
                }
            }
            /* [a5c2f-walk GATED UHA_WALK, DEFAUT-OFF, non-effet sans env] marche
             * byte-à-byte par CARRY : on maintient une distance promue
             * `s_walk_carry` et on presente sa CONTINUATION `matchlen(pos,carry)`
             * comme candidat (DL==matchlen==c30e, prouve 6059/6059 §13.320), au
             * lieu du glouton par position. On ne RE-PROMOT la distance depuis le
             * finder glouton QUE quand la continuation meurt (matchlen<2). La
             * classe token est rederivee de la position de `carry` dans MRU
             * (tok2=recent[0], tok3=recent[1..11], tok1=distance explicite). */
            {
                static int s_wk = -1;
                static uint32_t s_walk_carry = 0u;
                if (s_wk < 0) s_wk = ((const char *)0) ? 1 : 0;
                if (s_wk) {
                    /* HYBRIDE fresh-prioritaire + carry-en-repli (§13.321 : le
                     * legacy relit le finder À CHAQUE octet, mais présente le
                     * carry quand fresh=0). MODE 0 (defaut, §13.323 = 7024) : le
                     * candidat fresh (dist du finder) est PRIORITAIRE ; le carry
                     * n'est presente que si fresh=0. UHA_WALKMODE=1 : plus long
                     * parmi {fresh, carry} ; =2 : plus long parmi {fresh, carry,
                     * tous les slots MRU}. La classe token est rederivee de la
                     * position de `use` dans le MRU. */
                    static int s_wkmode = -1;
                    static int s_wkmin = -1;
                    static int s_wkrle = -1;
                    int gz;
                    uint32_t use = 0u, dl = 0u;
                    uint32_t floor_d;
                    if (s_wkmode < 0) {
                        const char *wm = ((const char *)0);
                        s_wkmode = wm ? atoi(wm) : 0;
                    }
                    if (s_wkrle < 0) {
                        const char *wr = ((const char *)0);
                        s_wkrle = wr ? atoi(wr) : 0;   /* dist==1 admis si run>=seuil */
                        if (s_wkrle < 0) s_wkrle = 0;
                    }
                    /* [walk-candidate GATED UHA_WALKNOCARRY, DEFAUT-OFF] neutralise
                     * la propager de distance (carry) en mode fresh : teste si le
                     * sur-match recent (TOK2/TOK3 stride 2^k) vient du carry. */
                    static int s_wknocarry = -1;
                    if (s_wknocarry < 0)
                        s_wknocarry = (((const char *)0) != NULL) ? 1 : 0;
                    floor_d = 2u;
                    if (s_wkmin < 0) {
                        const char *wv = ((const char *)0);
                        s_wkmin = wv ? atoi(wv) : 2;
                        if (s_wkmin < 2) s_wkmin = 2;
                    }
                    if (pos == 0u) s_walk_carry = 0u;
                    /* [walk-candidate RLE-DETECT GATED UHA_RLEDETECT=<seuil>,
                     * DEFAUT-OFF] SURFACE un run `dist=1` (octets consecutifs
                     * identiques) comme CANDIDAT, INDEPENDAMMENT de have2 (le
                     * matcher alz_find_match ne renvoie JAMAIS dist=1, cf §13.357).
                     * Condition valide : plain[pos]==plain[pos-1] (source = octet
                     * precedent egal) ; count = longueur du run (cap 255). Puis
                     * laisses au decideur (gov) le soin d'arbitrer (qui reproduit
                     * al legacy sous les memes entrees). */
                    {
                        static int s_rlrd = -1;
                        if (s_rlrd < 0) {
                            const char *rr = ((const char *)0);
                            s_rlrd = rr ? atoi(rr) : 0;   /* seuil de run ; 0 = OFF */
                            if (s_rlrd < 0) s_rlrd = 0;
                        }
                        if (s_rlrd > 0 && pos >= 1u && pos < usize &&
                            plain[pos] == plain[pos - 1u]) {
                            uint32_t run = 1u;
                            while (pos + run < usize && plain[pos + run] == plain[pos] &&
                                   run < 255u)
                                run++;
                            if ((int)run >= s_rlrd) {
                                have2 = 1; token = 1; dist = 1u; count = run;
                                use = 1u; dl = run;
                            }
                        }
                    }
                    if (s_wkmode == 0) {
                        /* fresh : dist>=2 normal ; dist==1 (RLE) admis UNIQUEMENT si
                         * run >= UHA_WALKRLE (le legacy n'emet un RLE dist=1 que pour
                         * les longues runs ; l'admettre partout SUR-emet, cf §13.326). */
                        if (have2 && (dist >= 2u || (s_wkrle > 0 && dist == 1u))) {
                            uint32_t n = alz_plain_match_len(d, plain, usize, pos, dist);
                            uint32_t need = (dist == 1u) ? (uint32_t)s_wkrle
                                                          : (uint32_t)s_wkmin;
                            if (n > 255u) n = 255u;
                            if (n >= need) { use = dist; dl = n; s_walk_carry = dist; }
                        }
                        if (use == 0u && s_walk_carry >= floor_d && !s_wknocarry) {
                            uint32_t n = alz_plain_match_len(d, plain, usize, pos, s_walk_carry);
                            if (n > 255u) n = 255u;
                            if (n >= 2u) { use = s_walk_carry; dl = n; }
                        }
                    } else {
                        /* modes 1/2 : choisir la PLUS LONGUE continuation parmi
                         * les distances candidates (fresh/carry[/MRU]). */
                        uint32_t cands[ALZ_MAX_RECENT + 2];
                        int nc = 0, ci;
                        if (have2 && dist >= 2u) cands[nc++] = dist;
                        if (s_walk_carry >= 2u) cands[nc++] = s_walk_carry;
                        if (s_wkmode >= 2) {
                            for (gz = 0; gz < ALZ_MAX_RECENT; gz++) {
                                uint32_t r = d->st.recent_distance[gz];
                                int dup = 0;
                                if (r == 0 || r > d->mode.dict_mask) continue;
                                for (ci = 0; ci < nc; ci++) if (cands[ci] == r) { dup = 1; break; }
                                if (!dup) cands[nc++] = r;
                            }
                        }
                        for (ci = 0; ci < nc; ci++) {
                            uint32_t n = alz_plain_match_len(d, plain, usize, pos, cands[ci]);
                            if (n > 255u) n = 255u;
                            if (n >= 2u && n > dl) { dl = n; use = cands[ci]; }
                        }
                        if (use >= 2u) s_walk_carry = use;
                    }
                    if (use >= 1u && dl >= 2u) {
                        dist  = use;
                        count = dl;
                        have2 = 1;
                        if (dist == d->st.recent_distance[0])
                            token = 2;
                        else {
                            token = 1;
                            for (gz = 1; gz < ALZ_MAX_RECENT; gz++)
                                if (d->st.recent_distance[gz] == dist) {
                                    token = 3;
                                    break;
                                }
                        }
                    } else {
                        have2 = 0;
                    }
                }
            }
            /* [RE b1b] Sonde de validation ISOLEE du scorer auto-entrene.
             * UHA_WARMDBG=<pos> : dump du run RLE en pos, cout LITTERAL froid
             * (lecture seule) vs CHAUD (self-training) vs cout-match. Ne change
             * PAS l'emission. Cible : image.raw pos57 (run 14x0xE2). */
            {
                static int s_wd_init = 0;
                static long long s_wd_pos = -1;
                if (!s_wd_init) {
                    const char *wd = ((const char *)0);
                    s_wd_pos = wd ? atoll(wd) : -1;
                    s_wd_init = 1;
                }
                if (s_wd_pos >= 0 && (long long)pos == s_wd_pos) {
                    uint32_t run = 1;
                    uint32_t cold, warm, mmc, cmc, mcf;
                    while (pos + run < usize && plain[pos + run] == plain[pos])
                        run++;
                    cold = alz_literal_cost(d, plain, usize, pos, run);
                    warm = alz_bm_literal_cost_warm(d, plain, usize, pos, run);
                    /* calibration estimateur fidèle : cout-match modele (bits
                     * equivalents = /4680) vs cout des `run` litteraux. */
                    mmc = alz_match_model_cost(d, 1, 1, run);
                    cmc = (4680u * (alz_floor_log2(run + 1u) + 4u) * (uint32_t)alz_match_cost_scale()) >> 8;
                    mcf = have2 ? alz_match_model_cost(d, token, dist, count) : ~0u;
                    fprintf(stderr,
                        "[WARM] pos=%u byte=%02X run=%u esc=%d cold=%u warm=%u "
                        "| have2=%d tok=%d dist=%u cnt=%u\n"
                        "[MCAL] RLE(1,1,%u): model=%u(%.1fbits) crude=%u | "
                        "lits=%u(%.1fbits) | gain=%d | FIND tok=%d model=%u\n",
                        pos, plain[pos], run, (int)d->st.escape_changed,
                        cold, warm, have2, token, dist, count,
                        run, mmc, (double)mmc / 4680.0, cmc,
                        cold, (double)cold / 4680.0, (int)(cold - mmc),
                        token, mcf);
                    fflush(stderr);
                }
            }
            /* [RE b2c] Sonde vrai-codier : UHA_MCOST=<pos> mesure le cout REEL
             * en bits du match RLE (1,dist=1,run) que le legacy emet ici vs les
             * `run` litteraux. Ne mute NI d NI w (clone scratch). */
            {
                static int s_mc_init = 0;
                static long long s_mc_pos = -1;
                if (!s_mc_init) {
                    const char *mc = ((const char *)0);
                    s_mc_pos = mc ? atoll(mc) : -1;
                    s_mc_init = 1;
                }
                if (s_mc_pos >= 0 && (long long)pos == s_mc_pos) {
                    uint32_t run = 1;
                    while (pos + run < usize && plain[pos + run] == plain[pos])
                        run++;
                    alz_trace_match_cost(d, plain, usize, pos, 1, 1, run, "RLE");
                    if (have2 && token == 1 && dist != 1)
                        alz_trace_match_cost(d, plain, usize, pos, token, dist,
                                         count, "FIND");
                }
            }
            /* [RE b3 sonde (a)+(b)] gate de budget par classe, lecture seule.
             * Log q brut (avant clamp) + u/byte + verdict allow pour cls 1..4.
             * N'empeche PAS l'emission : observe seulement si le gate Garderait
             * le match (attendu sur image.raw pos57 : allow=1 pour le RLE d1). */
            if (p3e && (pos == p3tgt || (pos & 0x1FFFu) == 0u)) {
                uint32_t qraw = p3_len ? (uint32_t)((p3_cost / p3_len) / 585ull) : 0u;
                uint32_t upb  = p3_len ? (uint32_t)(p3_cost / p3_len) : 0u;
                fprintf(stderr,
                    "[P3] blk=%u pos=%u runlen=%u q=%u(%u u/b) have2=%d tok=%d d=%u c=%u"
                    " | allow c1=%d c2=%d c3=%d c4=%d | r[0]=%u r[1]=%u r[2]=%u r[3]=%u\n",
                    p3_blocks, pos, p3_len, qraw, upb, have2, token, dist, count,
                    alz_parse_budget_allows_match(d, p3_cost, p3_len, 1),
                    alz_parse_budget_allows_match(d, p3_cost, p3_len, 2),
                    alz_parse_budget_allows_match(d, p3_cost, p3_len, 3),
                    alz_parse_budget_allows_match(d, p3_cost, p3_len, 4),
                    d->st.recent_distance[0], d->st.recent_distance[1],
                    d->st.recent_distance[2], d->st.recent_distance[3]);
                fflush(stderr);
            }
            /* cumul block-so-far du cout SSE des octets couverts par la position
             * (1 si litteral, count si match) — miroir de la somme par byte du
             * scorer (a) §13.46. Alz_literal_cost est LECTURE SEULE (predict only). */
            if (p3e) {
                uint32_t ncov = (have2 && count >= 2u) ? count : 1u;
                if (pos + ncov > usize)
                    ncov = usize - pos;
                p3_cost += (uint64_t)alz_literal_cost(d, plain, usize, pos, ncov);
                p3_len += ncov;
            }
            /* [RE (a) incrément 1] Argmin d'ordre par fenêtre : score chaque
             * ordre de contexte 1..6 sur la fenêtre de bloc écoulée, log le
             * coût cumulé par ordre + l'ordre gagnant. Valide que l'argmin
             * (a) VARIE réellement (préalable au câblage d'émission). Gated
             * UHA_P3A, LECTURE SEULE (alz_delta2_span_cost ne mute ni d ni l'output). */
            {
                static const char *pa = NULL;
                static int painit = 0;
                if (!painit) { pa = ((const char *)0); painit = 1; }
                if (pa && (pos == (uint32_t)atoi(pa) || (pos & 0x3FFFu) == 0u)
                    && pos > 16u) {
                    uint32_t bstart = (pos > 0x2000u) ? (pos - 0x2000u) : 0u;
                    uint64_t cc[7];
                    uint64_t best = ~(uint64_t)0;
                    int k, bi = 0;
                    for (k = 1; k <= 6; k++) {
                        cc[k] = alz_delta2_span_cost(plain, usize, bstart, pos, k);
                        if (cc[k] && cc[k] < best) { best = cc[k]; bi = k; }
                    }
                    fprintf(stderr,
                        "[P3A] pos=%u win=[%u,%u) o1=%llu o2=%llu o3=%llu "
                        "o4=%llu o5=%llu o6=%llu | ARGMIN=o%d (cls=%d)\n",
                        pos, bstart, pos,
                        (unsigned long long)cc[1], (unsigned long long)cc[2],
                        (unsigned long long)cc[3], (unsigned long long)cc[4],
                        (unsigned long long)cc[5], (unsigned long long)cc[6],
                        bi, bi);
                    fflush(stderr);
                }
            }
            /* [exp A / UHA_TRUEPARSE] Decision match-vs-litteral par VRAIS
             * bits (scratch-coder fidele, side-aware). Encodeur-only : ne
             * touche jamais l'emission reelle, seulement le CHOIX emettre ou
             * non le match candidat. Si le match ne gagne pas (mbits >=
             * lbits+margin), on force un litteral en pos. */
            if (alz_true_cost_parse_enabled() && have2 && count >= 2) {
                /* [exp A v1] Decision vrai-cote sur le match LE PLUS LONG
                 * trouve (pas de raccourcissement : raccourcir un match RLE
                 * cree une adjacency match->litteral-meme-octet qui viole
                 * l'invariant d'exclusion predb du bm-side -> encode invalide).
                 * On n'emets le match que si ses BITS REELS battent strictement
                 * ceux des litteraux couverts (mbits < lbits - margin).
                 * Resultat mesure : 7222 o > defaut 7052 -> le vrai-cote LOCAL
                 * (greedy) est SOUS-OPTIMAL ; seul un parse GLOBAL (block-argmin
                 * + gate budget legacy, ou DP) reproduit le legacy. Gated. */
                uint64_t mb = 0, lb = 0;
                alz_measure_match_and_literal_bits(d, plain, usize, pos, token, dist, count, &mb, &lb);
                if (mb + (uint64_t)(s_trueparse_margin < 0 ? 0 : s_trueparse_margin) >= lb)
                    emit_lit = 1;
            }
            /* [A5.3-i COSTTALLY, GATED, NON-ÉMISSIF] Matrice coût-fidèle vs décision legacy
             * sur le bloc1. ref = g_oracle (forcing → mesure TP/FN à l'état legacy) sinon
             * g_amref (non-forcing UHA_ARGMIN → clone greedy, mesure FP/TN = RETENUE).
             * Aucun effet sur l'émission. */
            const alz_oracle *ct_ref = g_oracle ? g_oracle : g_amref;
            if (ct_on && ct_ref && pos < 12544u && pos < ct_ref->n && have2 && count >= 2u &&
                pos + count <= usize) {
                uint64_t mb = 0, lb = 0;
                int legacy_match = (ct_ref->kind[pos] == 1);
                int sl, lbk;
                alz_measure_match_and_literal_bits(d, plain, usize, pos, token, dist, count, &mb, &lb);
                /* slot de récence courant de `dist` dans recent[] (12 = absent) + bucket longueur. */
                sl = ALZ_MAX_RECENT;
                for (int z = 0; z < ALZ_MAX_RECENT; z++)
                    if (d->st.recent_distance[z] == dist) { sl = z; break; }
                lbk = (count <= 3u) ? 0 : (count <= 7u) ? 1 : (count <= 15u) ? 2 : 3;
                if (ct_ref == g_oracle) {          /* forcé : état legacy → dist. des vrais matchs */
                    if (legacy_match) { lg_slot[sl]++; lg_len[lbk]++; }
                } else {                            /* non-forcé : candidats clone → table pour K/L */
                    rg_tbl[sl][lbk][legacy_match ? 1 : 0]++;
                }
                if (legacy_match) {
                    if (mb < lb) {
                        ct_tp++; ct_tp_under += (lb - mb);
                        if (token < 4) ct_tp_tok[token]++;
                        ct_tp_slot[sl]++; ct_tp_len[lbk]++;
                        if (sl == ALZ_MAX_RECENT) { if (count <= 7u) ct_tp_ns++; else ct_tp_nl++; }
                        else { if (count <= 7u) ct_tp_es++; else ct_tp_el++; }
                    } else { ct_fn++; ct_fn_over += (mb - lb); }
                } else {
                    if (mb < lb) {
                        ct_fp++; ct_fp_save += (lb - mb);
                        if (token < 4) ct_fp_tok[token]++;
                        ct_fp_slot[sl]++; ct_fp_len[lbk]++;
                        if (sl == ALZ_MAX_RECENT) { if (count <= 7u) ct_fp_ns++; else ct_fp_nl++; }
                        else { if (count <= 7u) ct_fp_es++; else ct_fp_el++; }
                    } else { ct_tn++; ct_tn_save += (mb - lb); }
                }
            }
            /* [A5.3-l RECENCYGATE-LEGACY, GATED UHA_RECENCYGATE, NON-ÉMISSIF] Sur l'état
             * legacy PROPRE, joint slot×len×kind : kind=1 = match legacy (oracle) ;
             * kind=0 = LIT legacy mais finder de base PROPOSE un match (cible de veto).
             * finder de base = lecture seule (ne mute ni d ni l'émission). */
            if (rgprobe_on && g_oracle && pos < 12544u && pos < g_oracle->n) {
                int sl2 = ALZ_MAX_RECENT, lbk2, kind2 = -1;
                uint32_t cdist = 0, ccount = 0;
                if (g_oracle->kind[pos] == 1) {
                    if (have2 && count >= 2u && pos + count <= usize) {
                        kind2 = 1; cdist = dist; ccount = count;
                    }
                } else {
                    int ftok = 0; uint32_t fd = 0, fc = 0;
                    if (alz_find_match(d, plain, usize, pos, min_len, tok2_min,
                                       hashtab, chain, hmask, cmask, &ftok, &fd, &fc)
                        && fc >= 2u && pos + fc <= usize) {
                        kind2 = 0; cdist = fd; ccount = fc;
                    }
                }
                if (kind2 >= 0) {
                    for (int z = 0; z < ALZ_MAX_RECENT; z++)
                        if (d->st.recent_distance[z] == cdist) { sl2 = z; break; }
                    lbk2 = (ccount <= 3u) ? 0 : (ccount <= 7u) ? 1 : (ccount <= 15u) ? 2 : 3;
                    lt_tbl[sl2][lbk2][kind2]++;
                }
            }
            /* [A5.3-m FINDERDBG, GATED, NON-ÉMISSIF] finder de base (pur) vs vrais matchs legacy
             * + classes des cibles de veto. N'émet rien, ne mute ni d (chemin par défaut). */
            if (fd_on && g_oracle && pos < 12544u && pos < g_oracle->n) {
                int ftok = 0; uint32_t fd = 0, fc = 0;
                if (!la_built) {   /* table des prochains départs-de-match legacy (strictement > p) */
                    int32_t nxt = -1;
                    if (!la_next) la_next = (int32_t *)malloc(12544u * sizeof(int32_t));
                    if (la_next) {
                        for (int p = 12543; p >= 0; p--) {
                            la_next[p] = nxt;
                            if ((uint32_t)p < g_oracle->n && g_oracle->kind[p] == 1) nxt = p;
                        }
                        la_built = 1;
                    }
                }
                int ffound = alz_find_match(d, plain, usize, pos, min_len, tok2_min,
                                            hashtab, chain, hmask, cmask, &ftok, &fd, &fc)
                             && fc >= 2u && pos + fc <= usize;
                int inrec = 0;
                for (int z = 0; z < ALZ_MAX_RECENT; z++)
                    if (d->st.recent_distance[z] == fd) { inrec = 1; break; }
                if (g_oracle->kind[pos] == 1) {
                    uint32_t odist = g_oracle->dist[pos], ocount = g_oracle->cnt[pos];
                    int otok = g_oracle->tok[pos];
                    fd_lmatch++;
                    if (ftok == otok) fd_tokmatch++;
                    if (!ffound) fd_miss++;
                    else if (fd == odist) {
                        if (fc == ocount) fd_same_eq++;
                        else if (fc > ocount) fd_same_long++;
                        else fd_same_short++;
                    } else {
                        fd_diff++;
                        if (fc > ocount) fd_diff_long++;
                        else if (fc < ocount) fd_diff_short++;
                        else fd_diff_eqlen++;
                        if (!inrec) fd_diff_new++;   /* le finder saute sur une distance NON récente */
                        if (fdump) fprintf(fdump, "D %u f=%u/%d/%u o=%u/%u/%d inrec=%d\n",
                                           pos, fd, ftok, fc, odist, ocount, otok, inrec);
                    }
                } else if (ffound) {                 /* cible de veto : finder propose, legacy LIT */
                    fb_veto++;
                    if (!inrec) fb_new++;
                    else if (fc <= 7u) fb_exist_short++;
                    else fb_exist_long++;
                    if (fdump) fprintf(fdump, "V %u f=%u/%d/%u inrec=%d\n",
                                       pos, fd, ftok, fc, inrec);
                    /* [A5.3-n] distance au prochain départ-de-match legacy après pos. */
                    if (la_next) {
                        int32_t q = la_next[pos];
                        uint32_t dlt = (q >= 0) ? (uint32_t)(q - (int32_t)pos) : 0xFFFFFFFFu;
                        if (q < 0) la_none++;
                        else if (dlt == 1u) la_d1++;
                        else if (dlt <= 4u) la_d2_4++;
                        else if (dlt <= 8u) la_d5_8++;
                        else if (dlt <= 16u) la_d9_16++;
                        else if (dlt <= 64u) la_d17_64++;
                        else la_d65p++;
                        if (q >= 0 && (uint64_t)fc > (uint64_t)(q - (int32_t)pos)) la_steal++;
                    }
                }
            }
            /* [a5c2e COSTFLUSH sonde GATED, LECTURE SEULE, non-émissif] Corrèle la
             * règle coût mc<lc avec la VRAIE décision legacy (flush) sur TOUTES les
             * positions. Sous oracle-replay le clone visite les positions legacy. */
            if (cfdump && g_oracle && pos < g_oracle->n) {
                int kind = (g_oracle->kind[pos] == 1) ? 1 : 0;
                int ptok = 0; uint32_t pdist = 0, pcount = 0;
                if (kind) {
                    ptok = g_oracle->tok[pos]; pdist = g_oracle->dist[pos];
                    pcount = g_oracle->cnt[pos];
                } else {
                    alz_find_match(d, plain, usize, pos, min_len, tok2_min,
                                   hashtab, chain, hmask, cmask,
                                   &ptok, &pdist, &pcount);
                    if (pcount < 2u || pos + pcount > usize) pcount = 0;
                }
                if (pcount >= 2u) {
                    uint32_t mc = alz_match_model_cost(d, ptok, pdist, pcount);
                    uint32_t lc = alz_bm_literal_cost_warm(d, plain, usize, pos, pcount);
                    uint64_t tb_m = 0, tb_l = 0;
                    if (pos < 12544u)   /* block0 : vrai-codage coteux mais exact */
                        alz_measure_match_and_literal_bits(d, plain, usize, pos, ptok, pdist, pcount,
                                      &tb_m, &tb_l);
                    fprintf(cfdump, "%u %d %d %u %u %u %u %llu %llu\n",
                            pos, kind, ptok, pdist, pcount, mc, lc,
                            (unsigned long long)tb_m, (unsigned long long)tb_l);
                } else {
                    fprintf(cfdump, "%u %d 0 0 0 0 0 0 0\n", pos, kind);
                }
            }
            /* Lazy matching (t14b) : si le match en pos+1 est plus long,
             * emettre un litteral en pos et lui laisser la place.
             * [a5c2c FALSIFIÉ] : câbler la porte 0x413530 en lookahead 1-PAS
             * (pos vs pos+1) grossit l'archive (7038 -> 7081) : le pending legacy
             * avance OCTET PAR OCTET (multi-d defers), pas une comparaison unique,
             * et l'approximation slot=0xff sur-declenche les vetos. Exigence du
             * scan-par-octet+pending complet (port du walker 0x412f70/0x41301c). */
            if (need_chain && have2 && count < 255 && pos + 1 < usize && !descent_adopt && !alz_true_cost_parse_enabled() && !g_oracle && !alz_dynamic_parse_window() && !alz_minimum_cost_parse_enabled() && !alz_true_cost_argmin_enabled()) {
                int t2;
                uint32_t d2, c2;
                static int s_lazyfix = -1;

                alz_chain_insert(hashtab, chain, plain, pos, usize,
                                 hmask, cmask);
                ins = pos + 1;
                /* [GATED UHA_LAZYFIX, defaut-OFF, non-emissif sans env] BUG
                 * mechanistique : le look-ahead appelle alz_find_match(pos+1)
                 * alors que d->st.window_pos == pos. alz_plain_match_len() lit la
                 * source via window[(window_pos - dist + n) & mask] (l.219-224) :
                 * avec base=pos au lieu de pos+1, toute lecture n<dist est DECALÉE
                 * d'une position -> match factice ~0. La sonde standalone (TRAJDUMP)
                 * n'a pas ce defaut car elle pose window_pos=q avant find(q)
                 * (l.2562) : find(257) y renvoie 84/256. Consequence : le lazy ne
                 * se declenche JAMAIS in-loop -> le clone ne differe jamais un match
                 * court la ou le legacy le fait (sur-emissions FP, cf §13.409-410).
                 * Branche else = comportement d'origine STRICT (defaut-OFF garanti). */
                if (s_lazyfix < 0)
                    s_lazyfix = ((const char *)0) ? 1 : 0;
                /* [finder-port GATED UHA_LAZYCOST, défaut-OFF] Le legacy ne
                 * diffère un match RÉCENT (TOK2/TOK3, bon marché) au profit d'une
                 * distance EXPLICITE éloignée (TOK1, chère) QUE si cette dernière est
                 * STRICTEMENT MOINS CHÈRE au modèle (l'arbre de distance est remboursé
                 * par la longueur). À 1448 TOK2 d256 c5 est gardé vs TOK1 d1023 c8
                 * (chère). Le lazy du clone comparait en LONGUEUR pure → sur-différait.
                 * UHA_LAZYREC=<marge> = variante empirique (proxy de coût par gain de
                 * longueur) conservée pour comparaison. §13.474. */
                {
                    static int s_lazyrec = -1, s_lazycost = -1;
                    if (s_lazyrec < 0)
                        s_lazyrec = ((const char *)0) ? atoi(((const char *)0)) : -1;
                    if (s_lazycost < 0)
                        s_lazycost = ((const char *)0) ? 1 : 0;
                    #define LAZY_SUPPRESS(sup_, c2_, cnt_, t2_, tok_, dist_, d2_) do { \
                        (sup_) = 0; \
                        if ((tok_ == 2 || tok_ == 3) && (t2_) == 1) { \
                            if (s_lazyrec >= 0 && (int)(c2_) - (int)(cnt_) < s_lazyrec) \
                                (sup_) = 1; \
                            if (s_lazycost) { \
                                uint32_t cur_c = alz_match_model_cost(d, tok_, dist_, cnt_); \
                                uint32_t la_c  = alz_match_model_cost(d, 1, d2_, c2_); \
                                if (!(la_c < cur_c)) (sup_) = 1; \
                            } \
                        } \
                    } while (0)
                    int lz_r = -1, lz_sup = -1;   /* [A3] trace du verdict lazy */
                    if (s_lazyfix) {
                        uint32_t save_wp_la = d->st.window_pos;
                        int r, sup;
                        d->st.window_pos = pos + 1;
                        r = alz_find_match(d, plain, usize, pos + 1, min_len, tok2_min,
                                          hashtab, chain, hmask, cmask, &t2, &d2, &c2);
                        if (r && alz_exclude_position_zero_enabled() && d2 == pos + 1)
                            r = 0;
                        d->st.window_pos = save_wp_la;
                        LAZY_SUPPRESS(sup, c2, count, t2, token, dist, d2);
                        lz_r = r; lz_sup = sup;
                        if (r && (int)c2 >= (int)count + lazy && !sup)
                            { emit_lit = 1; lazy_def = 1; }
                    } else {
                        int sup, rr = alz_find_match(d, plain, usize, pos + 1, min_len, tok2_min,
                                                    hashtab, chain, hmask, cmask, &t2, &d2, &c2);
                        if (rr && alz_exclude_position_zero_enabled() && d2 == pos + 1)
                            rr = 0;
                        LAZY_SUPPRESS(sup, c2, count, t2, token, dist, d2);
                        lz_r = rr; lz_sup = sup;
                        if (rr && (int)c2 >= (int)count + lazy && !sup)
                            { emit_lit = 1; lazy_def = 1; }
                    }
                    {
                        static int s_lzt = -2;
                        if (s_lzt == -2) {
                            const char *e = ((const char *)0);
                            s_lzt = e ? atoi(e) : -1;
                        }
                        if (s_lzt >= 0 && (int)pos == s_lzt)
                            fprintf(stderr, "[LZ] pos=%u cnt=%u t2=%d d2=%u c2=%u marge=%d rr=%d sup=%d emit_lit=%d\n",
                                (unsigned)pos, (unsigned)count, t2, (unsigned)d2,
                                (unsigned)c2, lazy, lz_r, lz_sup, emit_lit);
                    }
                    #undef LAZY_SUPPRESS
                }
                {
                    long long dbg = alz_parse_debug_position();
                    if (dbg >= 0 && (long long)pos == dbg)
                        fprintf(stderr, "[LAZY] pos=%u cnt=%u -> c2=%u d2=%u lazy=%d emit_lit=%d\n",
                                pos, count, c2, d2, lazy, emit_lit);
                }
            }
            /* [PORT pending GATED UHA_COSTLAZY=K, DEFAUT-OFF] approx. du walker
             * pending 0x412f70 : diffèrement MULTI-PAS borné. Quand un match-candidat
             * existe en pos, regarder jusqu'a K octets plus loin un match STRICTEMENT
             * plus long ; si trouvé, différer (emettre un litteral en pos) et laisser
             * la boucle externe avancer octet-par-octet (reproduit l'avance pending).
             * Le 1-pas LAZYFIX ne voit pas 956 (a 2 pas de 954) ; ici K>=2 le voit.
             * v1 = critere LONGUEUR (ck>count). Ne s'execute QUE si l'env est pose.
             * Interdit quand un autre arbitre global est actif (preserver leur test). */
            {
                static int s_cl_k = -1;
                if (s_cl_k < 0) {
                    const char *e = ((const char *)0);
                    s_cl_k = e ? atoi(e) : 0;
                }
                if (s_cl_k > 0 && have2 && count >= 2 && count < 255 && pos + 1 < usize
                    && !descent_adopt
                    && !alz_true_cost_parse_enabled() && !g_oracle && !alz_dynamic_parse_window() && !alz_minimum_cost_parse_enabled()
                    && !alz_true_cost_argmin_enabled()) {
                    int kk;
                    static int s_cgate = -1;
                    static int s_cglit = -2;
                    static int s_reach = -2;
                    uint32_t cost_cur;
                    static int s_tiny = -2;
                    static int s_margin = -2;
                    if (s_cgate < 0)
                        s_cgate = (((const char *)0) != NULL) ? 1 : 0;
                    if (s_cglit < 0)
                        s_cglit = (((const char *)0) != NULL) ? 1 : 0;
                    if (s_reach < 0)
                        s_reach = (((const char *)0) != NULL) ? 1 : 0;
                    if (s_tiny < 0)
                        s_tiny = (((const char *)0) != NULL) ? 1 : 0;
                    if (s_margin < 0)
                        s_margin = (((const char *)0) != NULL) ? 1 : 0;
                    static int s_costpri = -2;
                    if (s_costpri < 0)
                        s_costpri = (((const char *)0) != NULL) ? 1 : 0;
                    cost_cur = s_cgate ? alz_match_model_cost(d, token, dist, count) : 0u;
                    for (kk = 1; kk <= s_cl_k && (uint32_t)pos + (uint32_t)kk < usize; kk++) {
                        int tf;
                        uint32_t df, cf;
                        uint32_t save_wp = d->st.window_pos;
                        int rf;
                        d->st.window_pos = pos + (uint32_t)kk;
                        rf = alz_find_match(d, plain, usize, pos + (uint32_t)kk, min_len,
                                            tok2_min, hashtab, chain, hmask, cmask,
                                            &tf, &df, &cf);
                        d->st.window_pos = save_wp;
                        /* [REACH] le bon discriminant n'est PAS la longueur brute du
                         * match futur (sur-differement en 1191) mais le gain de PORTee :
                         * différer ne vaut que si le match en pos+kk FINIT plus LOIN que
                         * le match courant, i.e. kk+cf > count (couvre au-dela de pos+count).
                         * 954 : 2+9=11>4 differer ; 1231 : 1+3=4>2 differer ;
                         * 1191 : aucun match kk<=2 n'atteint >1194 -> flusher. */
                        /* [COSTPRI GATED UHA_COSTLAZY_COSTPRI] le legacy diffère un
                         * match MÊME vers plus COURT (3237 c4 -> 3238 c3@d511 récent
                         * moins cher) : le gate réel est le COÛT, pas la longueur. On
                         * ignore alors le portail `cf>count` et on ne garde que la
                         * comparaison de coût (portail CG/CGLIT en aval). Défaut-OFF. */
                        int len_ok = s_reach ? ((uint32_t)kk + cf > count) : (cf > count);
                        if (s_costpri)
                            len_ok = 1;
                        if (rf && cf >= 2 && len_ok) {
                            /* [MARGIN GATED] marge lazy classique : le match futur doit
                             * DEPASSER le courant de plus que le gap parcouru, i.e.
                             * cf > count + kk (le gain net de couverture apres paiement
                             * des kk litteraux doit etre strictement positif). Exempte
                             * count<=2 (cas TINY). Corrige le sur-differement 1364 :
                             * descente da d9 d8 d7 -> gain marginal, cf<=count+kk -> flush. */
                            if (s_margin && count >= 3
                                && cf <= count + (uint32_t)kk)
                                continue;
                            /* [portail cout GATED UHA_COSTLAZY_CG] ne differer que si
                             * le match futur est AUSSI strictement moins cher au modele
                             * (evite le sur-differement du critere-longueur seul, FN). */
                            if (s_cgate) {
                                uint32_t cost_fut = alz_match_model_cost(d, tf, df, cf);
                                if (s_tiny && count <= 2) {
                                    /* [TINY] un match-candidat de 2 octets ne vaut
                                     * rarement un token : différer au profit d'un
                                     * match plus long proche, SANS exiger coût
                                     * moindre (cas 1231 : c2 -> c3). */
                                } else if (s_cglit) {
                                    /* [CGLIT] penaliser le cout des kk litteraux payes
                                     * pour differer : ne différer que si
                                     * cost_fut + lit(pos,kk) < cost_cur. */
                                    uint32_t lit_k = alz_bm_literal_cost_warm(
                                        d, plain, usize, pos, (uint32_t)kk);
                                    if (cost_fut == ~(uint32_t)0
                                        || (uint64_t)cost_fut + lit_k >= cost_cur)
                                        continue;
                                } else {
                                    if (cost_fut == ~(uint32_t)0 || cost_fut >= cost_cur)
                                        continue;
                                }
                            }
                            emit_lit = 1;
                            lazy_def = 1;
                            break;
                        }
                    }
                }
            }
            /* [a5-e PRE-PAS scratch GATED] tally porte vs decision clone (ne mute
             * RIEN) ; q = gs_cost/gs_len/585 du bloc ECOULE (hors position courante).
             * UPDATE gs_cost/gs_len APRES lecture du verdict (miroir « allow match
             * maintenant » du legacy). */
            if (gse || bgate) {
                uint32_t ncov = (have2 && count >= 2u && pos + count <= usize)
                                ? count : 1u;
                if (pos + ncov > usize)
                    ncov = usize - pos;
                if (have2 && count >= 2u && pos + count <= usize) {
                    int allow = alz_parse_budget_allows_match(d, gs_cost, gs_len, 3);
                    int clone_match = !emit_lit;   /* have2 vrai ici */
                    if (bgate) {
                        /* [a5-c] le budget/aging bloc GOUVERNE lit-vs-match :
                         * allow=0 -> litteralise ; allow>=0 (dont -1 depart,
                         * blklen==0) -> emet le match deja choisi par le finder. */
                        if (allow == 0)
                            emit_lit = 1;
                        else
                            emit_lit = 0;
                    }
                    if (p1_on && p1g_ready) {
                        uint64_t sig; uint32_t bl;
                        int b = alz_reference_block_cost_at(pos, &sig, &bl);
                        if (b >= 0 && bl) {
                            int allow_t = alz_parse_budget_allows_match(d, sig, bl, 3);
                            p1_cand++;
                            if (allow_t) p1_true_allow++; else p1_true_deny++;
                            if (allow_t != allow) p1_vs_proxy_flip++;
                            if (g_oracle && pos < g_oracle->n) {
                                int legacy_match = (g_oracle->kind[pos] == 1);
                                if (allow_t == legacy_match) p1_legacy_agree++;
                                else p1_legacy_diff++;
                            }
                        }
                    }
                    if (allow && !clone_match) {
                        gs_flip_match++;                 /* lit->match : plus PETIT */
                        if (pos < 12544u) gs_flip_match_b1++;
                    } else if (!allow && clone_match) {
                        gs_flip_lit++;                   /* match->lit : plus GROS */
                        if (pos < 12544u) gs_flip_lit_b1++;
                    } else {
                        gs_agree++;
                    }
                    if (cm_on) {
                        int allow_t = alz_parse_budget_allows_match(d, cm_units_blk, cm_blklen, 3);
                        uint32_t q_p = gs_len ? (uint32_t)((gs_cost / gs_len) / 585ull) : 0u;
                        if (q_p > 10u) q_p = 10u;
                        cm_cand++;
                        if (q_p >= 10u) cm_q_proxy10++;
                        if (cm_q_true_const >= 10u) cm_q_true10++;
                        if (allow_t != allow) cm_flip_allow++;
                        if (allow_t && !clone_match) cm_flip_match++;
                        else if (!allow_t && clone_match) cm_flip_lit++;
                        else cm_agree++;
                    }
                } else {
                    gs_nomatch++;                        /* pas de match candidat */
                }
                gs_cost += (uint64_t)alz_literal_cost(d, plain, usize, pos, ncov);
                gs_len  += ncov;
            }
            /* [P1.1 GATED UHA_ARGMIN, LECTURE SEULE, non-émissif] Sur un DÉPART
             * de match LEGACY (kind[pos]==1) que le clone visite en pos : évalue
             * la regle H1 = coût_token(otok,odist,ocnt) < Σlittéraux(pos,ocnt),
             * NOTÉS SUR L'ÉTAT CHAUD live de d (alz_match_model_cost +
             * alz_bm_literal_cost_warm, unités 4680*bits comparables). Tally le
             * RAPPEL de la regle vs le legacy. Ne mute NI d NI l'émission. */
            if (am_on && pos < g_amref->n && g_amref->kind[pos] == 1 &&
                pos + g_amref->cnt[pos] <= usize) {
                uint32_t otok = (uint32_t)g_amref->tok[pos];
                uint32_t odist = g_amref->dist[pos], ocnt = g_amref->cnt[pos];
                uint32_t mc = alz_match_model_cost(d, (int)otok, odist, ocnt);
                uint32_t lc = alz_bm_literal_cost_warm(d, plain, usize, pos, ocnt);
                /* [A1 longueur] raw = oavail a odist ; enc = max codable au tok. */
                {
                    uint32_t raw = alz_plain_match_len(d, plain, usize, pos, odist);
                    int enc = alz_best_encodable_len(d, (int)otok, odist, raw);
                    if (ocnt == raw) am_raw_eq++;
                    if (ocnt == (uint32_t)enc) am_enc_eq++;
                    if (ocnt > raw) am_longer++;
                    else if (ocnt < raw) {
                        uint32_t dd = raw - ocnt;
                        am_shorter++;
                        am_hist[dd > 7u ? 7u : dd]++;
                    }
                    am_raw_sum += raw; am_cnt_sum += ocnt;
                }
                /* [A2/A4 choix de classe] énumère les candidats match sur
                 * l'état LEGACY (sous forcing) : TOK2=slot0, TOK3=slots 1..11
                 * (m_short_slot_for), RLE dist1, TOK1 chaîne. Deux règles :
                 *   R_cost = argmin coût-token ; R_len = max-longueur, tie-break coût. */
                {
                    struct { int tk; uint32_t dist; int len; uint32_t cost; }
                        cd[ALZ_MAX_RECENT + 2];
                    int nc = 0, s, k, ncmax = (int)(sizeof cd / sizeof cd[0]);
                    int wt = 0, wlt = 0, wl = 0, wtlen = 0;
                    uint32_t wd = 0, wc = ~(uint32_t)0, wld = 0, wlc = ~(uint32_t)0;
                    for (s = 0; s < ALZ_MAX_RECENT && nc < ncmax; s++) {
                        uint32_t r = d->st.recent_distance[s];
                        int tk = (s == 0) ? 2 : 3, cm = (s == 0) ? 2 : 4, el;
                        uint32_t n, c;
                        if (r == 0 || r > d->mode.dict_mask) continue;
                        n = alz_plain_match_len(d, plain, usize, pos, r);
                        el = alz_best_encodable_len(d, tk, r, n);
                        if (el < cm) continue;
                        c = alz_match_model_cost(d, tk, r, (uint32_t)el);
                        if (c == ~(uint32_t)0) continue;
                        cd[nc].tk = tk; cd[nc].dist = r; cd[nc].len = el; cd[nc].cost = c; nc++;
                    }
                    {
                        uint32_t n = alz_plain_match_len(d, plain, usize, pos, 1u);
                        int el = alz_best_encodable_len(d, 1, 1u, n);
                        if (el >= 3 && nc < ncmax) {
                            uint32_t c = alz_match_model_cost(d, 1, 1u, (uint32_t)el);
                            if (c != ~(uint32_t)0) {
                                cd[nc].tk = 1; cd[nc].dist = 1; cd[nc].len = el; cd[nc].cost = c; nc++;
                            }
                        }
                    }
                    {
                        uint32_t dd = 0, n = alz_chain_find_longest(d, plain, usize, pos,
                                                           hashtab, chain, hmask, cmask, &dd);
                        if (n >= 3 && dd != 1u && nc < ncmax) {
                            int el = alz_best_encodable_len(d, 1, dd, n);
                            if (el >= 3) {
                                uint32_t c = alz_match_model_cost(d, 1, dd, (uint32_t)el);
                                if (c != ~(uint32_t)0) {
                                    cd[nc].tk = 1; cd[nc].dist = dd; cd[nc].len = el; cd[nc].cost = c; nc++;
                                }
                            }
                        }
                    }
                    for (k = 0; k < nc; k++) {                 /* R_cost (récence = ordre) */
                        if (cd[k].cost < wc) { wc = cd[k].cost; wt = cd[k].tk; wd = cd[k].dist; wtlen = cd[k].len; }
                    }
                    for (k = 0; k < nc; k++) {                 /* R_len (plus long, tie coût) */
                        if (cd[k].len > wl || (cd[k].len == wl && cd[k].cost < wlc)) {
                            wl = cd[k].len; wlc = cd[k].cost; wlt = cd[k].tk; wld = cd[k].dist;
                        }
                    }
                    if (wt == 0) am_cls_nocand++;
                    else if ((uint32_t)wt == otok && wd == odist) am_cls_match++;
                    else {
                        am_cls_wrong++;
                        if (otok < 4) am_otok_h[otok]++;
                        if ((uint32_t)wt < 4) am_wtok_h[wt]++;
                        if (otok == 3) {
                            if (wt == 3) am_t3_nocand++;
                            else if (odist == d->st.recent_distance[1]) am_t3_eqr1++;
                            else if (odist == d->st.recent_distance[0]) am_t3_eqr0++;
                            else am_t3_other++;
                        }
                        /* [A4 sonde] vrais bits d'émission : la classe du legacy
                         * est-elle RÉELLEMENT moins chère que la nôtre ? */
                        if (cf_on && wt != 0 && wtlen > 0 &&
                            pos + ocnt <= usize &&
                            pos + (uint32_t)wtlen <= usize) {
                            uint64_t mo = 0, lo = 0, mw = 0, lw = 0;
                            alz_measure_match_and_literal_bits(d, plain, usize, pos, (int)otok, odist, ocnt, &mo, &lo);
                            alz_measure_match_and_literal_bits(d, plain, usize, pos, wt, wd, (uint32_t)wtlen, &mw, &lw);
                            cf_div++; cf_sum_o += mo; cf_sum_w += mw;
                            if (mo < mw) cf_oracle_lower++;
                            else if (mw < mo) cf_ours_lower++;
                            else cf_tie++;
                            if (ocnt > (uint32_t)wtlen) cf_oracle_longer++;
                            else if (ocnt == (uint32_t)wtlen) cf_same_len++;
                        }
                    }
                    if (wlt != 0 && (uint32_t)wlt == otok && wld == odist) am_cls_match_len++;
                }
                am_eval++;
                if (mc == ~(uint32_t)0) {
                    am_cantcode++;
                } else if (mc < lc) {
                    am_accept++;
                    if (pos < 12544u) am_accept_b1++;
                } else {
                    am_miss++;
                    if (pos < 12544u) am_miss_b1++;
                }
            }
            /* [A5.3-t8 GATED UHA_LM413530] Porte lit<->match fidele 0x413530,
             * miroir de l'arbre decode & VALIDÉ live (2998/2999, §13.218).
             * DecIDEUR UNIQUE quand activé et qu'aucun overlay (oracle/dp/tp/am)
             * ne tourne. Met à jour l'état croisé à CHAQUE item (miroir wrapper,
             * y compris sur les candidats rejetés). Défaut OFF : RIEN ne change. */
            if (lm_on && !g_oracle && !alz_dynamic_parse_window() && !alz_true_cost_parse_enabled() && !alz_minimum_cost_parse_enabled()) {
                /* [a5c2d ECHELLE LEGACY] Le registre legacy DH=[0x45ecb6] du
                 * SELECT 0x413920 est (longueur_encodee - 1), Prouve sur TOUTES
                 * les 1375 emissions du ground-truth (finder_full.log) : img_len
                 * == DL(p) == DH(p)+1, donc dh_legiste = count-1 (a5c_traj.csv
                 * 4403/4403 vetos meme-distance avec delta clone-legacy == +1).
                 * La porte 0x413530 et ses tables (dl<2, gap, bucket) sont
                 * VALIDees sur CETTE echelle (sim_413530.py 2998/2999 sur
                 * cap_s3k.log = DH bruts). Nourrir la porte avec count (1-based)
                 * sur-decale dh de +1 -> dl<dh declenche trop d'acceptations de
                 * match (les 28354 vetos RLE/meme-distance). `lm_dl` transporte
                 * donc la valeur -1 (regime de la position precedente du scan). */
                int dh = have2 ? (int)count - 1 : 0;
                int cls, slot;
                uint32_t s6c;
                int al;
                if (have2) {
                    s6c = dist;
                    if (token == 1) { cls = 1; slot = 0xff; }
                    else if (token == 2) { cls = 2; slot = 0; }
                    else { cls = 3; slot = 0xff;
                           for (lm_sl = 1; lm_sl < ALZ_MAX_RECENT; lm_sl++)
                               if (d->st.recent_distance[lm_sl] == dist) {
                                   slot = lm_sl; break;
                               }
                         }
                } else { cls = 1; slot = 0xff; s6c = 0xffffffffu; }
                al = alz_lazy_match_gate(lm_dl, lm_bl, dh, slot, cls,
                                       s6c, lm_s8c, lm_prevslot);
                /* [GATED UHA_A3_GATE17=<f>, LECTURE SEULE, défaut-OFF] entrées RÉELLES
                 * de la porte 0x413530 (`dl bl dh slot cls s6c s8c prevslot -> al`)
                 * confrontées aux globales legacy mesurées (capture n°17). */
                {
                    static FILE *g17 = NULL;
                    static int g17i = -1;
                    if (g17i < 0) {
                        const char *gp = ((const char *)0);
                        g17i = 0;
                        if (gp && *gp) { g17 = fopen(gp, "w"); g17i = g17 ? 1 : 0; }
                    }
                    if (g17)
                        fprintf(g17, "%u\t%d\t%d\t%d\t%d\t%d\t%u\t%u\t%d\t%d\n",
                                (unsigned) pos, lm_dl, lm_bl, dh, slot, cls,
                                s6c, lm_s8c, lm_prevslot, al);
                }
                /* [a5-c2 AUTOCORRECTION via ASM 0x41302e] La polarite DIRECTE
                 * est la bonne : `cmp [0x45ecb5],0; je 0x412fde` = chemin du
                 * LITTERAL (edx=4 token), donc [0x45ecb5]=al !=0 <=> EMET le
                 * match. Coherents avec sim_413530.py (al=1 accept, valide
                 * 2998/2999 §13.218). Le `al` est lu a L'ENTREE de la porte
                 * (dl=[0x45ecbe]=dh du CANDIDAT de la position precedente du
                 * SCAN lazy, PAS du match emis precedent) : d'ou l'artefact du
                 * standalone a5c_gatetest.py (nourri des prev* d'emission).
                 *emit_lit = (al == 0) ? 1 : 0;  // direct : al==1 -> emet match */
                {
                    static int s_lm_inv = -2;
                    if (s_lm_inv == -2)
                        s_lm_inv = (((const char *)0) != NULL) ? 1 : 0;
                    if (s_lm_inv)
                        emit_lit = (al != 0) ? 1 : 0;   /* [PROBE] polarite inverse */
                    else
                        emit_lit = (al == 0) ? 1 : 0;   /* direct (defaut porte) */
                }
                lm_dl = dh; lm_s8c = s6c; lm_bl = cls; lm_prevslot = slot;
            }
            /* [§13.513 GATED UHA_LAZY413530, défaut-OFF, exige LMGovern] La porte
             * 0x413530 est un FILTRE PRÉ-décideur (PAS l'émetteur) : elle décide si
             * la position ATTEINT le décideur 0x412c30 ou est DIFÉRÉE (LIT avance 1 +
             * carry tampon 0x4136a0). Preuve c30d : pos 954/955 AUCUNE ligne (difFérées
             * AVANT décideur) ; 3238/5120 ligne présente alR=1 (décideur émet). Ici on
             * ne remplace DONC PAS le verdict d'émission : on pose seulement
             * `lazy_def = (al==0)` (defer), que LAZYPRI appliquera PAR-DESSUS le
             * décideur. Mutuellement exclusif du bloc-décideur lm_on (éviter double
             * carry). Sans env : RIEN ne change (lazy_def reste posé par LAZYFIX). */
            {
                int s_lazy413530 = alz_lazy_gate_experiment_enabled();
                /* [DEFER13 OBS, GATED défaut-OFF] calcule
                 * la gate 0x413530 AU-DESSUS du véhicule LMGovern (lm_on=1) mais ne
                 * pose NI lazy_def NI lm_cur_* : DUMP PUR pour vérifier la loi #13
                 * (defer@256 OUI / defer@678 NON) avec le candidat RÉELLEMENT surfacé
                 * (le finder DEF sous-surface → dl=0@678, gate aveugle). */
                int s_obs413530 = alz_lazy_gate_trace_enabled();
                int s_defer13 = alz_deferred_match_enabled();
                /* [DEFER13 §13.640, GATED défaut-OFF] la gate FIDÈLE 0x413530 pose
                 * lazy_def AUSSI sous lm_on (véhicule no_trie), pour vetosser le
                 * décideur quand le legacy DIFFÈRE (C1 : flag==0 → LIT même si
                 * st=1/`je accept`). Le carry `lm_cur_*` reste réservé au chemin
                 * d'origine (!lm_on) pour éviter tout double-carry. */
                int g413530_assign = (s_lazy413530 && !lm_on);   /* carry d'origine */
                int g413530_defer  = g413530_assign || s_defer13; /* pose lazy_def */
                if (!in_pend_drain && (g413530_defer || s_obs413530) && !g_oracle && !alz_dynamic_parse_window()
                    && !alz_true_cost_parse_enabled() && !alz_minimum_cost_parse_enabled()) {
                    /* [§13.523 LOI look-ahead] dl=cnt(P) courant, dh=cnt(P+1)
                     * look-ahead, s8c=dist(P), s6c=dist(P+1), echelle BRUTE.
                     * cls=cls(candidat P+1), bl=cls(candidat P) ; slot/prevslot idem.
                     * Le finder est PUR (lecture seule) ; window_pos=pos+1 pendant la
                     * sonde (lecon LAZYFIX) pour eviter le decalage source. */
                    int cls = 1, slot = 0xff, al;
                    uint32_t s6c = 0xffffffffu;
                    int dh = 0;
                    int dh_faithful = 0;   /* [FINDER_GATE] dh vient du pipeline fidele */
                    static int s_ftg = -1;
                    if (s_ftg < 0) {
                        if (a3v_ft < 0)
                            a3v_ft = alz_promoted_feature_enabled("UHA_A3_FINDER_TRIG");   /* [PROMUE t138 — défaut‑ON, `=0` = l'ancien chemin] */
                        s_ftg = (a3v_ft && alz_matchfinder_gate_enabled()) ? 1 : 0;
                    }
                    if (!(s_ftg && alz_visit_tracking_enabled() && (uint32_t) pos + 1u < usize)) {
                        uint32_t la_c = 0, la_d = 0; int la_t = 0;
                        if (pos + 1 < usize) {
                            uint32_t save_wp = d->st.window_pos;
                            d->st.window_pos = pos + 1;
                            /* [§13.686 GATED UHA_LAZY413530_WARM, defaut-OFF, NET- ZERO]
                             * Le look-ahead de la porte 0x413530 porte sur le scan REEL de
                             * la position SUIVANTE (pos+1) : a ce moment-la le scan a deja
                             * TRAITE `pos` (insert chaine + octet dans la fenetre). Le find
                             * synthetique de block2 tourne avec chaine/fenetre echauffes
                             * seulement jusqu'a pos-1 -> RATE le match auto-recouvrant
                             * (RLE dist=1) de pos+1 (p.ex. @954 : legacy dh=count(955)=5
                             * via d1 RLE, clone trouve count(955)=4 d256). On RECHAUFFE
                             * donc `pos` exactement comme le ferait l'iteration suivante
                             * (insert chain + window[pos]=plain[pos]) puis on RESTAURE
                             * (3 slots) pour PRESERVER la non-regression (mutation nulle). */
                            static int s_lawarm = -1;
                            if (s_lawarm < 0)
                                s_lawarm = alz_promoted_feature_enabled("UHA_LAZY413530_WARM");
                            int r;
                            if (s_lawarm) {
                                /* [§13.687 CORRECTION] Le bloc LAZYFIX (l.4096-4103) a DEJA
                                 * insere `pos` dans la chaine (ins=pos+1) dans la MEME
                                 * iteration, avant block2. Ne PAS re-inserer : la
                                 * re-insertion posait chain[pos]=hashtab[h]=pos
                                 * (boucle-sur-elle-meme) et SEVRAIT la marche depuis les
                                 * sources profondes (ex. @1348 : la chaine ne remontait
                                 * plus a 582/d767 -> lookahead claque d255c5 au lieu de
                                 * d767c11). On remplit SEULEMENT la FENETRE en pos (source
                                 * dist=1 du run pos+1, non encore ecrite par l'emission)
                                 * puis on RESTAURE. window_pos est deja pose a pos+1.
                                 * Le run RLE (dist=1) passe par la fenetre, pas la chaine
                                 * -> @954 reste couvert sans re-insertion. */
                                uint32_t mask = d->mode.dict_mask;
                                uint8_t  sv_w = d->window[pos & mask];
                                d->window[pos & mask] = plain[pos];
                                r = alz_find_match(d, plain, usize, pos + 1, min_len,
                                                   tok2_min, hashtab, chain, hmask, cmask,
                                                   &la_t, &la_d, &la_c);
                                d->window[pos & mask] = sv_w;
                            } else {
                                r = alz_find_match(d, plain, usize, pos + 1, min_len,
                                                   tok2_min, hashtab, chain, hmask, cmask,
                                                   &la_t, &la_d, &la_c);
                            }
                            d->st.window_pos = save_wp;
                            if (!r || la_c < 2u || (uint64_t)pos + 1 + la_c > (uint64_t)usize)
                                la_c = 0;
                        }
                        dh = (int)la_c;
                        if (la_c >= 2u) {
                            s6c = la_d;
                            if (la_t == 1) { cls = 1; slot = 0xff; }
                            else if (la_t == 2) { cls = 2; slot = 0; }
                            else { cls = 3; slot = 0xff;
                                   for (lm_sl = 1; lm_sl < ALZ_MAX_RECENT; lm_sl++)
                                       if (d->st.recent_distance[lm_sl] == la_d) {
                                           slot = lm_sl; break;
                                       }
                                 }
                        } else { cls = 1; slot = 0xff; s6c = 0xffffffffu; }
                    }
                    /* courant (P) : dl=count, bl/prevslot/s8c = cls/slot/dist du courant */
                    int dl_cur = have2 ? (int)count : 0;
                    int bl_cur; uint32_t s8c_cur; int pslot_cur;
                    if (have2) {
                        s8c_cur = dist;
                        if (token == 1) { bl_cur = 1; pslot_cur = 0xff; }
                        else if (token == 2) { bl_cur = 2; pslot_cur = 0; }
                        else { bl_cur = 3; pslot_cur = 0xff;
                               for (lm_sl = 1; lm_sl < ALZ_MAX_RECENT; lm_sl++)
                                   if (d->st.recent_distance[lm_sl] == dist) {
                                       pslot_cur = lm_sl; break;
                                   }
                             }
                    } else { bl_cur = 1; pslot_cur = 0xff; s8c_cur = 0xffffffffu; }
                    /* [SOUS-GATE `UHA_A3_FINDER_GATE`, DÉFAUT-OFF, TOUR 98 incrément 3]
                     * les quatre entrees « look-ahead » de la porte emissive (dh/cls/
                     * slot/s6c) sont prises sur le SCAN FIDELE de `pos+1` (arbitre 0x413920
                     * + feed 0x413a60 + raffineur 0x4137a0 : 0 ecart en lockstep, §9) et
                     * non sur le finder du clone. Mesure tour 98, eng 502 : le look-ahead
                     * du clone rend dh=4 cls=1 slot=ff s6c=1f5 la ou le fidele rend
                     * dh=1 cls=2 slot=0 s6c=3b (= le brut champ a champ) - donc l'al
                     * émissif et le veto de diffeere etaient calcules sur de fausses
                     * entrees. Les quatre autres (dl_cur/bl_cur/s8c_cur/pslot_cur) viennent
                     * deja du REPORT porte par la machine de visite sous FINDER_TRIG.
                     * Le crochet PENDDESC (re-imposition du raffineur, dh_gate force >= 1)
                     * est ETEINT ici : il ferait double-emploi avec le pipeline fidele,
                     * qui applique deja plafonds/descente/seuil. Exige FINDER_TRIG+ARB+TRIG.
                     * [PROMUE tour 138 — DÉFAUT‑ON, échappatoire `UHA_A3_FINDER_GATE=0`] : le
                     * produit `a3v_ft && FINDER_GATE` reste la condition (FINDER_TRIG n'est pas
                     * encore promue — voir le bilan ; la porte ne s'ouvre donc QUE si la
                     * condition amont est elle‑même active). */
                    if (s_ftg && alz_visit_tracking_enabled() && (uint32_t) pos + 1u < usize) {
                        int f_cls = 1, f_slot = 0xff, f_cnt = 0;
                        uint32_t f_dist = 0xffffffffu;
                        alz_scan_match_visit(d, plain, usize, (uint32_t) pos + 1u, min_len,
                                 tok2_min, hashtab, chain, hmask, cmask,
                                 &f_cls, &f_slot, &f_dist, &f_cnt);
                        dh = f_cnt; cls = f_cls; slot = f_slot; s6c = f_dist;
                        dh_faithful = 1;
                    }
                    {
                        const int ecbb = alz_lazy_state_bucket_enabled();
                        uint32_t pend = ecbb ? dist : s6c;
                        int buck = ecbb ? (int) s_ecbb : pslot_cur;
                        int dh_gate = dh;
                        if (alz_pending_refinement_enabled() && !dh_faithful) {
                            int g = dh - dl_cur;
                            if (cls == 1 && g > 0 && g < 6) {
                                uint32_t thr = AlzA3RefineThr[g * 4
                                                + alz_recent_slot_bucket(pslot_cur)];
                                if (s6c >= thr)
                                    dh_gate = 1;
                            }
                            if (dh_gate < 1)
                                dh_gate = 1;
                        }
                        /* ⚠ N‑43 (tour 96, MESURÉ NÉGATIF, code retiré) : remplacer ici les
                         * neuf entrées ET le candidat (have2/token/dist/count) par le pipeline
                         * fidèle casse l'émission : hello.txt 135→823 o (div en 24), code.c et
                         * eng roundtrip NON, records.bin 97 629→155 719 o, et 6 entrées sans
                         * archive (erreur du codeur). Cause : le candidat du clone est lié au
                         * reste de sa machine (commit d'arène, classes de distance, vtab, Decideur);
                         * un remplacement a posteriori laisse ces etats sur l'ancien candidat.
                         * La porte fidèle doit donc devenir le CHOIX du finder lui-meme (site
                         * amont, avec son propre appel d'encodabilité), pas un surcouplage en
                         * aval. Baseline gardee : UHA_LAZY413530 seul = corpus INCHANGÉ (10/12). */
                        /* [UHA_A3_PREVDIST] s8c = distance du site PRÉCÉDENT
                         * (0x45cb8c), pas la courante. Sentinelle 0xffffffff =
                         * l'init de `[0x45cb6c]` au premier site. */
                        static uint32_t a3_prev_dist = 0xffffffffu;
                        static uint32_t a3_prev_pos = 0xffffffffu;
                        if (a3_prev_pos == 0xffffffffu || pos <= a3_prev_pos)
                            a3_prev_dist = 0xffffffffu;
                        al = alz_lazy_match_gate(dl_cur, bl_cur, dh_gate, slot, cls,
                                              pend, alz_previous_distance_gate_enabled() ? a3_prev_dist
                                                                  : s8c_cur, buck);
                        if (alz_previous_distance_gate_enabled()) {
                            a3_prev_dist = have2 ? dist : 0xffffffffu;
                            a3_prev_pos = pos;
                        }
                    }
                    {
                        static int s_swap = -1;
                        if (s_swap < 0)
                            s_swap = (((const char *)0) != NULL) ? 1 : 0;
                        if (s_swap)
                            al = alz_lazy_match_gate(dh, cls, dl_cur, pslot_cur, bl_cur,
                                                  s8c_cur, s6c, slot);
                    }
                    if (g413530_defer)
                        lazy_def = (al == 0) ? 1 : 0;   /* al==1 → passe au décideur */
                    /* [A3 UHA_A3_VISIT, DÉFAUT-OFF, JUGEMENT DE TRAJECTOIRE] visite de
                     * l'item en `pos` : le porte consomme le report de la visite
                     * précédente (état interne a3v_*) et le SCAN brut de `pos+1`
                     * (dh/cls/slot/s6c du bloc OBS, sans lifting PENDDESC/PREVDIST).
                     * Zéro effet sur emit_lit. */
                    /* [A3 UHA_A3_VISIT] la visite de l'item en `pos` : le porte consomme le
                     * report de la visite precedente (etat interne a3v_*) et le SCAN brut de
                     * `pos+1`. ZERO effet sur emit_lit. NOTE (tour 95) : un branchement
                     * DIRECT du verdict `al` sur l'emission a ete tente puis RETIRE - la
                     * porte 0x413530 est un FILTRE PRE-DECIDEUR (§13.513), pas un emetteur :
                     * `al!=0` means « la position atteint 0x412c30 », l'emission restant
                     * tranchee au cout par le decIDEUR. Voie correcte = nourrir les ENTREES
                     * du bloc ci-dessous avec le pipeline fidele, laisser la machinerie
                     * existante (defer + decIDEUR) faire l'emission. */
                    if (alz_visit_tracking_enabled()) {
                        if (!dh_faithful && (a3v_legscan || a3v_recf || a3v_arb)) {
                            /* entree `p+1` refaite par le scan legacy (arbitre),
                             * pour juger la classe D du tour 91 sur la meme voie
                             * que la visite n°2. */
                            int lc = 1, ls = 0xff, ln = 0;
                            uint32_t ld = 0xffffffffu;
                            if ((uint32_t) pos + 1u < usize)
                                alz_scan_match_visit(d, plain, usize, (uint32_t) pos + 1u,
                                         min_len, tok2_min, hashtab, chain,
                                         hmask, cmask, &lc, &ls, &ld, &ln);
                            alz_record_match_visit(d, plain, usize, (uint32_t) pos, ln, lc, ls, ld);
                        } else
                            alz_record_match_visit(d, plain, usize, (uint32_t) pos, dh, cls, slot, s6c);
                    }
                    {
                        static int s_gdbg = -1;
                        static FILE *s_gf = NULL;
                        if (s_gdbg < 0) {
                            const char *e = ((const char *)0);
                            const char *o = ((const char *)0);
                            /* [OBS] la valeur de UHA_LAZY413530_OBS est un CHEMIN → dump
                             * par position (LECTURE SEULE, non-émissif) ; prime sur DBG. */
                            if (o && strchr(o, '/')) { s_gdbg = 1; s_gf = fopen(o, "w"); }
                            else {
                                s_gdbg = e ? 1 : 0;
                                /* [§13.521 GATED full-traj] si la valeur est un CHEMIN
                                 * (contient '/'), dump exhaustif par position (LECTURE
                                 * SEULE, non-émissif) pour recoupement champ-à-champ vs
                                 * la capture legacy gate_pos3. Sinon : stderr pos<80. */
                                if (s_gdbg && e && strchr(e, '/'))
                                    s_gf = fopen(e, "w");
                            }
                        }
                        if (s_gf)
                            fprintf(s_gf,
                                "pos=%u dl=%d bl=%d dh=%d slot=%d cls=%d"
                                " s6c=%x s8c=%x pslot=%x al=%d defer=%d\n",
                                (unsigned)pos, dl_cur, bl_cur, dh, slot, cls,
                                (unsigned)s6c, (unsigned)s8c_cur, pslot_cur,
                                al, (al == 0) ? 1 : 0);
                        else if (s_gdbg && (int)pos < 80)
                            fprintf(stderr,
                                "[G413530] pos=%u dl=%d bl=%d dh=%d slot=%d cls=%d"
                                " s6c=%x s8c=%x pslot=%x -> al=%d defer=%d\n",
                                (unsigned)pos, dl_cur, bl_cur, dh, slot, cls,
                                (unsigned)s6c, (unsigned)s8c_cur, pslot_cur,
                                al, (al == 0) ? 1 : 0);
                    }
                    /* [§13.518] Ne PAS commiter le carry ici : le commit (avec
                     * reset dl=0 si emission) a lieu apres le decideur, quand
                     * emit_lit est connu. On memorise seulement le courant. */
                    if (g413530_assign) {
                        lm_cur_dh = dh; lm_cur_s6c = s6c; lm_cur_cls = cls;
                        lm_cur_slot = slot; lm_cur_set = 1;
                    }
                }
            }
            /* [A3 UHA_A3_VISIT] la visite n°2 du match est émise juste après le
             * commit, dans la branche d'émission du MATCH (voir plus bas). */
            /* [a5c2f-c-proxybud-wire GATED UHA_LMINDUMP, DEFAUT-OFF, ORACLE-ONLY,
             * LECTURE SEULE, NON-EMISSIF, NE MUTE RIEN] Dump des champs SCALAIRES
             * de lm_in (decideur flush 0x412c30) produits from-clone, par pos,
             * pour recoupement champ-a-champ vs la capture legacy c30e.tsv.
             * Sous forcing UHA_ORACLE, le clone visite les positions legacy et
             * have2/token/dist/count portent le choix force => les scalaires qui
             * en derivent (arg/DL/dh/bb/S8c) doivent tomber pile. But : prouver
             * la plomberie des scalaires AVANT d'investir dans les flux
             * v/sm/bud/cx/ce/loop (etat persistant requis). */
            {
                static FILE *s_mid = NULL;
                static int s_mid_init = -1;
                if (s_mid_init < 0) {
                    const char *me = ((const char *)0);
                    s_mid_init = (me && g_oracle) ? 1 : 0;
                    if (s_mid_init && me)
                        s_mid = fopen(me, "w");
                    if (s_mid)
                        fprintf(s_mid,
                            "pos\targ\tDL\tDH\tdh\tbb\tbc\tS8c\tpend\tw16\toff\tkey\tcx\tce\tsm_live\tbud_live\tloop_live\tseeds\n");
                }
                if (s_mid) {
                    int m_arg = alz_token_class_index_ro(d);
                    int m_slot = 0xff;
                    uint32_t m_w16, m_off, m_key;
                    uint32_t m_base = 0, m_sm_live = 0, m_bud_live = 0;
                    /* [WALKER par-octet] Le decideur legacy 0x412c30 opere sur le
                     * CANDIDAT SCANNE par le finder a CHAQUE position, MEME quand
                     * la decision finale est un litteral. Sous oracle le clone ne
                     * peuple token/dist/count que sur les matchs -> on relance ici
                     * le finder (PUR, non-emissif, comme les sondes cfdump/found)
                     * pour exposer le candidat scanne independamment de l'emission. */
                    int ftok = 0;
                    uint32_t fd = 0, fc = 0;
                    int fh = alz_find_match(d, plain, usize, pos, min_len, tok2_min,
                                            hashtab, chain, hmask, cmask,
                                            &ftok, &fd, &fc)
                                 && fc >= 2u && pos + fc <= usize;
                    int z;
                    if (fh && ftok == 2) m_slot = 0;
                    else if (fh && ftok == 3) {
                        for (z = 1; z < ALZ_MAX_RECENT; z++)
                            if (d->st.recent_distance[z] == fd) { m_slot = z; break; }
                    }
                    m_w16 = (uint32_t)plain[pos]
                          | ((pos + 1 < usize ? (uint32_t)plain[pos + 1] : 0u) << 8);
                    /* [a5c2f-c-dump-fixes] Base de bloc LEGACY pour l'index
                     * circulaire `off` : table blpos[6] des 6 blocs de scoring
                     * (§13.140/1107). base = plus grand blpos STRICTEMENT < pos
                     * (la position-frontiere elle-meme reste sur la base du bloc
                     * precedent : c30e off(12544)=12544, off(12545)=1). lim = len
                     * du bloc courant ([0x45cb5c]). */
                    {
                        static const uint32_t s_blpos[6] = {0x0000u, 0x3100u, 0x620cu,
                                                           0x931cu, 0xc4ffu, 0xff00u};
                        static const uint32_t s_blen[6]  = {0x3100u, 0x3100u, 0x3100u,
                                                           0x3100u, 0x3a01u, 0x100u};
                        uint32_t s_base = 0, s_lim = s_blen[0];
                        int bk;
                        if (g_nblk > 0) {          /* [A3 BLKCHAIN] chaîne réelle */
                            int lo = 0, hi = g_nblk - 1, best = 0;
                            while (lo <= hi) {      /* dernier base STRICTEMENT < pos */
                                int mid = (lo + hi) / 2;
                                if (g_blkpos[mid] < pos) { best = mid; lo = mid + 1; }
                                else hi = mid - 1;
                            }
                            s_base = g_blkpos[best]; s_lim = g_blklen[best];
                        } else {
                            for (bk = 0; bk < 6; bk++)
                                if (s_blpos[bk] < pos) { s_base = s_blpos[bk]; s_lim = s_blen[bk]; }
                        }
                        m_base = s_base;
                        m_off = (pos - s_base) & d->mode.dict_mask;
                        m_key = (fc + m_off < s_lim) ? (fc + m_off) : s_lim;
                    }
                    /* [a5c2f-c-cxce LIVE] cx/ce = couts modele (symbole-match /
                     * escape) de la LIGNE de classe courante, derives du modele
                     * d'emission `token_class[arg]` (miroir 0x45c308), via la
                     * primitive AlzSseMap[(freq<<14)/total] (0x43f154). Formule
                     * EXACTE lue du simulateur live sim412c30.py l.150-155 :
                     *   total=w[5] ; freq=w[dh+1]-w[dh] ; ce_freq=total-w[4]
                     *   cx=cost(freq,total) ; ce=cost(ce_freq,total).
                     * LECTURE SEULE (aucun effet modele/emission) ; etat aligne
                     * sur l'oracle (lockstep modele prouve 7002). dh borne a 1..3
                     * (TOK1/2/3) pour garder l'indice w[dh+1] <= 5. */
                    uint32_t m_cx = 0, m_ce = 0;
                    {
                        const uint16_t *tc = d->token_class[m_arg];
                        uint32_t tot = tc[5];
                        int di = (ftok >= 1 && ftok <= 3) ? ftok : 0;
                        uint32_t fsym = di >= 1
                            ? (uint32_t)((uint32_t)tc[di + 1] - tc[di]) & 0xFFFFu
                            : 0u;
                        uint32_t fes = ((uint32_t)tot - tc[4]) & 0xFFFFu;
                        uint32_t pi = tot ? ((fsym << 14) / tot) : 16384u;
                        uint32_t pe = tot ? ((fes << 14) / tot) : 16384u;
                        if (pi > 16384u) pi = 16384u;
                        if (pe > 16384u) pe = 16384u;
                        m_cx = (uint32_t) AlzSseMap[pi];
                        m_ce = (uint32_t) AlzSseMap[pe];
                    }
                    /* [a5c2f-c-lmin-asm] sm_live = SUM dens[off,key) (index bloc
                     * relatif -> absolu via m_base) ; bud_live = SUM dens[pos-256..pos)
                     * (proxy anneau 256, §13.246). Source = g_lmin_dens (UHA_LMINLIVE).
                     * Validation offline : sm_live==sm_capturé (c30e col32) block0. */
                    if (g_lmin_dens_ready) {
                        uint32_t j;
                        for (j = m_off; j < m_key && (m_base + j) < usize; j++)
                            m_sm_live += g_lmin_dens[m_base + j];
                        for (j = (pos >= 256u ? pos - 256u : 0u); j < pos; j++)
                            m_bud_live += g_lmin_dens[j];
                    }
                    /* [a5c2f-c-govern-loop VALIDATION] chain loop_live (meme
                     * walker que la gouvernance) pour recoupement offline vs la
                     * capture legacy c30e col `loop` (join pos). Sous oracle l'etat
                     * modele == legacy => teste le walker pur (graine last_byte +
                     * c2=cout-escape(cls)). LECTURE SEULE, non-émissif. */
                    char loopbuf[640];
                    {
                        const uint8_t *mc = alz_lm_mapcls_table();
                        uint32_t b = (uint32_t)d->st.literal_mode;   /* = [0x45ECC9] (prouve 100% §13.316) */
                        uint32_t steps = (fc > 1u) ? (fc - 1u) : 0u;
                        int li, off = 0;
                        loopbuf[0] = '\0';
                        for (li = 0; (uint32_t)li < steps && li < 64; li++) {
                            uint32_t cls = mc[b & 0xFFu];
                            const uint16_t *w2 = d->token_class[(cls < 66u) ? cls : 0u];
                            uint32_t t2 = w2[5];
                            uint32_t f2 = ((uint32_t)t2 - w2[4]) & 0xFFFFu;
                            uint32_t p2 = t2 ? ((f2 << 14) / t2) : 16384u;
                            uint32_t c2;
                            if (p2 > 16384u) p2 = 16384u;
                            c2 = (uint32_t) AlzSseMap[p2];
                            off += snprintf(loopbuf + off, sizeof(loopbuf) - (size_t)off,
                                            "%s%u:%u", li ? "," : "", (unsigned)cls, (unsigned)c2);
                            if (off < 0 || (size_t)off >= sizeof(loopbuf)) break;
                            if (cls == 0u) break;
                            b = cls;
                        }
                    }
                    fprintf(s_mid, "%u\t%d\t%u\t%d\t%d\t%d\t%d\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%s\t%u,%u,%u,%u,%u,%u,%u\n",
                            (unsigned) pos, m_arg, (unsigned) fc, (int) (fc ? fc - 1 : 0),
                            ftok, m_slot, d->mode.method_class,
                            (unsigned) (fh ? fd : 0xffffffffu),
                            (unsigned) d->st.repeat_run, m_w16, m_off, m_key,
                            (unsigned) m_cx, (unsigned) m_ce,
                            (unsigned) m_sm_live, (unsigned) m_bud_live, loopbuf,
                            (unsigned) d->st.last_byte, (unsigned) d->st.prev_byte,
                            (unsigned) d->st.literal_mode, (unsigned) d->st.match_flag_byte,
                            (unsigned) d->st.last_match_tail, (unsigned) d->st.escape_selector,
                            (unsigned) d->st.prev_delta);
                }
            }
            /* [a5c2f-c-replace GATED UHA_LMCOSTDUMP, DEFAUT-OFF, ORACLE-ONLY,
             * LECTURE SEULE, NON-EMISSIF] Par pos, expose les DEUX candidats en
             * competition (TOK1 glouton long vs meilleur recent TOK2/3) avec
             * leur ALZ MATCH MODEL COST REEL, pour determiner le discriminateur
             * legacy (argmin cout) offline vs c30e. Ne mute ni d ni l'emission. */
            {
                static FILE *s_cd = NULL;
                static int s_cd_init = -1;
                if (s_cd_init < 0) {
                    const char *ce = ((const char *)0);
                    s_cd_init = (ce && g_oracle) ? 1 : 0;
                    if (s_cd_init && ce) s_cd = fopen(ce, "w");
                    if (s_cd)
                        fprintf(s_cd, "pos\tt1d\tt1l\tt1c\trk\trd\trl\trc\tlo\thi\tgap\tt1lit\n");
                }
                if (s_cd) {
                    uint32_t maxenc = usize - pos, t1d = 0, t1l = 0, t1c = ~0u;
                    uint32_t rd = 0, rl = 0, rc = ~0u; int rk = 0, sl;
                    if (maxenc > 255u) maxenc = 255u;
                    {
                        uint32_t n1 = alz_plain_match_len(d, plain, usize, pos, 1u);
                        uint32_t cd = 0, cn;
                        int e1, ec;
                        if (n1 > maxenc) n1 = maxenc;
                        e1 = alz_best_encodable_len(d, 1, 1u, (int)n1);
                        if (e1 >= 2) { t1l = (uint32_t)e1; t1d = 1u; }
                        cn = alz_chain_find_longest(d, plain, usize, pos, hashtab, chain,
                                            hmask, cmask, &cd);
                        if (cn > maxenc) cn = maxenc;
                        ec = alz_best_encodable_len(d, 1, cd, (int)cn);
                        if (ec >= 2 && (uint32_t)ec > t1l) { t1l = (uint32_t)ec; t1d = cd; }
                        if (t1l >= 2) t1c = alz_match_model_cost(d, 1, t1d, t1l);
                    }
                    for (sl = 0; sl < ALZ_MAX_RECENT; sl++) {
                        uint32_t r = d->st.recent_distance[sl];
                        int tok = (sl == 0) ? 2 : 3; int e;
                        uint32_t n;
                        if (r == 0 || r > d->mode.dict_mask) continue;
                        n = alz_plain_match_len(d, plain, usize, pos, r);
                        if (n > maxenc) n = maxenc;
                        e = alz_best_encodable_len(d, tok, r, (int)n);
                        if (e >= 2 && (uint32_t)e > rl) { rl = (uint32_t)e; rd = r; rk = tok; }
                    }
                    if (rl >= 2) rc = alz_match_model_cost(d, rk, rd, rl);
                    /* Discriminateur amorti : sur la span max(t1l,rl) commune,
                     * le candidat le plus long ne gagne que si son cout-self est
                     * <= celui du plus court + cout LITTERAL des octets de gap.
                     * LECTURE SEULE (alz_bm_literal_cost_warm restaure l'etat). */
                    {
                        uint32_t lo = (t1l < rl) ? t1l : rl;
                        uint32_t hi = (t1l > rl) ? t1l : rl;
                        uint32_t gap = (hi > lo)
                            ? alz_bm_literal_cost_warm(d, plain, usize, pos + lo, hi - lo)
                            : 0u;
                        uint32_t t1lit = (t1l >= 2)
                            ? alz_bm_literal_cost_warm(d, plain, usize, pos, t1l)
                            : 0u;
                        fprintf(s_cd, "%u\t%u\t%u\t%u\t%d\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
                                (unsigned)pos, (unsigned)t1d, (unsigned)t1l, (unsigned)t1c,
                                rk, (unsigned)rd, (unsigned)rl, (unsigned)rc,
                                (unsigned)lo, (unsigned)hi, (unsigned)gap, (unsigned)t1lit);
                    }
                }
            }
            /* [a5c2f-c-govern GATED UHA_LMGovern, DEFAUT-OFF, FROM-SCRATCH]
             * Gouverne l'emission par le decideur de flush legacy 0x412c30
             * (alz_lm_decide) au lieu de la grille lazy/min_len. Assemble lm_in
             * from-clone (candidat greedy have2/token/dist/count + scalaires
             * prouves §13.314 : arg/DL/dh/bb/bc/S8c/pend/w16/off/key/cx/ce/sm/bud)
             * + v via g_lmgov_vtab, appelle le decideur, pose emit_lit=(al==0).
             * loop[] differe = VIDE (nloop=0) pour la 1re mesure (al=(ecx<esi),
             * conservateur). Exige la pre-pass dens (g_lmin_dens_ready). Zéro
             * effet quand UHA_LMGovern absent (s_lmgov==0) ou sous oracle. */
            {
                int s_lmgov = alz_match_governor_enabled();
                /* [mesure isolee] UHA_LMGovernOracle : gouverne SUR LE CANDIDAT
                 * ORACLE FORCE (parfait). Si la taille reste 7002, le decideur
                 * (nloop=0) est fidele au candidat -> le gap 7078-7002 vient de la
                 * CHAINE DIFFEREE loop[]. Sinon le gap vient du candidat lui-meme. */
                int s_lmgov_orc = alz_match_governor_oracle_enabled();
                /* [livebud-ring GATED UHA_BUDFORCE=chemin, DEFAUT-OFF, LECTURE
                 * SEULE] Injection du budget legacy EXACT par position dans le
                 * decideur, pour confirmer CAUSALEMENT que `bud` est la racine du
                 * premier flip (pos 690, scalaires sinon exacts, cf §13.330).
                 * Format : `<pos>\t<bud>` par ligne. Aucun effet si absent. */
                static int s_budforce = -1;
                static uint32_t *s_budforce_tab = NULL;
                if (s_budforce < 0) {
                    const char *bp = ((const char *)0);
                    s_budforce = bp ? 1 : 0;
                    if (s_budforce && bp) {
                        uint32_t zn;
                        s_budforce_tab = (uint32_t *) malloc((65536u + 1u) * sizeof(uint32_t));
                        if (s_budforce_tab) {
                            for (zn = 0; zn <= 65536u; zn++) s_budforce_tab[zn] = 0xFFFFFFFFu;
                            {
                                FILE *bf = fopen(bp, "r");
                                if (bf) {
                                    char ln[160];
                                    while (fgets(ln, sizeof ln, bf)) {
                                        unsigned p, v;
                                        if (sscanf(ln, "%u\t%u", &p, &v) == 2 && p <= 65536u)
                                            s_budforce_tab[p] = (uint32_t) v;
                                    }
                                    fclose(bf);
                                } else { s_budforce = 0; }
                            }
                        } else { s_budforce = 0; }
                    }
                }
                /* [GATED UHA_SMFORCE=chemin, DEFAUT-OFF, LECTURE SEULE, ORACLE-CHEAT]
                 * Injecte le `sm` legacy EXACT par position (Σ dens sur le span), pour
                 * trancher CAUSALEMENT si le frontier @13070 est la somme d'arène `sm`
                 * (et non bud/ecx/loop). Format `<pos>\t<sm>`. Aucun effet si absent. */
                static int s_smforce = -1;
                static uint32_t *s_smforce_tab = NULL;
                if (s_smforce < 0) {
                    const char *sp = ((const char *)0);
                    s_smforce = sp ? 1 : 0;
                    if (s_smforce && sp) {
                        uint32_t zn2;
                        s_smforce_tab = (uint32_t *) malloc((65536u + 1u) * sizeof(uint32_t));
                        if (s_smforce_tab) {
                            for (zn2 = 0; zn2 <= 65536u; zn2++) s_smforce_tab[zn2] = 0xFFFFFFFFu;
                            FILE *sf = fopen(sp, "r");
                            if (sf) {
                                char ln2[160];
                                while (fgets(ln2, sizeof ln2, sf)) {
                                    unsigned p2, v2;
                                    if (sscanf(ln2, "%u\t%u", &p2, &v2) == 2 && p2 <= 65536u)
                                        s_smforce_tab[p2] = (uint32_t) v2;
                                }
                                fclose(sf);
                            } else { s_smforce = 0; }
                        } else { s_smforce = 0; }
                    }
                }
                if (s_lmgov && (!g_oracle || s_lmgov_orc) && have2 && pos + count <= usize
                    && g_lmin_dens_ready) {
                    if (!g_lmgov_vtab)
                        g_lmgov_vtab = (uint8_t *) calloc(LM_V_CTXSIZE, 1u);
                    if (g_lmgov_vtab) {
                        lm_in     gin;
                        lm_out    gout;
                        int       g_slot = 0xff, gz;
                        uint32_t  g_w16, g_off, g_key, g_base = 0, g_sm = 0, g_bud = 0;
                        uint32_t  g_cx = 0, g_ce = 0, g_lim, j, tot, di, fsym, fes, pi, pe;
                        uint32_t  g_lpush = 0, g_lslot = 0, g_lold = 0; int g_budlit_on = 0;
                        /* [livebud-ring GATED UHA_BUDLIT, DEFAUT-OFF] anneau budget
                         * FIFO sur les 256 DERNIERS LITTÉRAUX (fenêtre EXACTE prouvée
                         * §13.346 : 29948/29948 bit-exact avec acc legacy), persistant
                         * sur TOUT le fichier, seed 255*37440, reset à pos==0. */
                        static uint32_t s_blit_ring[256];
                        static uint32_t s_blit_head = 0;
                        static uint64_t s_blit_sum  = 0;
                        static int      s_blit      = -1;
                        int       g_arg = alz_token_class_index_ro(d);
                        const uint16_t *gtc;
                        static const uint32_t s_blpos[6] = {0x0000u, 0x3100u, 0x620cu,
                                                           0x931cu, 0xc4ffu, 0xff00u};
                        static const uint32_t s_blen[6]  = {0x3100u, 0x3100u, 0x3100u,
                                                           0x3100u, 0x3a01u, 0x100u};
                        int bk;
                        if (pos == 0u)
                            memset(g_lmgov_vtab, 0, LM_V_CTXSIZE);
                        if (token == 2) g_slot = 0;
                        else if (token == 3) {
                            for (gz = 1; gz < ALZ_MAX_RECENT; gz++)
                                if (d->st.recent_distance[gz] == dist) { g_slot = gz; break; }
                        }
                        /* [DIAGNOSTIC GATED UHA_MRUDUMP=pos, LECTURE SEULE, DEFAUT-OFF,
                         * NON-MUTANT] dump de la table de recence recent_distance[] +
                         * du candidat finder (token,dist,count) a une position donnee,
                         * pour determiner si la divergence 954 est un probleme de
                         * SURFACAGE de candidat (d257 absent des recents clone) ou de
                         * decideur. Aucun effet sans env. */
                        {
                            static int s_mrud_init = 0;
                            static long s_mrud = -1;
                            if (!s_mrud_init) {
                                const char *e = ((const char *)0);
                                s_mrud = e ? atol(e) : -1;
                                s_mrud_init = 1;
                            }
                            if (s_mrud >= 0 && (long)pos == s_mrud) {
                                fprintf(stderr, "[MRU] pos=%u cand=tok%d/d%u/c%u slot=%d recent=[",
                                        (unsigned)pos, token, (unsigned)dist,
                                        (unsigned)count, g_slot);
                                for (gz = 0; gz < ALZ_MAX_RECENT; gz++)
                                    fprintf(stderr, "%u%s", (unsigned)d->st.recent_distance[gz],
                                            gz + 1 < ALZ_MAX_RECENT ? "," : "");
                                fprintf(stderr, "]\n");
                                fflush(stderr);
                            }
                        }
                        g_w16 = (uint32_t)plain[pos]
                              | ((pos + 1 < usize ? (uint32_t)plain[pos + 1] : 0u) << 8);
                        if (g_live_blk_len > 0u) {
                            g_base = g_live_blk_base;
                            g_lim  = g_live_blk_len;
                        } else if (g_nblk > 0) {        /* [A3 BLKCHAIN] chaîne réelle des blocs */
                            int lo = 0, hi = g_nblk - 1, best = 0;
                            while (lo <= hi) {
                                int mid = (lo + hi) / 2;
                                if (g_blkpos[mid] < pos) { best = mid; lo = mid + 1; }
                                else hi = mid - 1;
                            }
                            g_base = g_blkpos[best];
                            g_lim  = g_blklen[best];
                        } else {
                            g_lim = s_blen[0];
                            for (bk = 0; bk < 6; bk++)
                                if (s_blpos[bk] < pos) { g_base = s_blpos[bk]; g_lim = s_blen[bk]; }
                        }
                        /* ds:0x45dcac vaut exactement pos dans 0x412c30 */
                        g_off = (pos - g_base) & d->mode.dict_mask;
                        g_key = (count + g_off < g_lim) ? (count + g_off) : g_lim;
                        /* [GATED UHA_SM_LIVE, défaut-OFF, §14.068] Intégration single‑pass : le
                         * `sm` de la near‑tie (comparateur `0x412c30`) lit le coût LIVE du maître
                         * (`g_lmin_live`, avancé par l'acclive pendant l'émission pour j ≤ pos) au
                         * lieu de la fenêtre proxy pré‑passe. Retombe sur `g_lmin_dens` si live non
                         * encore posé. Défaut‑OFF = proxy strictement inchangé (prod 13809). */
                        {
                            static int s_smlive = -1;
                            /* [GATED `UHA_A3_DENSC=<pos>`, DÉFAUT-OFF, LECTURE SEULE] Instantané,
                             * A L'INSTANT DE LA SOMME, des cellules que le decideur ajoute a `sm`
                             * (miroir du BP 0x412e5e demande a la capture n°38). Joinure par NOM
                             * avec les index LEGACY : `j` = rang dans la fenetre, `plaintext` =
                             * g_base + j (L'INDEX REEL du tableau dens - `off`/`key` sont relatifs
                             * au bloc, pas des positions dans le flux : sommer dens[off..key)
                             * ne rend PAS sm, mesure 65 164 != 36 261 a image 13070).
                             * Zero effet sans env. */
                            static long s_dc = -2;
                            if (s_smlive < 0) s_smlive = ((const char *)0) ? 1 : 0;
                            if (s_dc == -2) {
                                const char *e = ((const char *)0);
                                s_dc = e ? atol(e) : -1;
                            }
                            for (j = g_off; j < g_key && (g_base + j) < usize; j++) {
                                /* [SOUS-GATE `UHA_A3_DENSREL`, DÉFAUT-OFF, TOUR 100] INDEX de la
                                 * cellule. Mesure (m40, 6 174 sommes legacy sur `image`) :
                                 * le legacy adresse `*[0x45cb7c] + idx*4` avec `idx = pos - base`
                                 * (bloc-relatif : 526 en 13 070, base 12 544) — notre port lit
                                 * l'index ABSOLU `g_base + j`. Conséquence mesurée : bloc base 0
                                 * (index relatif == absolu) = 5 819 sommes, 1 écart ; bloc base
                                 * 12 544 = 355 sommes, **355 écarts (100 %)**. En relatif, le
                                 * slot 526 de bloc 2 contient ce que le bloc 1 y a appris
                                 * (cases réutilisées : c'est le "plus chaud de 3,3 %" observé).
                                 * Sans env : index absolu, comportement inchangé. */
                                static int s_drel = -1;
                                if (s_drel < 0) s_drel = ((const char *)0) ? 1 : 0;
                                uint32_t di = s_drel ? j : (g_base + j);
                                uint32_t sv = (s_smlive && g_lmin_live_ready && g_lmin_live &&
                                               di >= 0x3100u && g_lmin_live[di])
                                            ? g_lmin_live[di]
                                            : (g_lmin_dens ? g_lmin_dens[di] : 0u);
                                g_sm += sv;
                                if (s_dc >= 0 && (long) pos == s_dc)
                                    fprintf(stderr,
                                        "[DENSC] pos=%u j=%u plaintext=%u valeur=%u\n",
                                        (unsigned) pos, (unsigned) j,
                                        (unsigned) di, (unsigned) sv);
                            }
                            if (s_dc >= 0 && (long) pos == s_dc)
                                fprintf(stderr,
                                    "[DENSC] pos=%u SOMME=%u off=%u key=%u base=%u n=%u\n",
                                    (unsigned) pos, (unsigned) g_sm, (unsigned) g_off,
                                    (unsigned) g_key, (unsigned) g_base,
                                    (unsigned) (g_key > g_off ? g_key - g_off : 0u));
                        }
                        /* [GATED UHA_SMFORCE] injecte le sm legacy EXACT par pos. */
                        if (s_smforce && s_smforce_tab && pos <= 65536u
                            && s_smforce_tab[pos] != 0xFFFFFFFFu)
                            g_sm = s_smforce_tab[pos];
                        /* [cost-literal-live esi LEVER GATED UHA_COSTSM, DEFAUT-OFF]
                         * isole le LEVIER `esi`/`mean` (pas bud) : remplace la
                         * moyenne du span par le coût byte-model PRÉDICTIF LIVE du
                         * littéral courant (modèle chaud lockstep, §13.351), i.e.
                         * g_sm := bm(pos)*(key-off) ⟹ mean = bm(pos) alimente esi.
                         * bud laisse dens (fenetre d'origine). */
                        {
                            static int s_cosm = -1;
                            if (s_cosm < 0)
                                s_cosm = (((const char *)0) != NULL) ? 1 : 0;
                            if (s_cosm) {
                                uint32_t nsp = (g_key > g_off) ? (g_key - g_off) : 1u;
                                uint32_t bm_cur = alz_literal_byte_model_predict_cost(d, plain);
                                g_sm = bm_cur * nsp;
                            }
                        }
                        if (s_blit < 0)
                            s_blit = (((const char *)0) != NULL) ? 1 : 0;
                        if (s_blit) {
                            uint32_t acc_push;
                            static int s_buddmix = -1;
                            if (pos == 0u) {
                                uint32_t k;
                                for (k = 0; k < 256u; k++) s_blit_ring[k] = 37440u;
                                s_blit_head = 0;
                                s_blit_sum  = 255ull * 37440ull;
                            }
                            if (s_buddmix < 0)
                                s_buddmix = (((const char *)0) != NULL) ? 1 : 0;
                            if (s_buddmix) {
                                /* [GATED UHA_BUDDMIX, DÉFAUT-OFF, §13.647] pousse la
                                 * valeur FIDÈLE `acc` = coût-symbole du mixeur du
                                 * littéral courant (alz_bm_literal_cost_mix, même
                                 * dérivation ctx/ctx2/sym que l'émission) dans
                                 * l'anneau bud, au lieu du proxy `dens`. Rollback
                                 * sur match (l.5174) inchangé => cadence par-LIT. */
                                int mctx, mctx2, msym;
                                alz_literal_byte_model_context(d, plain, &mctx, &mctx2, &msym);
                                acc_push = alz_bm_literal_cost_mix(d, mctx, mctx2, msym);
                            } else {
                                acc_push = g_lmin_dens[pos];
                            }
                            g_lold      = s_blit_ring[s_blit_head];
                            g_lslot     = s_blit_head;
                            g_lpush     = acc_push;
                            s_blit_sum += (uint64_t)acc_push - (uint64_t)g_lold;
                            s_blit_ring[s_blit_head] = acc_push;
                            s_blit_head = (s_blit_head + 1u) & 0xFFu;
                            g_bud       = (uint32_t) s_blit_sum;
                            g_budlit_on = 1;
                        }
                        if (!g_budlit_on) {
                            for (j = (pos >= 256u ? pos - 256u : 0u); j < pos; j++)
                                g_bud += g_lmin_dens[j];
                        }
                        /* [cost-literal-live GATED UHA_COSTLIVE] Le budget gin.bud
                         * vient de l'anneau LIVE FIFO-256-LIT alimenté dans la boucle
                         * d'émission (coûts byte-model a_bm lag-1, §13.351), PAS de
                         * la fenêtre dens. Lecture seule ici (la poussée est faite à
                         * l'émission). Seed 255*37440 tant qu'aucun littéralémis. */
                        if (s_costlive < 0)
                            s_costlive = alz_promoted_feature_enabled("UHA_COSTLIVE");
                        if (s_costlive) {
                            g_bud = s_cl_ready ? (uint32_t) s_cl_sum
                                               : (uint32_t)(255ull * (uint64_t)alz_literal_budget_seed());
                        }
                        /* [GATED UHA_BUDWIN255, défaut-OFF, §14.104] Le fit du legacy
                         * donne la fenêtre de budget = 255 littéraux (et non 256) :
                         * retirer un terme-graine aligne `bud` sous `0x91ADC0` → branche
                         * mean → rejets conformes. Défaut-OFF = s_cl_sum inchangé. */
                        {
                            static int s_budwin255 = -1;
                            if (s_budwin255 < 0)
                                s_budwin255 = ((const char *)0) ? 1 : 0;
                            if (s_costlive && s_budwin255 && s_cl_ready)
                                g_bud = (uint32_t)(s_cl_sum - (uint64_t)alz_literal_budget_seed());
                        }
                        /* [GATED UHA_BUDFORCE] remplace le proxy from-plain par le
                         * budget legacy exact a cette position (test causal bud). */
                        if (s_budforce && s_budforce_tab && pos <= 65536u
                            && s_budforce_tab[pos] != 0xFFFFFFFFu)
                            g_bud = s_budforce_tab[pos];
                        gtc = d->token_class[g_arg];
                        tot = gtc[5];
                        di = ((uint32_t)token >= 1u && (uint32_t)token <= 3u) ? (uint32_t)token : 0u;
                        fsym = di >= 1u ? ((uint32_t)((uint32_t)gtc[di + 1] - gtc[di]) & 0xFFFFu) : 0u;
                        fes = ((uint32_t)tot - gtc[4]) & 0xFFFFu;
                        pi = tot ? ((fsym << 14) / tot) : 16384u;
                        pe = tot ? ((fes << 14) / tot) : 16384u;
                        if (pi > 16384u) pi = 16384u;
                        if (pe > 16384u) pe = 16384u;
                        g_cx = (uint32_t) AlzSseMap[pi];
                        g_ce = (uint32_t) AlzSseMap[pe];
                        memset(&gin, 0, sizeof(gin));
                        gin.arg  = (uint32_t) g_arg;
                        gin.DL   = count;
                        gin.DH   = count ? count - 1u : 0u;
                        gin.dh   = (uint32_t) token;
                        gin.bb   = (uint32_t) g_slot;
                        gin.bc   = (uint32_t) d->mode.method_class;
                        gin.S8c  = dist;
                        gin.pend = (uint32_t) d->st.repeat_run;
                        /* [GATED UHA_BUDACC80, DEFAUT-OFF] `bud` = l'accumulateur RÉELLEMENT
                         * tenu par le byte-model, plus aucun proxy : `alz_bm_encode_literal`
                         * fait `pcounter=(pcounter+1)&0xFF; acc80 -= bm_table[pcounter]` (pop)
                         * puis `bm_pred_tail` : `bm_table[pcounter]=mixer; bm_acc80 += mixer`
                         * (push) = exactement l'anneau 256 legacy (éviction `0x4111db`,
                         * push `0x41137c/0x41137e`, `bud=[0x45cc80]`, invariant prouvé
                         * `bud == Σ ring[0..255] − 37440`). Les anneaux synthétiques
                         * COSTLIVE/ACCRING/BUDLIT (`s_cl_sum`) étaient un proxy divergent
                         * (mesuré 2026-10-20 : poussée C4 0,14 % / mix lag-1 96,37 % de la GT).
                         * Zéro effet hors gate. */
                        {
                            static int s_bud80 = -1;
                            if (s_bud80 < 0) s_bud80 = alz_promoted_feature_enabled("UHA_BUDACC80");
                            if (s_bud80) g_bud = d->bm_acc80;
                        }
                        gin.bud  = g_bud;
                        gin.w16  = g_w16;
                        gin.v    = alz_lm_v_get(g_lmgov_vtab, g_w16, (uint32_t) token);
                        gin.off  = g_off;
                        gin.key  = g_key;
                        gin.sm   = g_sm;
                        /* [GATED UHA_A3_LMSC, DEFAUT-OFF, M19] Chemin « bud>>8 » du
                         * legacy : 0x412e94 `cmp ebp,0x6D4250 / jae 0x412ec0`, puis
                         * 0x412ec0 `mov eax,[0x45cc90] / cmp eax,[0x45cc8c] / jae`
                         * (sinon on saute la SOMME de l'anneau et 0x412ecd voit
                         * `esi == off` => n == 0 => 0x412f35 `(bud>>8)*DL`).
                         * Sans ce drapeau le clone part TOUJOURS dans la branche
                         * moyenne densité : mesure `pos 62` code.c, esi=73022 au lieu
                         * de 109391 (= 36387*3 + ce 230), al=0 au lieu de 1. */
                        {
                            static int s_lmsc = -1;
                            if (s_lmsc < 0)
                                s_lmsc = alz_promoted_feature_enabled("UHA_A3_LMSC");
                            gin.shortcut =
                                (s_lmsc && g_bud >= 0x6D4250u
                                 && d->bm_acc90 < d->bm_acc8c) ? 1 : 0;
                            if (pos == 69 && alz_selector_debug_enabled())
                                fprintf(stderr, "[BM-69] bud=%u acc90=%u acc8c=%u shortcut=%d\n",
                                        g_bud, d->bm_acc90, d->bm_acc8c, gin.shortcut);
                        }
                        gin.cx   = g_cx;
                        gin.ce   = g_ce;
                        /* [a5c2f-c-govern-loop] Chaine differee loop[] (walker
                         * 0x412ded) generee from-clone : b=literal_mode (=[0x45ECC9],
                         * PROUVE seed exact 100% §13.316), cls=mapcls[b],
                         * c2=cout-escape(cls)=cost((tc[cls][5]-tc[cls][4]),tc[cls][5])
                         * (formule `ce` §13.312), puis `b=cls` jusqu'a cls==0 ou
                         * DL-1 pas. Le decideur applique lui-meme la coupure
                         * anticipée `ecx<esiD` (done chaine MAXIMALE = faithful).
                         * Seuil empirique : mapcls<=62 < 66 lignes token_class. */
                        {
                            const uint8_t *mc = alz_lm_mapcls_table();
                            uint32_t b = (uint32_t)d->st.literal_mode;   /* = [0x45ECC9] (prouve 100% §13.316) */
                            uint32_t steps = (count > 1u) ? (count - 1u) : 0u;
                            int li;
                            gin.nloop = 0;
                            for (li = 0; (uint32_t)li < steps && li < 64; li++) {
                                uint32_t cls = mc[b & 0xFFu];
                                const uint16_t *w2 =
                                    d->token_class[(cls < 66u) ? cls : 0u];
                                uint32_t t2 = w2[5];
                                uint32_t f2 = ((uint32_t)t2 - w2[4]) & 0xFFFFu;
                                uint32_t p2 = t2 ? ((f2 << 14) / t2) : 16384u;
                                if (p2 > 16384u) p2 = 16384u;
                                gin.loop[li].cls = (int) cls;
                                gin.loop[li].c2  = (uint32_t) AlzSseMap[p2];
                                gin.nloop = li + 1;
                                if (cls == 0u) break;
                                b = cls;
                            }
                        }
                        if (count >= 255u) {
                            gout.ecx = 0u;
                            gout.esi = 0u;
                            gout.al = 1;
                        } else {
                            alz_lm_decide(&gin, &gout);
                        }
                        /* [A3 LMDEC, GATED `UHA_A3_LMDEC=<pos>`, DEFAUT-OFF, LECTURE SEULE]
                         * Dump des entrees/sorties REELLES du port du decideur 0x412c30
                         * AU SITE D'APPEL : aucune reconstruction de bud/sm/esi. Sert a
                         * trancher « le clone aurait-il dit LIT/MATCH ? » a une position
                         * donnee (ex. 1255 = 1re divergence de eng.txt, 1036 = point GT). */
                        {
                            static long s_lmdec = -2;
                            if (s_lmdec == -2) {
                                const char *e = ((const char *)0);
                                s_lmdec = e ? atol(e) : -1;
                            }
                            if (s_lmdec >= 0 && (long)pos == s_lmdec) {
                                fprintf(stderr,
                                    "[LMDEC] pos=%u arg=%u DL=%u DH=%u dh=%u bb=%u bc=%u S8c=%u pend=%u "
                                    "bud=%u w16=%u v=%u off=%u key=%u sm=%u cx=%u ce=%u nloop=%d | "
                                    "ecx=%u esi=%u al=%d tok=%d dist=%u cnt=%u "
                                    "tc=%u,%u,%u,%u,%u,%u\n",
                                    (unsigned)pos, (unsigned)gin.arg, (unsigned)gin.DL,
                                    (unsigned)gin.DH, (unsigned)gin.dh, (unsigned)gin.bb,
                                    (unsigned)gin.bc, (unsigned)gin.S8c, (unsigned)gin.pend,
                                    (unsigned)gin.bud, (unsigned)gin.w16, (unsigned)gin.v,
                                    (unsigned)gin.off, (unsigned)gin.key, (unsigned)gin.sm,
                                    (unsigned)gin.cx, (unsigned)gin.ce, gin.nloop,
                                    (unsigned)gout.ecx, (unsigned)gout.esi, gout.al,
                                    token, (unsigned)dist, (unsigned)count,
                                    (unsigned)d->token_class[gin.arg < 66u ? gin.arg : 0u][0],
                                    (unsigned)d->token_class[gin.arg < 66u ? gin.arg : 0u][1],
                                    (unsigned)d->token_class[gin.arg < 66u ? gin.arg : 0u][2],
                                    (unsigned)d->token_class[gin.arg < 66u ? gin.arg : 0u][3],
                                    (unsigned)d->token_class[gin.arg < 66u ? gin.arg : 0u][4],
                                    (unsigned)d->token_class[gin.arg < 66u ? gin.arg : 0u][5]);
                                fflush(stderr);
                            }
                        }
                        emit_lit = (gout.al == 0) ? 1 : 0;
                        /* [A3 DECINJ, GATED `UHA_A3_DECINJ=<fichier>`, DÉFAUT-OFF, DIAGNOSTIC]
                         * Le fichier liste des positions (une par ligne) où le LEGACY émet un
                         * match (trace `[T] <pos> TOK*`). À ces positions, si le finder propose
                         * un candidat, on force l'ACCEPTATION. Mesure only : ne change rien hors
                         * gate, et sert à savoir si le décideur est la SEULE pièce manquante
                         * (records.bin : +41 416 o, finder exact à pos 67 585). */
                        {
                            static int s_decinj = -1;
                            static uint32_t *s_ditab = NULL;
                            static size_t s_din = 0u, s_dipos = 0u;
                            if (s_decinj < 0) {
                                const char *p = ((const char *)0);
                                s_decinj = 0;
                                if (p && *p) {
                                    FILE *fp = fopen(p, "r");
                                    size_t cap = 1u << 16;
                                    if (fp) {
                                        uint32_t v;
                                        s_ditab = (uint32_t *) malloc(cap * sizeof(uint32_t));
                                        while (s_ditab && fscanf(fp, "%u", &v) == 1) {
                                            if (s_din == cap) {
                                                uint32_t *nt;
                                                cap *= 2u;
                                                nt = (uint32_t *) realloc(s_ditab, cap * sizeof(uint32_t));
                                                if (!nt) break;
                                                s_ditab = nt;
                                            }
                                            s_ditab[s_din++] = v;
                                        }
                                        fclose(fp);
                                        if (s_ditab) s_decinj = 1;
                                    }
                                }
                            }
                            if (s_decinj && s_ditab && have2) {
                                while (s_dipos < s_din && s_ditab[s_dipos] < pos) s_dipos++;
                                if (s_dipos < s_din && s_ditab[s_dipos] == pos)
                                    emit_lit = 0;
                            }
                        }
                        /* [§13.526 GATED UHA_DECDBG=chemin, LECTURE SEULE] dump
                         * ecx (cout-match) / esi (cout-litteral) + entrees du
                         * decideur, pour designer la marge a la 1re divergence
                         * (ex. rampe 8192). Sans env : RIEN. */
                        {
                            static FILE *s_dec = NULL;
                            static int s_decinit = -1;
                            if (s_decinit < 0) {
                                const char *e = ((const char *)0);
                                s_decinit = e ? 1 : 0;
                                if (s_decinit && e) s_dec = fopen(e, "w");
                            }
                            if (s_dec) {
                                char lp[512];
                                int lo = 0, li;
                                lp[0] = '\0';
                                for (li = 0; li < gin.nloop && li < 64; li++)
                                    lo += snprintf(lp + lo, sizeof(lp) - (size_t)lo,
                                                   "%s%d:%u", li ? "," : "",
                                                   gin.loop[li].cls,
                                                   (unsigned) gin.loop[li].c2);
                                (void) lo;
                                fprintf(s_dec,
                                    "pos=%u al=%u ecx=%u esi=%u DL=%u S8c=%u dh=%u"
                                    " bb=%u bc=%u cx=%u ce=%u bud=%x v=%u pend=%u"
                                    " emit_lit=%d have2=%d key=%u off=%u sm=%u n=%u"
                                    " mean=%u sc=%u nloop=%d loop=%s\n",
                                    (unsigned)pos, (unsigned)gout.al, (unsigned)gout.ecx,
                                    (unsigned)gout.esi, (unsigned)gin.DL, (unsigned)gin.S8c,
                                    (unsigned)gin.dh, (unsigned)gin.bb, (unsigned)gin.bc,
                                    (unsigned)gin.cx, (unsigned)gin.ce, (unsigned)gin.bud,
                                    (unsigned)gin.v, (unsigned)gin.pend, emit_lit, have2,
                                    (unsigned)gin.key, (unsigned)gin.off, (unsigned)gin.sm,
                                    (unsigned)(gin.key - gin.off),
                                    (unsigned)((gin.key > gin.off) ?
                                        (gin.sm / (gin.key - gin.off)) : 0u),
                                    (unsigned)gin.shortcut,
                                    gin.nloop, lp);
                            }
                        }
                        /* [pending-law UHA_PENDLAW] rejet du decideur (al==0) sur un
                         * candidat de longueur count>=2 : poser le drain exact
                         * s_pend_ctr = (count-2) >> C (miroir [0x45ecb7], ASM
                         * 0x4131a5-0x4131b5 ; ignoré si C>=3). count==[0x45ecbe]. */
                        if (s_pendlaw >= 0 && s_pendlaw < 3
                            && !lazy_def
                            && gout.al == 0 && count >= 2u) {
                            s_pend_ctr = (count - 2u) >> (unsigned) s_pendlaw;
                            a3v_dl = 0;
                        }
                        /* [GATED UHA_A3_PENDC, DEFAUT-OFF, M19] loi exacte : decalage
                         * = bb du candidat rejete, et RIEN quand bb >= 3 (0x413196
                         * `cmp byte[0x45ecbc],3 / jae 0x412fde`). */
                        {
                            static int s_pendc2 = -1;
                            if (s_pendc2 < 0)
                                s_pendc2 = ((const char *)0) ? 1 : 0;
                            if (s_pendc2 && gout.al == 0 && count >= 2u
                                && gin.bb < 3u) {
                                s_pend_ctr = (count - 2u) >> (unsigned) gin.bb;
                                a3v_dl = 0;
                            }
                        }
                        /* [A3 CLSPICK_TRIG] même loi, compteur SÉPARÉ, sans forcer le parse. */
                        if (s_trig_c >= 0 && gout.al == 0 && count >= 2u) {
                            static int s_trigset = -1;
                            if (s_trigset < 0)
                                s_trigset = ((const char *)0) ? 1 : 0;
                            s_trig_ctr = (count - 2u) >> (unsigned) s_trig_c;
                            if (s_trigset && s_trig_ctr) {
                                static unsigned s_nset = 0;
                                if (s_nset++ < 64u)
                                    fprintf(stderr, "[CLSPICKTRIGSET] pos=%u count=%u ctr=%u\n",
                                            (unsigned) pos, (unsigned) count, (unsigned) s_trig_ctr);
                            }
                        }
                        /* [GATED UHA_LAZYPRI, defaut-OFF, exige UHA_LAZYFIX] Le legacy
                         * gouverne lit-vs-match par le PENDING octet-par-octet (lazy,
                         * lookahead pos+1), PAS par une comparaison unique par position.
                         * Sous LMGovern le decideur ecrase emit_lit et annule le differe
                         * du lazy : d5 c5 accepte en isolation la ou le legacy differe
                         * parce que pos+1 ouvre un bien plus long match (cf §13.410-411).
                         * Ici on laisse la difference lazy (lazy_def) l'emporter sur le
                         * verdict match du gov. Ne touche RIEN sans les DEUX env. */
                        {
                            static int s_lazypri = -1;
                            if (s_lazypri < 0)
                                s_lazypri = (((const char *)0) && ((const char *)0)) ? 1 : 0;
                            if (s_lazypri && lazy_def)
                                emit_lit = 1;
                        }
                        /* [DEFER13 GATED UHA_DEFER13, défaut-OFF, fidèle ASM §13.640]
                         * Veto d'émission FAIT PAR LA GATE FIDÈLE (pas le proxy
                         * LAZYFIX/LAZYPRI) : quand `alz_lazy_match_gate` DIFFÈRE
                         * (lazy_def=1 ⇔ C1 flag==0 → LIT), forcer emit_lit=1 PAR-DESSUS
                         * l'accept-coût du décideur. @256 (dh=84>dl=5) → defer → LIT ✓ ;
                         * @678 (dl=6, gate defer=0) → aucun veto (la fidélité @678 relève
                         * du COÛT, piste `size`). Sans env : RIEN. */
                        {
                            int s_d13 = alz_deferred_match_enabled();
                            if (s_d13 && lazy_def) emit_lit = 1;
                        }
                        /* [§13.518 GATED UHA_LAZY413530 commit-carry] Le carry de la
                         * porte suit le modele d'automate valide : dl(P)=dh(P-1) mais
                         * RESET dl=0 juste apres une emission (prom 0x4136e0);
                         * s8c/bl/prevslot continuent de porter le courant. Ne s'active
                         * que si le bloc porte a couru (lm_cur_set). Sans env : RIEN. */
                        {
                            int s_lc413 = alz_lazy_gate_experiment_enabled();
                            if (s_lc413 && lm_cur_set) {
                                int match_emitted = (emit_lit == 0 && have2);
                                lm_dl = match_emitted ? 0 : lm_cur_dh;
                                lm_s8c = lm_cur_s6c;
                                lm_bl = lm_cur_cls;
                                lm_prevslot = lm_cur_slot;
                                lm_cur_set = 0;
                            }
                        }
                        /* [DIAGNOSTIC CAUSAL GATED UHA_DENYPOS=chemin, LECTURE SEULE,
                         * DEFAUT-OFF, NON-MECANISME] force emit_lit=1 aux positions de la
                         * liste (une par ligne) : mesure la valeur en octets des
                         * sur-\u00e9missions connues (clone MATCH & oracle LIT) pour prouver
                         * que ce sont ELLES le gap. N'a AUCUN effet sans env. */
                        {
                            static int s_deny_init = -1;
                            static uint8_t *s_deny = NULL;
                            if (s_deny_init < 0) {
                                const char *dp = ((const char *)0);
                                s_deny_init = 1;
                                if (dp) {
                                    FILE *f = fopen(dp, "r");
                                    if (f) {
                                        s_deny = (uint8_t *)calloc(65537u, 1u);
                                        if (s_deny) {
                                            unsigned q;
                                            while (fscanf(f, "%u", &q) == 1) {
                                                if (q <= 65536u)
                                                    s_deny[q] = 1;
                                            }
                                        }
                                        fclose(f);
                                    }
                                }
                            }
                            if (s_deny && pos <= 65536u && s_deny[pos])
                                emit_lit = 1;
                        }
                        /* [GATED UHA_GOVERNDUMP=chemin, LECTURE SEULE, DEFAUT-OFF,
                         * NON-EMISSIF] dump des champs lm_in LIVE + verdict al, aux
                         * MEMES positions que UHA_LMINDUMP (reference forcing) pour
                         * diff live-vs-forcing. Aucun effet quand env absent. */
                        {
                            static FILE *s_gvd = NULL;
                            static int s_gvd_init = -1;
                            if (s_gvd_init < 0) {
                                const char *gv = ((const char *)0);
                                s_gvd_init = (gv != NULL) ? 1 : 0;
                                if (s_gvd_init && gv) {
                                    s_gvd = fopen(gv, "w");
                                    if (s_gvd)
                                        fprintf(s_gvd, "pos\targ\tDL\tDH\tdh\tbb\tS8c\tpend\tbud\tw16\tv\toff\tkey\tcm\tce\tsm\tecx\tesi\tal\temp\n");
                                }
                            }
                            if (s_gvd)
                                fprintf(s_gvd, "%u\t%u\t%u\t%u\t%d\t%d\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%d\t%d\n",
                                    (unsigned)pos, (unsigned)gin.arg, (unsigned)gin.DL,
                                    (unsigned)gin.DH, (int)gin.dh, (int)gin.bb,
                                    (unsigned)gin.S8c, (unsigned)gin.pend,
                                    (unsigned)gin.bud, (unsigned)gin.w16, (unsigned)gin.v,
                                    (unsigned)gin.off, (unsigned)gin.key, (unsigned)gin.cx,
                                    (unsigned)gin.ce, (unsigned)gin.sm,
                                    (unsigned)gout.ecx, (unsigned)gout.esi,
                                    (int)gout.al, emit_lit);
                        }
                        /* [livebud-ring GATED UHA_BUDLIT] si MATCH (al!=0), le pos
                         * courant n'est PAS un littéral : rétracter la poussée
                         * tentatively faite avant le décideur (le producteur legacy
                         * écrit acc pour un LITTÉRAL ; la conso 0x411fc0 tourne
                         * 29948x == nb LIT, donc un match ne consomme aucun slot). */
                        if (g_budlit_on && gout.al != 0) {
                            s_blit_head          = g_lslot;
                            s_blit_ring[g_lslot] = g_lold;
                            s_blit_sum          -= (uint64_t)g_lpush - (uint64_t)g_lold;
                        }
                        /* [a5c2f-walk GATED UHA_WALKDUMP=chemin, LECTURE SEULE]
                         * dump du candidat porte + decision (pos DL dist al) pour
                         * recoupe offline vs c30e (pos,DL,S8c,alR). */
                        {
                            static int s_wkd = -1;
                            static FILE *s_wkf = NULL;
                            if (s_wkd < 0) {
                                const char *wp = ((const char *)0);
                                s_wkd = wp ? 1 : 0;
                                if (s_wkd && wp) s_wkf = fopen(wp, "w");
                            }
                            if (s_wkf)
                                fprintf(s_wkf, "%u\t%u\t%u\t%d\n",
                                        (unsigned) pos, (unsigned) count,
                                        (unsigned) dist, (int) (gout.al != 0));
                        }
                        /* [cost-literal-live GATED UHA_BMDUMP=chemin, LECTURE SEULE]
                         * dump du coût BYTE-MODEL (alz_literal_cost sur 1 octet,
                         * miroir du produit `acc` legacy §13.349) du littéral courant
                         * à chaque décision, pour corréler offline vs `acc_cost` et
                         * valider la faisabilité from-scratch AVANT câblage. */
                        {
                            static int s_bmd = -1;
                            static FILE *s_bmf = NULL;
                            if (s_bmd < 0) {
                                const char *mp = ((const char *)0);
                                s_bmd = mp ? 1 : 0;
                                if (s_bmd && mp) s_bmf = fopen(mp, "w");
                            }
                            if (s_bmf)
                                fprintf(s_bmf, "%u\t%u\t%d\n", (unsigned) pos,
                                        (unsigned) alz_literal_cost(d, plain, usize, pos, 1u),
                                        (int) (gout.al != 0));
                        }
                        /* [gov-al-margin GATED UHA_SCALDUMP=chemin, LECTURE SEULE]
                         * dump des scalaires lm_in feeds + sortie decideur pour
                         * diagnostiquer les 127 `al` marginaux vs c30e. */
                        {
                            static int s_scd = -1;
                            static FILE *s_scf = NULL;
                            if (s_scd < 0) {
                                const char *sp = ((const char *)0);
                                s_scd = sp ? 1 : 0;
                                if (s_scd && sp) s_scf = fopen(sp, "w");
                            }
                            if (s_scf)
                                fprintf(s_scf,
                                    "%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%d"
                                    "\t%u\t%u\t%u\n",
                                    (unsigned) pos, (unsigned) count,
                                    (unsigned) dist, (unsigned) gin.arg,
                                    (unsigned) gin.bud, (unsigned) gin.sm,
                                    (unsigned) gin.cx, (unsigned) gin.ce,
                                    (unsigned) gin.v, (unsigned) gout.ecx,
                                    (unsigned) gout.esi, (unsigned) gin.w16,
                                    (int) (gout.al != 0),
                                    (unsigned) d->st.literal_mode,
                                    (unsigned) d->st.repeat_run,
                                    (unsigned) (d->st.rolling_history & 0xFFFFu));
                        }
                    }
                }
            }
            if (s_mrudbg) {
                int is_m = (have2 && !emit_lit);
                int mi;
                fprintf(stderr, "[M] %u %d %u %u", pos, is_m ? token : 0,
                        is_m ? dist : 0u, is_m ? count : 0u);
                for (mi = 0; mi < ALZ_MAX_RECENT; mi++)
                    fprintf(stderr, " %u", d->st.recent_distance[mi]);
                fprintf(stderr, "\n");
                fflush(stderr);
            }
            /* [domino-test GATED UHA_FORCEFIRST="pos:tok:dist:count", DEFAUT-OFF,
             * NON regressif, gov/`g_oracle` intacts] Epingle le MATCH legacy a UNE
             * seule position (la 1re divergence PROPRE, pos 71 = TOK1 d18 c3) et force
             * son emission ICI, le reste du chemin (finder+gov) demeurant normal.
             * Test du « domino » : la 1re divergence est-elle CAUSE racine ou EFFET en
             * aval de la co-evolution ? Taille seule autorite. Zero effet sans env. */
            {
                static int s_ff = -1;
                static int s_ff_pos = -1, s_ff_tok = 0;
                static uint32_t s_ff_dist = 0, s_ff_cnt = 0;
                if (s_ff < 0) {
                    const char *e = ((const char *)0);
                    unsigned pp, tt, dd, cc;
                    if (e && sscanf(e, "%u:%u:%u:%u", &pp, &tt, &dd, &cc) == 4) {
                        s_ff_pos = (int) pp; s_ff_tok = (int) tt;
                        s_ff_dist = dd; s_ff_cnt = cc; s_ff = 1;
                    } else {
                        s_ff = 0;
                    }
                }
                if (s_ff && s_ff_pos >= 0 && (int) pos == s_ff_pos
                    && pos + s_ff_cnt <= usize) {
                    have2 = 1; emit_lit = 0;
                    token = s_ff_tok; dist = s_ff_dist; count = s_ff_cnt;
                }
            }
            /* [A3-EMITDBG, LECTURE SEULE, défaut-OFF] Trace la décision RÉELLEMENT
             * utilisée par l'émetteur : lève l'ambiguïté entre le verdict du
             * décideur (dump UHA_DECDBG) et le token effectivement codé. */
            {
                static int s_ed = -1;
                if (s_ed < 0) s_ed = ((const char *)0) ? 1 : 0;
                if (s_ed && pos <= 2000u)
                    fprintf(stderr, "[EMIT] pos=%u have2=%d emit_lit=%d lazy_def=%d descent=%d tok=%d d=%u c=%u\n",
                            (unsigned)pos, have2, emit_lit, lazy_def, descent_adopt,
                            token, dist, count);
            }
            if (alz_lazy_state_bucket_enabled())
                s_ecbb = (have2 && !emit_lit) ? (uint8_t) token : 0u;
            /* [A3 UHA_A3_VISIT_PRE] stockage de la visite n°2, calculee avant commit */
            uint32_t a3v_vp = 0u, a3v_ndist = 0xffffffffu;
            int a3v_ncls = 1, a3v_nslot = 0xff, a3v_ncnt = 0, a3v_pre = 0;
            if (no_match) {
                have2 = 0;
                emit_lit = 1;
            }
            if (have2 && !emit_lit) {
                if (d->in_chain) {
                    static const uint8_t s_decim_tab[3][2] = {
                        {0x03, 0x01}, /* cls 1: ALZ_FAST   (-m1) */
                        {0x01, 0x00}, /* cls 2: ALZ_NORMAL (-m2) */
                        {0x00, 0x00}  /* cls 3: ALZ_BEST   (-m3) */
                    };
                    int cls = d->mode.method_class;
                    if (cls < 1) cls = 1;
                    if (cls > 3) cls = 3;
                    d->in_chain[pos] = 1;
                    if (pos + 1 < usize)
                        d->in_chain[pos + 1] = 1;
                    for (uint32_t p = pos + 2; p < pos + count; p++) {
                        uint32_t bl = (pos + count + 1u) - p;
                        uint8_t mask = (bl < 6u) ? s_decim_tab[cls - 1][1] : s_decim_tab[cls - 1][0];
                        d->in_chain[p] = ((bl & (uint32_t)mask) == 0u) ? 1 : 0;
                    }
                    if (pos + count < usize)
                        d->in_chain[pos + count] = 1;
                }
                if (alz_encode_token_class(d, token) != 0
                    || alz_m_encode_match(d, token, dist, count) != 0) {
                    if (alz_true_cost_parse_enabled())
                        fprintf(stderr, "[TP-FAIL] pos=%u tok=%d dist=%u count=%u\n",
                                pos, token, dist, count);
                    rc = 3;
                    break;
                }
                /* La rotation recent_distance[] est operee par
                 * alz_m_encode_match (etat strictement miroir du decodeur,
                 * init 0 comprise) — aucun suivi separle n'est necessaire
                 * depuis t15d. */
                /* [a5c2f-c-govern] put `v` = DL sur emission match FIDÈLE au legacy 0x41296a/0x412bb5 :
                 * mis à jour uniquement si (token==1 || repeat_run==0) && dist > 1. */
                if (g_lmgov_vtab && (token == 1 || d->st.repeat_run == 0u) && dist > 1u) {
                    uint32_t vw = (uint32_t)plain[pos]
                                | ((pos + 1 < usize ? (uint32_t)plain[pos + 1] : 0u) << 8);
                    alz_lm_v_put(g_lmgov_vtab, vw, (uint32_t) token, count);
                }
                /* [SOUS-GATE `UHA_A3_VISIT_PRE`, DÉFAUT-OFF] le legacy visite `p+1`
                 * AVANT d'émettre : le scan de la visite n°2 est calculé sur l'état
                 * d'anneau PRÉ-commit (recent[]/chaîne à l'instant du brut), rendu
                 * seulement après. `alz_scan_match_visit` est PUR (fenêtre et window_pos sauvés/
                 * rendus) : zéro effet sans env, aucun chemin émissif touché. */
                a3v_vp = pos + count - 1u;
                if (a3v_arb < 0)
                    a3v_arb = alz_promoted_feature_enabled("UHA_A3_VISIT_ARB");   /* [PROMUE t138 — défaut‑ON, `=0` = l'ancien chemin; 5 sites cohérents] */
                {
                    static int s_vpre = -1;
                    if (s_vpre < 0)
                        s_vpre = ((const char *)0) ? 1 : 0;
                    a3v_pre = (alz_visit_trace_enabled() && s_vpre) ? 1 : 0;
                }
                if (a3v_pre && (uint64_t) a3v_vp < (uint64_t) usize
                    && a3v_vp + 1u < usize)
                    alz_scan_match_visit(d, plain, usize, a3v_vp + 1u, min_len, tok2_min,
                             hashtab, chain, hmask, cmask,
                             &a3v_ncls, &a3v_nslot, &a3v_ndist, &a3v_ncnt);
                alz_commit_encoded_match(d, dist, count);
                /* [A3 UHA_A3_VISIT] le match émis CONSOMME le pending : dl retombe à 0
                 * (mesure n°31 : dl=0 en 39 et en 53 malgré dh=4 et dh=5 aux visites
                 * précédentes), sans toucher à bl/bb/prev. Fait AVANT la visite n°2. */
                if (a3v_track > 0)
                    alz_clear_committed_visit_length();
                /* [acclive GATED UHA_ACCLIVE, loi escape §13.621] le prochain
                 * littéral émis portera esc_flag=1 avec raw=plain[pos-dist+count]
                 * (octet source suivant la copie, site miroir 0x4130b7..e3).
                 * Zero effet si s_acclive==0 (défaut). */
                if (s_acclive < 0)
                    s_acclive = (((const char *)0) != NULL) ? 1 : 0;
                if (s_acclive && usize <= 0x10000u) {
                    s_acl.rawidx = (pos - dist + count) & 0xFFFFu;
                    s_acl.esc_wait = 1;
                }
                alz_record_emitted_token(pos, 1, token, dist, count);
                /* [A3 UHA_A3_VISIT, DÉFAUT-OFF, NON-ÉMISSIF] visite n°2 du match :
                 * le legacy appelle la porte sur le DERNIER OCTET COUVERT
                 * (`pos + count - 1`), pas en `pos + 1` (mesure n°31 : 1 875/1 875).
                 * Le scan y est relance PUR (finder en lecture seule, fenetre
                 * remplie puis RESTAUREE, window_pos sauve), comme le fait deja
                 * UHA_LAZY413530_WARM — le commit du match vient d'avoir lieu, donc
                 * l'etat recent[]/chaine est celui du legacy a cet instant. */
                if (alz_visit_tracking_enabled() && count >= 2u
                    && (uint64_t) pos + (uint64_t) count - 1u < (uint64_t) usize) {
                    uint32_t vp = pos + count - 1u;
                    /* Seule l'entree `p+1` compte : `dl/bl/bb/prev` viennent du report,
                     * et le scan de `vp` lui-meme ne serait lu qu'A la visite suivante. */
                    if (!a3v_pre && vp + 1u < usize)
                        alz_scan_match_visit(d, plain, usize, vp + 1u, min_len, tok2_min,
                                 hashtab, chain, hmask, cmask,
                                 &a3v_ncls, &a3v_nslot, &a3v_ndist, &a3v_ncnt);
                    alz_record_match_visit(d, plain, usize, vp, a3v_ncnt, a3v_ncls, a3v_nslot,
                              a3v_ndist);
                }
                /* [live-cls3-dens GATED, LECTURE SEULE] avance l'arène LIVE sur les
                 * `count` octets couverts par ce MATCH : prédit le coût de chacun,
                 * apprend seulement si UHA_LVDLEARNM!=0 (défaut 0 = pas d'apprentissage). */
                if (ld_ar)
                    alz_density_trace_advance_arena(ld_ar, ld_ctx3, ld_f, pos, count, usize, (int) ld_learnm,
                               ld_reset_at, &ld_reset_done, ld_inc, NULL);
                continue;
            }
            /* [livebud-ring GATED UHA_LIVEBUD=chemin, DEFAUT-OFF, LECTURE SEULE,
             * NON-EMISSIF, NE MUTE NI d NI l'emission] Reconstruction ONLINE du budget
             * legacy `bud=[0x45cc80]` : anneau `ring[256]` (seed 37440) avance d'1 cran
             * par LITTÉRAL émis, slot = coût du scoreur delta-2D order-1-par-valeur
             * (`alz_arena2d_score` -> `alz_score_proba_to_cost`), cadence Prouvée
             * §13.332 (0x411fc0 appelee 29948x == nb LIT). Dump (pos,relrow,delta,cost,
             * bud) pour calibrer la regle de contexte/inc contre
             * `_scratch/a5c2f/bud_gt_per_literal.tsv`. NE pilote PAS encore gin.bud. */
            {
                static int s_lb = -1;
                if (s_lb < 0)
                    s_lb = (((const char *)0) != NULL) ? 1 : 0;
                if (s_lb) {
                    static FILE        *s_lbf   = NULL;
                    static alz_arena2d_t *s_lba  = NULL;
                    static uint32_t      s_lbring[256];
                    static uint32_t      s_lbhead = 0;
                    static uint32_t      s_lbbud  = 0;
                    static uint32_t      s_lbseed_done = 0;
                    const char *lbp = ((const char *)0);
                    if (!s_lba) {
                        s_lba = (alz_arena2d_t *) malloc(sizeof(alz_arena2d_t));
                        if (s_lba) alz_arena2d_init(s_lba, 32u);
                    }
                    /* reset anneau au debut de bloc (pos==0) : 256 slots x 37440, bud=255x37440 */
                    if (!s_lbseed_done || pos == 0u) {
                        uint32_t zi;
                        for (zi = 0; zi < 256u; zi++) s_lbring[zi] = 37440u;
                        s_lbhead = 0u;
                        s_lbbud  = 255u * 37440u;
                        if (s_lba) { free(s_lba); s_lba = (alz_arena2d_t*)malloc(sizeof(alz_arena2d_t));
                                     if (s_lba) alz_arena2d_init(s_lba, 32u); }
                        s_lbseed_done = 1u;
                    }
                    if (s_lba && pos < usize) {
                        uint32_t relrow = (pos > 0u) ? (uint32_t)plain[pos - 1u] : 0u;
                        uint32_t delta  = (uint32_t)plain[pos];
                        uint32_t proba  = alz_arena2d_score(s_lba, relrow, delta, NULL);
                        uint32_t cost   = alz_score_proba_to_cost(proba);
                        s_lbhead = (s_lbhead + 1u) & 0xFFu;
                        s_lbbud -= s_lbring[s_lbhead];
                        s_lbring[s_lbhead] = cost;
                        s_lbbud += cost;
                        if (!s_lbf && lbp) {
                            s_lbf = fopen(lbp, "w");
                            if (s_lbf) fprintf(s_lbf, "idx\tpos\trelrow\tdelta\tproba\tcost\tbud\n");
                        }
                        if (s_lbf) {
                            static uint32_t s_lbidx = 0;
                            fprintf(s_lbf, "%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
                                    (unsigned)s_lbidx++, (unsigned)pos, (unsigned)relrow,
                                    (unsigned)delta, (unsigned)proba, (unsigned)cost,
                                    (unsigned)s_lbbud);
                        }
                    }
                }
            }
            /* [live-cls3-dens GATED, LECTURE SEULE] ce chemin = LITTÉRAL émis (les
             * matchs ont `continue` plus haut) : avance l'arène LIVE d'1 octet et
             * APPREND toujours le littéral (inc=16), quel que soit UHA_LVDLEARNM. */
            if (ld_ar)
                alz_density_trace_advance_arena(ld_ar, ld_ctx3, ld_f, pos, 1u, usize, 1,
                           ld_reset_at, &ld_reset_done, ld_inc, NULL);
            /* [a5-e3 sonde] entrainement de l'arene graine sur le LITTERAL emis
             * (inc=16, machine cls3), lecture seule (n'affecte pas d). */
            if (seed_arena && pos < usize) {
                uint32_t sc = seed_ctx3[pos];
                uint32_t srow = (sc >> 8) & (ALZ_ARENA2D_MAX_ROW - 1u);
                uint32_t sdelta = sc & 0xffu;
                uint32_t sctx = (srow << 8) | sdelta;
                uint16_t *sfr = &seed_arena->freq[sctx];
                if (*sfr == 0u) {
                    *sfr = 16u;
                    seed_arena->counter[srow] = (uint16_t)(seed_arena->counter[srow] + 16u);
                    seed_arena->total[srow] = (uint16_t)(seed_arena->total[srow] + 32u);
                } else {
                    *sfr = (uint16_t)(*sfr + 16u);
                    seed_arena->total[srow] = (uint16_t)(seed_arena->total[srow] + 16u);
                }
                if (seed_arena->total[srow] >= ALZ_ARENA2D_RESCALE)
                    alz_arena2d_rescale(seed_arena, srow);
                seed_nlit++;
                if (srow == 5u) {
                    if (sdelta == 4u) seed_n4++;
                    else if (sdelta == 0xfcu) seed_nfc++;
                    else if (sdelta == 0xfdu) seed_nfd++;
                }
            }
            /* [a5c2f-c ACCDUMP, GATED UHA_ACCDUMP, DEFAUT-OFF, LECTURE SEULE,
             * NON-EMISSIF, NE MUTE RIEN] Candidat `acc` = bm(symbole) +
             * class4(selecteur token_class=4), lus PRE-update (avant le
             * encode_token_class(4) ci-dessous, qui met a jour la ligne ; le
             * bm n'est mis a jour que plus bas par alz_encode_literal).
             * ctx/ctx2/sym miroirs exacts d'alz_encode_literal /
             * alz_side_encode_literal. Sous forcing UHA_ORACLE=img.trace, le
             * parse clone == legacy => etat modele aligne sur l'oracle.
             * Compare a accprobe.tsv par `pos`. */
            {
                static int s_on = -1;
                static FILE *s_f = NULL;
                if (s_on < 0) {
                    const char *ae = ((const char *)0);
                    s_on = ae ? 1 : 0;
                    if (s_on && ae)
                        s_f = fopen(ae, "w");
                    if (s_f)
                        fprintf(s_f, "pos\tbm\tclass4\tsum\n");
                }
                if (s_on && s_f) {
                    uint8_t lb0 = plain[d->st.output_pos];
                    int a_ctx, a_ctx2, a_sym;
                    uint32_t a_bm, a_c4;
                    int a_ci;
                    uint32_t a_tot, a_w, a_idx;
                    if (d->st.escape_selector != 0) {
                        uint8_t a_bias = d->st.side_bias;
                        a_ctx = (int) d->st.side_secondary;
                        a_ctx2 = 0x402 + (int) d->st.escape_selector;
                        a_sym = (int) ((d->st.side_dir == 0)
                                           ? (uint8_t)(lb0 - a_bias)
                                           : (uint8_t)(a_bias - lb0));
                    } else if (!d->st.escape_changed) {
                        int a_last = (int) d->st.last_byte;
                        int a_prev = (int) d->st.prev_byte;
                        a_ctx = a_last;
                        if ((a_last & 0xC0) == (a_prev & 0xC0))
                            a_ctx += 0x100;
                        a_ctx2 = ((a_last & 0xE0) >> 5) + 0x3F9;
                        a_sym = (int) lb0;
                    } else {
                        a_ctx = (int) d->st.last_byte + 0x200;
                        a_ctx2 = 0x401;
                        a_sym = (int) lb0;
                    }
                    a_bm = alz_bm_predict_cost(d, a_ctx, a_ctx2, a_sym);
                    a_ci = alz_token_class_index_ro(d);
                    a_tot = d->token_class[a_ci][5];
                    a_w = (a_tot >= d->token_class[a_ci][4])
                              ? (a_tot - d->token_class[a_ci][4]) : 0u;
                    if (a_w == 0 || a_tot == 0) {
                        a_c4 = 4680u * 8u;
                    } else {
                        a_idx = (a_w << 14) / a_tot;
                        if (a_idx == 0)
                            a_idx = 1;
                        if (a_idx > 16384)
                            a_idx = 16384;
                        a_c4 = (uint32_t) AlzSseMap[a_idx];
                    }
                    fprintf(s_f, "%u\t%u\t%u\t%u\n", (unsigned) pos,
                            (unsigned) a_bm, (unsigned) a_c4,
                            (unsigned) (a_bm + a_c4));
                }
            }
            /* [cost-literal-live GATED UHA_COSTLIVE, DEFAUT-OFF] Poussée LIVE de
             * l'anneau budget FIFO-256-LIT avec le coût byte-model `a_bm` du
             * littéral COURANT (lu pré-update sur le modèle chaud lockstep), qui
             * devient l'`acc` du LITTÉRAL SUIVANT (lag-1, §13.351). Une seule
             * poussée par littéral réellement émis (pas par candidat). Seed unique
             * 255*37440 au premier littéral. MUTE s_cl_* uniquement (RIEN d'autre). */
            if (s_costlive < 0)
                s_costlive = alz_promoted_feature_enabled("UHA_COSTLIVE");
            if (s_costlive) {
                uint32_t k;
                uint8_t  lb0 = plain[d->st.output_pos];
                int  c_ctx, c_ctx2, c_sym;
                uint32_t c_bm;
                if (!s_cl_ready) {
                    uint32_t sd = alz_literal_budget_seed();
                    for (k = 0; k < 256u; k++) s_cl_ring[k] = sd;
                    s_cl_head = 0;
                    s_cl_sum  = 255ull * (uint64_t) sd;
                    s_cl_ready = 1;
                }
                if (d->st.escape_selector != 0) {
                    uint8_t c_bias = d->st.side_bias;
                    c_ctx = (int) d->st.side_secondary;
                    c_ctx2 = 0x402 + (int) d->st.escape_selector;
                    c_sym = (int) ((d->st.side_dir == 0)
                                       ? (uint8_t)(lb0 - c_bias)
                                       : (uint8_t)(c_bias - lb0));
                } else if (!d->st.escape_changed) {
                    int c_last = (int) d->st.last_byte;
                    int c_prev = (int) d->st.prev_byte;
                    c_ctx = c_last;
                    if ((c_last & 0xC0) == (c_prev & 0xC0))
                        c_ctx += 0x100;
                    c_ctx2 = ((c_last & 0xE0) >> 5) + 0x3F9;
                    c_sym = (int) lb0;
                } else {
                    c_ctx = (int) d->st.last_byte + 0x200;
                    c_ctx2 = 0x401;
                    c_sym = (int) lb0;
                }
                c_bm = alz_bm_predict_cost(d, c_ctx, c_ctx2, c_sym);
                /* [GATED UHA_ACCMIX=chemin, RE §13.436, LECTURE SEULE, DEFAUT-OFF,
                 * NON-MECANISME] substitue le cout litterel FIDELE (mixeur
                 * multi-contexte `decode_mix`/`acc` legacy) au proxy mono-terme
                 * alz_bm_predict_cost, et DUMP (pos,c_ctx,c_ctx2,c_sym,predict,mix)
                 * pour jointure vs GT acc_deconv (join par pos). Ne touche PAS le
                 * stream : c_bm ne sert qu'a la sonde de budget ici. */
                {
                    static int s_accmix_any = -1;
                    if (s_accmix_any < 0)
                        s_accmix_any = (((const char *)0) || ((const char *)0)) ? 1 : 0;
                    if (s_accmix_any) {
                    static FILE *s_mixf = NULL;
                    static int s_mixf_init = -1;
                    static int s_accnolag = -1;
                    uint32_t mixc = alz_bm_literal_cost_mix(d, c_ctx, c_ctx2, c_sym);
                    if (pos == 0u)
                        s_cl_mixlag_prev = 37440u;
                    if (s_mixf_init < 0) {
                        const char *mp = ((const char *)0);
                        s_mixf_init = 1;
                        if (mp && *mp) { s_mixf = fopen(mp, "w");
                            if (s_mixf) fprintf(s_mixf, "pos\tctx\tctx2\tsym\tpredict\tmix\n"); }
                    }
                    if (s_mixf)
                        fprintf(s_mixf, "%u\t%d\t%d\t%d\t%u\t%u\n",
                            (unsigned) d->st.output_pos, c_ctx, c_ctx2, c_sym,
                            (unsigned) c_bm, (unsigned) mixc);
                    /* [lag-1 §13.437] le legacy pousse acc[pos-1] dans l'anneau bud.
                     * [GATED UHA_ACCNOLAG, DEFAUT-OFF, §13.544] PREUVE offline :
                     * mix[pos] (cout du symbole COURANT) == acc legacy 7507/7829
                     * (95,9 %) alors que mix[pos-1] (lag-1) == 0/7507 (0 %). Le lag-1
                     * de §13.437 est FAUX ; pousser le cout COURANT rend `bud` quasi
                     * exact. Defaut (env absent) = lag-1, comportement inchange.
                     * ⚠ MESURE 2026-10-20 (jointure GT acc, prefixe aligne) : c'est
                     * l'INVERSE qui tient — lag-1 = 96,37 %, courant = 0,11 %. */
                    if (s_accnolag < 0)
                        s_accnolag = ((const char *)0) ? 1 : 0;
                    if (s_accnolag) {
                        c_bm = mixc;
                    } else {
                        c_bm = s_cl_mixlag_prev;
                        s_cl_mixlag_prev = mixc;
                    }
                    s_cl_mixlag = c_bm;   /* valeur lag-1 retenue, reprise au push si UHA_ACCMIXLAG */
                    }
                }
                /* [GATED UHA_ACCRING, DEFAUT-OFF, non-régressif] pousse le VRAI `acc`
                 * legacy = coût-SYMBOLE d'arène delta-2D du LITTÉRAL (order-1-par-
                 * valeur : relrow=byte précedent, delta=byte émis), via une ARÈNE
                 * PERSISTANTE qui APPREND à chaque littéral (alz_arena2d_score score+
                 * update, proba sur le total AVANT MAJ = sémantique legacy exacte,
                 * self-test §ARENA valide le total vs GT 2000 pos). Distribution cible
                 * mean~10700/median~6200 (§13.386) ; la sonde LIVEBUD mesurait mean
                 * clone 9445 ≈ GT. Graine 37440 et branche INCHANGÉES. Reset arène/pos
                 * à pos==0 (début de bloc, comme l'héritage). Zéro effet si env absent.*/
                {
                    static int s_accring_on = -1;
                    if (s_accring_on < 0)
                        s_accring_on = ((const char *)0) ? 1 : 0;
                    if (s_accring_on) {
                    static alz_arena2d_t *s_ar = NULL;
                    static uint32_t s_ar_seed = 0;
                    static int s_ararow_mask = -1;
                    uint32_t op = d->st.output_pos;
                    /* [§13.651 FIX clé] le row/delta validés §13.82-90 (80/80,
                     * alz_block_score_class_stub, "récurrence legacy 0x415444") sont
                     * relrow=prev, delta=(cur-prev)&0xFF — PAS l'octet absolu. Avec
                     * delta absolu, la rampe 167,168,169 rend chaque paire unique
                     * (clone froid jusqu'à idx55) ; avec delta=différence, les écarts
                     * 1,1,2 répètent et chauffent dès idx8 (comme la GT). */
                    uint8_t  ar_prev  = (op > 0u) ? plain[op - 1u] : 0u;
                    uint32_t relrow   = (uint32_t)ar_prev & (ALZ_ARENA2D_MAX_ROW - 1u);
                    uint32_t delta    = (uint32_t)((int32_t)plain[op] - (int32_t)ar_prev) & 0xFFu;
                    /* [GATED UHA_ARAROW=<bits>, DEFAUT-OFF, DIAGNOSTIC §13.655-(5)]
                     * La capture LIVE montre que la row d'arene legacy est une PETITE
                     * BANDE de classe (0x3e5..0x3e8 pour cls=6, ~4 valeurs, edi=0),
                     * PAS prev_byte (0..255). Ce knob confine la row clone a (1<<bits)
                     * lignes pour MESURER la theorie "spread = cause du bud hors-
                     * echelle" : si bud@690 chute de 8,26M vers 2,40M et que le warm
                     * rate rejoint GT, la structure bande est confirme. NON-CLoS :
                     * ne remplace PAS le vrai dispatch cls (SUBSTITUTION interdite). */
                    if (s_ararow_mask < 0) {
                        const char *arw = ((const char *)0);
                        int b = arw ? atoi(arw) : 0;
                        s_ararow_mask = (b >= 1 && b < 9) ? (int)((1u << b) - 1u) : 0;
                    }
                    if (s_ararow_mask)
                        relrow &= (uint32_t)s_ararow_mask;
                    uint32_t proba, acost, tot0;
                    if (!s_ar) { s_ar = (alz_arena2d_t *) malloc(sizeof(alz_arena2d_t));
                                 if (s_ar) alz_arena2d_init(s_ar, 32u); }
                    if (s_ar && (pos == 0u || !s_ar_seed)) {
                        alz_arena2d_init(s_ar, 32u);   /* reset bloc */
                        s_ar_seed = 1;
                    }
                    if (s_ar) {
                        uint32_t f0 = alz_arena2d_freq(s_ar, relrow, delta);
                        proba = alz_arena2d_score(s_ar, relrow, delta, &tot0);
                        (void) tot0;
                        /* [§13.393 cold-default] Symbole JAMAIS VU dans cette ligne
                         * (freq AVANT MAJ == 0) : le legacy charge le COUT FROID de
                         * graine (37440), PAS la proba 16384->cout 0 du scoreur (dont
                         * total=counter=INIT_VAL=1 donne num/total==1). Sans ceci
                         * l'anneau se remplit de 0 aux nouveaux (relrow,delta) => bud
                         * s'effondre (GT pos0-7 = 37440 froids ; GT pos8+ chauds
                         * = 27284/4785 issus de proba_to_cost). Le score est QUAND
                         * MEME appele (fait APPRENDRE l'arène, effet de bord voulu). */
                        acost = (f0 == 0u) ? alz_literal_budget_seed()
                                           : alz_score_proba_to_cost(proba);
                        c_bm  = acost;
                        /* [GATED UHA_ARACC=chemin, LECTURE SEULE, DEFAUT-OFF,
                         * NON-MECANISME] trace l'`acc` d'arène par littéral émis
                         * pour recoupement direct vs GT acc_deconv (join par pos). */
                        {
                            static FILE *s_acf = NULL;
                            static int s_acf_init = -1;
                            if (s_acf_init < 0) {
                                const char *ap = ((const char *)0);
                                s_acf_init = 1;
                                if (ap) { s_acf = fopen(ap, "w");
                                    if (s_acf) fprintf(s_acf, "pos\trelrow\tdelta\tproba\tacc\n"); }
                            }
                            if (s_acf)
                                fprintf(s_acf, "%u\t%u\t%u\t%u\t%u\n",
                                        (unsigned)op, (unsigned)relrow, (unsigned)delta,
                                        (unsigned)proba, (unsigned)acost);
                        }
                    }
                    }
                }
                /* [GATED UHA_ACCRING_C4, DEFAUT-OFF, §13.683] pousse le VRAI `acc`
                 * de l'arène fidèle alz_arena_c4 (loi row=classe §13.621, lockstep
                 * 29948/29948) dans l'anneau bud, au lieu du proxy delta-2D (ACCRING)
                 * ou byte-model. Consommation `once` (partagée avec l'injection dens
                 * UHA_ACCLIVE en dessous) => une seule avance de cascade par pos. */
                if (s_accring_c4 < 0)
                    s_accring_c4 = alz_promoted_feature_enabled("UHA_ACCRING_C4");
                if (s_accring_c4) {
                    uint32_t ac4 = alz_literal_live_score_once(plain, usize, pos);
                    if (ac4 != 0xFFFFFFFFu)
                        c_bm = ac4;
                }
                /* [GATED UHA_ACCMIXLAG, DEFAUT-OFF] le feeder de l'anneau bud redevient
                 * le `mix` byte-model du litteral PRECEDENT (lag-1), qui ECRASE la valeur
                 * C4 ci-dessus. L'evenement arene reste CONSOMME (alz_literal_live_score_once
                 * appelé) : seul le choix de la source poussee change. Zéro effet hors gate. */
                {
                    static int s_mixlag = -1;
                    if (s_mixlag < 0) s_mixlag = ((const char *)0) ? 1 : 0;
                    if (s_mixlag) c_bm = s_cl_mixlag;
                }
                /* [GATED UHA_CLPUSH=chemin, LECTURE SEULE, DEFAUT-OFF] trace la valeur
                 * REELLE poussee dans l'anneau budget (`c_bm` apres choix de source),
                 * par litteral em : `pos\tacc_pousse`. A joindre a la GT legacy
                 * `acc_legacy` (recurrence bud[t]-bud[t-1]=acc[t]-acc[t-256], verifiee
                 * 29692/29692) pour epingler l'ecart de fidelite de l'accumulateur. */
                {
                    static FILE *s_psh = NULL;
                    static int s_psh_init = -1;
                    if (s_psh_init < 0) {
                        const char *pp = ((const char *)0);
                        s_psh_init = 1;
                        if (pp && *pp) { s_psh = fopen(pp, "w"); if (s_psh) fprintf(s_psh, "pos\tacc\n"); }
                    }
                    if (s_psh) fprintf(s_psh, "%u\t%u\n", (unsigned)pos, (unsigned)c_bm);
                }
                /* [GATED UHA_LIVEWALK_PMDUMP=chemin, LECTURE SEULE, DEFAUT-OFF] publie
                 * l'etat du MAITRE porte par l'EMISSION (`s_acl.mem`, actif sous
                 * UHA_CM_EMISS) a chaque frontiere de bloc, au FORMAT de UHA_LIVEWALK_PHDUMP
                 * (`b phys relrow sum nz counter total promo`), afin d'etre juge TEL QUEL par
                 * `work/an_front.py` contre les bands LEG. Thus la granularite par EVENEMENT
                 * d'emission est testee independamment du cable dens (aucune influence sur le
                 * stream ici). Zero effet hors gate. */
                {
                    static FILE *s_pmd = NULL;
                    static int s_pmd_init = -1;
                    static uint32_t s_pmd_blk = 1u;
                    static const uint32_t s_pmd_blpos[6] =
                        { 0x0000u, 0x3100u, 0x620cu, 0x931cu, 0xc4ffu, 0xff00u };
                    if (s_pmd_init < 0) {
                        const char *pd = ((const char *)0);
                        s_pmd_init = 1;
                        if (pd && *pd) { s_pmd = fopen(pd, "w");
                            if (s_pmd) fprintf(s_pmd, "b\tphys\trelrow\tsum\tnz\tcounter\ttotal\tpromo\n"); }
                    }
                    if (s_pmd && s_acl.mem && s_pmd_blk <= 5u && pos >= s_pmd_blpos[s_pmd_blk]) {
                        while (s_pmd_blk <= 5u && pos >= s_pmd_blpos[s_pmd_blk]) {
                            uint32_t rr2;
                            for (rr2 = 0u; rr2 < ALZ_ARENA2D_MAX_ROW; rr2++) {
                                uint32_t sy2, sm2 = 0u, nz2 = 0u;
                                for (sy2 = 0u; sy2 < 256u; sy2++) {
                                    uint32_t f = s_acl.mem->freq[(rr2<<8)|sy2];
                                    sm2 += f; if (f != 0u) nz2++;
                                }
                                fprintf(s_pmd, "%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n", (unsigned)s_pmd_blk,
                                        (unsigned)(833u + rr2), (unsigned)rr2, (unsigned)sm2, (unsigned)nz2,
                                        (unsigned)s_acl.mem->counter[rr2], (unsigned)s_acl.mem->total[rr2],
                                        (unsigned)s_acl.mem->promo[rr2]);
                            }
                            fflush(s_pmd);
                            s_pmd_blk++;
                        }
                    }
                }
                s_cl_sum += (uint64_t)c_bm - (uint64_t)s_cl_ring[s_cl_head];
                s_cl_ring[s_cl_head] = c_bm;
                s_cl_head = (s_cl_head + 1u) & 0xFFu;
            }
            /* [acclive GATED UHA_ACCLIVE, DEFAUT-OFF, recette hybride §13.348]
             * Injecte le coût-littéral LIVE `acc` (arène portée alz_arena_c4,
             * lois §13.621) dans g_lmin_dens[pos] UNIQUEMENT ici, au littéral
             * réellement émis ; les positions MATCH gardent `dens`. Auto-gardé
             * si g_lmin_dens absent (UHA_LMINLIVE off) -> zéro régression. */
            if (s_acclive < 0)
                s_acclive = (((const char *)0) != NULL) ? 1 : 0;
            if (s_cmwire < 0)
                s_cmwire = (((const char *)0) != NULL) ? 1 : 0;
            /* [GATED UHA_CM_WIRE, §13.803] quand la voie fidèle est active, le producteur
             * emiprod a déjà posé g_lmin = cost[rc] BIT-EXACT (M5) : ne PAS l'écraser
             * par le coût arena_c4 approximatif d'acclive. */
            if (s_acclive && !s_cmwire && g_lmin_dens_ready && g_lmin_dens && pos < usize) {
                static int s_acl_int = -1;
                uint32_t ac;
                if (s_acl_int < 0)
                    s_acl_int = ((const char *)0) ? 1 : 0;
                g_bm_freq = d->bm_freq; g_bm_tree = d->bm_tree; g_bm_sel = (int)d->st.escape_selector;   /* expose le bm live à alz_literal_live_score_event (escape) */
                ac = alz_literal_live_score_once(plain, usize, pos);
                if (!s_acl_int && ac != 0xFFFFFFFFu)
                    g_lmin_dens[pos] = ac;
            }
            /* [A3 ESCSCHED2, PROMUE tour 138 — DÉFAUT‑ON, échappatoire `UHA_A3_ESCSCHED2=0`]
             * Horloge d'escape du legacy : la décision de classe `0x413ea0` n'est atteinte QUE par le chemin
             * du LITTÉRAL (`0x412f70`, appelé pour émettre un littéral), et seulement
             * quand `pos >= [0x45cc84]` (`0x412fe3`). `cc84` est posé par la fonction
             * elle-même (`0x4143eb mov ds:0x45cc84,eax`) au début de bloc suivant :
             *   rest = usize - pos
             *   rest <= 0x100        -> bloc de queue, classe 0, PAS de classificateur
             *   sinon blen = min(0x3200, rest) - 0x100 ; blen <= 0x800 -> classe 0
             *   sinon                -> alz_choose_block_literal_class (0x415100) sur blen octets
             * L'escape n'est émis QUE si la classe change (`0x41454a`).
             * Mesure d'appui : `mixed` = 3 appels (0, 30003, 34747) et longueurs
             * 12544 / 4744 / 256 (captures n°3 et n°14) ; `random` = 11 appels de 0 à
             * 119744, escapes seulement aux bascules 5->6 (75264) et 6->0 (119744).
             * Exécuté AVANT `alz_encode_token_class(4)` : l'escape précède le littéral. */
            if (live_sel_mode && !((const char *)0)) {
                if (pos >= live_cc84) {
                    int new_sel = (int)d->st.escape_selector;
                    uint32_t blen = 0u;
                    alz_live_select_block(d, plain, next_boundary, pos, order, live_nomm,
                                       &k_state, &new_sel, &blen,
                                       &g_lmin_dens, &g_lmin_dens_cap, &g_lmin_dens_ready);
                    if (new_sel != (int)d->st.escape_selector || d->st.escape_changed) {
                        if (alz_encode_token_class(d, 0) != 0 ||
                            alz_encode_escape(d, new_sel) != 0) {
                            rc = 3;
                            break;
                        }
                    }
                    live_cc84 = pos + (blen ? blen : 1u);
                    g_live_blk_base = pos;
                    g_live_blk_len = blen ? blen : 1u;
                    g_live_blk_end = pos + g_live_blk_len;
                }
            } else {
                static int s_es2 = -1;
                static uint32_t s_es2_cc84 = 0u;
                static uint32_t s_es2_win_end = 0u;   /* pos + fenêtre du bloc en cours */
                static uint32_t s_es2_prev_start = 0u; /* début du jeton émis au tour précédent */
                static int s_es2_pending = 0;         /* queue de parse pas encore connue */
                if (s_es2 < 0)
                    s_es2 = alz_promoted_feature_enabled("UHA_A3_ESCSCHED2");
                if (s_es2) {
                    if (pos == 0u) {
                        s_es2_cc84 = 0u;
                        s_es2_pending = 0;
                        s_es2_prev_start = 0u;
                    }
                    /* `0x4143e4: mov eax,ds:[0x45dc9c] / add eax,ebp / mov ds:[0x45cc84],eax` :
                     * cc84 = pos + QUEUE du parse de fenêtre (`0x414c20`), pas pos + fenêtre.
                     * La queue est la fin du jeton qui couvre `pos+fenêtre-1` : un match peut
                     * DÉPASSER la fenêtre (mesure : image.raw 12556, 12771 pour une fenêtre de
                     * 12544). On ne la connaît donc qu'à l'émission de ce jeton ; on pose la borne
                     * basse (fenêtre) au moment de la décision et le jeton la rectifie. */
                    if (s_es2_pending && s_es2_prev_start < s_es2_win_end && pos >= s_es2_win_end) {
                        s_es2_cc84 = pos;      /* = fin du jeton qui couvre la fenêtre */
                        s_es2_pending = 0;
                    }
                    if (pos >= s_es2_cc84) {
                        uint32_t rest = usize - pos, blen = 0u, nb = 1u, window = 0u;
                        int cur = (int)d->st.escape_selector;
                        int cls = cur;
                        if (rest <= 0x100u) {
                            nb = rest;               /* 0x413f41 : ebp <= 0x100 */
                            /* queue : ne RÉTABLIT 0 que depuis une classe STORE
                             * (mixed@34747, cur=6). Une classe CM (3) reste :
                             * image.raw@65280 et image24@190 le prouvent (aucun
                             * second escape dans les deux archives). */
                            if (pos != 0u && cur >= 5)
                                cls = 0;
                        } else {
                            /* 0x413ed9 `cmp ebp,0x4b00 ; jb 0x4143fa` : le plafond 0x3200 ne
                             * s'applique QUE si le reste >= 0x4b00 ; en dessous le bloc vaut le
                             * reste entier (mesure : image.raw@50431, reste 15105, fenêtre 14849
                             * = la queue rendue par la capture n°14). */
                            blen = (rest >= 0x4b00u) ? 0x3100u : (rest - 0x100u);
                            window = blen;
                            nb = blen;
                            /* pos 0 : appel d'INIT (capture n°14, al_in=0xff) — la
                             * fonction ne fait que POSER cc84, elle ne décide pas :
                             * la classe reste celle du `sel` d'en-tête.
                             * Classes 0/1/2/4 : le chemin B (min de coût sur les
                             * classes 0..4, `0x413fce`-`0x414008`, avec copie d'état)
                             * n'est PAS porté — on laisse la classe intacte plutôt que
                             * d'appliquer le chemin A hors de son domaine (mesure :
                             * biased/code.c/eng/records basculeraient à tort en 5). */
                            if (pos != 0u) {
                                static int s_selblk = -1;
                                if (s_selblk < 0)
                                    s_selblk = ((const char *)0) ? 1 : 0;
                                if (s_selblk && blen > 0x800u) {
                                    /* [GATED UHA_A3_SEL_BLOCK, défaut-OFF, tour 130 — opération §5-2]
                                     * la chaîne COMPLÈTE par bloc : argmin CM du bloc COURANT
                                     * (0x413fce-0x414015, `alz_ps_snapshot_percost` à `(pos, blen)`) ->
                                     * gardes `best ∈ {0,3}` -> porte RÉELLE `T×K[best] > 64×K[0]`
                                     * (0x414099, `K` recalculé à `pos` par la loi n°50) -> finder
                                     * `0x415100`. Remplace l'approximation « porte de taux `esi ≤ 64` ».
                                     * La géométrie de bloc (`0x413ed9`) et la remise à 0 de queue restent
                                     * celles portées ci-dessus. */
                                    uint32_t bp = pos, bl = blen, ci;
                                    /* `out[]` est indexe EN VALEUR ABSOLUE (`out[base..base+len)`) :
                                     * dimension usize, pas blen ; calloc car `alz_selector_try_class10` lit le
                                     * préfixe 555 même si la passe n'écrit pas tout le bloc. */
                                    uint32_t *cold = (uint32_t *) calloc((size_t) usize, sizeof(uint32_t));
                                    int best = cur;
                                    unsigned long long tot = 0ull;
                                    if (cold) {
                                        if (alz_ps_snapshot_percost(plain, usize, &bp, &bl, 1, cold) == 0
                                            && alz_ps_snapwin_n >= 1)
                                            best = alz_ps_snapwin_blk[0];
                                        for (ci = 0u; ci < bl && (uint64_t) pos + ci < (uint64_t) usize; ci++)
                                            tot += (unsigned long long) cold[pos + ci];
                                    }
                                    fprintf(stderr, "[A3SELB] pos=%u blen=%u cur=%d argmin=%d cout=%llu\n",
                                            (unsigned) pos, (unsigned) blen, cur, best, tot);
                                    cls = alz_selector_pick_candidate(plain, usize, pos, blen, best,
                                                      alz_selector_order_shift(order), cold, tot);
                                    free(cold);
                                } else if (cur != 3 && cur < 5)
                                    cls = cur;
                                else if (blen <= 0x800u)
                                    cls = (cur >= 5) ? 0 : cur;
                                else {
                                    unsigned long long bud = 0ull;
                                    int dec = alz_choose_block_literal_class(plain, pos, blen, cur,
                                                                NULL, &bud, NULL);
                                    /* `0x4140c5 mov bl,al ; test bl,bl ; je 0x4144e0` :
                                     * al == 0 = REFUS du finder = PAS de changement de
                                     * classe (ce n'est pas la classe 0). */
                                    if (dec == 0)
                                        dec = cur;
                                    if (dec != cur) {
                                        /* Porte de TAUX `0x414099` : `esi > ecx` avec
                                         *   q = cost[best] / blen / 0x249 (clamp 10)
                                         *   esi = (0x50 si best==1 sinon 0x4b) - 4*(10-q)
                                         *   ecx = 0x40 (64)
                                         * Si esi <= 64, le legacy N'APPELLE PAS `0x415100`
                                         * et garde la meilleure classe CM (`0x414435`).
                                         * Mesure : image24@12544 (constant, q~3) est
                                         * protégé ; mixed@30003 (q=10) appelle ;
                                         * image.raw@12544 (q=10) appelle et le finder
                                         * refuse (0) ; random (q=10) appelle. */
                                        unsigned long long qq;
                                        long esi;
                                        if (blen == 0u) blen = 1u;
                                        qq = bud / (unsigned long long)blen;
                                        qq /= 0x249ull;
                                        if (qq > 10ull) qq = 10ull;
                                        esi = 0x4bL - 4L * (10L - (long)qq);
                                        if (esi <= 64L)
                                            dec = cur;
                                    }
                                    cls = dec;
                                }
                            }
                        }
                        {   /* diagnostic LECTURE SEULE : sites de décision et classe rendue */
                            static int s_es2_dbg = -1;
                            if (s_es2_dbg < 0)
                                s_es2_dbg = (((const char *)0) != NULL) ? 1 : 0;
                            if (s_es2_dbg)
                                fprintf(stderr, "[ES2] pos=%u rest=%u blen=%u win=%u cur=%d cls=%d\n",
                                        (unsigned)pos, (unsigned)rest, (unsigned)blen,
                                        (unsigned)window, cur, cls);
                        }
                        if (nb == 0u) nb = 1u;
                        /* borne basse de cc84 = pos + queue minimale (la fenêtre) ; le jeton
                         * qui couvre la fenêtre la portera à sa vraie fin (cf. plus haut). */
                        if (window != 0u) {
                            s_es2_win_end = pos + window;
                            s_es2_pending = 1;
                        }
                        if (cls != (int)d->st.escape_selector || (pos != 0u && d->st.escape_changed)) {
                            if (alz_encode_token_class(d, 0) != 0 ||
                                alz_encode_escape(d, cls) != 0) {
                                rc = 3;
                                break;
                            }
                        }
                        s_es2_cc84 = pos + nb;
                        g_live_blk_base = pos;
                        g_live_blk_len  = (blen > 0u) ? blen : nb;
                        g_live_blk_end  = pos + g_live_blk_len;
                        /* [GATED UHA_A3_DENSREFRESH, défaut-ON] recalcul frais des cellules du
                         * bloc. Le legacy `0x414630` score le bloc sur l'état d'ÉMISSION sauvegardé
                         * (CHAUD), pas sur une arène fraîche : ce recalcul froid écrase les cellules
                         * chaudes du producteur (mesure eng.txt queue : sm=378976 froid vs 83464 GT,
                         * décideur 20104 al=1 à tort). `=0` laisse le producteur chaud intact. */
                        {
                            static int s_dref = -1;
                            if (s_dref < 0) s_dref = ((const char *)0) ? 1 : 0;
                            if (s_dref && g_lmin_dens && pos != 0u && pos + g_live_blk_len <= usize) {
                                uint32_t np = 0;
                                alz_ps_class_sigma((uint32_t)cls, plain + pos, g_live_blk_len, 32u, ALZ_PS_COLD0, NULL, g_lmin_dens + pos, &np);
                            }
                        }
                    }
                    s_es2_prev_start = pos;   /* début du jeton que ce tour va émettre */
                }
            }
            if (alz_encode_token_class(d, 4) != 0) {
                if (alz_true_cost_parse_enabled())
                    fprintf(stderr, "[TP-FAIL-LIT-TOK] pos=%u\n", pos);
                rc = 3;
                break;
            }
            alz_record_emitted_token(pos, 0, 4, 0u, 0u);
            /* ordre strictement miroir d'alz_decode_item (token 4) : litteral
             * (side si escape_selector != 0) => bm_flag=0 => put_byte =>
             * side_post_update (si side). */
            lb = plain[d->st.output_pos];
            /* [SOUDURE warmed‑live escape, gated UHA_LIVEWALK_ESCDUMP, défaut‑OFF] : snapshot de la
             * ligne d'escape du byte‑model live du CLONE (`bm[0x402+3]`, cls3 → 1029) à chaque FRONTIÈRE
             * de bloc (freqM par delta + fen=bm_tree). Consommé par la pré‑passe comme escape SANS GT
             * (valeurs propres émises par le clone, pas m9). Zéro effet hors gate (lecture seule). */
            {
                static FILE *s_ed = NULL; static int s_edi = -1; static uint32_t s_lastb = 0xFFFFFFFFu;
                if (s_edi < 0) { const char *ee = ((const char *)0); s_edi = (ee && *ee) ? 1 : 0; if (s_edi) s_ed = fopen(ee, "w"); }
                if (s_ed) {
                    static const uint32_t bstart[6] = {0u,0x3100u,0x620cu,0x931cu,0xc4ffu,0xff00u};
                    int bi; for (bi=0; bi<6; bi++) if (d->st.output_pos == bstart[bi] && (uint32_t)bi != s_lastb) {
                        s_lastb = (uint32_t)bi; uint32_t erow = 0x405u;   /* 0x402+cls3 */
                        uint32_t sy2;
                        for (sy2=0u; sy2<256u; sy2++)
                            fprintf(s_ed, "%u\t%u\t%u\t%u\n", (unsigned)bi, (unsigned)erow, (unsigned)sy2,
                                    (unsigned)d->bm_freq[erow][sy2]);
                        fprintf(s_ed, "%u\t%u\t%u\t%u\n", (unsigned)bi, (unsigned)erow, 9999u, (unsigned)d->bm_tree[erow][0]); /* fen */
                        fflush(s_ed);
                    }
                }
            }
            /* [DIAG UHA_ESCBMFREQ_PROBE gated, isolat, défaut‑OFF, read‑only] validation du pivot
             * in‑encode : le byte‑model LIVE du clone (bit‑exact décodeur) reproduit‑il déja
             * `freqM`/`tree` d'escape du legacy aux cellules froides `m9` ? Charge la table froide
             * (pos→(delta,freqM,fen)) puis à l'émission de ces pos, compare bm_freq[0x3F9+high3(last)][delta]
             * et bm_tree[..][0]. Zéro effet sur l'émission (sonde). Jamais expédition. */
            {
                static FILE *s_bp = NULL; static int s_bpi = -1;
                static long tp[64]; static long td[64]; static long tfm[64]; static long tfen[64]; static int tn = 0;
                if (s_bpi < 0) {
                    const char *e = ((const char *)0);
                    s_bpi = (e && *e) ? 1 : 0;
                    if (s_bpi) {
                        const char *mf = ((const char *)0);
                        s_bp = fopen(e, "w");
                        if (mf && *mf) {   /* lit les froides pass0 de m9_prodstate_b1.log */
                            char ln[256]; FILE *fp = fopen(mf, "r");
                            if (fp) { while (tn < 64 && fgets(ln, sizeof ln, fp)) {
                                char kk[16]; long a,b,c,d,e2,g,h,i,j,k,l;
                                if (sscanf(ln,"%ld %ld %ld %15s %ld %ld %ld %ld %ld %ld %ld %ld",&a,&b,&c,kk,&d,&e2,&g,&h,&i,&j,&k,&l)==12
                                    && b==0 && kk[0]=='c') { tp[tn]=12544L+a; td[tn]=e2; tfm[tn]=i; tfen[tn]=j; tn++; } } fclose(fp); } }
                        if (s_bp) fprintf(s_bp,"# pos ctx2 myfreqM legfreqM mytree legtree okm okt\n");
                    }
                }
                if (s_bp) {
                    int z; for (z=0; z<tn; z++) if ((uint32_t)tp[z] == d->st.output_pos) {
                        /* balaye les familles de contexte 0x3F9..0x410 pour TROUVER celle dont
                         * (bm_freq[.][delta], bm_tree[.][0]) == (freqM, fen) du LEG (m9).
                         * Révèle la vraie ligne d'escape (side `0x402+sel` vs high3 `0x3F9+`). */
                        int ctx; uint32_t dl = (uint32_t)td[z] & 0xffu;
                        for (ctx=0x3F9; ctx<=0x410; ctx++) {
                            long myf=(long)d->bm_freq[ctx][dl], myt=(long)d->bm_tree[ctx][0];
                            if (myf==tfm[z] || myt==tfen[z])   /* au moins un match → candidat */
                                fprintf(s_bp, "%u ctx%03X sel%u d%u myf=%ld legf=%ld myt=%ld legt=%ld %d %d\n",
                                        (unsigned)d->st.output_pos,(unsigned)ctx,(unsigned)d->st.escape_selector,(unsigned)dl,
                                        myf, tfm[z], myt, tfen[z], (myf==tfm[z]), (myt==tfen[z]));
                        }
                        fflush(s_bp);
                    }
                }
            }
            /* [DIAG UHA_SIDEFEED_PROBE gated, isolat, défaut‑OFF, read‑only] dé‑risque le port
             * in‑encode : liste les évènements d'ÉMISSION side (`escape_selector!=0`) = le feed
             * réel des lignes d'escape `0x402+cls`. Dump pos/sel/lb ; puis croiser avec la
             * distribution `freqM` LEG (m9) pour prouver que `#side_events(cls,delta avant pos)` ≈ (freqM‑2)/32. */
            {
                static FILE *s_sf = NULL; static int s_sfi = -1;
                if (s_sfi < 0) { const char *se = ((const char *)0); s_sfi = (se && *se) ? 1 : 0; if (s_sfi) { s_sf = fopen(se, "w"); if (s_sf) fprintf(s_sf,"# pos sel escrow=0x402+sel bm_tree[escrow][0] bm_tree[0x405][0]\n"); } }
                if (s_sf) {
                    uint32_t esrow = 0x402u + (uint32_t)d->st.escape_selector;
                    fprintf(s_sf, "%u\t%u\t%u\t%u\t%u\t%u\t%u\n", (unsigned)d->st.output_pos, (unsigned)d->st.escape_selector,
                            (unsigned)esrow, (unsigned)d->bm_tree[esrow][0], (unsigned)d->bm_tree[0x405][0],
                            (unsigned)d->bm_freq[0x405][3], (unsigned)d->bm_freq[0x405][251]);
                    fflush(s_sf);
                }
            }
            if (d->st.escape_selector != 0) {
                if (alz_side_encode_literal(d, lb) != 0) {
                    if (alz_true_cost_parse_enabled())
                        fprintf(stderr, "[TP-FAIL-LIT] pos=%u lb=%02X\n", pos, lb);
                    rc = 3;
                    break;
                }
            } else {
                if (alz_encode_literal(d, lb) != 0) {
                    rc = 3;
                    break;
                }
            }
            d->bm_flag = 0;
            alz_put_byte(d, lb);
            if (d->in_chain)
                d->in_chain[pos] = 1;
            if (d->st.escape_selector != 0)
                alz_side_post_update(d, lb);
            d->st.repeat_run = 0;
        }
        if (gse)
            fprintf(stderr,
                "[GATESTAT] cls3(gagnant) blk=%u | flips lit->match (PORTE accepte "
                "match que clone littéralise, PETIT)=%u (b1<12544=%u) | flips "
                "match->lit (GROS)=%u (b1=%u) | accord=%u | sans-match=%u\n",
                gs_blk, gs_flip_match, gs_flip_match_b1,
                gs_flip_lit, gs_flip_lit_b1, gs_agree, gs_nomatch);
        if (p1_on)
            fprintf(stderr,
                "[P1GATE] cls3(gagnant) Σ VRAI (persistance) | cand=%u | allow=%u "
                "deny=%u (%.1f%% allow) | diff_vs_proxy=%u | LEGACY-match: accord=%u "
                "diff=%u (%.1f%%)\n",
                p1_cand, p1_true_allow, p1_true_deny,
                p1_cand ? 100.0 * (double)p1_true_allow / (double)p1_cand : 0.0,
                p1_vs_proxy_flip, p1_legacy_agree, p1_legacy_diff,
                (p1_legacy_agree + p1_legacy_diff)
                    ? 100.0 * (double)p1_legacy_agree / (double)(p1_legacy_agree + p1_legacy_diff)
                    : 0.0);
        if (cm_on)
            fprintf(stderr,
                "[CMCOST] cls3 | cand=%u | allow_true!=allow_proxy=%u "
                "(q_proxy>=10:%u q_true>=10:%u/%u) | TRUE-cout flips "
                "lit->match(PETIT)=%u match->lit(GROS)=%u accord=%u\n",
                cm_cand, cm_flip_allow, cm_q_proxy10, cm_q_true10, cm_cand,
                cm_flip_match, cm_flip_lit, cm_agree);
        if (am_on)
            fprintf(stderr,
                "[ARGMIN] H1 (cout_token<Slittéraux, état CHAUD) | legacy-matchstarts "
                "visités=%u | regle ACCEPTE=%u MISS=%u cantcode=%u | b1 accept=%u "
                "miss=%u | rappel=%.1f%%\n",
                am_eval, am_accept, am_miss, am_cantcode,
                am_accept_b1, am_miss_b1,
                am_eval ? 100.0 * (double)(am_accept + am_cantcode) / (double)am_eval : 0.0);
        if (am_on)
            fprintf(stderr,
                "[ARGMIN-LEN] (piece (c) longueur) n=%u | ocnt==raw:%u ocnt==enc:%u "
                "ocnt<raw(longueur-limite):%u ocnt>raw(introuvable):%u | "
                "avg_raw=%.1f avg_cnt=%.1f | hist(raw-ocnt)[0..7+]=%u/%u/%u/%u/%u/%u/%u/%u\n",
                am_eval, am_raw_eq, am_enc_eq, am_shorter, am_longer,
                am_eval ? (double)am_raw_sum / (double)am_eval : 0.0,
                am_eval ? (double)am_cnt_sum / (double)am_eval : 0.0,
                am_hist[0], am_hist[1], am_hist[2], am_hist[3],
                am_hist[4], am_hist[5], am_hist[6], am_hist[7]);
        if (am_on)
            fprintf(stderr,
                "[ARGMIN-CLS] (piece (c) choix classe) n=%u | gagnant==oracle:%u "
                "DIFFERENT:%u sans-cand:%u | quand DIFF: oracle tok[t1/t2/t3]=%u/%u/%u "
                "vs notre tok=%u/%u/%u | R_len(plus-long+tie-cout) accord=%u/%u\n",
                am_eval, am_cls_match, am_cls_wrong, am_cls_nocand,
                am_otok_h[1], am_otok_h[2], am_otok_h[3],
                am_wtok_h[1], am_wtok_h[2], am_wtok_h[3],
                am_cls_match_len, am_eval);
        if (am_on)
            fprintf(stderr,
                "[ARGMIN-CLS3DIAG] oracle=TOK3 & divergent : odist==recent[1]:%u "
                "==recent[0]:%u autre:%u | notre TOK3 absent:%u\n",
                am_t3_eqr1, am_t3_eqr0, am_t3_other, am_t3_nocand);
        if (cf_on)
            fprintf(stderr,
                "[COSTFIT] divergences mesurees:%u | vrais-bits: legacy_inférieur:%u "
                "notre_inférieur:%u égal:%u | legacy_plus-long:%u même-len:%u | "
                "moy-bits legacy=%.1f notre=%.1f\n",
                cf_div, cf_oracle_lower, cf_ours_lower, cf_tie,
                cf_oracle_longer, cf_same_len,
                cf_div ? (double)cf_sum_o / cf_div : 0.0,
                cf_div ? (double)cf_sum_w / cf_div : 0.0);
        if (ct_on)
            fprintf(stderr,
                "[COSTTALLY] bloc1 (état forcé-oracle, bits fidèles) règle (match<run-lit) vs legacy :\n"
                "  legacy-MATCH : TP(coût=d'accord match)=%u  FN(coût=eût dit lit)=%u  → rappel=%.1f%%\n"
                "  legacy-LIT   : FP(coût autorise sur-match)=%u  TN(coût veto bien)=%u  → FP/(FP+TN)=%.1f%%\n"
                "  TP économie moy=%.1f o  |  FN surcoût moy=%.1f o (match pris à perte = INVESTISSEMENT recent[])  |  FP=%.1f o TN=%.1f o\n",
                ct_tp, ct_fn,
                (ct_tp + ct_fn) ? 100.0*ct_tp/(ct_tp + ct_fn) : 0.0,
                ct_fp, ct_tn,
                (ct_fp + ct_tn) ? 100.0*ct_fp/(ct_fp + ct_tn) : 0.0,
                ct_tp ? (double)ct_tp_under/ct_tp/8.0 : 0.0,
                ct_fn ? (double)ct_fn_over/ct_fn/8.0 : 0.0,
                ct_fp ? (double)ct_fp_save/ct_fp/8.0 : 0.0,
                ct_tn ? (double)ct_tn_save/ct_tn/8.0 : 0.0);
        if (ct_on && (ct_tp + ct_fp))
            fprintf(stderr,
                "[COSTTALLY-HIST] TP n=%u : tok[1/2/3]=%u/%u/%u | slot0..4=%u/%u/%u/%u/%u absent=%u | len[2-3/4-7/8-15/16+]=%u/%u/%u/%u\n"
                "[COSTTALLY-HIST] FP n=%u : tok[1/2/3]=%u/%u/%u | slot0..4=%u/%u/%u/%u/%u absent=%u | len[2-3/4-7/8-15/16+]=%u/%u/%u/%u\n",
                ct_tp, ct_tp_tok[1], ct_tp_tok[2], ct_tp_tok[3],
                ct_tp_slot[0], ct_tp_slot[1], ct_tp_slot[2], ct_tp_slot[3], ct_tp_slot[4], ct_tp_slot[ALZ_MAX_RECENT],
                ct_tp_len[0], ct_tp_len[1], ct_tp_len[2], ct_tp_len[3],
                ct_fp, ct_fp_tok[1], ct_fp_tok[2], ct_fp_tok[3],
                ct_fp_slot[0], ct_fp_slot[1], ct_fp_slot[2], ct_fp_slot[3], ct_fp_slot[4], ct_fp_slot[ALZ_MAX_RECENT],
                ct_fp_len[0], ct_fp_len[1], ct_fp_len[2], ct_fp_len[3]);
        if (ct_on && (ct_tp + ct_fp))
            fprintf(stderr,
                "[COSTTALLY-JOINT] (nouvelle=dist absente de recent[] ; court=len<=7)\n"
                "  TP : new_short=%u new_long=%u | exist_short=%u exist_long=%u\n"
                "  FP : new_short=%u new_long=%u | exist_short=%u exist_long=%u\n",
                ct_tp_ns, ct_tp_nl, ct_tp_es, ct_tp_el,
                ct_fp_ns, ct_fp_nl, ct_fp_es, ct_fp_el);
        /* [A5.3-k a] calibration sur l'état legacy (mode forcé) : slot×len des vrais matchs. */
        if (ct_on && g_oracle && (ct_tp + ct_fn))
            fprintf(stderr,
                "[RECENCYCAL-LEGACY] vrais matchs (état legacy) : slot0..11/absent=%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u | len[2-3/4-7/8-15/16+]=%u/%u/%u/%u\n",
                lg_slot[0], lg_slot[1], lg_slot[2], lg_slot[3], lg_slot[4], lg_slot[5],
                lg_slot[6], lg_slot[7], lg_slot[8], lg_slot[9], lg_slot[10], lg_slot[11], lg_slot[ALZ_MAX_RECENT],
                lg_len[0], lg_len[1], lg_len[2], lg_len[3]);
        /* [A5.3-k b] table des candidats clone (mode non-forcé) → balayage K/L hors-ligne, écrite 1×. */
        if (ct_on && !g_oracle && g_amref) {
            FILE *fo = fopen("research/gt_scorer/recencygate_table.tsv", "w");
            if (fo) {
                int s_, l_, k_;
                fprintf(fo, "# slot len_bucket legacykind count  (len:0=2-3,1=4-7,2=8-15,3=16+ ; slot %d=nouvelle/absente)\n",
                        ALZ_MAX_RECENT);
                for (s_ = 0; s_ <= ALZ_MAX_RECENT; s_++)
                    for (l_ = 0; l_ < 4; l_++)
                        for (k_ = 0; k_ < 2; k_++)
                            if (rg_tbl[s_][l_][k_])
                                fprintf(fo, "%d %d %d %u\n", s_, l_, k_, rg_tbl[s_][l_][k_]);
                fclose(fo);
                fprintf(stderr, "[RECENCYGATE] table clone écrite research/gt_scorer/recencygate_table.tsv\n");
            }
        }
        /* [A5.3-l] dump de la table propre (état legacy, mode forcé + UHA_RECENCYGATE). */
        if (rgprobe_on && g_oracle && !lt_dumped) {
            lt_dumped = 1;
            FILE *fo = fopen("research/gt_scorer/recencygate_table_legacy.tsv", "w");
            if (fo) {
                int s_, l_, k_;
                uint32_t n1 = 0, n0 = 0;
                fprintf(fo, "# slot len_bucket kind count  (len:0=2-3,1=4-7,2=8-15,3=16+ ; slot %d=nouvelle ; kind:1=match legacy,0=LIT legacy mais finder propose)\n",
                        ALZ_MAX_RECENT);
                for (s_ = 0; s_ <= ALZ_MAX_RECENT; s_++)
                    for (l_ = 0; l_ < 4; l_++)
                        for (k_ = 0; k_ < 2; k_++)
                            if (lt_tbl[s_][l_][k_]) {
                                fprintf(fo, "%d %d %d %u\n", s_, l_, k_, lt_tbl[s_][l_][k_]);
                                if (k_) n1 += lt_tbl[s_][l_][k_]; else n0 += lt_tbl[s_][l_][k_];
                            }
                fclose(fo);
                fprintf(stderr,
                    "[RECENCYGATE-LEGACY] état legacy propre : %u matchs legacy (kind1) + %u cibles veto (kind0, finder propose) → research/gt_scorer/recencygate_table_legacy.tsv\n",
                    n1, n0);
            }
        }
        alz_replay_trace_free(g_amref); g_amref = NULL;
        /* [A5.3-m] bilan finder de base vs legacy (mode forcé, non-émissif). */
        if (fd_on && fd_lmatch) {
            fprintf(stderr,
                "[FINDERDBG-a] vrais matchs legacy=%u | finder: MISS=%u sameEq=%u sameLong=%u sameShort=%u DIFF=%u(long=%u short=%u eqlen=%u NEWdist=%u) tokmatch=%u/%u\n",
                fd_lmatch, fd_miss, fd_same_eq, fd_same_long, fd_same_short,
                fd_diff, fd_diff_long, fd_diff_short, fd_diff_eqlen, fd_diff_new, fd_tokmatch, fd_lmatch);
            fprintf(stderr,
                "[FINDERDBG-b] cibles veto (finder propose/legacy LIT)=%u : newdist=%u | exist_short(len<=7)=%u | exist_long(len>=8)=%u\n",
                fb_veto, fb_new, fb_exist_short, fb_exist_long);
            fprintf(stderr,
                "[LOOKAHEAD-n] delta au prochain départ legacy après cible veto : d1=%u d2-4=%u d5-8=%u d9-16=%u d17-64=%u d65+=%u none=%u | steal(finder couvrirait le départ)=%u\n",
                la_d1, la_d2_4, la_d5_8, la_d9_16, la_d17_64, la_d65p, la_none, la_steal);
            fflush(stderr);
        }
        if (fdump) fclose(fdump);
        if (cfdump) { fflush(cfdump); fclose(cfdump);
            fprintf(stderr, "[COSTFLUSH] wrote %s\n", cfe); fflush(stderr); }
        free(seed_arena);
        free(seed_ctx3);
        if (ld_f) { fflush(ld_f); fclose(ld_f); }
        if (s_c4df) { fflush(s_c4df); fclose(s_c4df); s_c4df = NULL; }
        free(ld_ar);
        free(ld_ctx3);
    }

    if (rc == 0 && uha_rcw_flush(&w) != 0)
        rc = 3;

    alz_replay_trace_free(g_oracle);
    g_oracle = NULL;

    if (rc != 0) {
        if (g_a3_pass != 0 && w.buf) {
            s_pass_rc_buf = w.buf;
            s_pass_rc_cap = w.cap;
            w.buf = NULL;
            w.cap = 0u;
        }
        uha_rcw_free(&w);
        return rc;
    }
    if (g_a3_pass != 0) {
        uha_progress_report(progress_stage, usize, usize, UHA_PROGRESS_SIZE_UNKNOWN);
        s_pass_rc_buf = w.buf;
        s_pass_rc_cap = w.cap;
        w.buf = NULL;
        w.cap = 0u;
        uha_rcw_free(&w);
        *out = NULL;
        *outlen = 0;
        return 0;
    }
    *out = w.buf;
    *outlen = w.pos;
    uha_progress_report(progress_stage, usize, usize, w.pos);
    w.buf = NULL;
    uha_rcw_free(&w);
    return 0;
}

int uha_alz_encode_ws(const uint8_t *plain, uint32_t usize,
                      int order,
                      const uint32_t *member_ends, int nmembers,
                      int escape_sel, int min_len, int tok2_min, int lazy,
                      uint8_t **out, size_t *outlen,
                      uha_alz_ws *ws)
{
    (void)ws;
    return uha_alz_encode(plain, usize, order, member_ends, nmembers,
                          escape_sel, min_len, tok2_min, lazy,
                          out, outlen);
}

