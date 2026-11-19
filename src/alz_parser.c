/* Candidate cost comparison, dynamic parsing, and scratch-coder measurement.
 * Extracted from alz.c; experiment paths and state lifetimes are preserved. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "alz_priv.h"
#include "alz_parse_score.h"
#include "alz_score.h"
#include "alz_encode_internal.h"
#include "alz_literal_cost_internal.h"
#include "alz_matchfinder_internal.h"
#include "alz_parser_internal.h"

/* ===== [RE c2] Arbitre MIN-COUT (route hybride, §13.12-§13.17) =====
 * Le vrai geste UHARC compare au cout LITTERAL REEL (byte-model, donc
 * content-adaptatif) : un match n'est emis que s'il COUTE moins que les
 * litteraux qu'il remplace. Active par UHA_COST=1 ; sinon le chemin legacy
 * "le plus long + seuil min_len" reste aux commandes (garde anti-regression
 * le temps de valider sur corpus). */
static int s_cost_arbiter = -1;
int alz_cost_arbitration_enabled(void)
{
    if (s_cost_arbiter < 0)
        s_cost_arbiter = (((const char *)0) != NULL) ? 1 : 0;
    return s_cost_arbiter;
}

/* [exp] min_len/tok2_min adaptatifs : seuil rampe de 2 -> min_len sur la
 * premiere moitie du fichier (approxime le comportement legacy ou les debuts
 * sont litteraux-chers et les fins litteraux-marche). Gated UHA_ADAPTIVE. */
int s_adaptive = -1;
int alz_adaptive_min_length_enabled(void)
{
    if (s_adaptive < 0)
        s_adaptive = (((const char *)0) != NULL) ? 1 : 0;
    return s_adaptive;
}

/* [exp A] Parseur VRAI-COTe (option B-plein / clone CM, §13.71) : a chaque
 * position ou un match est candidat, compare les BITS REELS du match (via
 * scratch-coder fidele, side-aware) aux bits reels des `count` littéraux.
 * N'emet le match que si mbits < lbits - margin. Encodeur-only (le decodeur
 * lit les émis quel que soit le choix) -> round-trip sur. Gated UHA_TRUEPARSE,
 * aucun effet sur le chemin par defaut (baseline 7052 intact). */
static int s_trueparse = -1;
int s_trueparse_margin = -1;
int alz_true_cost_parse_enabled(void)
{
    if (s_trueparse < 0) {
        const char *e = ((const char *)0);
        s_trueparse = e ? 1 : 0;
        e = ((const char *)0);
        s_trueparse_margin = e ? atoi(e) : 0;   /* bits de marge (defaut 0) */
    }
    return s_trueparse;
}

/* [§13.79 UHA_BUDGETPARSE] Selecteur « recency-first ». Contrairement au
 * greedy « plus long » de la grille (qui épuise déjà les seuils : t2∈{2,8,16}
 * testés → 6977), le legacy PREFÈRE la classe récente la plus proche adéquate
 * (TOK2 slot0, puis TOK3 slots1..), y compris sur des matches COURTS, puis
 * retombe sur TOK1 (distance explicite). Cible le +47 = les ~160 matches courts
 * récents (len 2..7 @ d~256) que le plus-long n'émet JAMAIS. Encodeur-only :
 * émet un flux valide quel que soit le choix (le décodeur lit l'émis) →
 * round-trip intact. Gated : aucun effet sur le défaut (7052). */
static int s_budgetparse = -1;
int alz_budget_parse_enabled(void)
{
    if (s_budgetparse < 0)
        s_budgetparse = (((const char *)0) != NULL) ? 1 : 0;
    return s_budgetparse;
}

/* [P1.2-fidèle] Arbitre PARSE par argmin de coût RC sur les classes (dont
 * littéral), notées par sous-modèles CHAUDS (§13.19). Gated UHA_ARGMINPARSE. */
static int s_argminparse = -1;
int alz_minimum_cost_parse_enabled(void)
{
    if (s_argminparse < 0)
        s_argminparse = (((const char *)0) != NULL) ? 1 : 0;
    return s_argminparse;
}

/* [A4 sonde coût] UHA_COSTFIT : sur les divergences de classe (notre argmin
 * coût != classe oracle), compare les VRAIS bits d'émission (alz_measure_match_and_literal_bits)
 * pour trancher si un coût fidèle serait un levier viable vers ~99 %. */
static int s_costfit = -1;
int alz_cost_comparison_trace_enabled(void)
{
    if (s_costfit < 0)
        s_costfit = (((const char *)0) != NULL) ? 1 : 0;
    return s_costfit;
}

int alz_floor_log2(uint32_t v)
{
    int r = 0;
    while (v > 1) {
        v >>= 1;
        r++;
    }
    return r;
}

/* bits de la distance explicite TOK1 : index de bucket (slot) + span.
 * Miroir grossier de m_encode_class1_dist (slot_encode ~log2(k+1) puis
 * repartition uniforme du span ~log2(span)). */
static uint32_t alz_estimate_distance_bits(uint32_t dist)
{
    int k;
    uint32_t base, span;

    for (k = 0; k < 44; k++) {
        if (AlzDistanceBase[k] > dist)
            break;
    }
    if (k > 0)
        k--;
    base = AlzDistanceBase[k];
    span = (k + 1 < 44) ? (AlzDistanceBase[k + 1] - base) : (base >> 1);
    if (span < 1)
        span = 1;
    return (uint32_t)(alz_floor_log2((uint32_t)k + 1) + alz_floor_log2(span) + 1);
}

/* cout d'un match (units 4680*bits) selon sa classe. TOK2 (recent[0]) ne
 * paye pas la distance ; TOK3 un slot recent court ; TOK1 la distance
 * explicite. Le modele de longueur adaptatif est approxime par log2(count+1).
 * K (UHA_COSTK, bits par 256) penalise le cout-match : sur modele froid
 * l'estimateur litteral surestime (planche 8 bits) -> sans K le min-cout
 * sur-ancre. Calibre par balayage corpus. */
