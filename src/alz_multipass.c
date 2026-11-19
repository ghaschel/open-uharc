/* Literal-mask fixed-point passes and pass-state reset.
 * Extracted from alz.c; experiment paths and state lifetimes are preserved. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "alz.h"
#include "alz_priv.h"
#include "alz_lm.h"
#include "alz_literal_cost_internal.h"
#include "alz_literal_live_internal.h"
#include "alz_literal_prepass_internal.h"
#include "alz_multipass_internal.h"

/* [GATED UHA_A3_TWOPASS] remise à zéro des états de PROCESSUS entre passes internes.
 * Deux fuites mesurées ce tour (2026‑11‑01), toutes deux innocentes en un fichier par
 * processus mais décisives dès qu'une encode en rappelle une autre dans le même process :
 *  - `g_lmin_dens`/`g_lmin_dens_ready` : cache GLOBAL du producteur, pas de l'appel — sans
 *    reset la passe suivante réutilise le `dens` de la précédente (30 247 vs 29 899) ;
 *  - `g_lmgov_vtab` (table `v` du gouverneur `0x412c0a`, init 0 par fichier) : le memset
 *    interne est gardé par `if (pos == 0u)` **à l'intérieur** du bloc du gouverneur, bloc
 *    jamais atteint en `pos 0` (gare `have2`) → la table survit à la passe précédente et
 *    la première décision de la passe suivante lit `v=14` au lieu de `v=0` (mesuré sur
 *    `UHA_DECDBG`, `pos=57`). Remise à zéro ici = exactement la sémantique calloc du
 *    processus frais. Aucune valeur ajustée : on rétablit l'init observée du legacy.
 * Appelée uniquement par `alz_prepare_converged_literal_mask` (gate OFF = jamais exécutée, chemin figé). */
void alz_reset_internal_pass_state(void);

/* [walk-candidate GATED UHA_EMITWALK=chemin, LECTURE SEULE] dump de la MARCHE
 * RÉELLEMENT ÉMISE par le clone (UN seul enregistrement par token engagé, pas
 * par candidat visité) : `pos\tM\ttoken\tdist\tcount` pour un match, `pos\tL`
 * pour un littéral. Sert à diffister offline le parse du clone (7024) vs la
 * marche legacy (c30e_proxybud.tsv, lignes alR==1 = matchs émis) pour localiser
 * le 1er fork de MARCHE. Zero effet quand UHA_EMITWALK absent (defaut-OFF). */
/* [GATED UHA_A3_TWOPASS, DEFAUT-OFF, TOUR 115, lane ALZ -m3] PASSE 1 INTERNALISÉE : le
 * masque des positions‑LITTÉRAL n'est plus un fichier `tmp` passé par `UHA_EMIPROD`, il
 * naît **dans** `uha_c`. Déroulé d'une encode jugée :
 *   passe 1 (froide)  = le chemin standard d'aujourd'hui (`alz_ps_snapshot_percost`,
 *                       voie single‑pass) ; elle ENREGISTRE ses propres positions‑LIT ;
 *   passes chaudes    = `UHA_A3_DENSV2` + `UHA_A3_ESCLINE` avec le masque interne, et
 *                       on regénére le masque à chaque passe jusqu'au POINT FIXE ;
 *   passe finale      = l'appel réel, avec le masque convergé, qui rend l'archive.
 * C'est la mécanique à deux passes du legacy (la salve de frontière `0x414997` recalcule
 * les cellules du bloc à partir de l'état laissé par l'émission des blocs précédents) :
 * la table des positions‑LIT est un état INTERNE du moteur, pas une donnée extérieure.
 * Zéro effet sans `UHA_A3_TWOPASS` : `g_a3_pass` reste 0 et la branche `EMIPROD` lit
 * exactement le fichier comme avant. */
uint8_t *g_a3_litmask = NULL;      /* masque auto‑produit : 1 = position émise en LIT */
static uint32_t g_a3_litmask_n = 0u;
static uint32_t g_a3_litmask_cap = 0u;
int      g_a3_pass = 0;            /* 0 = cours normale · 1 = passe froide · 2 = passe chaude */
int      g_a3_twopass_ready = 0;   /* 1 = un masque convergé est prêt pour la passe finale */
int      g_a3_class0_ready = 0;    /* [UHA_A3_CLASS0] 1 = masque de la passe froide -m1/-m2 prêt */
static int      g_a3_twopass_passes = 0;  /* [diagnostic] nombre de passes internes effectuées */
uint8_t *g_a3_mask_prev = NULL;    /* DOUBLE BUFFER : masque transmis au producteur de la
                                           * passe en cours (= celui enregistre par la precedente) */
