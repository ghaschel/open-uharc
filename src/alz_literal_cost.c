/* Literal cost snapshots, reference-block budgets, and arena scan diagnostics.
 * Extracted from alz.c; experiment paths and state lifetimes are preserved. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "alz_priv.h"
#include "alz_parse_score.h"
#include "alz_arena2d.h"
#include "alz_literal_cost_internal.h"
#include "alz_parser_internal.h"

/* [A5.2 gated UHA_P1GATE, LECTURE SEULE, non-wired] Table des VRAIS Σ du vainqueur
 * par bloc de scoring (image.raw), pré-roulée par PERSISTANCE carry (P1 déterministe
 * du plaintext, §13.167). Fichier-scope pour relecture dans la boucle d'émission : on
 * alimente alz_parse_budget_allows_match avec le Σ VRAI (au lieu du proxy gs_cost) et on mesure
 * l'accord de la porte avec la DECISION LEGACY (g_oracle->kind) + retournement de la
 * dominance DENY (mémoire 847098a9). N'affecte RIEN hors garde. */
static uint32_t p1g_lo[6], p1g_hi[6], p1g_sig[6], p1g_len[6];
int      p1g_ready = 0;

void alz_precompute_reference_block_costs(const uint8_t *plain, uint32_t usize)
{
    static const uint32_t blpos[6] = {0x0000u, 0x3100u, 0x620cu, 0x931cu, 0xc4ffu, 0xff00u};
    static const uint32_t blen[6]  = {0x3100u, 0x3100u, 0x3100u, 0x3100u, 0x3a01u, 0x100u};
    alz_ps_carry_t st[ALZ_PS_NCLASS];
    uint32_t seed = 0u;
    int b, k;
    for (k = 0; k < (int)ALZ_PS_NCLASS; k++) { st[k].arena = NULL; st[k].ebx = st[k].flag = st[k].ebp = 0u; }
    for (b = 0; b < 6; b++) {
        uint32_t sigma[ALZ_PS_NCLASS];
        uint32_t base = blpos[b], len = blen[b], w;
        if (base >= usize) { len = 0u; }
        else if (base + len > usize) { len = usize - base; }
        p1g_lo[b] = base; p1g_hi[b] = base + len; p1g_len[b] = len; p1g_sig[b] = 0u;
        if (len) {
            w = alz_ps_block_argmin_carry(st, seed, plain, base, len, 32u, ALZ_PS_COLD0, sigma, NULL);
            p1g_sig[b] = sigma[w];
            seed = w;
        }
    }
    alz_ps_carry_free(st);
    p1g_ready = 1;
}

int alz_reference_block_cost_at(uint32_t pos, uint64_t *sig, uint32_t *len)
{
    int b;
    for (b = 0; b < 6; b++)
        if (pos >= p1g_lo[b] && pos < p1g_hi[b]) { *sig = p1g_sig[b]; *len = p1g_len[b]; return b; }
    return -1;
}

/* [a5c2f-c-lmin-asm GATED UHA_LMINLIVE, LECTURE SEULE, NON-EMISSIF, DEFAUT-OFF]
 * Table `dens[]` GLOBALE = cout LUT de la classe GAGNANTE par bloc (argmin),
 * pre-roulee from-plain. Miroir EXACT du producteur UHA_PSDUMP (d2_costdump_dump,
 * alz_d2score.c l.609) dont la justesse est prouvee 4014/4014 vs la verite legacy
 * (dens_clone.tsv==dens_truth.tsv). Sert a `sm=SUM dens[off,key)` (et `bud` proxy)
 * du feeder lm_in LIVE. Indexee en position ABSOLUE (chaque bloc a sa table propre,
 * base-reset : block0 base=0 donc abs==rel). Ne mute NI d NI l'emission. */
uint32_t *g_lmin_dens = NULL;
uint32_t  g_lmin_dens_cap = 0u;
int g_lmin_dens_ready = 0;
/* [GATED UHA_LIVEGOV, défaut-OFF, §14.043] Coût LIVE du maître (arena2d promo‑échauffée
 * +0x20/position émise), écrit par l'acclive (EMISS) pendant l'émission. Quand actif,
 * alz_dynamic_parse_literal_cost préfère cette table (voie single‑pass/point‑fixe) à la fenêtre proxy
 * COSTSNAP. Sans gate : g_lmin_live jamais consulté → comportement strictement inchangé. */