static int s_cost_k = -1;
int alz_match_cost_scale(void)
{
    if (s_cost_k < 0) {
        const char *e = ((const char *)0);
        s_cost_k = e ? atoi(e) : 256;   /* 256 = echelle 1.0 */
        if (s_cost_k < 1)
            s_cost_k = 1;
    }
    return s_cost_k;
}

static uint32_t alz_match_cost(alz_dec *d, int token, uint32_t dist, uint32_t count)
{
    uint32_t bits;
    static int s_model = -1;

    /* [RE b3a] Route fidele (UHA_MODEL=1) : somme des couts-modele reels des
     * sous-champs (miroir des uha_rcw_encode), memes unites AlzSseMap que le
     * littéral alz_literal_cost. Defaut (env absent) : chemin crude inchange. */
    if (s_model < 0) {
        const char *e = ((const char *)0);
        s_model = (e && atoi(e)) ? 1 : 0;
    }
    if (s_model) {
        uint32_t m = alz_match_model_cost(d, token, dist, count);
        if (m != ~(uint32_t)0)
            return m;
    }

    (void)d;
    if (token == 2)
        bits = 3;
    else if (token == 3)
        bits = 6;
    else
        bits = 4 + alz_estimate_distance_bits(dist);
    bits += (uint32_t)alz_floor_log2(count + 1u);
    return (4680u * bits * (uint32_t)alz_match_cost_scale()) >> 8;
}

/* cout (units 4680*bits) d'encoder plain[pos..pos+len-1] en LITTERAUX,
 * via le byte-model REEL en lecture seule. ctx miroir de alz_encode_literal
 * (history = octets originaux, since l'alphabet reconstruit == plain). */
uint32_t alz_literal_cost(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                 uint32_t pos, uint32_t len)
{
    uint32_t p, end = pos + len, cost = 0;
    int esc = d->st.escape_changed;

    if (end > usize)
        end = usize;
    for (p = pos; p < end; p++) {
        int last = (p >= 1) ? (int)plain[p - 1] : (int)d->st.last_byte;
        int prev = (p >= 2) ? (int)plain[p - 2] : (int)d->st.prev_byte;
        int ctx, ctx2;

        if (!esc) {
            ctx = last;
            if ((last & 0xC0) == (prev & 0xC0))
                ctx += 0x100;
            ctx2 = ((last & 0xE0) >> 5) + 0x3F9;
        } else {
            ctx = last + 0x200;
            ctx2 = 0x401;
        }
        cost += alz_bm_predict_cost(d, ctx, ctx2, (int)plain[p]);
    }
    return cost;
}

/* Avance = litteraux economises - cout du match ; ne retient le match que
 * si strictement positif (sinon return 0 -> litteral). Miroir de la
 * minimisation de cout de 0x413ea0 (§13.12). */

/* [RE b3 sonde] Choisit la LONGUEUR du match, pas juste oui/non.
 * Mode argmin (esprit de l'argmin de cout cumule 0x414630/0x415444) : balaie
 * L in [2..encmax] codable, retient le L maximisant
 *     gain(L) = litcost(pos,L) - modelcost(tok,dist,L)
 * avec l'estimateur FIDELE alz_match_model_cost et le cout litteral WARM
 * (auto-entraine, miroir de l'entrainement de la boucle 0x415444). Emets
 * seulement si gain>0. Ablations : UHA_COLDLIT=1 (litteral froid),
 * UHA_ARGLMIN=0 (force l'ancien « longueur max codable » + alz_match_cost).
 * Retourne le gain (0 = aucun match gagnant) et ecrit L* dans *len_out. */
static uint32_t alz_pick_profitable_match_length(alz_dec *d, const uint8_t *plain, uint32_t usize,
                             uint32_t pos, int token, uint32_t dist, uint32_t n,
                             uint32_t *len_out)
{
    static int arglmin = -1, coldlit = -1;
    int encmax;
    uint32_t L, bestL = 0, bestgain = 0;

    if (arglmin < 0) {
        const char *e = ((const char *)0);
        arglmin = (e && atoi(e) == 0) ? 0 : 1;
        e = ((const char *)0);
        coldlit = (e && atoi(e)) ? 1 : 0;
    }
    /* [RE-DBG parse] sonde lecture-seule : dump les couts par candidat L au
     * pos cible (etat clone==legacy garanti avant toute cascade). */
    {
        long long dbg = alz_parse_debug_position();
        if (dbg >= 0 && (long long)pos == dbg)
            fprintf(stderr, "[DBG] pos=%u tok=%d dist=%u n=%u\n", pos, token, dist, n);
    }
    encmax = alz_best_encodable_len(d, token, dist, n);
    if (encmax < 2) {
        *len_out = 0;
        return 0;
    }

    if (!arglmin) {   /* ablation : longueur max codable, chemin crude/model */
        uint32_t mc, lc, g;
        L = (uint32_t)encmax;
        mc = alz_match_cost(d, token, dist, L);
        lc = coldlit ? alz_literal_cost(d, plain, usize, pos, L)
                     : alz_bm_literal_cost_warm(d, plain, usize, pos, L);
        if (mc >= lc) {
            *len_out = 0;
            return 0;
        }
        g = lc - mc;
        *len_out = L;
        return g;
    }

    for (L = 2; L <= (uint32_t)encmax; L++) {
        uint32_t mc, lc, g;
        if (!alz_m_can_encode_match(d, token, dist, L))
            continue;
        mc = alz_match_model_cost(d, token, dist, L);
        if (mc == ~(uint32_t)0)
            continue;
        lc = coldlit ? alz_literal_cost(d, plain, usize, pos, L)
                     : alz_bm_literal_cost_warm(d, plain, usize, pos, L);
        g = (lc > mc) ? (lc - mc) : 0;
        {
            long long dbg = alz_parse_debug_position();
            if (dbg >= 0 && (long long)pos == dbg)
                fprintf(stderr, "[DBG]   L=%u mc=%u lc=%u g=%u\n", L, mc, lc, g);
        }
        if (g > bestgain) {
            bestgain = g;
            bestL = L;
        }
    }
    *len_out = bestL;
    return bestgain;
}