static uint32_t g_a3_mask_prev_cap = 0u;

/* Le producteur d'une passe doit lire le masque ENREGISTRE PAR LA PASSE PRECEDENTE, pas le
 * tampon que cette passe est en train de remplir (mesure 2026-11-01 : confusion des deux =
 * `nlit=0` dans le producteur, ligne d'escape jamais creditée, point fixe interne faux a
 * 29 616 LIT / 7 003 o au lieu de 29 948 / 7 002 o). */
const uint8_t *alz_previous_pass_literal_mask(uint32_t usize)
{
    const uint8_t *m;
    if (g_a3_pass == 1 || g_a3_pass == 3) /* passe froide / class0 chaude : pas de masque twopass */
        return NULL;
    if (g_a3_pass == 0 && !g_a3_twopass_ready)
        return NULL;                    /* gate OFF : cours normal, rien ne change */
    m = (g_a3_pass != 0) ? g_a3_mask_prev : g_a3_litmask;
    return (m && g_a3_litmask_n == usize) ? m : NULL;
}

void alz_record_emitted_token(uint32_t pos, int is_match, int token,
                           uint32_t dist, uint32_t count)
{
    static int s_inited = 0;
    static FILE *s_f = NULL;
    /* [GATED UHA_A3_TWOPASS] enregistrement du masque interne : même sémantique que la
     * trace `[T] <pos> LIT` du décodeur (position de départ du jeton). */
    if (g_a3_pass != 0 && !is_match && g_a3_litmask && pos < g_a3_litmask_n)
        g_a3_litmask[pos] = 1u;
    if (!s_inited) {
        const char *ep = ((const char *)0);
        s_inited = 1;
        if (ep) s_f = fopen(ep, "w");
    }
    if (!s_f)
        return;
    if (is_match)
        fprintf(s_f, "%u\tM\t%d\t%u\t%u\n", (unsigned) pos, token,
                (unsigned) dist, (unsigned) count);
    else
        fprintf(s_f, "%u\tL\n", (unsigned) pos);
}

void alz_reset_internal_pass_state(void)
{
    g_lmin_dens_ready = 0;
    if (g_lmgov_vtab) memset(g_lmgov_vtab, 0, LM_V_CTXSIZE);
    g_nblk = 0;
    g_live_blk_base = 0u;
    g_live_blk_len  = 0u;
    g_live_blk_end  = 0u;
    g_lmin_live_ready = 0;
    s_cl_ready = 0;
    s_cl_mixlag = 37440u;
    s_cl_mixlag_prev = 37440u;
    s_acl_ev_pos = 0xFFFFFFFFu;
    s_acl_ev_cost = 0xFFFFFFFFu;
    s_acl.done = ACL_DONE_NONE;
    s_acl.esc_wait = 0;
    s_acl.kprev = 0u;
    s_acl.sg = 0;
    s_acl.ctx = 0u;
}

/* [GATED UHA_A3_TWOPASS_DUMP=<prefixe>, LECTURE SEULE] dump du masque interne après chaque
 * passe interne (`<prefixe>.p<n>.lits`, une position par ligne) : sert à diffasser les
 * passes imbriquées contre leurs jumelles rendues par des PROCESSUS FRAIS (même masque
 * d'entrée) et à localiser la première position divergente. Aucun effet sur les décisions. */
static void alz_dump_internal_pass_mask(int np, const uint8_t *mask, uint32_t usize)
{
    const char *dp = ((const char *)0);
    char path[1100];
    FILE *f;
    uint32_t s;
    if (!dp || !*dp)
        return;
    snprintf(path, sizeof path, "%s.p%d.lits", dp, np);
    f = fopen(path, "w");
    if (!f)
        return;
    for (s = 0u; s < usize; s++)
        if (mask[s])
            fprintf(f, "%u\n", (unsigned) s);
    fclose(f);
}