uint32_t *g_lmin_live = NULL;
int g_lmin_live_ready = 0;
int alz_live_master_cost_enabled(void)
{
    static int s = -1;
    if (s < 0)
        s = ((const char *)0) ? 1 : 0;
    return s;
}
/* [GATED UHA_LIVEGOV, défaut-OFF, §14.044] Cœur single‑pass : avance un réplica du
 * MAÎTRE (arena2d, promo‑échauffée +0x20) sur les octets `plain` jusqu'à `p` et renvoie
 * le coût LIVE en `p` (row=(ctx>>8)&0x1ff, ctx roule plain — valable sur le front
 * LITTÉRAL où recon==plain, la région de la razor @13809). Mémorisé par (plain,usize,
 * covered). Re-init si `p` repart à 0 (nouvel appel/entrée). Zéro effet hors gate. */
uint32_t alz_live_master_literal_cost_at(const uint8_t *plain, uint32_t usize, uint32_t p)
{
    static alz_arena2d_t *m = NULL;
    static const uint8_t *s_pl = NULL;
    static uint32_t s_cov = 0u, s_ctx = 0u;
    if (!m) { m = (alz_arena2d_t *) malloc(sizeof(alz_arena2d_t)); if (m) alz_arena2d_init(m, 32u); }
    if (!m) return alz_literal_cost(NULL, plain, usize, p, 1);
    if (plain != s_pl || p == 0u) { alz_arena2d_init(m, 32u); s_pl = plain; s_cov = 0u; s_ctx = 0u; }
    if (p > usize) p = usize;
    while (s_cov < p) {   /* avancer le maître sur plain[s_cov] : score+LEARN (promo +0x20) */
        uint32_t sym = (uint32_t) plain[s_cov] & 0xffu, row, out = 0u, cost;
        s_ctx = ((s_ctx << 8) | sym) & 0x1FFFFu;
        row = (s_ctx >> 8) & 0x1FFu;
        cost = alz_arena2d_score(m, row, sym, &out);   /* &out ⇒ LEARN promo (single‑pass à chaud) */
        /* [§14.049 cadence] rescale FLOOR `0x414590` dès que le total de ligne franchit
         * le seuil (miroir `alz_density_trace_advance_arena` l.1870) : évite la saturation/surchauffe du maître. */
        if (m->total[row] >= ALZ_ARENA2D_RESCALE)
            alz_arena2d_rescale(m, row);
        s_cov++;
        if (s_cov - 1u == p - 1u) return cost;          /* coût évalué au dernier octet avant p */
    }
    return alz_literal_cost(NULL, plain, usize, p, 1);
}
/* [a5-d3 UHA_DPSNAP, DEFAUT-OFF] Definitions des forward-decls de l.~820.
 * alz_dynamic_parse_literal_cost : poids litteral du DP = cout d'arène SNAPSHOT (g_lmin_dens,
 * alimente par alz_ps_snapshot_percost sous UHA_COSTSNAP) ; repli sur
 * alz_literal_cost si le snapshot n'est pas pret (garde non-émissive). */
int alz_dynamic_parse_snapshot_enabled(void)
{
    static int s = -1;
    if (s < 0)
        s = ((const char *)0) ? 1 : 0;
    return s;
}
uint32_t alz_dynamic_parse_literal_cost(alz_dec *d, const uint8_t *plain, uint32_t usize,
                           uint32_t p)
{
    /* [GATED UHA_LIVEGOV] gouverner la near‑tie par le coût LIVE du maître quand prêt. */
    if (alz_live_master_cost_enabled() && plain) {
        uint32_t lc = alz_live_master_literal_cost_at(plain, usize, p);
        if (lc) return lc;
    }
    if (alz_live_master_cost_enabled() && g_lmin_live_ready && g_lmin_live && p < usize && g_lmin_live[p])
        return g_lmin_live[p];
    if (g_lmin_dens_ready && g_lmin_dens && p < usize)
        return g_lmin_dens[p];
    return alz_literal_cost(d, plain, usize, p, 1);
}
/* [a5c2f-c-govern GATED UHA_LMGovern] Table primaire `v` du décideur (0x412c0a,
 * LM_V_CTXSIZE octets, init 0) : get au contexte courant w16+(dh!=1?0x10000:0)
 * avant décision, put = DL à CHAQUE émission match. Non-NULL <=> gouvernance
 * active (donc le put en l.3153 est auto-gardé, zéro effet défaut). */