int alz_find_match_cost(alz_dec *d, const uint8_t *plain, uint32_t usize,
                               uint32_t pos, const uint32_t *hashtab,
                               const uint32_t *chain, uint32_t hmask,
                               uint32_t cmask, int *token_out,
                               uint32_t *dist_out, uint32_t *count_out)
{
    int best_token = 0;
    uint32_t best_dist = 0, best_len = 0, best_adv = 0;
    int slot;
    uint32_t dist, n;

    /* modele de cote (escape) : l'estimateur byte-model principal n'est pas
     * fidele -> on s'abstient d'emettre un match (chemin litteral). */
    if (d->st.escape_selector != 0)
        return 0;

    for (slot = 0; slot < ALZ_MAX_RECENT; slot++) {
        uint32_t r = d->st.recent_distance[slot];
        int tok = (slot == 0) ? 2 : 3;
        uint32_t L, g;

        if (r == 0 || r > d->mode.dict_mask)
            continue;
        n = alz_plain_match_len(d, plain, usize, pos, r);
        g = alz_pick_profitable_match_length(d, plain, usize, pos, tok, r, n, &L);
        if (L >= 2 && g > best_adv) {
            best_adv = g;
            best_token = tok;
            best_dist = r;
            best_len = L;
        }
    }

    {
        uint32_t L, g;

        dist = 1;
        n = alz_plain_match_len(d, plain, usize, pos, dist);
        g = alz_pick_profitable_match_length(d, plain, usize, pos, 1, dist, n, &L);
        if (L >= 2 && g > best_adv) {
            best_adv = g;
            best_token = 1;
            best_dist = dist;
            best_len = L;
        }
    }

    {
        uint32_t L, g;

        n = alz_chain_find_longest(d, plain, usize, pos, hashtab, chain, hmask, cmask,
                           &dist);
        if (n >= 2) {
            g = alz_pick_profitable_match_length(d, plain, usize, pos, 1, dist, n, &L);
            if (L >= 2 && g > best_adv) {
                best_adv = g;
                best_token = 1;
                best_dist = dist;
                best_len = L;
            }
        }
    }

    if (best_token == 0)
        return 0;
    *token_out = best_token;
    *dist_out = best_dist;
    *count_out = best_len;
    return 1;
}

/* ===== [RE DP] Parse GLOBAL par fenetre glissante (horizon decroissant).
 * Surrogate de cout 4680*bits : match = alz_match_cost, litt = alz_literal_cost
 * (tous deux LECTURE SEULE). Replanifie a chaque position sur l'etat REEL
 * courant -> vise l'argmin global du legacy (§13.73) en gardant les matches
 * a leur LONGUEUR EN TIERE (pas de troncature : invariant adjacency sur).
 * Gated UHA_DP=<W> (W=horizon octets ; <2 => 16). Repli grille si absent. */
#define ALZ_DP_MAXC 12
#define ALZ_DP_WMAX 256
typedef struct { int tok; uint32_t dist; uint32_t len; } alz_cand;

static int s_dp_init = 0, s_dp_window = 0;
int alz_dynamic_parse_window(void)
{
    if (!s_dp_init) {
        const char *e = ((const char *)0);
        int w = e ? atoi(e) : 0;
        s_dp_window = (w == 0) ? 0 : (w < 2 ? 16 : (w > ALZ_DP_WMAX ? ALZ_DP_WMAX : w));
        s_dp_init = 1;
    }
    return s_dp_window;
}

/* Enumere les candidats de match en `pos` (slots recents->TOK2/TOK3 = les
 * correspondances 2D verticales/diagonales ; dist=1->TOK1 RLE ; chaine->TOK1
 * lointain), chacun a sa longueur EN TIERE encodable (>=2). */
static int alz_dynamic_parse_candidates(alz_dec *d, const uint8_t *plain, uint32_t usize,
                             uint32_t pos, const uint32_t *hashtab,
                             const uint32_t *chain, uint32_t hmask, uint32_t cmask,
                             alz_cand *out, int max)
{
    int n = 0, slot;
    uint32_t r, L;
    int tok, e;

    for (slot = 0; slot < ALZ_MAX_RECENT && n < max; slot++) {
        r = d->st.recent_distance[slot];
        if (r == 0 || r > d->mode.dict_mask)
            continue;
        tok = (slot == 0) ? 2 : 3;
        L = alz_plain_match_len(d, plain, usize, pos, r);
        e = alz_best_encodable_len(d, tok, r, L);
        if (e >= 2) { out[n].tok = tok; out[n].dist = r; out[n].len = (uint32_t)e; n++; }
    }
    if (n < max) {
        L = alz_plain_match_len(d, plain, usize, pos, 1);
        e = alz_best_encodable_len(d, 1, 1, L);
        if (e >= 2) { out[n].tok = 1; out[n].dist = 1; out[n].len = (uint32_t)e; n++; }
    }
    {
        uint32_t cd = 0, nn;
        nn = alz_chain_find_longest(d, plain, usize, pos, hashtab, chain, hmask, cmask, &cd);
        if (n < max && nn >= 2 && cd != 1) {
            e = alz_best_encodable_len(d, 1, cd, nn);
            if (e >= 2) { out[n].tok = 1; out[n].dist = cd; out[n].len = (uint32_t)e; n++; }
        }
    }
    return n;
}

/* Prototype : mesure bits REELS (defini plus bas). Utilise par le DP real-bits. */
void alz_measure_match_and_literal_bits(alz_dec *d, const uint8_t *plain, uint32_t usize,
                          uint32_t pos, int token, uint32_t dist, uint32_t count,
                          uint64_t *mbits_out, uint64_t *lbits_out);
static int s_dp_real = -1;
static int alz_dynamic_parse_true_bits_enabled(void)
{
    if (s_dp_real < 0)
        s_dp_real = ((const char *)0) ? 1 : 0;
    return s_dp_real;
}