/* [GATED UHA_A3_TWOPASS] préparation des passes internes (voir le bloc ci‑dessus).
 * Appelée EN TÊTE d'encode, avant tout état local : les imbrications se déroulent donc
 * sur des appels jumeaux du chemin normal. Garde anti‑récursion : `g_a3_pass != 0`.
 * Plafond de 8 passes ; au‑delà, la dernière table obtenue est utilisée, et le compte
 * de passes est rendu par `[A3TP]` sur stderr (diagnostic gated, aucune valeur injectée). */
void alz_prepare_converged_literal_mask(const uint8_t *plain, uint32_t usize, int order,
                               const uint32_t *member_ends, int nmembers,
                               int escape_sel, int min_len, int tok2_min, int lazy)
{
    uint8_t *bout = NULL;
    size_t   blen = 0;
    int      k, n;

    uint32_t need = usize ? usize : 1u;
    if (!g_a3_mask_prev || g_a3_mask_prev_cap < need) {
        free(g_a3_mask_prev);
        g_a3_mask_prev = (uint8_t *) calloc(need, 1u);
        g_a3_mask_prev_cap = g_a3_mask_prev ? need : 0u;
    }
    if (!g_a3_litmask || g_a3_litmask_cap < need) {
        free(g_a3_litmask);
        g_a3_litmask = (uint8_t *) calloc(need, 1u);
        g_a3_litmask_cap = g_a3_litmask ? need : 0u;
    }
    if (!g_a3_mask_prev || !g_a3_litmask) return;
    g_a3_litmask_n = usize;
    g_a3_twopass_passes = 0;

    /* (1) passe FROIDE : le chemin standard d'aujourd'hui (aucun masque, aucun DENSV2) ;
     *     elle enregistre ses propres positions‑LIT dans `g_a3_litmask`. */
    memset(g_a3_litmask, 0, (size_t) usize);
    g_a3_pass = 1;
    alz_reset_internal_pass_state();
    n = uha_alz_encode(plain, usize, order, member_ends, nmembers, escape_sel,
                       min_len, tok2_min, lazy, &bout, &blen);
    free(bout); bout = NULL; blen = 0;
    g_a3_twopass_passes++;
    if (n != 0) { g_a3_pass = 0; return; }
    alz_dump_internal_pass_mask(0, g_a3_litmask, usize);   /* [UHA_A3_TWOPASS_DUMP] masque de la passe froide */
    {   /* [diagnostic gated] compte de la passe froide : doit tomber sur le masque que
         * rendrait la voie single-pass lue dans sa propre trace de jetons. */
        uint32_t s0, n0 = 0u;
        if (((const char *)0)) {
            for (s0 = 0u; s0 < usize; s0++) n0 += g_a3_litmask[s0] ? 1u : 0u;
            fprintf(stderr, "[A3TP] passe froide: %u LIT\n", (unsigned) n0);
        }
    }

    /* (2) passes CHAUDES : producteur hybride `DENSV2` + ligne d'escape dérivée
     *     `ESCLINE`, masque régénéré à chaque passe jusqu'au POINT FIXE (le masque
     *     utilisé rend exactement le même masque) — auto‑cohérence, aucune GT. */
    for (k = 0; k < 8; k++) {
        memcpy(g_a3_mask_prev, g_a3_litmask, (size_t) usize);   /* le masque de LA PASSE PRECEDENTE */
        memset(g_a3_litmask, 0, (size_t) usize);                /* tampon d'enregistrement neuf */
        g_a3_pass = 2;
        alz_reset_internal_pass_state();
        n = uha_alz_encode(plain, usize, order, member_ends, nmembers, escape_sel,
                           min_len, tok2_min, lazy, &bout, &blen);
        free(bout); bout = NULL; blen = 0;
        g_a3_twopass_passes++;
        alz_dump_internal_pass_mask(k + 1, g_a3_litmask, usize);   /* masque de la passe chaude k */
        if (n != 0) break;
        if (memcmp(g_a3_mask_prev, g_a3_litmask, (size_t) usize) == 0) break;
        if (((const char *)0)) {   /* [diagnostic gated] masque rendu par la passe chaude no k. */
            uint32_t s0, n0 = 0u;
            for (s0 = 0u; s0 < usize; s0++) n0 += g_a3_litmask[s0] ? 1u : 0u;
            fprintf(stderr, "[A3TP] passe chaude %d: %u LIT\n", (unsigned) k, (unsigned) n0);
        }
    }
    g_a3_pass = 0;
    g_a3_twopass_ready = 1;
    alz_reset_internal_pass_state();          /* la passe finale doit REcalculer son propre `dens` */
    if (((const char *)0)) {
        uint32_t s, nl = 0u;
        for (s = 0u; s < usize; s++) nl += g_a3_litmask[s] ? 1u : 0u;
        fprintf(stderr, "[A3TP] passes internes=%d masque=%u LIT\n",
                (unsigned) g_a3_twopass_passes, (unsigned) nl);
    }
}