uint8_t *g_lmgov_vtab = NULL;

/* [GATED UHA_DENSDUMP=chemin, LECTURE SEULE] dump pos\tcost de g_lmin_dens,
 * pour comparer offline le sm produit par cold-dens vs snapshot-dens au `sm`
 * RÉEL du decide legacy (c30e_proxybud.tsv). zéro effet défaut. */
void alz_dump_literal_density(uint32_t usize)
{
    const char *dp = ((const char *)0);
    if (dp && g_lmin_dens) {
        FILE *f = fopen(dp, "w");
        uint32_t q;
        if (f) {
            for (q = 0; q < usize; q++)
                fprintf(f, "%u\t%u\n", (unsigned) q, (unsigned) g_lmin_dens[q]);
            fclose(f);
        }
    }
}

/* Somme des coûts side-model (g_lmin_dens, unités 4680·bits §13.51) des `count`
 * littéraux à partir de pos. 0 si le pré-pass LMINLIVE n'est pas prêt. Appelé par
 * UHA_T1NET=2 (net en coût side-model, rapide : aucun scratch-coder littéral). */
uint64_t alz_literal_density_span_cost(uint32_t usize, uint32_t pos, uint32_t count)
{
    uint64_t s = 0;
    uint32_t i;
    if (!g_lmin_dens_ready || !g_lmin_dens)
        return 0;
    for (i = 0; i < count; i++) {
        uint32_t p = pos + i;
        if (p >= usize)
            break;
        s += g_lmin_dens[p];
    }
    return s;
}

/* ---- [UHA_ARENASCAN=<p1,p2,...>, GATED DEFAUT-OFF, a5-e briquet 1, MESURE] ----
 * Arène delta-2D LIVE DENSE inc32 calée sur la classe gagnante cls3 (miroir exact
 * du scoreur validé `alz_ps_snapshot_percost`/`ps_score_ctxs` §13.149 : `Σ_cls3`
 * bloc1 oracle reproduit à l'octet près), avancée en lockstep position par
 * position par le finder. `alz_arena_scan_match_cover_cost` rejoue le SCAN d'extension 0x415444 sur
 * CLONE jetable : à chaque octet couvert q, ctx=source du match plain[q-dist]
 * (rotation 0x415700 => delta=(plain[q]-plain[q-dist])&0xff, =0 si exact), ligne
 * = machine cls3 threadée (ps_ctx_step) ; coût cumulé = `total` que le legacy
 * compare à `best` (jbe étendre / ja finaliser). Zéro effet si env absent. */
#if 0
static uint32_t      *s_as_ctx3  = NULL;   /* (réservé futur) ctx cls3 par pos */
#endif
static alz_arena2d_t *s_as_arena = NULL;   /* arène LIVE dense inc32            */
const uint8_t *g_plain_as = NULL;   /* vue plaintext pour le scan        */
static uint32_t       s_as_pos   = 0;      /* progressions déjà ingestées       */
static uint32_t       s_as_list[16];                          /* cibles du gate */
static uint32_t       s_as_mm[3] = {0u,0u,0u};                 /* machine cls3 global */
static uint32_t       s_as_mm_at[16][3];                       /* snapshot aux cibles */
static int            s_as_n     = -1;     /* <0 non init; 0 désactivé          */