/* [a5-d3 GATED UHA_DPSNAP, DEFAUT-OFF] Poids LITTERAL du DP = cout d'arène
 * SNAPSHOT par position (g_lmin_dens sous UHA_COSTSNAP), soit la proposition
 * §13.352 testee en ARGMIN GLOBAL (DP) et non glouton (§snap-dens-impl 7052).
 * Forward-decl ; definitions apres g_lmin_dens (l.~1147). */
int alz_dynamic_parse_snapshot_enabled(void);
uint32_t alz_dynamic_parse_literal_cost(alz_dec *d, const uint8_t *plain, uint32_t usize,
                           uint32_t p);

/* Plus-court-chemin (DAG forward) sur la fenetre [base, base+W) avec poids
 * surrogate ; retourne le PREMIER mouvement (tok=0 => litteral). dp[] relatif. */
void alz_dynamic_parse_first_move(alz_dec *d, const uint8_t *plain, uint32_t usize,
                              uint32_t base, int W, const uint32_t *hashtab,
                              const uint32_t *chain, uint32_t hmask, uint32_t cmask,
                              int *tok_out, uint32_t *dist_out, uint32_t *cnt_out)
{
    static uint64_t dp[ALZ_DP_WMAX + 1];
    static int ch_tok[ALZ_DP_WMAX];
    static uint32_t ch_dist[ALZ_DP_WMAX], ch_len[ALZ_DP_WMAX];
    alz_cand cs[ALZ_DP_MAXC];
    uint32_t nmax;
    int i, nc, w;

    *tok_out = 0; *dist_out = 0; *cnt_out = 0;
    if (base >= usize)
        return;
    if (W > ALZ_DP_WMAX) W = ALZ_DP_WMAX;
    nmax = usize - base;
    if (nmax > (uint32_t)W) nmax = (uint32_t)W;
    dp[nmax] = 0;
    for (i = (int)nmax - 1; i >= 0; i--) {
        uint32_t p = base + (uint32_t)i;
        uint64_t best, litc, mc, tot;
        int btok = 0, k;
        uint32_t bdist = 0, blen = 1;
        litc = alz_dynamic_parse_snapshot_enabled()
            ? (uint64_t)alz_dynamic_parse_literal_cost(d, plain, usize, p)
            : alz_dynamic_parse_true_bits_enabled()
            ? ({ uint64_t mb, lb; alz_measure_match_and_literal_bits(d, plain, usize, p, 1, 1, 1, &mb, &lb); lb; })
            : (uint64_t)alz_literal_cost(d, plain, usize, p, 1);
        best = litc + dp[i + 1];
        nc = alz_dynamic_parse_candidates(d, plain, usize, p, hashtab, chain, hmask, cmask, cs, ALZ_DP_MAXC);
        for (k = 0; k < nc; k++) {
            int j = i + (int)cs[k].len;
            mc = alz_dynamic_parse_true_bits_enabled()
                ? ({ uint64_t mb, lb; alz_measure_match_and_literal_bits(d, plain, usize, p, cs[k].tok, cs[k].dist, cs[k].len, &mb, &lb); mb; })
                : (uint64_t)alz_match_cost(d, cs[k].tok, cs[k].dist, cs[k].len);
            tot = (j >= (int)nmax) ? mc : (mc + dp[j]);
            if (tot < best) { best = tot; btok = cs[k].tok; bdist = cs[k].dist; blen = cs[k].len; }
        }
        dp[i] = best; ch_tok[i] = btok; ch_dist[i] = bdist; ch_len[i] = blen;
    }
    w = 0;
    *tok_out = ch_tok[w]; *dist_out = ch_dist[w]; *cnt_out = ch_len[w];
    (void)w;
}

/* ===== [RE A] Mesure des VRAIS bits (match vs litteraux) par scratch-coder.
 * Clone l'etat (d + window + w range-coder SCRATCH) et code (a) le token match
 * (token_class + m_encode_match), (b) la meme couverture en `count` litteraux
 * side-aware. Les deux via le MEME procede -> la constante d'init du coder se
 * soustrait. NULLE MUTATION de d ni w reels (regression-safe, encodeur-only).
 * Expose mbits/lbits ; sert a la fois a alz_trace_match_cost (print) et au
 * parseur vrai-cote (UHA_TRUEPARSE). */
void alz_measure_match_and_literal_bits(alz_dec *d, const uint8_t *plain, uint32_t usize,
                          uint32_t pos, int token, uint32_t dist, uint32_t count,
                          uint64_t *mbits_out, uint64_t *lbits_out)
{
    size_t wbytes = (size_t)d->mode.dict_size + 4096;
    uint64_t mbits = 0, lbits = 0;
    alz_dec *c;
    uha_rcw sw;
    uint32_t i;

    if (mbits_out)
        *mbits_out = 0;
    if (lbits_out)
        *lbits_out = 0;
    if (count == 0 || pos + count > usize)
        return;

    /* --- match : token_class(token) + m_encode_match --- */
    c = malloc(sizeof *c);
    if (!c)
        return;
    memcpy(c, d, sizeof *c);
    c->window = malloc(wbytes);
    if (!c->window) { free(c); return; }
    memcpy(c->window, d->window, wbytes);
    if (uha_rcw_init(&sw) == 0) {
        c->w = &sw;
        if (alz_encode_token_class(c, token) == 0)
            alz_m_encode_match(c, token, dist, count);
        uha_rcw_flush(&sw);
        mbits = (uint64_t)sw.pos * 8u;
        uha_rcw_free(&sw);
    }
    free(c->window);
    free(c);

    /* --- litteraux : token_class(4) + encode_literal + put_byte, x count ---
     * SAUTE si lbits_out==NULL (mode mb-only, rapide : evite la boucle O(count)). */
    if (lbits_out) {
    c = malloc(sizeof *c);
    if (!c)
        return;
    memcpy(c, d, sizeof *c);
    c->window = malloc(wbytes);
    if (!c->window) { free(c); return; }
    memcpy(c->window, d->window, wbytes);
    if (uha_rcw_init(&sw) == 0) {
        c->w = &sw;
        for (i = 0; i < count; i++) {
            uint8_t lb = plain[pos + i];
            if (alz_encode_token_class(c, 4) != 0)
                break;
            if (c->st.escape_selector != 0) {
                if (alz_side_encode_literal(c, lb) != 0)
                    break;
            } else {
                if (alz_encode_literal(c, lb) != 0)
                    break;
            }
            c->bm_flag = 0;
            alz_put_byte(c, lb);
            if (c->st.escape_selector != 0)
                alz_side_post_update(c, lb);
            c->st.repeat_run = 0;
        }
        uha_rcw_flush(&sw);
        lbits = (uint64_t)sw.pos * 8u;
        uha_rcw_free(&sw);
    }
    free(c->window);
    free(c);
    *lbits_out = lbits;
    }

    if (mbits_out)
        *mbits_out = mbits;
}