/* [UHA_A3_CLASS0, défaut-ON, -m1/-m2 (order<72, sel 0/10)] PASSE FROIDE + point fixe
 * interne : enregistre ses positions-LITTÉRAL dans g_a3_litmask puis itère jusqu'au
 * point fixe (g_a3_pass=3, max 8 passes chaudes) en relisant g_a3_mask_prev via
 * alz_overlay_class0_density. La passe finale (g_a3_pass=0, g_a3_class0_ready=1) réutilise
 * le masque convergé. Anti-récursion : g_a3_pass!=0. */
void alz_prepare_class0_literal_mask(const uint8_t *plain, uint32_t usize, int order,
                              const uint32_t *member_ends, int nmembers, int escape_sel,
                              int min_len, int tok2_min, int lazy)
{
    uint8_t *bout = NULL;
    size_t   blen = 0;
    int      k, n, c0_passes = 0;
    uint32_t need = usize ? usize : 1u;
    if (!g_a3_mask_prev || g_a3_mask_prev_cap < need) {
        free(g_a3_mask_prev);
        g_a3_mask_prev = (uint8_t *) calloc(need, 1u);
        g_a3_mask_prev_cap = g_a3_mask_prev ? need : 0u;
    }
    if (!g_a3_litmask || g_a3_litmask_cap < need) {
        free(g_a3_litmask);
        g_a3_litmask = (uint8_t *) calloc(need, 1u);
        g_a3_litmask_cap = g_a3_litmask ? need : 0u;
    }
    if (!g_a3_mask_prev || !g_a3_litmask) return;
    g_a3_litmask_n = usize;
    memset(g_a3_litmask, 0, (size_t) usize);
    g_a3_pass = 1;                 /* passe froide : chemin standard, enregistre ses LIT */
    alz_reset_internal_pass_state();
    n = uha_alz_encode(plain, usize, order, member_ends, nmembers, escape_sel,
                       min_len, tok2_min, lazy, &bout, &blen);
    free(bout); bout = NULL; blen = 0;
    c0_passes++;
    if (n != 0) { g_a3_pass = 0; return; }
    g_a3_class0_ready = 1;
    for (k = 0; k < 8; k++) {
        memcpy(g_a3_mask_prev, g_a3_litmask, (size_t) usize);
        memset(g_a3_litmask, 0, (size_t) usize);
        g_a3_pass = 3;             /* passe chaude class0 : overlay depuis g_a3_mask_prev */
        alz_reset_internal_pass_state();
        n = uha_alz_encode(plain, usize, order, member_ends, nmembers, escape_sel,
                           min_len, tok2_min, lazy, &bout, &blen);
        free(bout); bout = NULL; blen = 0;
        c0_passes++;
        if (n != 0) {
            memcpy(g_a3_litmask, g_a3_mask_prev, (size_t) usize);
            break;
        }
        if (memcmp(g_a3_mask_prev, g_a3_litmask, (size_t) usize) == 0)
            break;
    }
    g_a3_pass = 0;
    g_a3_class0_ready = 1;
    alz_reset_internal_pass_state();               /* la passe finale REcalcule dens + overlay fidèle */
    if (((const char *)0)) {
        uint32_t s, nl = 0u;
        for (s = 0u; s < usize; s++) nl += g_a3_litmask[s] ? 1u : 0u;
        fprintf(stderr, "[A3C0] passes=%d masque=%u LIT\n", c0_passes, (unsigned) nl);
    }
}