static void alz_arena_scan_init_targets(void)
{
    const char *e;
    int i = 0;
    char buf[128];
    char *tok;
    if (s_as_n >= 0)
        return;
    e = ((const char *)0);
    if (!e || !*e) { s_as_n = 0; return; }
    strncpy(buf, e, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    tok = strtok(buf, ",");
    while (tok && i < 16) { s_as_list[i++] = (uint32_t)strtoul(tok, NULL, 10); tok = strtok(NULL, ","); }
    s_as_n = i;
}

#if 0
static int alz_arena_scan_wants_position(uint32_t pos)
{
    int i;
    alz_arena_scan_init_targets();
    for (i = 0; i < s_as_n; i++)
        if (s_as_list[i] == pos)
            return 1;
    return 0;
}
#endif

/* Allouer/lancer l'infra de mesure (ctx3 global threadé = le MEME producteur
 * validé `alz_ps_gen_ctxs(3)` ; arène dense inc32 = cadence `ps_score_ctxs`). */
void alz_arena_scan_ensure(const uint8_t *plain, uint32_t usize)
{
    alz_arena_scan_init_targets();
    if (s_as_n <= 0)
        return;                              /* gate éteint */
    if (!s_as_arena) {
        s_as_arena = (alz_arena2d_t *)malloc(sizeof(alz_arena2d_t));
        if (s_as_arena)
            alz_arena2d_init(s_as_arena, 32u);
    }
    (void)plain; (void)usize;
}

/* Faire progresser l'arène LIVE + la machine cls3 jusqu'à `pos` (read+train
 * dense inc32, cadence `ps_score_ctxs`) ; snapshotter mm aux positions cibles. */
void alz_arena_scan_advance(uint32_t usize, uint32_t pos)
{
    uint32_t tot;
    if (!s_as_arena)
        return;
    if (pos > usize)
        pos = usize;
    while (s_as_pos < pos) {
        uint32_t sc = alz_ps_ctx_step_run(3u, g_plain_as, s_as_pos, s_as_mm);
        uint32_t row   = (sc >> 8) & (ALZ_ARENA2D_MAX_ROW - 1u);
        uint32_t delta = sc & 0xFFu;
        int k;
        (void)alz_arena2d_score(s_as_arena, row, delta, &tot);
        for (k = 0; k < s_as_n; k++)
            if (s_as_list[k] == s_as_pos) {
                s_as_mm_at[k][0] = s_as_mm[0];
                s_as_mm_at[k][1] = s_as_mm[1];
                s_as_mm_at[k][2] = s_as_mm[2];
            }
        s_as_pos++;
    }
}

/* Scan de couverture 0x415444 FIDÈLE (variante b) : clone arène + clone mm à
 * `pos` ; à chaque octet q, delta=plain[q]-plain[q-dist] (0 si exact), ligne =
 * machine cls3 avançant sur CE delta ; total = Σ coûts lus (miroir `esi`). */
long long alz_arena_scan_match_cover_cost(uint32_t usize, uint32_t pos, uint32_t dist, uint32_t span)
{
    alz_arena2d_t tmp;
    uint32_t mm[3];
    uint64_t total = 0;
    uint32_t i;
    int k, found = -1;
    if (!s_as_arena || dist == 0u)
        return -1;
    for (k = 0; k < s_as_n; k++)
        if (s_as_list[k] == pos) { found = k; break; }
    if (found < 0)
        return -1;
    tmp = *s_as_arena;                      /* clone : l'état global reste intact */
    mm[0] = s_as_mm_at[found][0]; mm[1] = s_as_mm_at[found][1]; mm[2] = s_as_mm_at[found][2];
    for (i = 0; i < span; i++) {
        uint32_t q = pos + i;
        uint32_t sc, row, delta, tot;
        if (q >= usize || q < dist)
            break;
        delta = (uint32_t)((uint32_t)g_plain_as[q] - (uint32_t)g_plain_as[q - dist]) & 0xFFu;
        sc = alz_ps_ctx_scan3(g_plain_as, q, mm, delta);
        row = (sc >> 8) & (ALZ_ARENA2D_MAX_ROW - 1u);
        (void)alz_arena2d_score(&tmp, row, delta, &tot);
        total += tot;
    }
    return (long long)total;
}
/* --------------------------------------------------------------------------- */