/* ===== [C2' FIDELITE alz_measure_match_and_literal_bits, gated UHA_TRUEBITS — non-wired, lecture] =====
 * Miroir INDEPENDANT du chemin d'EMISION des litteraux, transcrit depuis la
 * boucle REELLE src/alz.c l.1653..1680 (token_class(4) => litteral side/primary
 * => bm_flag=0 => put_byte => side_post_update => repeat_run=0). Monte sur un
 * CLONE jetable de `base` (window+OUT frais) + range-coder SCRATCH -> mesure les
 * bits consommes pour `L` litteraux en base->st.output_pos. Doit EGALER lbits
 * d'alz_measure_match_and_literal_bits (meme contrat) : verrou differentiel de fidelite du proxy.
 * NULLE mutation de `base` (out/window/coder distincts). */
uint64_t alz_measure_literal_prefix_bits(alz_dec *base, const uint8_t *plain,
                               uint32_t usize, uint32_t L, int *ok_out)
{
    size_t wbytes = (size_t)base->mode.dict_size + 4096;
    uint64_t bits = 0;
    int ok = 1;
    alz_dec *m;
    uha_rcw sw;
    uint32_t i;

    m = (alz_dec *)malloc(sizeof *m);
    if (!m) { if (ok_out) *ok_out = 0; return 0; }
    memcpy(m, base, sizeof *m);
    m->window = (uint8_t *)malloc(wbytes);
    m->out = (uint8_t *)malloc((size_t)usize + 1u);
    if (!m->window || !m->out) {
        free(m->window); free(m->out); free(m);
        if (ok_out)
            *ok_out = 0;
        return 0;
    }
    memcpy(m->window, base->window, wbytes);
    m->outlen = (size_t)usize;
    if (uha_rcw_init(&sw) != 0) {
        free(m->window); free(m->out); free(m);
        if (ok_out)
            *ok_out = 0;
        return 0;
    }
    m->w = &sw;
    for (i = 0; i < L; i++) {
        uint32_t p = m->st.output_pos;
        uint8_t lb;
        if (p >= usize) { ok = 0; break; }
        if (alz_encode_token_class(m, 4) != 0) { ok = 0; break; }
        lb = plain[p];
        if (m->st.escape_selector != 0) {
            if (alz_side_encode_literal(m, lb) != 0) { ok = 0; break; }
        } else {
            if (alz_encode_literal(m, lb) != 0) { ok = 0; break; }
        }
        m->bm_flag = 0;
        alz_put_byte(m, lb);
        if (m->st.escape_selector != 0)
            alz_side_post_update(m, lb);
        m->st.repeat_run = 0;
    }
    if (ok && uha_rcw_flush(&sw) == 0)
        bits = (uint64_t)sw.pos * 8u;
    else
        ok = 0;
    uha_rcw_free(&sw);
    free(m->window); free(m->out); free(m);
    if (ok_out) *ok_out = ok;
    return bits;
}

/* Avance EN PLACE un etat (clon chaud `e`, e->w = coder persistant) de `L`
 * litteraux via les MEMES primitives d'emission ; sert uniquement a echauffer
 * les modeles (side/CM/bm) vers la prochaine position d'echantillon. Bits jetes. */
void alz_advance_literal_clone(alz_dec *e, const uint8_t *plain, uint32_t usize, uint32_t L)
{
    uint32_t i;
    for (i = 0; i < L; i++) {
        uint32_t p = e->st.output_pos;
        uint8_t lb;
        if (p >= usize) break;
        if (alz_encode_token_class(e, 4) != 0) break;
        lb = plain[p];
        if (e->st.escape_selector != 0) {
            if (alz_side_encode_literal(e, lb) != 0) break;
        } else {
            if (alz_encode_literal(e, lb) != 0) break;
        }
        e->bm_flag = 0;
        alz_put_byte(e, lb);
        if (e->st.escape_selector != 0)
            alz_side_post_update(e, lb);
        e->st.repeat_run = 0;
    }
}

/* ===== [RE b2c] Sonde VRAI-CODIER : cout REEL (bits) match vs litteraux =====
 * Repond a "arbitre suffisant vs fideliser d'abord le codage match" : mesure,
 * dans un range-coder SCRATCH monte sur un CLONE jetable de l'etat (d et w
 * reels JAMAIS touches -> regression-safe), les octets REELS a emettre (a) le
 * token match (token,dist,count) et (b) la meme couverture en litteraux. Les
 * deux mesurés par le MEME procede (coder scratch + flush) -> la constante
 * d'initialisation du coder se soustrait. Glose par UHA_MCOST=<pos>.
 * Modele a l'identique de l'emission reelle (token_class + m_encode_match /
 * encode_literal + put_byte + side). */
void alz_trace_match_cost(alz_dec *d, const uint8_t *plain, uint32_t usize,
                             uint32_t pos, int token, uint32_t dist,
                             uint32_t count, const char *tag)
{
    uint64_t mbits = 0, lbits = 0;

    alz_measure_match_and_literal_bits(d, plain, usize, pos, token, dist, count, &mbits, &lbits);
    if (!tag)
        return;
    fprintf(stderr,
        "[MCOST] %s pos=%u tok=%d dist=%u count=%u | match=%llu bits "
        "lit=%llu bits | match-lit=%lld (match %s)\n",
        tag, pos, token, dist, count,
        (unsigned long long)mbits, (unsigned long long)lbits,
        (long long)mbits - (long long)lbits,
        (mbits < lbits) ? "GAGNE" : "PERD");
    fflush(stderr);
}

/* [RE b3 sonde (a)+(b)] Portee fidele du gate de budget (b), READ-ONLY.
 * q = (cout_cumule_du_bloc / len) / 585  (unites 4680*bits ; 585=4680/8) ;
 * clamp q<=10 ; base = 80 (cls==1) sinon 75 ; delta=(10-q)*4 ;
 * budget = (base - delta) * recent[cls] ; allow match ssi budget > recent[0]<<6.
 * recent[] = d->st.recent_distance[] (mapping verifie RE §13.47 : 0x45cbb4).
 * Retourne 1=match autorise (finder), 0=force litterale, -1=donnee de bloc absente. */
int alz_parse_budget_allows_match(alz_dec *d, uint64_t blkcost, uint32_t blklen, int cls)
{
    uint32_t q, r0, rc;
    int base;
    uint64_t value, budget, thresh;

    if (blklen == 0)
        return -1;
    q = (uint32_t)((blkcost / blklen) / 585ull);
    if (q > 10)
        q = 10;
    base = (cls == 1) ? 80 : 75;
    value = (uint64_t)(base - (uint32_t)(q < 10 ? (10u - q) * 4u : 0u));
    rc = (cls >= 0 && cls < ALZ_MAX_RECENT) ? d->st.recent_distance[cls] : 0u;
    r0 = d->st.recent_distance[0];
    if (rc == 0)
        rc = 1;
    if (r0 == 0)
        r0 = 1;
    budget = value * (uint64_t)rc;
    thresh = (uint64_t)r0 << 6;
    return budget > thresh;
}

/* [RE (a) incrément 1 — UHA_P3A] Scoreur delta-2D autonome, LECTURE SEULE.
 * Miroir structurel de 0x414630/0x415444 : modèle freq[row][delta] avec
 * delta = byte - prev (colonne 0..255), row = hash des `order` octets
 * précédents (la « catégorie » legacy = un ordre de contexte). Coût par
 * octet = AlzSseMap[(freq≪14)/total] (unités 4680*bits, §13.51 : AlzSseMap[i]
 * = 65520-4680*log2(i)), auto-entraînement en place + rescale (total≥0x4000
 * → ÷2, miroir du call 0x414590). Retourne le coût cumulé de coder [start,end)
 * sous cet ordre. N'affecte NI d NI l'émission (fonction pure, buffers locaux). */
uint64_t alz_delta2_span_cost(const uint8_t *plain, uint32_t usize,
                                uint32_t start, uint32_t end, int order)
{
    const uint32_t ROWS = 4096;
    uint16_t *freq, *tot;
    uint64_t cost = 0;
    uint32_t p;
    int j;

    (void)usize;
    if (end <= start || order < 1)
        return 0;
    freq = calloc((size_t)ROWS * 256, sizeof(uint16_t));
    tot  = calloc(ROWS, sizeof(uint16_t));
    if (!freq || !tot) {
        free(freq); free(tot);
        return 0;
    }
    for (p = start; p < end; p++) {
        uint32_t prev = (p >= 1) ? plain[p - 1] : 0u;
        uint32_t delta = (uint32_t)(plain[p] - prev) & 0xFFu;
        uint32_t h = 0, row, t, f, idx;
        for (j = 1; j <= order; j++) {
            if ((int)p - j >= 0)
                h = h * 223u + plain[p - j];
        }
        row = h & (ROWS - 1);
        t = tot[row];
        f = (uint32_t)freq[row * 256 + delta];
        if (t == 0 || f == 0) {
            cost += 4680ull * 8u;      /* delta jamais vu dans la ligne : ~8 bits */
        } else {
            idx = (f << 14) / t;
            if (idx > 16384u)
                idx = 16384u;
            cost += AlzSseMap[idx];
        }
        freq[row * 256 + delta] = (uint16_t)(freq[row * 256 + delta] + 1);
        t += 1;
        if (t >= 16384u) {
            uint32_t c;
            for (c = 0; c < 256; c++)
                freq[row * 256 + c] >>= 1;
            t >>= 1;
        }
        tot[row] = (uint16_t)t;
    }
    free(freq); free(tot);
    return cost;
}

/* [§13.79 UHA_BUDGETPARSE] Selecteur recency-first. Préférence marquée pour
 * les classes de distances RÉCENTES (coût d'émission faible : pas d'arbre de
 * distance), même sur des matches courts ; ne bascule sur la distance
 * explicite TOK1 qu'en dernier recours. Mins par classe calés sur l'oracle
 * legacy image.raw (TOK2 min=2, TOK3 min=4, TOK1 min=3). */
int alz_find_match_budget(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                 uint32_t pos, const uint32_t *hashtab,
                                 const uint32_t *chain, uint32_t hmask,
                                 uint32_t cmask, int *token_out,
                                 uint32_t *dist_out, uint32_t *count_out)
{
    int slot;
    uint32_t n, dist;
    int elen;

    /* 1) classes recentes par ordre de recence (slot0=TOK2 d'abord). */
    for (slot = 0; slot < ALZ_MAX_RECENT; slot++) {
        uint32_t r = d->st.recent_distance[slot];
        int tok = (slot == 0) ? 2 : 3;
        int cmin = (slot == 0) ? 2 : 4;
        if (r == 0 || r > d->mode.dict_mask)
            continue;
        n = alz_plain_match_len(d, plain, usize, pos, r);
        elen = alz_best_encodable_len(d, tok, r, n);
        if (elen >= cmin) {
            *token_out = tok;
            *dist_out = r;
            *count_out = (uint32_t)elen;
            return 1;
        }
    }
    /* 2) TOK1 RLE (dist=1), min 3. */
    n = alz_plain_match_len(d, plain, usize, pos, 1u);
    elen = alz_best_encodable_len(d, 1, 1u, n);
    if (elen >= 3) {
        *token_out = 1; *dist_out = 1; *count_out = (uint32_t)elen;
        return 1;
    }
    /* 3) TOK1 distance explicite via chaines de hachage, min 3. */
    n = alz_chain_find_longest(d, plain, usize, pos, hashtab, chain, hmask, cmask, &dist);
    if (n >= 3 && dist != 1u) {
        elen = alz_best_encodable_len(d, 1, dist, n);
        if (elen >= 3) {
            *token_out = 1; *dist_out = dist; *count_out = (uint32_t)elen;
            return 1;
        }
    }
    return 0;
}

/* [P1.2-fidèle GATED UHA_ARGMINPARSE] Transcription de l'arbitre de PARSE
 * 0x413ea0 (marche §13.19) : argmin de coût RC sur les candidats de CLASSE
 * {TOK1 dist explicite, TOK2 recent[0], TOK3 recent[1], RLE dist=1}, chacun
 * noté par son SOUS-MODÈLE CHAUD (alz_match_model_cost), le LITTÉRAL (cls0,
 * alz_bm_literal_cost_warm) RESTANT DANS LA COMPÉTITION — « littéral-vs-match
 * = argmin direct de coûts de modèles » (§13.19). Min par classe calés sur
 * l'oracle image.raw (TOK2=2, TOK3=4, TOK1/RLE=3, §13.79). Encodeur-only :
 * émet un flux VALIDE q.q.s. → roundtrip intact. Aucun effet défaut (7052). */
int alz_find_match_argmin(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                 uint32_t pos, const uint32_t *hashtab,
                                 const uint32_t *chain, uint32_t hmask,
                                 uint32_t cmask, int *token_out,
                                 uint32_t *dist_out, uint32_t *count_out)
{
    int btok = 0;
    uint32_t bdist = 0, blen = 0, bcost = ~(uint32_t)0;
    int slot;

    /* classes de récence : slot0 → TOK2 (min 2) ; slots 1..11 → TOK3 (arbre
     * de slots courts m_short_slot_for, min 4). Tie-break : le slot le plus
     * récent (indice bas) gagne à coût égal (c < wcost strict). */
    for (slot = 0; slot < ALZ_MAX_RECENT; slot++) {
        uint32_t r = d->st.recent_distance[slot];
        int tok = (slot == 0) ? 2 : 3;
        int cmin = (slot == 0) ? 2 : 4;
        uint32_t n, cost;
        int elen;
        if (r == 0 || r > d->mode.dict_mask)
            continue;
        n = alz_plain_match_len(d, plain, usize, pos, r);
        elen = alz_best_encodable_len(d, tok, r, n);
        if (elen < cmin)
            continue;
        cost = alz_match_model_cost(d, tok, r, (uint32_t)elen);
        /* [GATED UHA_ARGDUMP, lecture seule, défaut-OFF] journal coût modèle par candidat. */
        if (((const char *)0) && pos >= 690u && pos <= 700u)
            fprintf(stderr, "[ARG] pos=%u tok=%d dist=%u len=%d cost=%u\n",
                    (unsigned)pos, tok, r, elen, cost);
        if (cost != ~(uint32_t)0 && cost < bcost) {
            bcost = cost; btok = tok; bdist = r; blen = (uint32_t)elen;
        }
    }
    /* RLE dist=1 codé en TOK1 (min 3). */
    {
        uint32_t n = alz_plain_match_len(d, plain, usize, pos, 1u);
        int elen = alz_best_encodable_len(d, 1, 1u, n);
        if (elen >= 3) {
            uint32_t cost = alz_match_model_cost(d, 1, 1u, (uint32_t)elen);
            if (cost != ~(uint32_t)0 && cost < bcost) {
                bcost = cost; btok = 1; bdist = 1; blen = (uint32_t)elen;
            }
        }
    }
    /* TOK1 distance explicite via chaînes de hachage (min 3). */
    {
        uint32_t dist = 0, n = alz_chain_find_longest(d, plain, usize, pos, hashtab,
                                              chain, hmask, cmask, &dist);
        if (n >= 3 && dist != 1u) {
            int elen = alz_best_encodable_len(d, 1, dist, n);
            if (elen >= 3) {
                uint32_t cost = alz_match_model_cost(d, 1, dist, (uint32_t)elen);
                if (((const char *)0) && pos >= 690u && pos <= 700u)
                    fprintf(stderr, "[ARG] pos=%u TOK1 dist=%u len=%d cost=%u\n",
                            (unsigned)pos, dist, elen, cost);
                if (cost != ~(uint32_t)0 && cost < bcost) {
                    bcost = cost; btok = 1; bdist = dist; blen = (uint32_t)elen;
                }
            }
        }
    }
    if (btok == 0)
        return 0;                     /* aucun match candidat → littéral */
    /* [GATED UHA_ARGMIN_NOLIT, défaut-OFF] Décomposition fidèle en DEUX temps du
     * legacy : (1) `0x413ea0` = argmin de COÛT sur les CLASSES de MATCH (ci-dessus,
     * sans littéral), puis (2) `0x412c30` = le décideur gov qui tranche déjà le
     * match-vs-LITTÉRAL (`emit_lit = al==0`) quand UHA_LMGovern est actif. Le veto
     * littéral ci-dessous replie (2) dans (1) et casse le RLE@57 (le match est tué
     * AVANT que le gov puisse l'accepter). NOLIT saute le veto : l'argmin ne retient
     * QUE la classe la moins chère, le littéral est décidé par le gov. Zéro effet
     * sans env (comportement ARGMINPARSE inchangé). */
    {
        static int s_nolit = -1;
        if (s_nolit < 0)
            s_nolit = (((const char *)0) != NULL) ? 1 : 0;
        if (!s_nolit &&
            alz_bm_literal_cost_warm(d, plain, usize, pos, blen) <= bcost)
            return 0;
    }
    *token_out = btok;
    *dist_out = bdist;
    *count_out = blen;
    return 1;
}

/* [a5-e GATED UHA_TRUEARGMIN, défaut OFF = baselines/corpus intacts] Arbitre de
 * parse par COÛT-RÉEL (alz_measure_match_and_literal_bits, non l'estimé alz_match_model_cost). §13.225
 * recette : (1) min_len court (2) pour laisser passer RLE/TOK2/TOK3, (2) argmin de
 * CLASSE sur le VRAI nombre de bits d'émission {TOK2 slot0, TOK3 slots, RLE d1,
 * TOK1 chaîne}, (3) veto lit-vs-match : le gagnant n'est émis que si ses bits
 * match < bits du run littéral de même couverture. Coûteux (clone+fenêtre par
 * appel) : à développer sous UHA_FORCESCFG (passe unique). Ne mute PAS d. */
static int s_trueargmin = -2;
int alz_true_cost_argmin_enabled(void)
{
    if (s_trueargmin == -2)
        s_trueargmin = ((const char *)0) ? 1 : 0;
    return s_trueargmin;
}

int alz_find_match_truecost(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                   uint32_t pos, const uint32_t *hashtab,
                                   const uint32_t *chain, uint32_t hmask,
                                   uint32_t cmask, int *token_out, uint32_t *dist_out,
                                   uint32_t *count_out)
{
    alz_cand cd[ALZ_MAX_RECENT + 2];
    int nc = 0, s, k, ncmax = (int)(sizeof cd / sizeof cd[0]);
    int bidx = -1;
    uint32_t minlen = 2u;
    uint64_t bmbits = ~(uint64_t)0, blbits = 0;
    uint32_t maxenc;

    maxenc = usize - pos;
    if (maxenc > 255u)
        maxenc = 255u;
    if (maxenc < minlen)
        return 0;

    /* (A) slots de récence : TOK2 slot0 (min 2), TOK3 slots 1..11 (min 2). */
    for (s = 0; s < ALZ_MAX_RECENT && nc < ncmax; s++) {
        uint32_t r = d->st.recent_distance[s], n;
        int tok = (s == 0) ? 2 : 3, el;
        if (r == 0 || r > d->mode.dict_mask || r > pos)
            continue;
        n = alz_plain_match_len(d, plain, usize, pos, r);
        el = alz_best_encodable_len(d, tok, r, n);
        if ((uint32_t)el >= minlen) {
            cd[nc].tok = tok; cd[nc].dist = r; cd[nc].len = (uint32_t)el; nc++;
        }
    }
    /* (B) RLE dist=1 en TOK1. */
    if (nc < ncmax) {
        uint32_t n = alz_plain_match_len(d, plain, usize, pos, 1u);
        int el = alz_best_encodable_len(d, 1, 1u, n);
        if ((uint32_t)el >= minlen) {
            cd[nc].tok = 1; cd[nc].dist = 1u; cd[nc].len = (uint32_t)el; nc++;
        }
    }
    /* (C) TOK1 distance explicite via chaîne de hachage (hors récence). */
    if (nc < ncmax) {
        uint32_t dd = 0, n = alz_chain_find_longest(d, plain, usize, pos, hashtab, chain,
                                            hmask, cmask, &dd);
        if (n >= minlen && dd != 1u) {
            int inrec = 0;
            for (s = 0; s < ALZ_MAX_RECENT; s++)
                if (d->st.recent_distance[s] == dd) { inrec = 1; break; }
            if (!inrec) {
                int el = alz_best_encodable_len(d, 1, dd, n);
                if ((uint32_t)el >= minlen) {
                    cd[nc].tok = 1; cd[nc].dist = dd; cd[nc].len = (uint32_t)el; nc++;
                }
            }
        }
    }

    /* argmin par VRAIS bits match ; tie-break = plus long (miroir longueur legacy). */
    for (k = 0; k < nc; k++) {
        uint64_t mb = 0, lb = 0;
        if (pos + cd[k].len > usize)
            continue;
        alz_measure_match_and_literal_bits(d, plain, usize, pos, cd[k].tok, cd[k].dist, cd[k].len,
                      &mb, &lb);
        if (mb < bmbits || (mb == bmbits && bidx >= 0 && cd[k].len > cd[bidx].len)) {
            bmbits = mb; blbits = lb; bidx = k;
        }
        /* [GATED UHA_ARGDUMP=chemin, LECTURE SEULE, défaut-OFF] journal candidats + bits. */
        {   static FILE *s_ad = NULL; static int s_ad_init = 0;
            if (!s_ad_init) { const char *ad = ((const char *)0);
                s_ad = ad ? fopen(ad, "w") : NULL; s_ad_init = 1;
                if (s_ad) fprintf(s_ad, "pos tok dist len mbits lbits\n"); }
            if (s_ad) fprintf(s_ad, "%u %d %u %u %llu %llu\n", (unsigned)pos,
                              cd[k].tok, (unsigned)cd[k].dist, (unsigned)cd[k].len,
                              (unsigned long long)mb, (unsigned long long)lb);
        }
    }
    if (bidx < 0)
        return 0;
    /* veto lit-vs-match : si coder le run en littéraux coûte <= le match, on
     * littéralise (§13.225 ACCEPT = coût). Mode investissement (UHA_TRUEINV) :
     * le veto ne frappe QUE les TOK1 ÉLOIGNÉS (dist != 1) ; les matchs RÉCENTS
     * (TOK2/TOK3, distance déjà dans recent[]) et le RLE (dist==1) sont ACCEPTÉS
     * sans veto = investissement de récence (scanlines) que le veto local tuerait. */
    {
        static int s_trueinv = -2;
        if (s_trueinv == -2)
            s_trueinv = ((const char *)0) ? 1 : 0;
        int is_recent_or_rle = (cd[bidx].tok == 2 || cd[bidx].tok == 3 ||
                                cd[bidx].dist == 1u);
        if (!(s_trueinv && is_recent_or_rle) && blbits <= bmbits)
            return 0;
    }
    *token_out = cd[bidx].tok;
    *dist_out = cd[bidx].dist;
    *count_out = cd[bidx].len;
    return 1;
}

