/* Hash-chain and binary-tree match search, distance refinement, and visit tracking.
 * Extracted from alz.c; experiment paths and state lifetimes are preserved. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "alz_priv.h"
#include "simd.h"
#include "alz_parse_score.h"
#include "alz_score.h"
#include "alz_lm.h"
#include "alz_bound.h"
#include "alz_encode_internal.h"
#include "alz_literal_cost_internal.h"
#include "alz_matchfinder_internal.h"
#include "alz_parser_internal.h"

uint32_t alz_plain_match_len(alz_dec *d, const uint8_t *plain,
                                    uint32_t usize, uint32_t pos,
                                    uint32_t dist)
{
    uint32_t n = 0;
    uint32_t limit, wp, mask, n1, wstart;
    const uint8_t *dst;

    if (dist == 0 || dist > pos || dist > d->mode.dict_mask)
        return 0;
    limit = usize - pos;
    if (limit > 255)
        limit = 255;
    wp = d->st.window_pos;
    mask = d->mode.dict_mask;
    dst = plain + pos;
    n1 = (dist < limit) ? dist : limit;
    wstart = (wp - dist) & mask;
    if (wstart + n1 <= d->mode.dict_size) {
        const uint8_t *wsrc = d->window + wstart;
        n = (uint32_t)uha_lcp(wsrc, dst, n1);
    } else {
        while (n < n1) {
            if (d->window[(wp - dist + n) & mask] != dst[n])
                return n;
            n++;
        }
    }
    if (n == n1 && n < limit) {
        const uint8_t *psrc = dst - dist;
        n += (uint32_t)uha_lcp(psrc + n, dst + n, limit - n);
    }
    return n;
}

int alz_best_encodable_len(alz_dec *d, int token, uint32_t dist,
                                  uint32_t n)
{
    while (n >= 2) {
        if (alz_m_can_encode_match(d, token, dist, n))
            return (int)n;
        n--;
    }
    return 0;
}

/* [A3 NOPOS0, TENTÉE tour 138 — NON PROMOUVE, RESTE DÉFAUT-OFF] Loi mesurée : la position 0
 * n'est JAMAIS une source de match dans le legacy (0 / 3 260 matches sur eng.txt + image.raw).
 * FINDING PROMO_ALZ-1 (OUT/A3_promo_NOPOS0_2026-11-02.md) : sous la voie actuelle, le `=0` de
 * cette gate ne déplace AUCUN octet, ni sur les 12 entrées du corpus, ni sur une entrée
 * synthétique taillée pour elle (`ABCDEFGHIJ` + 4 096 o pseudo-aléatoires + `ABCDEFGHIJ`) :
 * la loi est SOUS-SOMMÉE par le port fidèle du pipeline de visite (`VISIT_ARB` + `VISIT_TRIG`,
 * qui commence la promenade en `lo = 1` et ne désigne donc jamais l'index 0). Le critère 3 de la
 * directive (preuve que `=0` rétablit l'ancien chemin) ne peut donc pas être satisfait par la
 * mesure : la gate reste défaut-OFF, le défaut ON serait un quasi-résultat verrouillé. */
int alz_exclude_position_zero_enabled(void)
{
    static int s = -1;
    if (s < 0)
        s = alz_promoted_feature_enabled("UHA_A3_NOPOS0");
    return s;
}

/* Insertion en tete de chaine de hachage 3 octets pour la position pos. */
void alz_chain_insert(uint32_t *hashtab, uint32_t *chain,
                             const uint8_t *plain, uint32_t pos,
                             uint32_t usize, uint32_t hmask, uint32_t cmask)
{
    uint32_t h;
    static int s_nopos0 = -1;
    (void)hmask; /* h est deja dans [0, 2^22[ */
    if (s_nopos0 < 0)
        s_nopos0 = alz_promoted_feature_enabled("UHA_A3_NOPOS0");
    /*
     * [A3-NOPOS0, gate défaut-OFF — NON PROMOUVABLE tour 138, sous-sommée] La position 0 n'entre
     * JAMAIS dans la chaîne.
     * Loi mesurée sur les 12 archives legacy du corpus (516 872 tokens, plus
     * ALL__m3) : AUCUN match n'a une source en position 0 (d == pos), alors que
     * les sources 1 sont fréquentes (zeros pos2 d1, pattern pos17 d16, records
     * pos2 d1, image.raw pos257 d256, code.c pos71 d70). Le clone, lui, insère
     * pos 0 et émet ces matches : c'est exactement firstdiv=1 (zeros, records),
     * =16 (pattern). Skip d'insertion = sémantique « position 0 non cherchable »
     * (sentinelle 0 du legacy), pas un réglage de coût.
     */
    if (s_nopos0 && pos == 0)
        return;
    if (pos + 2 >= usize)
        return;
    h = (((uint32_t)plain[pos] << 16) | ((uint32_t)plain[pos + 1] << 8)
         | plain[pos + 2]) * 1140071481u >> (32 - 22);
    chain[pos & cmask] = hashtab[h];
    hashtab[h] = pos;
}

#if 0
/* [0x4131ee..0x41320b] Loi universelle de décimation du hash par classe ALZ :
 * Pendant l'avancement d'un match, les positions intermédiaires sont
 * insérées selon la table 0x439909 + 2*(cls - 1). */
static int alz_should_insert_decimated_position(int cls, uint32_t bl)
{
    static const uint8_t s_decim_table[4][2] = {
        {0x00, 0x00},
        {0x03, 0x01}, /* cls 1: ALZ_FAST   (-m1) */
        {0x01, 0x00}, /* cls 2: ALZ_NORMAL (-m2) */
        {0x00, 0x00}  /* cls 3: ALZ_BEST   (-m3) */
    };
    if (bl <= 1u)
        return 1;
    if (cls < 1) cls = 1;
    if (cls > 3) cls = 3;
    uint8_t mask = (bl < 6u) ? s_decim_table[cls][1] : s_decim_table[cls][0];
    return ((bl & (uint32_t)mask) == 0u);
}
#endif

/* Recherche par chaines de hachage : meilleure longueur <= 255 dans la
 * fenetre, candidates les plus recentes d'abord, elagage par comparaison
 * du byte preceding (prune standard LZ). */
uint32_t alz_chain_find_longest(alz_dec *d, const uint8_t *plain, uint32_t usize,
                               uint32_t pos,
                               const uint32_t *hashtab, const uint32_t *chain,
                               uint32_t hmask, uint32_t cmask,
                               uint32_t *dist_out)
{
    uint32_t best_len = 0, best_dist = 0;
    uint32_t limit, h, p, depth;
    /* [GATED UHA_CHAINMAX, défaut 1024 = comportement actuel inchangé] Borne de la
     * marche de chaîne du finder DÉFAUT. RE §13.x (l.1675) : le conducteur legacy
     * 0x413ea0 marche les candidats de chaîne en EXACTEMENT 4 itérations (cmp $4,%cl),
     * chacune étendue par 0x414630. Le clone (depth<1024) SUR-CHERCHE : il trouve des
     * TOK1 lointains/profonds que le legacy ne voit jamais -> sur-émission (226 sur-accepts
     * dont 128 dist>=512 mesurés ici). Non-émissif sans env. */
    static uint32_t s_cap = 0;
    if (s_cap == 0) {
        const char *c = ((const char *)0);
        s_cap = (c && atoi(c) > 0) ? (uint32_t)atoi(c) : 1024u;
    }
    /* [GATED UHA_AGEBOUND, défaut-OFF = marche inchangée] Port fidèle de la BORNE
     * D'ÂGE de la marche profonde legacy 0x4137a0 (cf. §13.469/§13.471) : le legacy
     * STOPPE la descente dès qu'une tête de chaîne est plus ancienne que
     * AlzChainAgeBound[row][group] (row≈niveau, group=AlzOrderGroup[ordre]). Ici on
     * approxime row et group par la LONGUEUR du candidat (structure monotone de la
     * table : plus le match est court, plus la distance tolérée est petite), et on
     * rompt la marche quand `dist` dépasse la borne. Reproduit 1364 (d1279 len5 ->
     * borne 128 -> break -> retombe sur le TOK2 récent) SANS règle de taille maison.
     * Sans env : strictement inerte (s_agebound<0). */
    static int s_agebound = -1;
    if (s_agebound < 0) {
        const char *a = ((const char *)0);
        s_agebound = a ? atoi(a) : -1;
    }

    if (pos + 2 >= usize)
        return 0;
    h = (((uint32_t)plain[pos] << 16) | ((uint32_t)plain[pos + 1] << 8)
         | plain[pos + 2]) * 1140071481u >> (32 - 22);
    limit = usize - pos;
    if (limit > 255)
        limit = 255;
    p = hashtab[h & hmask];
    for (depth = 0; p != 0xFFFFFFFFu && depth < s_cap; depth++) {
        uint32_t dist, n;
        if (p >= pos)
            p = chain[p & cmask];
        if (p == 0xFFFFFFFFu)
            break;
        dist = pos - p;
        if (dist > d->mode.dict_mask) {
            /* trop loin ; la suite de la chaine est plus ancienne : hors
             * du seuil raisonnable, on s'arrete si elle depasse la fenetre */
            break;
        }
        if (best_len >= 2 && plain[p + best_len] != plain[pos + best_len]) {
            p = chain[p & cmask];
            continue;
        }
        n = alz_plain_match_len(d, plain, usize, pos, dist);
        if (s_agebound >= 0) {
            uint32_t ab_group = AlzOrderGroup[(n < 16u) ? n : 15u];
            uint32_t ab_row = (n >= 12u) ? 3u : (n / 4u);
            uint32_t ab_lim = AlzChainAgeBound[ab_row & 3u][ab_group & 3u];
            if (dist > ab_lim)
                break;   /* tête trop ancienne pour cet ordre : le legacy n'y descend pas */
        }
        if (n > best_len) {
            best_len = n;
            best_dist = dist;
            if (n >= limit)
                break;
        }
        /* economie : au-dela de 400 candidats sans match correcte, la
         * queue de chaine n'ameliore plus le choix (evalue sur corpus) */
        if (depth > 400 && best_len < 16)
            break;
        p = chain[p & cmask];
    }
    *dist_out = best_dist;
    return best_len;
}

/* [GATED UHA_T1FIRSTD, défaut-OFF — n'est appelée que si l'env est posé]
 * Miroir de la descente 0x4137a0 qui ANCRE à la PLUS PETITE distance qualifiée :
 * la chaîne est chaînée récent->ancien (hashtab tète = distance MINIMALE, puis
 * chain[] = distances CROISSANTES). On renvoie le PREMIER candidat dont la
 * longueur brute n >= min_q (et n>=2), au lieu du max-longueur (alz_chain_find_longest).
 * Cas @4608 : legacy TOK1 d5 c5 (dist 5, len 5) vs clone max-long d518 c6. */
static uint32_t alz_chain_find_first_qualifying(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                uint32_t pos, const uint32_t *hashtab,
                                const uint32_t *chain, uint32_t hmask,
                                uint32_t cmask, uint32_t min_q, uint32_t *dist_out)
{
    uint32_t h, p, depth, n;
    static uint32_t s_cap = 0;
    if (s_cap == 0) {
        const char *c = ((const char *)0);
        s_cap = (c && atoi(c) > 0) ? (uint32_t)atoi(c) : 1024u;
    }
    *dist_out = 0;
    if (pos + 2 >= usize)
        return 0;
    h = (((uint32_t)plain[pos] << 16) | ((uint32_t)plain[pos + 1] << 8)
         | plain[pos + 2]) * 1140071481u >> (32 - 22);
    p = hashtab[h & hmask];
    for (depth = 0; p != 0xFFFFFFFFu && depth < s_cap; depth++) {
        uint32_t dist;
        if (p >= pos)
            p = chain[p & cmask];
        if (p == 0xFFFFFFFFu)
            break;
        dist = pos - p;
        if (dist > d->mode.dict_mask)
            break;
        n = alz_plain_match_len(d, plain, usize, pos, dist);
        if (n >= 2 && n >= min_q) {
            *dist_out = dist;
            return n;
        }
        p = chain[p & cmask];
    }
    return 0;
}

/* Table shr de la descente 0x4137a0 (déclaration anticipée ; définition l.~2020) : */
static inline uint32_t alz_refinement_shift(int bit, uint32_t lvl);

/* [GATED UHA_SHRWALK, défaut-OFF — n'est appelée que si l'env est posé]
 * Miroir FIDÈLE de la descente 0x4137a0 (la VRAIE, pas la cible naive
 * UHA_T1FIRSTD §13.692). Le constructeur legacy ne retient NI le max-longueur
 * NI le min-distance : il (1) REMPLIT une pile de buckets par LONGUEUR
 * `bucket[len]=DISTANCE` en write-if-empty (la chaîne étant chaînée
 * récent->ancien = distance CROISSANTE, le 1er à écrire un bucket = la PLUS
 * PETITE distance pour CE len), puis (2) DESCEND de `top` vers le bas :
 * `acc=bucket[top]` ; à chaque pas `lvl--` ; si `lvl>=3` : `acc >>= shr(lvl,
 * acc>=0x200000)` ; si `bucket[lvl]!=0 && acc>bucket[lvl]` -> abaisser
 * `top=lvl ; acc=bucket[lvl]`. Retourne la (longueur, distance) ainsi élue.
 * Cas @4608 : bucket[6]=518 (d518 c6), bucket[5]=5 (d5 c5) ; descente 518>>3=64
 * >5 -> top=5 acc=5 -> 5>>4=0 break -> len5 dist5 = EXACTEMENT `d5 c5` legacy.
 * La finalisation chaîne<->récent (`dh`, gap, AlzSeuil) est DÉJÀ portée par la
 * porte UHA_REFINED en amont ; ici on ne fait que SURFACER le bon candidat. */
static uint32_t alz_chain_find_with_distance_refinement(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                  uint32_t pos, const uint32_t *hashtab,
                                  const uint32_t *chain, uint32_t hmask,
                                  uint32_t cmask, uint32_t *len_out,
                                  uint32_t *dist_out)
{
    uint32_t bucket[256];
    uint32_t h, p, depth, top = 0, maxenc, hmask_local = hmask;
    static uint32_t s_cap = 0;
    if (s_cap == 0) {
        const char *c = ((const char *)0);
        s_cap = (c && atoi(c) > 0) ? (uint32_t)atoi(c) : 1024u;
    }
    *len_out = 0;
    *dist_out = 0;
    if (pos + 2 >= usize)
        return 0;
    maxenc = usize - pos;
    if (maxenc > 255u)
        maxenc = 255u;
    if (maxenc < 3u)
        return 0;
    for (top = 0; top < 256u; top++)
        bucket[top] = 0u;
    top = 0;
    h = (((uint32_t)plain[pos] << 16) | ((uint32_t)plain[pos + 1] << 8)
         | plain[pos + 2]) * 1140071481u >> (32 - 22);
    p = hashtab[h & hmask_local];
    /* (1) remplissage des buckets par longueur, write-if-empty. */
    for (depth = 0; p != 0xFFFFFFFFu && depth < s_cap; depth++) {
        uint32_t dist, n, ah;
        if (p >= pos)
            p = chain[p & cmask];
        if (p == 0xFFFFFFFFu)
            break;
        dist = pos - p;
        if (dist > d->mode.dict_mask)
            break;
        n = alz_plain_match_len(d, plain, usize, pos, dist);
        ah = (n < maxenc) ? n : maxenc;
        if (ah > 2u && bucket[ah] == 0u) {
            bucket[ah] = dist;              /* write-if-empty -> plus petite dist */
            if (ah > top)
                top = ah;
        }
        p = chain[p & cmask];
    }
    /* (2) descente 0x4137a0 (shr-walk). */
    if (top > 2u) {
        uint32_t acc = bucket[top];
        int lvl = (int)top;
        if (acc == 0u) {
            top = 0u;
        } else {
            for (;;) {
                uint32_t ebp_v;
                lvl--;
                if (lvl < 3)
                    break;
                acc >>= alz_refinement_shift(acc >= 0x200000u, (uint32_t)lvl);
                if (acc == 0u)
                    break;
                ebp_v = (uint32_t)bucket[lvl];
                if (ebp_v != 0u && acc > ebp_v) {
                    top = (uint32_t)lvl;
                    acc = ebp_v;
                }
            }
        }
    }
    if (top > 2u && bucket[top] != 0u) {
        *len_out = top;
        *dist_out = bucket[top];
        return top;
    }
    return 0;
}

/* [RE c1] Seuil TOK1 dependant de la distance, MESURE sur l'oracle UHARC
 * (sondes boîte-noire §13.13/§13.14, archives legacy decodees sous
 * UHA_TRACE). Traduit le cout de la distance explicite (~log2 dist) :
 * un match court lointain ne rembourse pas les litteraux. Paliers : 3
 * (dist <= 143), 4 (144..863), 5 (>= 864). dist==1 (RLE) tombe dans le
 * premier palier => count minimal 3, coherent avec §13.14 (run>=4). */
static int alz_explicit_distance_min_length(uint32_t dist)
{
    if (dist < 144u)
        return 3;
    if (dist < 864u)
        return 4;
    return 5;
}

/* [A5.3-w6b UHA_FINDER=legacy] Route fidèle au MATCHER legacy décodé
 * (§13.200..203) : MRU12 (0x439904) + chaîne hash bornée à 99 nœuds
 * ([0x439908]), distance <= fenêtre-255 ([0x45dcbc]=130817), sélection de la
 * longueur STRICTEMENT maximale à égalité par récence (le slot MRU le plus
 * récent gagne car mise à jour stricte). GATED, non-émissif par défaut. */
static int s_finder_legacy = -1;
static int alz_legacy_matchfinder_enabled(void)
{
    if (s_finder_legacy < 0) {
        const char *e = ((const char *)0);
        s_finder_legacy = (e && e[0] == 'l' && e[1] == 'e' && e[2] == 'g') ? 1 : 0;
    }
    return s_finder_legacy;
}
#define ALZ_LEGACY_CHAIN_DEPTH 99u    /* [0x439908] */
#define ALZ_LEGACY_MAX_DIST    130817u /* [0x45dcbc] = fenêtre(131072)-255 */

/* [A5.3-t8 GATED UHA_LM413530] Porte lit<->match exacte 0x413530, miroir fidèle
 * de l'arbre décodé et VALIDÉ contre le ground-truth live (2998/2999, §13.218).
 * Comparaison lazy match COURANT-vs-PRÉCÉDENT : dl=dh du bloc précédent (long.),
 * dh=longueur courante, Σ6c=[0x45cb6c]=DISTANCE gagnante courante, Σ8c=distance
 * précédente (les tables de seuil sont ABSOLUES), cls/bl=classes, slot/prevslot
 * = indices MRU (0xff = chaîne). Retourne 1 = émettre le MATCH, 0 = littéral. */
static const uint32_t AlzLMBucket[16] =
    {0,1,1,2,2,2,3,3,3,3,3,3,3,3,3,3};
/* THR834 (0x439834) : idx = gap*4 + bucket ; gap 0..4 ; main-path (dl>=dh). */
static const uint32_t AlzLMThr834[20] = {
    1,8,32,128,
    32,256,1024,4096,
    1024,8192,32768,131072,
    65536,524288,2097152,8388608,
    0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu};
/* THR884 (0x439884) : idx = gap*4 + bucket ; gap 0..7 ; FA-path (dl<dh). */
static const uint32_t AlzLMThr884[32] = {
    1,1,1,1,
    4,32,128,512,
    128,1024,4096,16384,
    1024,8192,32768,131072,
    2048,32768,131072,524288,
    4096,65536,262144,1048576,
    8192,131072,524288,2097152,
    16384,262144,1048576,4194304};
static const uint32_t AlzLMShiftA[5] = {4,8,12,16,0};   /* 0x439a10[gap] */
static const uint32_t AlzLMShiftB[7] = {0,0,3,7,12,18,0}; /* 0x439a14[gap] */

uint32_t alz_recent_slot_bucket(int slot)
{
    /* [§13.587 FIDÈLE PAR DÉFAUT] Le legacy évalue BYTE[slot*4+0x439794] ; pour
     * slot=0xff (« nouvelle », carry bb dans la branche dl<dh / slot courant vierge
     * dl>=dh du gate 0x413530), l'octet lu @0x439794+0xFF*4 = 0x439B90 = 2 (PROUVÉ
     * runtime §13.587), NON 3. Cette table n'est ATTEIGNABLE que via
     * alz_lazy_match_gate (call sites UHA_LM413530 / UHA_LAZY413530) ; BASE/DEF ne
     * posent aucune de ces env => fonction jamais appelée sous BASE/DEF => ce
     * défaut fidèle est non-régressif par atteignabilité. Mesure GATE : neutre
     * (7015/8192, §13.588) mais fidelity AVANT taille. */
    if (slot == 0xff)
        return 2u;
    return (slot >= 0 && slot < 16) ? AlzLMBucket[slot] : 3u;
}

int alz_lazy_match_gate(int dl, int bl, int dh, int slot, int cls,
                             uint32_t s6c, uint32_t s8c, int prevslot)
{
    if (dl < 2)
        return 0;                       /* 0x41368e */
    if (dl < dh) {                      /* 0x4135fa : match courant plus long */
        int gap = dh - dl;
        if (cls != 1) {                 /* 0x413670 */
            if (bl != 2) return 0;
            if (cls == bl) return 0;
            return gap < 3 ? 1 : 0;
        }
        if (bl == 1) {                  /* 0x413650 */
            if (gap >= 6) return 0;
            return (s6c >> AlzLMShiftB[gap]) > s8c ? 1 : 0;
        }
        {                                /* 0x413616 : bucket depuis prevslot */
            int e = gap > 7 ? 7 : gap;
            uint32_t thr = AlzLMThr884[e * 4 + alz_recent_slot_bucket(prevslot)];
            return s6c >= thr ? 1 : 0;
        }
    }
    /* dl >= dh && dl >= 2 */
    if (bl == 1 && cls == 1) {          /* 0x4135dc / gap>=4 accept */
        int gap = dl - dh;
        if (gap < 4)
            return (s8c >> AlzLMShiftA[gap]) <= s6c ? 1 : 0;
        return 1;
    }
    if (bl != 1)                        /* 0x413575 -> 0x4135f6 accept forcé */
        return 1;
    {                                    /* bl==1, cls!=1 : 0x413586 */
        int gap = dl - dh;
        int e = gap > 4 ? 4 : gap;
        uint32_t thr = AlzLMThr834[e * 4 + alz_recent_slot_bucket(slot)];
        return s8c < thr ? 1 : 0;
    }
}

/* ============================================================================
 * [A3 GATED `UHA_A3_VISIT=<chemin>`, DÉFAUT-OFF, LECTURE SEULE, NON-ÉMISSIF]
 * Port de la LOI DE VISITE et de la LOI DE REPORT mesurées sur la capture n°31
 * (OUT/A3_capture31_resultats.md §4-§5, confirmées sur image.raw par n°32 §4) :
 *   VISITE  : la porte 0x413530 est appelée UNE fois par item émis (à `s`) et
 *             UNE seconde fois sur le DERNIER OCTET COUVERT de chaque match
 *             émis (`s + count - 1`). Compte mesuré : 3 975 = 2×1 875 + 225
 *             (eng.txt, 225/225 et 1875/1875) et 32 718 = 2×1 385 + 29 948
 *             (image.raw). Le clone, sans cette gate, visite une fois par item.
 *   REPORT  : `prev(i) == cur(i-1)` (3 974/3 974, zéro écart). RELU par la
 *             trajectoire du port (30 oct.) : a une visite en `p`, le legacy a
 *             `dl/bl/pslot/prev` = le candidat scanné en `p`, et
 *             `dh/cls/slot/cur` = le candidat scanne en `p+1`. La loi
 *             `dl(i+1) == dh(i)` n'est QUE la consequence des visites
 *             consecutives dans une rampee de litteraux, PAS un report d'etat.
 *             Le port est donc : les MEMES entrees que le bloc OBS, plus la
 *             VISITE SUPPLEMENTAIRE en fin de match.
 *             (Verification : pos 41 legacy `dl=3 prev=13` == le match emis en
 *             41 `TOK1 d13 c3`, et `dh=0 cur=ffffffff` == rien en 42.)
 * Cet étage est d'abord un JUGE de trajectoire : il dump la suite de visites du
 * clone (même format que UHA_LAZY413530_OBS, champ à champ comparable au brut
 * legacy par work/a3_c31_replay.py) SANS toucher emit_lit. Zéro effet sans env.
 * ==========================================================================*/
static int a3v_on = -1;
static FILE *a3v_out = NULL;
/* Etat porte d'une visite a l'autre (miroir des octets du binaire) :
 * dl=[0x45ecbe] bl=[0x45ecb9] bb=[0x45ecbb] prev=[0x45cb8c].
 * Init mesuree sur le brut n°31 (ligne pos=0) : dl=0 bl=1 bb=255 prev=-1. */
int a3v_dl = 0, a3v_bl = 1, a3v_bb = 0xff;
uint32_t a3v_prev = 0xffffffffu;
int a3v_legscan = -1;   /* sous-gate UHA_A3_VISIT_LEGSCAN, lue une fois */
int a3v_recf = -1;      /* sous-gate UHA_A3_VISIT_REC : arbitre 0x413920 */
static int a3v_tail = -1;      /* sous-gate UHA_A3_VISIT_TAIL : loi dh = dl-1 */
int a3v_arb = -1;       /* sous-gate UHA_A3_VISIT_ARB : pipeline fidele */
int a3v_trig = -1;      /* sous-gate UHA_A3_VISIT_TRIG : source de chaîne = anneau */
int a3v_ft = -1;        /* gate émissive UHA_A3_FINDER_TRIG : le pipeline fidèle produit
                                * le candidat À SON SITE AMONT (l. 7112), en conservant
                                * encodabilité + lazy_def + décideur + commit du clone */
int a3v_track = -1;     /* maintenance de l'etat porte (report) : VISIT et/ou FINDER_TRIG */

/* Tables STATIQUES du raffineur 0x4137a0, lues dans UHARC.EXE (DGROUP) et validées
 * sur 2 466/2 466 rejets (OUT/A3_arbitre_413920.md §3-D) :
 *   seuil = 0x4397d4[gap*4 + 0x439794[slot]]   (gap = b8 - dh, 1..5 observes)
 *   bucket = 0x439794[slot]                    (0 pour slot 0, rampe 0..3) */
static const uint32_t a3v_thr[24] = {
    0u, 0u, 0u, 0u,
    4u, 8u, 128u, 1024u,
    16u, 64u, 1024u, 8192u,
    64u, 256u, 8192u, 0xFFFFFFFFu,
    256u, 2048u, 0xFFFFFFFFu, 0xFFFFFFFFu,
    2048u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu };
static const int a3v_bkt[13] = { 0, 1, 1, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3 };
/* Table shr de la descente 0x41381d : 0x439a1c[bloc*0x400 + len*4], bloc =
 * (distance_courante >= 2^21). Lues dans UHARC.EXE [Prouvé, dump image]. */
static int alz_visit_refinement_shift(int bloc, uint32_t len)
{
    if (!bloc) {
        if (len <= 3u) return 5;
        if (len <= 6u) return 4;
        if (len <= 15u) return 3;
        return 2;
    }
    if (len <= 3u) return 3;
    if (len <= 6u) return 2;
    return 1;
}

int alz_visit_trace_enabled(void)
{
    if (a3v_on < 0) {
        const char *e = ((const char *)0);
        a3v_on = (e && *e && strchr(e, '/')) ? 1 : 0;
        if (a3v_on) {
            a3v_out = fopen(e, "w");
            a3v_dl = 0; a3v_bl = 1; a3v_bb = 0xff; a3v_prev = 0xffffffffu;
            a3v_legscan = ((const char *)0) ? 1 : 0;
            a3v_recf = ((const char *)0) ? 1 : 0;
            if (a3v_arb < 0)
                a3v_arb = alz_promoted_feature_enabled("UHA_A3_VISIT_ARB");   /* [PROMUE t138 — défaut‑ON, `=0` = l'ancien chemin; 5 sites cohérents] */
            if (a3v_tail < 0)
                a3v_tail = ((const char *)0) ? 1 : 0;
        }
        if (!a3v_out)
            a3v_on = 0;
    }
    return a3v_on;
}

/* L'ETAT de porte (report dl/bl/bb/prev) doit etre porte aussi quand seule la gate
 * émissive UHA_A3_FINDER_TRIG est armee : la loi d'emission mesuree au tour 98
 * (work/a3_emit_law.py, 2 789 emissions / 2 fichiers, accord 100 %) consomme le
 * REPORT de la visite precedente, pas le scan frais. Sans VISIT : meme machine,
 * aucun dump (a3v_out == NULL). Zéro effet si aucune des deux gates n'est armée. */
int alz_visit_tracking_enabled(void)
{
    if (a3v_track < 0) {
        a3v_track = (alz_visit_trace_enabled() || alz_promoted_feature_enabled("UHA_A3_FINDER_TRIG")) ? 1 : 0;   /* [FINDER_TRIG PROMUE t138 — défaut‑ON ; SANS `UHA_A3_VISIT=<fichier>`, aucun fichier n'est ouvert : seul l'état de suivi est initialisé, zéro effet émissif de dump] */
        if (a3v_track && !a3v_out) {
            a3v_dl = 0; a3v_bl = 1; a3v_bb = 0xff; a3v_prev = 0xffffffffu;
            if (a3v_arb < 0)
                a3v_arb = alz_promoted_feature_enabled("UHA_A3_VISIT_ARB");   /* [PROMUE t138 — défaut‑ON, `=0` = l'ancien chemin; 5 sites cohérents] */
            if (a3v_trig < 0)
                a3v_trig = alz_promoted_feature_enabled("UHA_A3_VISIT_TRIG");   /* [PROMUE t138 — défaut‑ON, `=0` = l'ancien chemin] */
        }
    }
    return a3v_track;
}

/* Une visite en `p` : le porte lit le REPORT de la visite precedente (dl/bl/bb/prev)
 * et le SCAN brut de `p+1` (dh/sel/b3/cur). Aprés le verdict, le scan devient le report.
 * Zappings mesurés sur le brut n°31 (seq 33→69) :
 *   - `prev(i) == cur(i-1)` : 3 974 / 3 974 (report strict) ;
 *   - `bl(i) == sel(i-1)` et `bb(i) == b3(i-1)` : idem (ex. 53 : bl=3 bb=1 = 48) ;
 *   - `dl(i) == dh(i-1)` SAUF apres le commit d'un match, ou `dl` est remis a 0
 *     (ex. 39 : dh(35)=4 mais dl=0 ; 53 : dh(48)=5 mais dl=0) — seul `dl` est remis,
 *     pas bl/bb/prev (tour 45 §3, lecture du commit 0x4136a0).
 * Le reset de `dl` est pose par alz_clear_committed_visit_length(), appelee sur l'emission d'un match. */
void alz_record_match_visit(alz_dec *d, const uint8_t *plain, uint32_t usize,
                      uint32_t pos, int dh, int sel, int b3, uint32_t cur)
{
    int al;
    int ri;
    /* ★ LOI DU PENDING QUI S'ETEND (mesuree tour 92 sur les 3 975 tirs du brut
     * n°31 : dh == dl-1 sur 1 890 / 1 982 lignes ou dl >= 2, et alors les QUATRE
     * champs du regard sont le pending decale : dh=dl-1, sel=bl, b3=pslot,
     * cur=prev). Exemples bruts : 1255 (dl5 bl1 prev59 -> dh4 sel1 b3=ff cur59),
     * 74 (dl5 bl1 prev16 -> dh4 ... cur16), 48 (dl6 bl3 bb1 prev18 -> dh5 sel3
     * b3=1 cur18). Quand le pending ne s'etend plus en p+1, c'est le SCAN frais
     * (recence d'abord, puis chaine) qui decide : les 92 exceptions.
     * Condition testee : plain[p+1] == plain[p+1 - prev] (reprise au bord). */
    if (a3v_tail > 0 && a3v_dl >= 2 && cur != 0xffffffffu
        && a3v_prev != 0xffffffffu && a3v_prev <= pos + 1u
        && pos + 1u < usize
        && plain[pos + 1u] == plain[pos + 1u - a3v_prev]) {
        dh = a3v_dl - 1; sel = a3v_bl; b3 = a3v_bb; cur = a3v_prev;
    }
    al = alz_lazy_match_gate(a3v_dl, a3v_bl, dh, b3, sel, cur, a3v_prev, a3v_bb);
    if (a3v_out) {
    fprintf(a3v_out,
        "pos=%u dl=%d bl=%d dh=%d slot=%d cls=%d s6c=%x s8c=%x pslot=%x al=%d defer=%d",
        (unsigned) pos, a3v_dl, a3v_bl, dh, b3, sel,
        (unsigned) cur, (unsigned) a3v_prev, a3v_bb, al, (al == 0) ? 1 : 0);
    /* [tour 92] les 12 distances de recence au moment de la visite : sert a tester
     * la loi de l'arbitre 0x413920, qui choisit dans recent[0..11] (le brut rend
     * `sel` et `b3`, donc l'index et la valeur attendus). */
    for (ri = 0; ri < ALZ_MAX_RECENT; ri++)
        fprintf(a3v_out, " r%d=%x", ri, (unsigned) d->st.recent_distance[ri]);
    fprintf(a3v_out, "\n");
    fflush(a3v_out);
    }
    a3v_dl = dh; a3v_bl = sel; a3v_bb = b3; a3v_prev = cur;
}

/* Le commit d'un match consomme le pending : seul `dl` retombe a 0. */
void alz_clear_committed_visit_length(void)
{
    a3v_dl = 0;
}

/* Scan PUR d'une position (finder lecture seule, fenetre remplie puis RESTAUREE,
 * window_pos sauve/rendu) : meme discipline que UHA_LAZY413530_WARM. Rends
 * (cls, slot, dist, cnt) du candidat, cnt<2 => candidate absent (cnt=0).
 * [SOUS-GATE `UHA_A3_VISIT_LEGSCAN`] alterne le find max-longueur generique par
 * `alz_find_match_legacy` (port de l'arbitre 0x413920/0x413a60 : 12 distances de
 * recence + extension du pendant). Motif mesure (tour 91, OUT/A3_trajectoire_eng_classes.md)
 * : a `eng 502`, le legacy scanne en 503 un TOK2 `slot=0 dist=59 len=1` la ou notre
 * find max-longueur rend TOK1 `d501 c4` - c'est LE seul ecart de scan qui retourne la
 * premiere divergence d'eng. Sans cette env : comportement inchange. */
int alz_find_match(alz_dec *d, const uint8_t *plain, uint32_t usize,
                          uint32_t pos, int min_len, int tok2_min,
                          const uint32_t *hashtab, const uint32_t *chain,
                          uint32_t hmask, uint32_t cmask, int *token_out,
                          uint32_t *dist_out, uint32_t *count_out);
static int alz_find_match_legacy(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                 uint32_t pos, int min_len, int tok2_min,
                                 const uint32_t *hashtab, const uint32_t *chain,
                                 uint32_t hmask, uint32_t cmask, int *token_out,
                                 uint32_t *dist_out, uint32_t *count_out);
static inline uint8_t alz_bst_read_padded_byte(const uint8_t *plain, uint32_t usize,
                                 uint32_t dict_size, uint32_t idx)
{
    if (idx < usize)
        return plain[idx];
    if (idx >= dict_size) {
        uint32_t wrap = idx - dict_size;
        if (wrap < usize)
            return plain[wrap];
    }
    return 0u;
}

static inline uint32_t alz_bst_hash_position(const uint8_t *plain, uint32_t usize,
                                    uint32_t dict_size, uint32_t p)
{
    uint32_t b0, b1, b2;
    if (usize >= 3u && p <= usize - 3u) {
        b0 = (uint32_t)plain[p];
        b1 = (uint32_t)plain[p + 1u];
        b2 = (uint32_t)plain[p + 2u];
    } else {
        b0 = (uint32_t)alz_bst_read_padded_byte(plain, usize, dict_size, p);
        b1 = (uint32_t)alz_bst_read_padded_byte(plain, usize, dict_size, p + 1u);
        b2 = (uint32_t)alz_bst_read_padded_byte(plain, usize, dict_size, p + 2u);
    }
    return ((b1 << 5) ^ b0 ^ (b2 << 10)) & 0x3ffffu;
}

/* Cache hints only: do not change the tree, traversal, or parser decisions.
 * Disable with -DUHA_BST_PREFETCH=0 for paired baseline measurements. */
#ifndef UHA_BST_PREFETCH
#define UHA_BST_PREFETCH 1
#endif
static inline void alz_bst_prefetch(const alz_dec *d, const uint8_t *plain,
                                   uint32_t usize, uint32_t p)
{
#if UHA_BST_PREFETCH && (defined(__GNUC__) || defined(__clang__))
    if (usize >= 13u && p <= usize - 13u) {
        uint32_t h = alz_bst_hash_position(plain, usize, d->mode.dict_size, p + 10u);
        __builtin_prefetch(&d->bst_head[h], 0, 3);
    }
    if (usize >= 6u && p <= usize - 6u) {
        uint32_t h = alz_bst_hash_position(plain, usize, d->mode.dict_size, p + 3u);
        uint32_t q = d->bst_head[h];
        if (q != 0xFFFFFFFFu) {
            __builtin_prefetch(&d->bst_tree[(size_t)(q & d->mode.dict_mask) * 2u], 1, 3);
            if (q < usize)
                __builtin_prefetch(plain + q, 0, 3);
        }
    }
#else
    (void)d; (void)plain; (void)usize; (void)p;
#endif
}

static void alz_bst_insert_position(alz_dec *d, const uint8_t *plain,
                                uint32_t usize, uint32_t p)
{
    alz_bst_prefetch(d, plain, usize, p);
    uint32_t dict_size = d->mode.dict_size;
    uint32_t mask = d->mode.dict_mask;
    uint32_t h = alz_bst_hash_position(plain, usize, dict_size, p);
    uint32_t q_id = d->bst_head[h];
    uint32_t slot = p & mask;
    uint32_t *c0_ptr = &d->bst_tree[(size_t)slot * 2u + 0u];
    uint32_t *c1_ptr = &d->bst_tree[(size_t)slot * 2u + 1u];
    uint32_t max_0 = 0u, max_1 = 0u, l0 = 0u;
    int rem = d->bst_depth_limit;
    const int fast_p = (usize >= 0xffu && p <= usize - 0xffu);
    const uint8_t *pp = fast_p ? (plain + p) : NULL;

    d->bst_head[h] = p;
    *c0_ptr = 0xFFFFFFFFu;
    *c1_ptr = 0xFFFFFFFFu;
    if (q_id == 0xFFFFFFFFu || (p - q_id) > d->bst_max_dist)
        return;

    for (;;) {
        uint32_t nslot = q_id & mask;
        uint32_t l = l0;
        uint8_t pb_p, pb_q;
        if (fast_p && q_id < p) {
            const uint8_t *qp = plain + q_id;
            l += (uint32_t)uha_lcp(pp + l, qp + l, 0xffu - l);
            if (l == 0xffu) {
                *c0_ptr = d->bst_tree[(size_t)nslot * 2u + 0u];
                *c1_ptr = d->bst_tree[(size_t)nslot * 2u + 1u];
                return;
            }
            pb_p = pp[l];
            pb_q = qp[l];
        } else {
            while (l < 0xffu
                   && alz_bst_read_padded_byte(plain, usize, dict_size, p + l)
                      == alz_bst_read_padded_byte(plain, usize, dict_size, q_id + l)) {
                l++;
            }
            if (l == 0xffu) {
                *c0_ptr = d->bst_tree[(size_t)nslot * 2u + 0u];
                *c1_ptr = d->bst_tree[(size_t)nslot * 2u + 1u];
                return;
            }
            pb_p = alz_bst_read_padded_byte(plain, usize, dict_size, p + l);
            pb_q = alz_bst_read_padded_byte(plain, usize, dict_size, q_id + l);
        }
        if (pb_p < pb_q) {
            *c1_ptr = q_id;
            c1_ptr = &d->bst_tree[(size_t)nslot * 2u + 0u];
            max_1 = l;
            q_id = *c1_ptr;
        } else {
            *c0_ptr = q_id;
            c0_ptr = &d->bst_tree[(size_t)nslot * 2u + 1u];
            max_0 = l;
            q_id = *c0_ptr;
        }
        l0 = (max_0 < max_1) ? max_0 : max_1;
        if (--rem == 0 || q_id == 0xFFFFFFFFu || (p - q_id) > d->bst_max_dist) {
            *c0_ptr = 0xFFFFFFFFu;
            *c1_ptr = 0xFFFFFFFFu;
            return;
        }
    }
}

static void alz_bst_find_and_insert(alz_dec *d, const uint8_t *plain,
                                  uint32_t usize, uint32_t p, uint32_t K,
                                  uint32_t s_len[256], uint32_t *b8_out)
{
    alz_bst_prefetch(d, plain, usize, p);
    uint32_t dict_size = d->mode.dict_size;
    uint32_t mask = d->mode.dict_mask;
    uint32_t h = alz_bst_hash_position(plain, usize, dict_size, p);
    uint32_t q_id = d->bst_head[h];
    uint32_t slot = p & mask;
    uint32_t *c0_ptr = &d->bst_tree[(size_t)slot * 2u + 0u];
    uint32_t *c1_ptr = &d->bst_tree[(size_t)slot * 2u + 1u];
    uint32_t max_0 = 0u, max_1 = 0u, l0 = 0u, b8 = 2u;
    int rem = d->bst_depth_limit;
    const int fast_p = (usize >= 0xffu && p <= usize - 0xffu);
    const uint8_t *pp = fast_p ? (plain + p) : NULL;

    d->bst_head[h] = p;
    *c0_ptr = 0xFFFFFFFFu;
    *c1_ptr = 0xFFFFFFFFu;
    if (q_id == 0xFFFFFFFFu || (p - q_id) > d->bst_max_dist) {
        *b8_out = b8;
        return;
    }

    for (;;) {
        uint32_t nslot = q_id & mask;
        uint32_t l = l0, ah;
        uint8_t pb_p, pb_q;
        if (fast_p && q_id < p) {
            const uint8_t *qp = plain + q_id;
            l += (uint32_t)uha_lcp(pp + l, qp + l, 0xffu - l);
            ah = (l <= K) ? l : K;
            if (s_len[ah] == 0u)
                s_len[ah] = p - q_id;
            if (ah > b8)
                b8 = ah;
            if (l == 0xffu) {
                *c0_ptr = d->bst_tree[(size_t)nslot * 2u + 0u];
                *c1_ptr = d->bst_tree[(size_t)nslot * 2u + 1u];
                *b8_out = b8;
                return;
            }
            pb_p = pp[l];
            pb_q = qp[l];
        } else {
            while (l < 0xffu
                   && alz_bst_read_padded_byte(plain, usize, dict_size, p + l)
                      == alz_bst_read_padded_byte(plain, usize, dict_size, q_id + l)) {
                l++;
            }
            ah = (l <= K) ? l : K;
            if (s_len[ah] == 0u)
                s_len[ah] = p - q_id;
            if (ah > b8)
                b8 = ah;
            if (l == 0xffu) {
                *c0_ptr = d->bst_tree[(size_t)nslot * 2u + 0u];
                *c1_ptr = d->bst_tree[(size_t)nslot * 2u + 1u];
                *b8_out = b8;
                return;
            }
            pb_p = alz_bst_read_padded_byte(plain, usize, dict_size, p + l);
            pb_q = alz_bst_read_padded_byte(plain, usize, dict_size, q_id + l);
        }
        if (pb_p < pb_q) {
            *c1_ptr = q_id;
            c1_ptr = &d->bst_tree[(size_t)nslot * 2u + 0u];
            max_1 = l;
            q_id = *c1_ptr;
        } else {
            *c0_ptr = q_id;
            c0_ptr = &d->bst_tree[(size_t)nslot * 2u + 1u];
            max_0 = l;
            q_id = *c0_ptr;
        }
        l0 = (max_0 < max_1) ? max_0 : max_1;
        if (--rem == 0 || q_id == 0xFFFFFFFFu || (p - q_id) > d->bst_max_dist) {
            *c0_ptr = 0xFFFFFFFFu;
            *c1_ptr = 0xFFFFFFFFu;
            *b8_out = b8;
            return;
        }
    }
}

void alz_scan_match_visit(alz_dec *d, const uint8_t *plain, uint32_t usize, uint32_t p,
                     int min_len, int tok2_min, const uint32_t *hashtab,
                     const uint32_t *chain, uint32_t hmask, uint32_t cmask,
                     int *cls_out, int *slot_out, uint32_t *dist_out, int *cnt_out)
{
    uint32_t sv_wp = d->st.window_pos;
    uint32_t mask = d->mode.dict_mask;
    uint8_t  sv_w = d->window[p & mask];
    int t = 0, sl = 0xff, cls = 1, i;
    uint32_t dd = 0, cc = 0;
    d->st.window_pos = p;
    d->window[p & mask] = plain[p];
    if (a3v_arb < 0)
        a3v_arb = alz_promoted_feature_enabled("UHA_A3_VISIT_ARB");   /* [PROMUE t138 — défaut‑ON, `=0` = l'ancien chemin; 5 sites cohérents] */
    if (a3v_arb) {
        /* PORT FIDELE DU PIPELINE par position (OUT/A3_arbitre_413920.md) :
         * le scan se fait en `p` (= pos+1 du courant), conformement au setup
         * 0x4136a0 qui pose [0x45cb78] = (pos_abs+1)&mask. Deux SOURCES de
         * candidat, puis arbitrage, jamais une seule. */
        uint32_t *const s_len = d->a3v_slen;     /* mirror of 0x4490b0: length -> distance.
                                                  * Persistent table, all-zero on entry; only
                                                  * entries [0, b8] can be written, so only that
                                                  * prefix is cleared on exit (see s_hw). */
        uint32_t s_hw = 6u;                      /* highest index possibly non-zero */
        uint32_t K = (p < usize) ? ((usize - p > 255u) ? 255u : (usize - p)) : 0u;
        {
            static int s_k255 = -1;
            if (s_k255 < 0)
                s_k255 = alz_promoted_feature_enabled("UHA_A3_K255");
            if (!s_k255) {
                uint32_t lp = (p >= 1u ? p - 1u : 0u) & 0xFFFFu;
                K = 0x10000u - lp - 1u;
            }
        }
        uint32_t dh = 0u, cur = 0xffffffffu, b8, ah, dist = 0u, q;
        uint32_t hh;
        int sel = 1, ord = 0xFF, dl, depth, adopt = 0;
        if (a3v_trig < 0)
            a3v_trig = alz_promoted_feature_enabled("UHA_A3_VISIT_TRIG");   /* [PROMUE t138 — défaut‑ON, `=0` = l'ancien chemin] */
        if (K > 255u)
            K = 255u;
        /* (1) ARBITRE 0x413920 : dh=0, 12 recences, rejet rapide EN dh,
         * prefixe commun borne K, retention bl > dh STRICT, bl>=K -> stop. */
        if (K >= 2u) {
            for (dl = 0; dl < ALZ_MAX_RECENT; dl++) {
                uint32_t r = d->st.recent_distance[dl];
                uint32_t bl = 0u;
                if (r == 0u || r > p)
                    continue;                    /* -1 / case vide (0x413946) */
                if (p + dh >= usize || (p - r + dh) >= usize
                    || plain[p + dh] != plain[p - r + dh])
                    continue;                    /* rejet rapide 0x413974..7a */
                {
                    uint32_t avail = (p + K <= usize) ? K : (usize - p);
                    bl = (uint32_t)uha_lcp(plain + p, plain + p - r, avail);
                }
                if (bl > dh) {
                    dh = bl; ord = dl; cur = r;
                    sel = 2 + (dl != 0);         /* 0x413a37..44 */
                }
                if (bl >= K)
                    break;                       /* 0x413a49 jae -> sortie */
            }
        }
        /* (2) FEED 0x413a60 : Okumura BST exact (profondeur 17/28/99, distance <= dict_size - 255),
         * écriture premier-writer dans s_len[ah], b8 = max(2, ah). */
        b8 = 2u;                                 /* graine 0x413740/0x41375d */
        if (a3v_trig) {
            static int s_td_init = 0;
            static const char *s_trig_env = NULL;
            static const char *s_dist_env = NULL;
            if (!s_td_init) {
                s_trig_env = ((const char *)0);
                s_dist_env = ((const char *)0);
                s_td_init = 1;
            }
            if (d && d->bst_head && d->bst_tree && (!s_trig_env || !*s_trig_env) && (!s_dist_env || !*s_dist_env)) {
                if (p == d->bst_last_p) {
                    b8 = d->bst_last_b8;
                    memcpy(s_len, d->bst_last_slen, ((size_t)b8 + 1u) * sizeof(*s_len));
                } else {
                    /* s_len is already all-zero (persistent table invariant) */
                    for (; d->bst_fed < p; d->bst_fed++) {
                        if (!d->in_chain || d->mode.method_class >= ALZ_BEST || d->in_chain[d->bst_fed])
                            alz_bst_insert_position(d, plain, usize, d->bst_fed);
                    }
                    alz_bst_find_and_insert(d, plain, usize, p, K, s_len, &b8);
                    d->bst_fed = p + 1u;
                    d->bst_last_p = p;
                    d->bst_last_b8 = b8;
                    memcpy(d->bst_last_slen, s_len, ((size_t)b8 + 1u) * sizeof(*s_len));
                }
            } else {
                const char *trig_env = s_trig_env;
                const char *dist_env = s_dist_env;
                uint32_t k0 = plain[p];
                uint32_t k1 = (p + 1u < usize) ? plain[p + 1u] : 0u;
                uint32_t k2 = (p + 2u < usize) ? plain[p + 2u] : 0u;
                uint32_t s_td_max = 130817u;
                uint32_t lo;
                int nodes = 0;
                int s_trign = (d && d->trign > 0) ? d->trign : 99;
                /* s_len is already all-zero (persistent table invariant) */
                if (dist_env && *dist_env) {
                    long v = atol(dist_env);
                    s_td_max = (v > 0) ? (uint32_t) v : 130817u;
                }
                lo = (p > s_td_max) ? p - s_td_max : 0u;
                if (trig_env && *trig_env) {
                    int v = atoi(trig_env);
                    s_trign = (v > 0) ? v : 99;
                }
                if (lo < 1u)
                    lo = 1u;
                for (q = p; q-- > lo && nodes < s_trign; ) {
                    uint32_t bl = 0u;
                    if (d && d->in_chain && d->mode.method_class < 3 && !d->in_chain[q])
                        continue;
                    if (q + 2u >= usize)
                        continue;
                    if (plain[q] != k0 || plain[q + 1u] != k1 || plain[q + 2u] != k2)
                        continue;
                    nodes++;
                    dist = p - q;
                    if (dist == 0u)
                        continue;
                    while (bl < K && p + bl < usize && q + bl < usize
                           && plain[p + bl] == plain[q + bl])
                        bl++;
                    ah = bl;
                    if (ah >= 2u && s_len[ah] == 0u)
                        s_len[ah] = dist;
                    if (ah > b8) {
                        b8 = ah;
                        if (b8 >= K) break;
                    }
                }
            }
        } else {
        /* s_len is already all-zero (persistent table invariant) */
        hh = ((((uint32_t)plain[p] << 16)
               | ((uint32_t)(p + 1u < usize ? plain[p + 1u] : 0u) << 8)
               | (uint32_t)(p + 2u < usize ? plain[p + 2u] : 0u))
              * 1140071481u >> (32 - 22)) & hmask;
        for (depth = 0, q = hashtab[hh]; q != 0xFFFFFFFFu && depth < 99; depth++) {
            uint32_t bl = 0u;
            if (q >= p) {
                q = chain[q & cmask];
                if (q == 0xFFFFFFFFu)
                    break;
            }
            dist = p - q;
            if (dist == 0u || dist > 130817u) {
                q = chain[q & cmask];
                continue;                        /* hors fenetre 0x413aca */
            }
            while (bl < K && p + bl < usize && q + bl < usize
                   && plain[p + bl] == plain[q + bl])
                bl++;
            ah = bl;                             /* clamp K deja applique */
            if (ah >= 2u && s_len[ah] == 0u)
                s_len[ah] = dist;                /* premier-writer 0x413b99 */
            if (ah > b8)
                b8 = ah;                         /* 0x413bb0..b8 */
            q = chain[q & cmask];
        }
        }
        if (b8 > s_hw)
            s_hw = b8;                           /* refiner below never raises b8 */
        /* (3) RAFFINEUR 0x4137a0, appele ssi b8 > 2 (test 0x413774 AVANT la
        * descente). Plafonds de longueur courte 0x4137b2..0x413807, puis
        * descente de longueurs 0x41381d..0x41384f, puis test d'adoption. */
        if (b8 > 2u) {
            uint32_t gap, orig_b8 = b8;
            uint32_t ref = (b8 < 256u) ? s_len[b8] : 0u;
            int lvl;
            if (s_len[3] >= 256u)     s_len[3] = 0u;    /* 0x4137bf */
            if (s_len[4] >= 4096u)    s_len[4] = 0u;    /* 0x4137cb */
            if (s_len[5] >= 65536u)   s_len[5] = 0u;    /* 0x4137df */
            if (s_len[6] >= 1048576u) s_len[6] = 0u;    /* 0x4137f3 */
            /* Le test de rejet 0x41380f relit la MEMOIRE (valeurs APRES plafonds),
             * alors que la descente marche avec eax charge a 0x4137b8 (AVANT) :
             * memoire nulle remet b8=0 tout en descendant depuis orig_b8-1. */
            if ((b8 < 256u ? s_len[b8] : 0u) == 0u)
                b8 = 0u;                                /* 0x4138b7 */
            for (lvl = (int)orig_b8 - 1; lvl >= 3; lvl--) {
                ref >>= alz_visit_refinement_shift(ref >= 0x200000u, (uint32_t)lvl);
                if (ref == 0u)
                    break;                              /* 0x413849 */
                if (s_len[lvl] != 0u && ref > s_len[lvl]) {
                    b8 = (uint32_t)lvl;                 /* ADOPTER lvl 0x4138da */
                    ref = s_len[lvl];
                }
            }
            ref = (b8 < 256u) ? s_len[b8] : 0u;       /* 0x413893 relit dist[b8] */
            gap = (b8 > dh) ? b8 - dh : 0u;
            if (sel == 1)
                adopt = 1;                       /* 0x41384f je 0x4138e7 */
            else if (b8 <= dh)
                adopt = 0;                       /* 0x413867 jbe -> ret */
            else if (gap >= 6u)
                adopt = 1;                       /* 0x41387f jae */
            else {
                uint32_t bk = ((uint32_t)ord < 13u) ? (uint32_t)a3v_bkt[ord] : 2u;
                uint32_t thr = a3v_thr[gap * 4u + (bk & 3u)];
                if (ref != 0u && ref < thr)
                    adopt = 1;                   /* 0x4138a1 jb */
            }
            if (adopt) {
                dh = b8; sel = 1; ord = 0xFF;
                cur = (b8 < 256u) ? s_len[b8] : 0u;   /* pend <- dist[b8] 0x4138f2 */
            }
        }
        /* Restore the all-zero invariant of the persistent table. */
        memset(s_len, 0, ((size_t)(s_hw < 255u ? s_hw : 255u) + 1u) * sizeof(*s_len));
        d->window[p & mask] = sv_w;
        d->st.window_pos = sv_wp;
        *cls_out = sel; *slot_out = ord; *dist_out = cur; *cnt_out = (int) dh;
        return;
    }
    if (a3v_recf < 0)
        a3v_recf = ((const char *)0) ? 1 : 0;
    if (a3v_recf) {
        /* Arbitre 0x413920 (loi MESUREE sur le brut n°31, tour 92) : on parcourt
         * recent[0..11] et on retient la PLUS LONGUE etendue; a egalite c'est le
         * PLUS PETIT index qui gagne (25/25 sur les lignes dh=1 sel>=2).
         * dh = longueur de l'etendue, sel = 2 + (slot != 0), cur = recent[slot].
         * Evidence de la regle « plus longue » : pos 48, recent[0] etend de 1 mais
         * le legacy rend dh=6 avec b3=1; evidence du rang a egalite : pos 502,
         * tous les slots gagnants valent 1 et b3 = le premier qui etend.
         * Seulement si AUCUNE recence n'etend on retombe sur le find chaine. */
        int ri, bestk = -1;
        uint32_t bestd = 0, bestc = 0;
        for (ri = 0; ri < ALZ_MAX_RECENT; ri++) {
            uint32_t rd = d->st.recent_distance[ri];
            uint32_t ln = 1u;
            if (rd == 0u || rd > p) continue;
            if (plain[p] != plain[p - rd]) continue;
            ln = (uint32_t)uha_lcp(plain + p, plain + p - rd, usize - p);
            if (bestk < 0 || ln > bestc) { bestk = ri; bestd = rd; bestc = ln; }
        }
        if (bestk >= 0) {
            d->window[p & mask] = sv_w;
            d->st.window_pos = sv_wp;
            *cls_out = (bestk == 0) ? 2 : 3;
            *slot_out = bestk;
            *dist_out = bestd;
            *cnt_out = (int) bestc;
            return;
        }
    }
    if (a3v_legscan < 0)
        a3v_legscan = ((const char *)0) ? 1 : 0;
    if ((a3v_legscan ? alz_find_match_legacy : alz_find_match)
            (d, plain, usize, p, min_len, tok2_min, hashtab, chain,
             hmask, cmask, &t, &dd, &cc)
        && cc >= 2u && (uint64_t) p + cc <= (uint64_t) usize) {
        if (t == 2) { cls = 2; sl = 0; }
        else if (t >= 3) {
            cls = 3;
            for (i = 1; i < ALZ_MAX_RECENT; i++)
                if (d->st.recent_distance[i] == dd) { sl = i; break; }
        }
    } else {
        cc = 0; cls = 1; sl = 0xff; dd = 0xffffffffu;
    }
    d->window[p & mask] = sv_w;
    d->st.window_pos = sv_wp;
    *cls_out = cls; *slot_out = sl; *dist_out = dd; *cnt_out = (int) cc;
}

static int s_lm413530 = -2;
int alz_lazy_match_gate_enabled(void)
{
    if (s_lm413530 == -2)
        s_lm413530 = ((const char *)0) ? 1 : 0;
    return s_lm413530;
}

/* [A3 GATED UHA_LAZY413530_ECBB, DEFAUT-OFF] Sémantique MÉMOIRE de la porte
 * 0x413530, relue dans l'ASM (2026-10-29) :
 *   - le sélecteur de bucket de la branche `dl < dh` est l'OCTET D'ÉTAT
 *     `[0x45ecbb]` (0x413618 : `mov cl,BYTE PTR ds:0x45ecbb`), PAS le slot
 *     récent du candidat ; cet octet vaut 0 après un LITTÉRAL (écrit par
 *     0x410f58 : `[0x45ecbb] = dl = 0`) et 1/2/3 après un MATCH (0x410f3f :
 *     `[0x45ecbb] = bl`), 0xFF à l'init (0x40f9d1) ;
 *   - la valeur comparée au seuil est `[0x45cb6c]` (0x41363d), la DISTANCE DU
 *     CANDIDAT COURANT, pas celle du lookahead (`s6c`).
 * Le port passait `pslot_cur` (slot récent 0..15) et `s6c` : deux lectures
 * différentes de l'ASM. Sans env : comportement inchangé. */
static int s_ecbb_on = -2;
int alz_lazy_state_bucket_enabled(void)
{
    if (s_ecbb_on == -2)
        s_ecbb_on = ((const char *)0) ? 1 : 0;
    return s_ecbb_on;
}

/* [A3 GATED UHA_A3_PENDDESC, DEFAUT-OFF] Descente 0x4137a0 appliquée au
 * candidat de LOOKAHEAD qui alimente `dh` ([0x45ecb6]) de la porte 0x413530.
 * Loi du binaire (0x4137a0, déjà portée dans alz_find_match_legacy) : un
 * candidat de CHAÎNE (classe TOK1 = distance explicite) n'est adopté que si
 * `gap >= 6` OU `dist < seuil(gap, bucket(slot))` ; sinon il est rejeté et le
 * pendant retombe sur le littéral (longueur 1, sentinelle observée en GT :
 * `dh = 1` à 131 et 502 dans m17_gate_eng.log).
 * Mesure : sur les 20 points GT comparables de la capture #17, `dh` passe de
 * 18/20 à 19/20 exact (le dernier n'est que la sentinelle 0→1). */
static int s_penddesc = -2;
int alz_pending_refinement_enabled(void)
{
    if (s_penddesc == -2)
        s_penddesc = ((const char *)0) ? 1 : 0;
    return s_penddesc;
}

/* [A3 GATED UHA_A3_PREVDIST, défaut-OFF] La porte 0x413530 compare DEUX
 * DISTANCES distinctes : `[0x45cb6c]` = meilleure distance du site COURANT, et
 * `[0x45cb8c]` = la valeur de `[0x45cb6c]` AVANT l'appel (0x4136a3
 * `mov eax,ds:0x45cb6c` ; 0x4136a8 `mov ds:0x45cb8c,eax`) = distance du site
 * PRÉCÉDENT. Le port DEFER13 passait deux fois la distance courante
 * (`s8c_cur = dist`), ce qui rend la branche 0x4135dc ((s8c>>shift) <= s6c)
 * TOUJOURS vraie pour gap<4 et accepte des matchs que le legacy refuse.
 * Mesure : à eng 502 le flag legacy vaut 1 (clone 0) et le seul écart du
 * 8-tuple est cette paire ; code 767 (flag legacy 0) doit rester refusé. */
static int s_prevd = -2;
int alz_previous_distance_gate_enabled(void)
{
    if (s_prevd == -2)
        s_prevd = ((const char *)0) ? 1 : 0;
    return s_prevd;
}
/* Copie des seuils 0x4397d4 (AlzRefineThr de alz_find_match_legacy). */
const uint32_t AlzA3RefineThr[24] = {
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000004u, 0x00000008u, 0x00000080u, 0x00000400u,
    0x00000010u, 0x00000040u, 0x00000400u, 0x00002000u,
    0x00000040u, 0x00000100u, 0x00002000u, 0xffffffffu,
    0x00000100u, 0x00000800u, 0xffffffffu, 0xffffffffu,
    0x00000800u, 0xffffffffu, 0xffffffffu, 0xffffffffu
};

/* Table shr de la descente 0x4137a0 : cl = BYTE[bit*0x400 + lvl*4 + 0x439a1c]
 * (0x41383e), bit = (acc >= 0x200000) (0x41382d setae). Paliers extraits
 * runtime winedbg sur les 256 niveaux (/tmp/shr_fam0.txt, /tmp/shr_fam1.txt) :
 *   famille0 (bit=0) : lvl0-1->0, lvl2-3->5, lvl4-6->4, lvl7-15->3, lvl16+->2
 *   famille1 (bit=1) : lvl0-1->0, lvl2-3->3, lvl4-6->2, lvl7+  ->1 */
static inline uint32_t alz_refinement_shift(int bit, uint32_t lvl)
{
    if (!bit) {
        if (lvl < 2u) return 0u;
        if (lvl < 4u) return 5u;
        if (lvl < 7u) return 4u;
        if (lvl < 16u) return 3u;
        return 2u;
    }
    if (lvl < 2u) return 0u;
    if (lvl < 4u) return 3u;
    if (lvl < 7u) return 2u;
    return 1u;
}

/* [A5.3-w6b] Matcher legacy fidèle (incrément 1 : pipeline de sélection,
 * chaîne bornée à 99 + fenêtre 130817 ; raffineur/seuil = itération suivante).
 * opère sur plain[] + hashtab/chain + recent_distance[] du clone. */
/* [GATED UHA_LVLWALK, defaut-OFF] Signal encodeur-seul : la descente exacte
 * 0x4137a0 a ACCEPTE un match TOK1 a distance EXPLICITE (top>=3) et il est
 * codable. En -m3 le pending-walker 0x412f70 est EXCLU (preuve ASM 0x413196
 * cmp BYTE[0x45ecbc],3 jae, cf S13.497) : le legacy EMET la decision du finder
 * DIRECTEMENT, sans defer. Ce flag dit au caller de ne PAS appliquer le proxy
 * COSTLAZY/LAZYFIX (qui sur-differe exactly la frontiere 5120). */
int g_lvlwalk_adopt = 0;
static int alz_find_match_legacy(alz_dec *d, const uint8_t *plain, uint32_t usize,
                                 uint32_t pos, int min_len, int tok2_min,
                                 const uint32_t *hashtab, const uint32_t *chain,
                                 uint32_t hmask, uint32_t cmask,
                                 int *token_out, uint32_t *dist_out,
                                 uint32_t *count_out)
{
    uint32_t best_len = 0, best_dist = 0;
    g_lvlwalk_adopt = 0;   /* reinitialise par APPEL (les look-aheads ne doivent
                            * pas laisser fuiter un adopt d'un appel precedent) */
    {   /* [sonde lecture-seule UHA_FMPROBE] sequence des pos demandes par le
         * parser (feed 1x/pos?). N'emet que si env pose. Defaut-OFF. */
        static int s_fm = -2;
        if (s_fm == -2) s_fm = ((const char *)0) ? 1 : 0;
        if (s_fm) fprintf(stderr, "[FMPOS pos=%u out=%u]\n", pos, d->st.output_pos);
    }
    int best_tok = 0;
    uint32_t dist_limit, maxenc, h, p, depth;
    uint32_t rc_len = 0, rc_dist = 0, t1_len = 0, t1_dist = 0;
    uint64_t t1_bestmb = 0, t1_bestnet = 0; int t1_cost_set = 0;
    int slot, eff_ml, margin, rc_tok = 0, rc_slot = -1, use_cost, use_refine, use_slotmin, use_t1cost, use_t1first, use_t1net;
    static int s_margin = -2, s_use_cost = -2, s_use_refine = -2, s_slotmin = -2, s_t1cost = -2, s_t1first = -2, s_t1net = -2;
    static int s_chainmax = -2;
    static int s_lvlwalk = -2;
    static int s_triewalk = -2;   /* [GATED UHA_TRIEWALK, defaut-OFF, imbrique dans
                                   * UHA_LVLWALK] miroir fiddle du trie legacy 0x4373c4
                                   * (1 seul chemin branch6 par l'octet post-match) */
    static int s_triecmp = -2;    /* [GATED UHA_TRIECMP=N, defaut 0] offset base de
                                   * comparaison du trie : 0=plain[head+n] (tete
                                   * 1-based utilisee comme offset brut) ;
                                   * 1=plain[head-1+n] (position REELLE = head-1). */
    unsigned chain_cap;
    /* Tables STATIQUES du raffineur legacy 0x4137a0 (ground-truth dump winedbg,
     * research/gt_scorer/alz_finder_tables.txt). AlzOrderBucket = 0x439794[slot]
     * (rampe recence->bucket 0..3) ; AlzRefineThr = 0x4397d4[gap*4+bucket]
     * (seuil de DISTANCE ; 0xffffffff = jamais-rejete). Le hash n'est adopte
     * (vs recent garde) que si gap>=6 OU dist < seuil. */
    static const uint8_t AlzOrderBucket[12] =
        { 0, 1, 1, 2, 2, 2, 3, 3, 3, 3, 3, 3 };
    static const uint32_t AlzRefineThr[24] = {
        /* gap0 */ 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
        /* gap1 */ 0x00000004u, 0x00000008u, 0x00000080u, 0x00000400u,
        /* gap2 */ 0x00000010u, 0x00000040u, 0x00000400u, 0x00002000u,
        /* gap3 */ 0x00000040u, 0x00000100u, 0x00002000u, 0xffffffffu,
        /* gap4 */ 0x00000100u, 0x00000800u, 0xffffffffu, 0xffffffffu,
        /* gap5 */ 0x00000800u, 0xffffffffu, 0xffffffffu, 0xffffffffu
    };
    (void)AlzOrderBucket; (void)AlzRefineThr;
    /* [A5.3-w6b UHA_LVLWALK, GATED DEFAUT-OFF] Miroir EXACT du matcher legacy
     * par position (§13.495, validé runtime winedbg) : scan MRU-12 en dh-OCTETS
     * (pas en coût encodable) -> memset de la pile de buckets + top=2 -> promenade
     * de chaîne complète SANS prune (leçon §13.204) avec write-if-empty
     * bucket[len]=DISTANCE -> descente 0x4137a0 (shr-walk + gap>=6 + seuil par
     * groupe) -> accept. Les tables viennent du dump oracle complet
     * (research/gt_scorer/alz_finder_tables.txt + /tmp/tables_full.txt). */
    static const uint8_t AlzSlotGroup[16] =
        { 0, 1, 1, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 };
    static const uint32_t AlzSeuil[16][4] = {
        /* gap 0  */ { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
        /* gap 1  */ { 0x00000004u, 0x00000008u, 0x00000080u, 0x00000400u },
        /* gap 2  */ { 0x00000010u, 0x00000040u, 0x00000400u, 0x00002000u },
        /* gap 3  */ { 0x00000040u, 0x00000100u, 0x00002000u, 0xffffffffu },
        /* gap 4  */ { 0x00000100u, 0x00000800u, 0xffffffffu, 0xffffffffu },
        /* gap 5  */ { 0x00000800u, 0xffffffffu, 0xffffffffu, 0xffffffffu },
        /* gap 6  */ { 0x00000001u, 0x00000008u, 0x00000020u, 0x00000080u },
        /* gap 7  */ { 0x00000020u, 0x00000100u, 0x00000400u, 0x00001000u },
        /* gap 8  */ { 0x00000400u, 0x00002000u, 0x00008000u, 0x00020000u },
        /* gap 9  */ { 0x00010000u, 0x00080000u, 0x00200000u, 0x00800000u },
        /* gap 10 */ { 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu },
        /* gap 11 */ { 0x00000001u, 0x00000001u, 0x00000001u, 0x00000001u },
        /* gap 12 */ { 0x00000004u, 0x00000020u, 0x00000080u, 0x00000200u },
        /* gap 13 */ { 0x00000080u, 0x00000400u, 0x00001000u, 0x00004000u },
        /* gap 14 */ { 0x00000400u, 0x00002000u, 0x00008000u, 0x00020000u },
        /* gap 15 */ { 0x00000800u, 0x00008000u, 0x00020000u, 0x00080000u }
    };
    /* [A5.3-w6b INCREMENT 2/3, GATED UHA_FINDER=legacy] Règle récence-d'abord
     * du matcher legacy. §13.205 : aux 20 DIFF le legacy GARDE le token récent
     * bon marché (TOK2/3) contre un TOK1 lointain même nettement plus long
     * (pos 11375 : legacy TOK2 c6 vs notre TOK1 c11). La vraie loi est donc un
     * ARGMIN DE COÛT, et le coût fidèle = bits RÉELS (émission prouvée bit-exact
     * via alz_measure_match_and_literal_bits). (A) récent -> rc_*, (B) TOK1 explicite -> t1_*,
     * (C) arbitre : bits réels si UHA_LEGACY_COST, sinon marge plate `margin`
     * (UHA_LEGACY_MARGIN, défaut 0 = reproduction du chemin de base). */
    alz_adaptive_min_length_enabled();
    if (s_margin == -2) {
        const char *m = ((const char *)0);
        s_margin = m ? atoi(m) : 0;
        if (s_margin < 0)
            s_margin = 0;
    }
    margin = s_margin;
    if (s_use_cost == -2)
        s_use_cost = ((const char *)0) ? 1 : 0;
    use_cost = s_use_cost;
    if (s_use_refine == -2)
        s_use_refine = ((const char *)0) ? 1 : 0;
    use_refine = s_use_refine;
    /* [a5.3-t4 GATED UHA_SLOTMIN, défaut OFF = 7041/7052 intacts] Loi d'acceptation
     * GRADUÉE par slot mesurée §13.214 (état legacy propre) : TOK2(slot0) min court
     * inchangé ; TOK3(slot>=1) = 4 (slots peu profonds) / 8 (slot>=3), miroir de la
     * grille de seuils par ordre 0x4397d4. Le défaut applique eff_t2 PLAT à tous les
     * slots -> sur-émission de TOK3 courts (662 vetos §13.214). */
    if (s_slotmin == -2)
        s_slotmin = ((const char *)0) ? 1 : 0;
    use_slotmin = s_slotmin;
    /* [GATED UHA_T1COST, défaut-OFF] Sélection TOK1 (block B) par COÛT-RÉEL
     * (alz_measure_match_and_literal_bits, bit-exact prouvé) au lieu de la longueur MAX. Le legacy
     * retient `d5 c5` (petite distance) contre `d518 c6` (grande distance, +1
     * long) : la distance DOMINE le coût d'un TOK1 (§13.479, mur 4608). Sans
     * ce gate : comportement argmax-longueur + élagage inchangés. */
    if (s_t1cost == -2)
        s_t1cost = ((const char *)0) ? 1 : 0;
    use_t1cost = s_t1cost;
    /* [GATED UHA_T1FIRST, défaut-OFF] Marche de chaîne 0x4137a0 = ACCEPTER le
     * 1er candidat passant la borne (min_len), PUIS stopper : la chaîne est
     * chaînée récent→ancien (distance croissante), donc le 1er qualifié = la
     * PLUS PETITE distance (ex. d5 c5 @4608), pas la plus longue (d518 c6).
     * Le legacy n'argmine PAS la longueur de chaîne, il ANCRE au plus tôt. */
    if (s_t1first == -2)
        s_t1first = ((const char *)0) ? 1 : 0;
    use_t1first = s_t1first;
    /* [GATED UHA_T1NET, défaut-OFF] Sélection TOK1 (block B) par ÉCONOMIE NETTE
     * de bits RÉELS (alz_measure_match_and_literal_bits) : maximiser net = lb − mb (littéraux économisés
     * − coût du token). Contrairement à T1COST qui minimisait mb seul (donc atomise,
     * §13.479), le net intègre le SURCOÛT de la distance : `d5 c5` (token near
     * bon marché) bat `d518 c6` (distance loin = beaucoup de bits) même si le
     * second sauve un littéral de plus (mur 4608). Cohérent avec la décision
     * coût-littéral-vs-match PAR POSITION du legacy (≠ DP global rejeté §13.485). */
    if (s_t1net == -2) {
        const char *e = ((const char *)0);
        s_t1net = e ? atoi(e) : 0;               /* 1 = net bits émission ; 2 = net coût side-model */
        if (s_t1net < 0) s_t1net = 0;
    }
    use_t1net = s_t1net;
    /* [A5.3-t7 GATED UHA_CHAINMAX, defaut 1024] Borne de la MARCHE DE CHAINE du
     * hash. RE §13.x (l.1326) : le conducteur legacy 0x413ea0 marche les candidats
     * de chaine en EXACTEMENT 4 iterations (0x413fb6->0x414015, cmp $4,%cl), chacune
     * etendue par 0x414630. Le clone (depth<1024) SUR-CHERCHE : il trouve des TOK1
     * profonds que le legacy ne voit jamais -> sur-emission (§13.216, 1910 vs 1385).
     * Recopier la borne exacte = reproduire la GENERATION BORNEE de candidats. */
    if (s_chainmax == -2) {
        const char *c = ((const char *)0);
        s_chainmax = (c && atoi(c) > 0) ? atoi(c) : 1024;
    }
    chain_cap = (unsigned)s_chainmax;
    eff_ml = min_len;
    if (s_adaptive) {
        int half = (int)usize / 2;
        eff_ml = 2 + (int)((min_len - 2) * (int)pos / (half > 0 ? half : 1));
        if (eff_ml > min_len) eff_ml = min_len;
        if (eff_ml < 2) eff_ml = 2;
    }

    maxenc = usize - pos;            /* restant bloc (garde [0x45ecb4]) */
    if (maxenc > 255)
        maxenc = 255;
    if (maxenc < 2)
        return 0;                     /* < 2 octets : littéral */
    dist_limit = d->mode.dict_mask;
    if (dist_limit > ALZ_LEGACY_MAX_DIST)
        dist_limit = ALZ_LEGACY_MAX_DIST;
    /* [GATED UHA_MINMATCHPOS=<n>, défaut-OFF] Aucun match avant `pos>=n` (littéraux
     * de tête au démarrage de flux). §13.977 (zeros : legacy 1ᵉʳ match à pos≥2). */
    {   static int s_minpos = -1;
        if (s_minpos < 0) { const char *v = ((const char *)0); s_minpos = v ? atoi(v) : -1; }
        if (s_minpos > 0 && (int)pos < s_minpos)
            return 0;
    }

    /* (A) récence : meilleur match parmi les 12 slots MRU RÉELS, strict-longest
     * (tie => slot le plus récent, scan legacy 0x413920), seuil eff_t2. */
    for (slot = 0; slot < ALZ_MAX_RECENT; slot++) {
        uint32_t r = d->st.recent_distance[slot];
        int tok = (slot == 0) ? 2 : 3;
        int n, e, eff_t2;
        if (r == 0 || r > dist_limit)
            continue;
        n = (int)alz_plain_match_len(d, plain, usize, pos, r);
        if (n > (int)maxenc)
            n = (int)maxenc;
        e = alz_best_encodable_len(d, tok, r, n);
        eff_t2 = tok2_min;
        if (s_adaptive) {
            int half = (int)usize / 2;
            eff_t2 = 2 + (int)((tok2_min - 2) * (int)pos / (half > 0 ? half : 1));
            if (eff_t2 > tok2_min) eff_t2 = tok2_min;
            if (eff_t2 < 2) eff_t2 = 2;
        }
        if (use_slotmin && tok == 3)
            eff_t2 = (slot >= 3) ? 8 : 4;   /* §13.214 : TOK3 jamais court, croît avec profondeur */
        if (e >= eff_t2 && (uint32_t)e > rc_len) {
            rc_len = (uint32_t)e;
            rc_dist = r;
            rc_tok = tok;
            rc_slot = slot;
        }
    }

    /* (B) meilleur TOK1 (distance EXPLICITE non récente) : run d1 + chaîne
     * hash. Les distances déjà dans le MRU sont ignorées (couvertes par (A)
     * avec un token moins cher). t1_* retient le TOK1 le plus long >= eff_ml. */
    {
        uint32_t n1 = alz_plain_match_len(d, plain, usize, pos, 1u);
        int e1;
        if (n1 > maxenc)
            n1 = maxenc;
        e1 = alz_best_encodable_len(d, 1, 1u, (int)n1);
        if (e1 >= eff_ml) {
            t1_len = (uint32_t)e1;
            t1_dist = 1u;
            if (use_t1cost) {
                uint64_t mb, lb;
                alz_measure_match_and_literal_bits(d, plain, usize, pos, 1, 1u, t1_len, &mb, &lb);
                t1_bestmb = mb; t1_cost_set = 1;
            } else if (use_t1net) {
                uint64_t mb, lbv;
                alz_measure_match_and_literal_bits(d, plain, usize, pos, 1, 1u, t1_len, &mb, use_t1net == 2 ? (uint64_t *)0 : &lbv);
                if (use_t1net == 2) {
                    uint64_t lhs = alz_literal_density_span_cost(usize, pos, t1_len);
                    lbv = (lhs >= mb * 4680ull) ? (lhs - mb * 4680ull) : 0;
                } else {
                    lbv = (lbv > mb) ? (lbv - mb) : 0;
                }
                t1_bestnet = lbv; t1_cost_set = 1;
            }
        }
    }
    if (s_lvlwalk == -2)
        s_lvlwalk = ((const char *)0) ? 1 : 0;
    if (s_triewalk == -2)
        s_triewalk = ((const char *)0) ? 1 : 0;
    if (s_triecmp == -2) {
        const char *ce = ((const char *)0);
        s_triecmp = ce ? atoi(ce) : 0;
    }
    if (s_lvlwalk) {
        /* --- setup 0x4136a0 : scan MRU-12 en OCTETS (dh=[0x45ecb6], bl>dh strict) --- */
        static uint32_t s_lvl_bucket[256];
        uint8_t  s_lvl_ord = 0xFFu;  /* [0x45ecb3] : reset 0xff à CHAQUE position (0x4136eb) */
        uint8_t  s_lvl_st  = 1u;     /* [0x45ecb2] : reset 1 à CHAQUE position (0x4136f6) */
        uint32_t top, lvl, dh = 0, bl, dist_sel = 0;
        uint32_t dist_off = 0u;   /* [1-based §13.628] triewalk bucket = actual-1; linear = actual */
        int emit_walk = 0, lw_tok = 1;
        for (slot = 0; slot < ALZ_MAX_RECENT; slot++) {
            uint32_t r = d->st.recent_distance[slot];
            if (r == 0 || r > dist_limit || r > pos)
                continue;
            if (dh >= maxenc)
                break;                      /* bl >= [0x45ecb4] -> stop 0x413a49 */
            if (plain[(pos - r + dh) & d->mode.dict_mask] != plain[pos + dh])
                continue;                   /* rejet rapide 0x413974 */
            bl = 0;
            while (bl < maxenc &&
                   plain[(pos - r + bl) & d->mode.dict_mask] == plain[pos + bl])
                bl++;
            if (bl > dh) {
                dh = bl;
                s_lvl_ord = (uint8_t)slot;
                s_lvl_st = (uint8_t)((slot == 0) ? 2 : 3);
            }
        }
        /* --- memset(0x4490b0,0,1024) + top=2 (0x413758..0x41376a) --- */
        for (lvl = 0; lvl < 256; lvl++)
            s_lvl_bucket[lvl] = 0;
        top = 2;
        /* --- feed 0x413a60 : promenade complète SANS prune, write-if-empty,
         * bucket[len] = DISTANCE (prouvé runtime §13.495) --- */
        h = ((((uint32_t)plain[pos] << 16) | ((uint32_t)plain[pos + 1] << 8)
              | plain[pos + 2]) * 1140071481u >> (32 - 22)) & hmask;
        if (s_triewalk && d->mode.dict_mask + 1u <= (1u << 17)) {
            /* [fidelite §13.6xx] DECOUPLAGE DU FEED. Le legacy promene le trie
             * (0x413a60) EXACTEMENT 1x/position en ordre ASCENDANT STRICT (prouve
             * Wine : *[0x45dc98] += 1 par appel feed, captures 0..59 consecutifs).
             * Notre parser DP/rappel rappelle ce finder ~528x/pos (sonde UHA_FMPROBE
             * = 7.8M appels, fenetre 250..258 rejouee 528x). Si la promenade MUTANTE
             * (ecriture tete + self-threading) tourne a CHAQUE rappel, l'etat
             * persistant du trie est recorrompu (pos 256 donnait p=252 dist=4 n=0 au
             * lieu de src 251 dist 5 len 5). Le threading + bucket[]/top sont PURES
             * en l'entree (octets <= fp) : on les calcule UNE FOIS par position dans
             * une boucle de feed ascendante, on les CACHE par position ; le finder ne
             * fait que RELIRE le cache (lecture seule). MRU (dh/st/ord) + descente
             * restent LIVE. Reglage FIDELE 1-based : head stocke pos+1, src=tete-1,
             * dist=pos-src ; dist_off=0 (bucket = distance REELLE). */
            dist_off = 0u;
#define ALZ_TRIE_MAX (1u << 17)
#define ALZ_TRIE_HBITS (1u << 18)   /* 0x40000 tetes (masque hash XOR 0x3ffff) */
            static int32_t (*s_trie)[2] = NULL;
            static int32_t *s_triehead = NULL;
            static uint32_t *s_fc_b   = NULL;   /* [cap*256] bucket trie par pos */
            static uint32_t *s_fc_top = NULL;   /* [cap] top trie par pos */
            static uint32_t  s_fc_fed = 0;      /* prochaine pos a feeder */
            static uint32_t  s_fc_cap = 0;      /* capacite du cache (en pos) */
            static int       s_fc_fail = 0;     /* malloc echoue -> fallback lineaire */
            uint32_t mask = d->mode.dict_mask;
            if (!s_trie)     s_trie     = (int32_t (*)[2])malloc(ALZ_TRIE_MAX * sizeof(*s_trie));
            if (!s_triehead) s_triehead = (int32_t *)malloc(ALZ_TRIE_HBITS * sizeof(int32_t));
            if (!s_trie || !s_triehead) {
                s_fc_fail = 1;
            } else if (pos == 0u || s_fc_cap < usize) {
                uint32_t i;
                for (i = 0; i < ALZ_TRIE_MAX; i++) { s_trie[i][0] = -1; s_trie[i][1] = -1; }
                for (i = 0; i < ALZ_TRIE_HBITS; i++) s_triehead[i] = -1;
                s_fc_fed = 0;                    /* bloc nouveau : reinit trie + feed */
                if (s_fc_cap < usize) {
                    free(s_fc_b); free(s_fc_top);
                    s_fc_b   = (uint32_t *)malloc((size_t)usize * 256u * sizeof(uint32_t));
                    s_fc_top = (uint32_t *)malloc((size_t)usize * sizeof(uint32_t));
                    s_fc_cap = (s_fc_b && s_fc_top) ? usize : 0u;
                    s_fc_fail = (s_fc_cap < usize) ? 1 : 0;
                }
            }
            if (s_fc_fail) {                     /* fallback DECLARE : promenade lineaire */
                for (depth = 0, p = hashtab[h];
                     p != 0xFFFFFFFFu && p < pos && depth < 99u; depth++) {
                    uint32_t dist = pos - p;
                    uint32_t n = 0, ah;
                    if (dist > ALZ_LEGACY_MAX_DIST)
                        break;
                    n = (uint32_t)uha_lcp(plain + p, plain + pos, maxenc);
                    ah = (n < maxenc) ? n : maxenc;
                    if (ah > 2 && s_lvl_bucket[ah] == 0) {
                        s_lvl_bucket[ah] = dist;
                        if (ah > top)
                            top = ah;
                    }
                    p = chain[p & cmask];
                    if (p == 0xFFFFFFFFu || p >= pos)
                        break;
                }
            } else {
                uint32_t fp;
                for (fp = s_fc_fed; fp <= pos; fp++) {
                    uint32_t *b = s_fc_b + (size_t)fp * 256u;
                    uint32_t ft = 2u;
                    uint32_t mxfp = usize - fp; if (mxfp > 255u) mxfp = 255u;
                    uint32_t cur, ht, pn, prev, dist, edi_n, edi_s, ebp_n, ebp_s, walkp, l;
                    int bound;
                    for (l = 0; l < 256u; l++) b[l] = 0u;
                    if (mxfp < 2u) { s_fc_top[fp] = ft; s_fc_fed = fp + 1u; continue; }
                    cur = (fp + 1u) & mask;                 /* slot 1-based (0x413aa2/aa8) */
                    s_trie[cur][0] = -1; s_trie[cur][1] = -1;
                    ht = ((uint32_t)plain[fp] ^ ((uint32_t)plain[fp + 1] << 5)
                          ^ ((uint32_t)plain[fp + 2] << 10)) & (ALZ_TRIE_HBITS - 1u);
                    walkp = (uint32_t)s_triehead[ht];       /* edx = tete (0x413a8a) */
                    s_triehead[ht] = (int32_t)(fp + 1u);    /* ebx=pos+1 (0x413a8c) */
                    if (walkp != 0xFFFFFFFFu && (uint32_t)(fp + 1u - walkp) <= ALZ_LEGACY_MAX_DIST) {
                        edi_n = cur; edi_s = 0;             /* 0x413a99/a9f */
                        ebp_n = cur; ebp_s = 1;
                        bound = 255;                        /* [esp+0x14] (0x439908=255) */
                        for (;;) {                          /* corps @0x413ae6 */
                            uint32_t n = 0, ah;
                            uint8_t db, sb;
                            uint32_t bsrc = (walkp >= 1u) ? (walkp - 1u) : walkp;
                            dist = fp - bsrc;               /* 0x413ac6/0x413ba2 */
                            n = (uint32_t)uha_lcp(plain + bsrc, plain + fp, mxfp);
                            ah = (n < mxfp) ? n : mxfp;      /* 0x413b80 min(len,maxenc) */
                            if (ah > 2 && b[ah] == 0u) {     /* 0x413b99 write-if-empty */
                                b[ah] = dist;
                                if (ah > ft) ft = ah;        /* 0x413bb8 top */
                            }
                            db = (fp + ah < usize) ? plain[fp + ah] : 0u;   /* 0x413be0 */
                            sb = (bsrc + ah < usize) ? plain[bsrc + ah] : 0u;
                            {   /* [sonde lecture-seule UHA_PARSEDBG=pos] */
                                long long dbg = alz_parse_debug_position();
                                if (dbg >= 0 && (long long)fp == dbg)
                                    fprintf(stderr, "[TRIEWALK pos=%u ht=%u head=%u walkp=%u bsrc=%u dist=%u n=%u ah=%u b[ah]=%u ft=%u bound=%d db=%02X sb=%02X]\n",
                                            fp, ht, (uint32_t)s_triehead[ht], walkp, bsrc, dist, n, ah, b[ah], ft, bound, db, sb);
                            }
                            prev = walkp;
                            pn = prev & mask;
                            if (db >= sb) {                  /* jb NOT taken 0x413be6 -> fils[1]/edi */
                                s_trie[edi_n][edi_s] = (int32_t)prev;
                                edi_n = pn; edi_s = 1;
                                walkp = (uint32_t)s_trie[pn][1];
                            } else {                         /* jb taken 0x413c43 -> fils[0]/ebp */
                                s_trie[ebp_n][ebp_s] = (int32_t)prev;
                                ebp_n = pn; ebp_s = 0;
                                walkp = (uint32_t)s_trie[pn][0];
                            }
                            if (--bound < 0 || walkp == 0xFFFFFFFFu
                                || (uint32_t)(fp + 1u - walkp) > ALZ_LEGACY_MAX_DIST) {
                                s_trie[edi_n][edi_s] = -1;   /* 0x413c2c */
                                s_trie[ebp_n][ebp_s] = -1;
                                break;
                            }
                        }
                    }
                    s_fc_top[fp] = ft;
                    s_fc_fed = fp + 1u;
                }
                /* Relire le cache de POS (lecture seule ; DP peut re-demander). */
                memcpy(s_lvl_bucket, s_fc_b + (size_t)pos * 256u, 256u * sizeof(uint32_t));
                top = s_fc_top[pos];
            }
#undef ALZ_TRIE_MAX
        } else {
            for (depth = 0, p = hashtab[h];
                 p != 0xFFFFFFFFu && p < pos && depth < 99u; depth++) {
                uint32_t dist = pos - p;
                uint32_t n = 0, ah;
                if (dist > ALZ_LEGACY_MAX_DIST)
                    break;                      /* 0x413aca : trop ancien -> stop */
                n = (uint32_t)uha_lcp(plain + p, plain + pos, maxenc);
                ah = (n < maxenc) ? n : maxenc;
                if (ah > 2 && s_lvl_bucket[ah] == 0) {
                    s_lvl_bucket[ah] = dist;
                    if (ah > top)
                        top = ah;
                }
                p = chain[p & cmask];
                if (p == 0xFFFFFFFFu || p >= pos)
                    break;
            }
        }
        /* --- descente 0x4137a0, miroir littéral (acc = bucket[top] ; à chaque
         * itération on DECREMENTE lvl d'abord, puis si lvl>=3 : acc >>= shr[lvl]
         * (shr dépend de lvl et du bit (acc>=0x200000)) ; si bucket[lvl]!=0 et
         * acc>bucket[lvl] on abaisse top=lvl et acc=bucket[lvl]). --- */
        if (top > 2u) {
            uint32_t acc = s_lvl_bucket[top];   /* 0x4137b8 : eax = bucket[top] */
            int ok = 0;
            lvl = top;                          /* ebx @0x4137aa */
            if (acc == 0u)                      /* 0x41380f je -> 0x4138b7 */
                top = 0u;
            for (;;) {                          /* boucle 0x413824 (dec d'abord) */
                uint32_t ebp_v;
                lvl--;                          /* 0x413824 dec ebx */
                if (lvl < 3u) break;            /* 0x413828/0x41382b jb 0x41384f */
                acc >>= alz_refinement_shift(acc >= 0x200000u, lvl);   /* 0x413845 shr eax,cl */
                if (acc == 0u) break;           /* 0x413847/0x413849 jne fall */
                ebp_v = s_lvl_bucket[lvl];      /* 0x4138c4 ebp = bucket[lvl] */
                if (ebp_v != 0u && acc > ebp_v) {   /* 0x4138d2/0x4138da */
                    top = lvl;
                    acc = ebp_v;
                }
            }
            /* finalisation 0x41384f : st==1 accept ; sinon top>dh, gap=top-dh,
             * gap>=6 OU bucket[top] < seuil[gap][group[ord]] accept. */
            if (s_lvl_st == 1u) {               /* 0x413856 je 0x4138e7 */
                dist_sel = s_lvl_bucket[top];
                ok = (top >= 2u && dist_sel != 0u);
            } else if (top > dh) {              /* 0x413869 jbe 0x4138a3 (no-accept) */
                uint32_t gap = top - dh;
                if (gap >= 6u ||                /* 0x41387f jae 0x4138e7 */
                    s_lvl_bucket[top] < AlzSeuil[gap & 15u][AlzSlotGroup[s_lvl_ord & 15u]]) {
                    dist_sel = s_lvl_bucket[top];   /* 0x4138a1 jb 0x4138e7 */
                    ok = 1;
                }
            }
            if (ok) {                           /* ACCEPT 0x4138e7 */
                long long dbg = alz_parse_debug_position();
                if (dbg >= 0 && (long long)pos == dbg)
                    fprintf(stderr, "[LWOK pos=%u top=%u dist=%u outpos=%u canenc=%d]\n",
                            pos, top, dist_sel + dist_off, d->st.output_pos,
                            alz_m_can_encode_match(d, 1, dist_sel + dist_off, top));
                s_lvl_ord = 0xFFu;              /* [0x45ecb3] = 0xff */
                s_lvl_st  = 1u;                 /* [0x45ecb2] = 1 */
                emit_walk = 1;
                lw_tok = 1;                     /* [0x45cb6c] = bucket[top] = dist_sel */
                for (slot = 0; slot < ALZ_MAX_RECENT; slot++)
                    if (d->st.recent_distance[slot] == dist_sel + dist_off) {
                        lw_tok = (slot == 0) ? 2 : 3;
                        break;
                    }
            }
        }
        {   /* [sonde lecture-seule UHA_PARSEDBG=pos] etat de la descente LVLWALK */
            long long dbg = alz_parse_debug_position();
            if (dbg >= 0 && (long long)pos == dbg) {
                fprintf(stderr, "[LVLWALK pos=%u top=%u dh=%u st=%u ord=%u acc=%u bucket[top]=%u emit=%d]\n",
                        pos, top, dh, s_lvl_st, s_lvl_ord, s_lvl_bucket[top > 0u ? top - 1u : 0u],
                        s_lvl_bucket[top], emit_walk);
            }
        }
        if (top <= 2u && dh >= 2u) {
            /* 0x413774 : pas de raffineur ; MRU-scan gagnant direct. N'écrase PAS
             * best_* (sinon une chute dans l'arbitre sans candidat fuiterait ce
             * token). Retourne seulement si le token récent est codable. */
            uint32_t mru_len = dh;
            uint32_t mru_dist = (s_lvl_ord < (uint32_t)ALZ_MAX_RECENT)
                            ? d->st.recent_distance[s_lvl_ord] : 0u;
            int mru_tok = (s_lvl_ord == 0u) ? 2 : 3;
            if (mru_dist != 0u && mru_len >= (uint32_t)eff_ml &&
                alz_m_can_encode_match(d, mru_tok, mru_dist, mru_len)) {
                /* [GATED UHA_LVLW3GOV, défaut-OFF, §14.058] Le legacy émet via le
                 * décideur `0x412c30` (veto match‑vs‑littéral) MÊME pour le vainqueur
                 * MRU direct ; ici on NE retourne PAS 1 d'office pour un TOK3 → on
                 * retombe sur l'arbitre/décideur qui tranche au coût. Défaut‑OFF =
                 * chemin strict inchangé (image24/hello/zeros non affectés). */
                static int s_lw3gov = -1;
                if (s_lw3gov < 0)
                    s_lw3gov = (((const char *)0) != NULL) ? 1 : 0;
                if (!(s_lw3gov && mru_tok == 3)) {
                    *token_out = mru_tok;
                    *dist_out = mru_dist;
                    *count_out = mru_len;
                    return 1;
                }
            }
        }
        if (emit_walk && top >= 2u && dist_sel != 0u) {
            if (top == 2u && lw_tok == 1)
                return 0;   /* [PORT] TOK2_MIN=3 : un TOK1 c2 n'est pas émissible ici */
            /* Garde d'encodabilité : la pile de buckets du clone peut exposer une
             * distance non TOK1-atteignable (le feed legacy 0x4373c4 est indexé sur
             * la fenêtre RELATIVE et ne le produirait jamais). Si le token n'est pas
             * codable, on NE l'émet pas et on retombe sur l'arbitre (A)/(B)/(C) qui
             * posera lui-même best_* (aucune fuite du descente). */
            if (alz_m_can_encode_match(d, lw_tok, dist_sel + dist_off, top)) {
                if (lw_tok == 1 && top >= 3u)
                    g_lvlwalk_adopt = 1;   /* accept TOK1 explicite = emit direct -m3 */
                *token_out = lw_tok;
                *dist_out = dist_sel + dist_off;
                *count_out = top;
                return 1;
            }
        }
        /* descente non émissive (dh==0 + st!=1, ou seuil) : 0x413920 a gardé le
         * MRU-scan ; on retombe sur l'arbitre historique (A)/(B)/(C) du port. */
    }
    h = ((((uint32_t)plain[pos] << 16) | ((uint32_t)plain[pos + 1] << 8)
          | plain[pos + 2]) * 1140071481u >> (32 - 22)) & hmask;
    for (depth = 0, p = hashtab[h];
         p != 0xFFFFFFFFu && depth < chain_cap; depth++) {
        uint32_t dist, n; int e, inrec = 0;
        if (p >= pos) {
            p = chain[p & cmask];
            if (p == 0xFFFFFFFFu)
                break;
        }
        dist = pos - p;
        if (dist == 0 || dist > dist_limit) {
            p = chain[p & cmask];
            continue;
        }
        for (slot = 0; slot < ALZ_MAX_RECENT; slot++)
            if (d->st.recent_distance[slot] == dist) { inrec = 1; break; }
        if (inrec) {
            p = chain[p & cmask];
            continue;                      /* déjà couvert par (A) */
        }
        /* élagage (hors modes coût/first) : candidat ne battant pas t1_len au-delà du hash 3-octets. */
        if (!use_t1cost && !use_t1first && !use_t1net && t1_len >= 2 && plain[p + t1_len] != plain[pos + t1_len]) {
            p = chain[p & cmask];
            continue;
        }
        n = alz_plain_match_len(d, plain, usize, pos, dist);
        if (n > maxenc)
            n = maxenc;
        e = alz_best_encodable_len(d, 1, dist, (int)n);
        /* [sonde lecture-seule UHA_PARSEDBG] dump des divers coûts de chaque
         * candidat de chaîne à la pos cible, pour inverse-engineer la règle de
         * sélection de distance du legacy (ex. 4608 : d5 c5 vs d518 c6). Nulle
         * mutation (alz_measure_match_and_literal_bits/alz_literal_density_span_cost non-effatifs), gated défaut-OFF. */
        {
            long long dbg = alz_parse_debug_position();
            if (dbg >= 0 && (long long)pos == dbg && e >= 2) {
                uint64_t mb, lb, lhs, n1, n2;
                long long cov;
                g_plain_as = plain;
                alz_arena_scan_ensure(plain, usize);
                alz_arena_scan_advance(usize, pos);
                cov = alz_arena_scan_match_cover_cost(usize, pos, dist, (uint32_t)e);
                alz_measure_match_and_literal_bits(d, plain, usize, pos, 1, dist, (uint32_t)e, &mb, &lb);
                lhs = alz_literal_density_span_cost(usize, pos, (uint32_t)e);
                n1 = (lb > mb) ? (lb - mb) : 0;
                n2 = (lhs >= mb * 4680ull) ? (lhs - mb * 4680ull) : 0;
                fprintf(stderr, "[CAND] pos=%u dist=%u e=%d mb=%llu lb_emit=%llu lb_side=%llu net1=%llu net2=%llu cov=%lld\n",
                        pos, dist, e,
                        (unsigned long long)mb, (unsigned long long)lb, (unsigned long long)lhs,
                        (unsigned long long)n1, (unsigned long long)n2, cov);
            }
        }
        if (use_t1first) {
            /* premier candidat de chaîne (distance min) atteignant min_len = retenu. */
            if (e >= eff_ml) {
                t1_len = (uint32_t)e;
                t1_dist = dist;
                break;
            }
        } else if (use_t1cost) {
            if (e >= eff_ml) {
                uint64_t mb, lb;
                alz_measure_match_and_literal_bits(d, plain, usize, pos, 1, dist, (uint32_t)e, &mb, &lb);
                if (!t1_cost_set || mb < t1_bestmb ||
                    (mb == t1_bestmb && (uint32_t)e > t1_len)) {
                    t1_bestmb = mb; t1_len = (uint32_t)e; t1_dist = dist;
                    t1_cost_set = 1;
                }
            }
        } else if (use_t1net) {
            if (e >= eff_ml) {
                uint64_t mb, lbv, net;
                if (use_t1net == 2) {
                    uint64_t lhs;
                    alz_measure_match_and_literal_bits(d, plain, usize, pos, 1, dist, (uint32_t)e, &mb, (uint64_t *)0);
                    lhs = alz_literal_density_span_cost(usize, pos, (uint32_t)e);
                    net = (lhs >= mb * 4680ull) ? (lhs - mb * 4680ull) : 0;
                } else {
                    uint64_t lb;
                    alz_measure_match_and_literal_bits(d, plain, usize, pos, 1, dist, (uint32_t)e, &mb, &lb);
                    net = (lb > mb) ? (lb - mb) : 0;
                }
                lbv = net;
                if (!t1_cost_set || lbv > t1_bestnet ||
                    (lbv == t1_bestnet && (uint32_t)e > t1_len)) {
                    t1_bestnet = lbv; t1_len = (uint32_t)e; t1_dist = dist;
                    t1_cost_set = 1;
                }
            }
        } else if (e >= eff_ml && (uint32_t)e > t1_len) {
            t1_len = (uint32_t)e;
            t1_dist = dist;
        }
        p = chain[p & cmask];
    }

    /* (C) arbitre final : raffineur fidèle 0x4137a0 (gated) sinon bits réels
     * sinon marge plate. */
    if (rc_tok && t1_len) {
        if (use_refine) {
            uint32_t gap = t1_len - rc_len;
            if (t1_len <= rc_len) {
                goto legacy_keep_recent;
            }
            if (gap >= 6u) {
                goto legacy_adopt_hash;             /* 0x41387c jae */
            }
            {
                /* 0x413881..0x4138a3 : group = AlzOrderGroup[[0x45ecb3=slot]] ;
                 * thr = AlzChainAgeBound[gap][group] (0x4397d4) ; cmp dist(hash) thr.
                 * gap borne a 3 (table [4][4]). Transcription fidele (et non AlzRefineThr). */
                uint32_t grp = AlzOrderGroup[(rc_slot >= 0 && rc_slot < 12)
                                             ? (uint32_t)rc_slot : 15u];
                uint32_t grow = (gap > 3u) ? 3u : gap;
                uint32_t thr = AlzChainAgeBound[grow][grp & 3u];
                if (t1_dist < thr)
                    goto legacy_adopt_hash;         /* 0x4138a1 jb */
                goto legacy_keep_recent;            /* 0x4138a3 ret */
            }
        } else if (use_cost) {
            uint64_t mb_rc = 0, mb_t1 = 0, lb_dummy;
            alz_measure_match_and_literal_bits(d, plain, usize, pos, rc_tok, rc_dist, rc_len,
                          &mb_rc, &lb_dummy);
            alz_measure_match_and_literal_bits(d, plain, usize, pos, 1, t1_dist, t1_len,
                          &mb_t1, &lb_dummy);
            if (mb_t1 < mb_rc) {
                best_len = t1_len; best_dist = t1_dist; best_tok = 1;
            } else {
                best_len = rc_len; best_dist = rc_dist; best_tok = rc_tok;
            }
            goto legacy_done;
        } else if (t1_len > rc_len + (uint32_t)margin) {
            best_len = t1_len; best_dist = t1_dist; best_tok = 1;
        } else {
            best_len = rc_len; best_dist = rc_dist; best_tok = rc_tok;
        }
        goto legacy_done;
legacy_adopt_hash:
        best_len = t1_len; best_dist = t1_dist; best_tok = 1;
        goto legacy_done;
legacy_keep_recent:
        best_len = rc_len; best_dist = rc_dist; best_tok = rc_tok;
legacy_done: ;
    } else if (rc_tok) {
        best_len = rc_len; best_dist = rc_dist; best_tok = rc_tok;
    } else if (t1_len) {
        best_len = t1_len; best_dist = t1_dist; best_tok = 1;
    }

    if (best_tok == 0 || best_len < 2)
        return 0;
    /* [GATED UHA_LM_DEFER, défaut-OFF, §13.967] Différé par récence : si le gagnant est
     * un TOK1 de CHAÎNE lointain (dist hors recent[]) mais qu'un match recent[] dès
     * `pos+1` couvre au moins autant (`len+1 >= best_len`), le legacy LITTÉRALISE `pos`
     * pour prendre le récent (moins cher) en `pos+1`. Miroir pos7341 (d6573 différé au
     * profit de d76@7342). Non‑émissif sans env ; gated ; ne mute pas `d`. */
    if (best_tok == 1 && best_len >= 2u && ((const char *)0) != NULL
        && pos + 1u < usize) {
        int s2; uint32_t rlen_max = 0u;
        for (s2 = 0; s2 < ALZ_MAX_RECENT; s2++) {
            uint32_t r = d->st.recent_distance[s2];
            if (r == 0u || r > dist_limit || r > pos + 1u) continue;
            if (r == (uint32_t)best_dist) continue;
            {
                uint32_t nl = alz_plain_match_len(d, plain, usize, pos + 1u, r);
                if (nl + 1u > rlen_max) rlen_max = nl + 1u;
            }
        }
        if (rlen_max >= best_len)          /* le récent qui suit couvre ≥ l'actuel lointain */
            return 0;                       /* différer : émettre un littéral en `pos` */
    }
    /* [1-based §13.628] En -m3, le finder legacy émet DIRECTEMENT (0x413196 cmp
     * BYTE[0x45ecbc],3 → jae) sans defer/LAZY. Le drapeau adopt court-circuite
     * le proxy COSTLAZY/LAZYFIX du caller pour toute émission TOK1 >= 3. */
    if (best_tok == 1 && best_len >= 3u && s_lvlwalk)
        g_lvlwalk_adopt = 1;
    *token_out = best_tok;
    *dist_out = best_dist;
    *count_out = best_len;
    return 1;
}

static int alz_find_match_greedy(alz_dec *d, const uint8_t *plain, uint32_t usize,
                          uint32_t pos, int min_len, int tok2_min,
                          const uint32_t *hashtab, const uint32_t *chain,
                          uint32_t hmask, uint32_t cmask,
                          int *token_out,
                          uint32_t *dist_out, uint32_t *count_out)
{
    uint32_t best_len = 0;
    uint32_t best_dist = 0;
    int best_token = 0;
    int elen;
    int slot;
    int slot_best = 0;
    int best_slot = -1;   /* [UHA_REFINED] index du slot récent gagnant (pour bucket 0x439794) */
    /* [GATED UHA_RECPRIO, défaut-OFF = comportement longueur inchangé] Le finder
     * legacy 0x4136a0 est PRIORITÉ-RÉCENCE : un match sur un slot recent[] (TOK2/
     * TOK3) est retenu MEME SI une distance explicite (chaîne TOK1) est plus longue
     * (cas 1364 : legacy émet TOK2 d256 c3 court, le clone longueur choisit TOK1
     * d1279 c5). Quand un slot récent a matché, on interdit à TOK1 (RLE et chaîne)
     * d'écraser le gagnant. Sans env : strict `elen > best_len` (comportement actuel). */
    static int s_recprio = -1;
    if (s_recprio < 0) s_recprio = ((const char *)0) ? 1 : 0;
    alz_adaptive_min_length_enabled();  /* lazy-init s_adaptive */
    /* [GATED UHA_LEADLIT2, défaut-OFF, §14.081] Règle de DÉMARRAGE legacy : les
     * DEUX premiers octets sont des LITTÉRAUX obligatoires (aucun jeton match, y
     * compris RLE/TOK1 d1, avant pos≥2). Le legacy records.bin = LIT(0) LIT(1)
     * TOK1@d1(2) ; le clone émettait TOK1@d1(1) → divergence dès le token 1.
     * MINMATCHPOS ne couvre que le finder général, pas ce chemin RLE. Défaut‑OFF
     * = comportement strictement inchangé (prod 13809). */
    {
        static int s_leadlit = -1;
        if (s_leadlit < 0) s_leadlit = ((const char *)0) ? 1 : 0;
        if (s_leadlit && pos < 2u)
            return 0;
    }
    uint32_t dist, n;

    /* NOTE (RE c1, revert) : le simple seuil distance (alz_explicit_distance_min_length)
     * sans arbitre min-cout fait REGRESSER image.raw (9615 vs 6986) : notre
     * choix "plus long" avale des matchs medians. L'aide reste en place ;
     * le vrai correctif est la comparaison de cout match-vs-litteral. */
    (void)alz_explicit_distance_min_length;

    /* [RE c2] route hybride : arbitre min-cout si active (UHA_COST=1). */
    if (alz_legacy_matchfinder_enabled())
        return alz_find_match_legacy(d, plain, usize, pos, min_len, tok2_min,
                                     hashtab, chain, hmask, cmask,
                                     token_out, dist_out, count_out);

    if (alz_cost_arbitration_enabled())
        return alz_find_match_cost(d, plain, usize, pos, hashtab, chain,
                                   hmask, cmask, token_out, dist_out, count_out);

    /* [§13.79] Selecteur recency-first (UHA_BUDGETPARSE) : préférence des
     * classes récentes courtes avant la distance explicite. */
    if (alz_budget_parse_enabled())
        return alz_find_match_budget(d, plain, usize, pos, hashtab, chain,
                                     hmask, cmask, token_out, dist_out, count_out);

    /* [P1.2-fidèle] arbitre argmin 5 classes (UHA_ARGMINPARSE). */
    if (alz_minimum_cost_parse_enabled())
        return alz_find_match_argmin(d, plain, usize, pos, hashtab, chain,
                                     hmask, cmask, token_out, dist_out, count_out);

    /* [a5-e] arbitre de parse par COÛT-RÉEL alz_measure_match_and_literal_bits (UHA_TRUEARGMIN). */
    if (alz_true_cost_argmin_enabled())
        return alz_find_match_truecost(d, plain, usize, pos, hashtab, chain,
                                       hmask, cmask, token_out, dist_out, count_out);

    /* t15d — fidelite stricte UHARC : recent_distance[] init a 0 (slots
     * jamais ecrits par une rotation). Un slot non nul est donc LA preuve
     * qu'il a ete écrit par la rotation symetrique enc/dec — le verrou
     * r0_live (t14f) devient inutile : TOK2 (slot 0) et TOK3 (slots 1..11)
     * sont candidats des que slot > 0. Le legacy vit de ces tokens (vrai
     * code.c__m1 : 1520 TOK2 / 280 TOK1) — chaque match recent evite
     * l'arbre de distance explicite.
     * Seuil min_len applique UNIQUEMENT aux candidats TOK1 (distance
     * explicite = chere) ; les slots recents restent candidats des 2 o.
     * Balayage empirique : le vrai biased.bin est ~100 % litteral (le
     * legacy n'emet quasi pas de TOK1) tandis que le vrai records.bin vit
     * de TOK2 courts (37 889) — un seuil global ecraserait l'un ou l'autre. */
    /* [finder-port GATED UHA_T3MIN=<n>, défaut-OFF] Le legacy exige un seuil de
     * longueur MINIMUM plus haut pour TOK3 (slots 1..11, distance via arbre de
     * slots courts) que pour TOK2 (slot 0, sans arbre). Le finder défaut appliquait
     * le MÊME `tok2_min` aux deux → sur-émettait de courts TOK3 (ex. d511 c3 @4004)
     * que le legacy LITTÉRALISE ; ces courts voleurs DÉCALENT le départ des vrais
     * runs (±1) et sont la source dominante des FP/FN appariés. §13.476. */
    static int s_t3min = -1;
    if (s_t3min < 0)
        s_t3min = ((const char *)0) ? atoi(((const char *)0)) : -1;
    for (slot = 0; slot < ALZ_MAX_RECENT; slot++) {
        uint32_t r = d->st.recent_distance[slot];
        int tok = (slot == 0) ? 2 : 3;
        if (r == 0 || r > d->mode.dict_mask)
            continue;
        n = alz_plain_match_len(d, plain, usize, pos, r);
        elen = alz_best_encodable_len(d, tok, r, n);
        {
            int eff_t2 = tok2_min;
            if (s_adaptive) {
                int half = (int)usize / 2;
                eff_t2 = 2 + (int)((tok2_min - 2) * (int)pos / (half > 0 ? half : 1));
                if (eff_t2 > tok2_min) eff_t2 = tok2_min;
                if (eff_t2 < 2) eff_t2 = 2;
            }
            if (tok == 3 && s_t3min > eff_t2)
                eff_t2 = s_t3min;   /* TOK3 : seuil dédié (>= TOK2) */
            if (elen >= eff_t2 && elen > (int)best_len) {
                best_len = (uint32_t)elen;
                best_dist = r;
                best_token = tok;
                slot_best = 1;
                best_slot = slot;
            }
        }
    }

    /* candidat dist=1 en TOK1 (evalue apres les slots : a egalite de
     * longueur, le slot reste gagne car evalue en premier et le remplacement
     * est strict) */
    /* [GATED UHA_T1MIN, défaut-OFF = comportement plat inchangé] Plancher TOK1
     * GRADUÉ par DISTANCE (`alz_explicit_distance_min_length` 3/4/5), substitué au seuil plat
     * `min_len` des candidats TOK1 (dist=1 et chaîne). Reproduit la loi de seuil
     * par ordre legacy (0x4397d4) : proposer selon la distance, laisser le décideur
     * gov trancher le coût. Non-émissif sans env ; jugé sur taille. */
    static int s_t1min = -1;
    if (s_t1min < 0) s_t1min = ((const char *)0) ? 1 : 0;
    {
        int eff_ml = min_len;
        if (s_adaptive) {
            int half = (int)usize / 2;
            eff_ml = 2 + (int)((min_len - 2) * (int)pos / (half > 0 ? half : 1));
            if (eff_ml > min_len) eff_ml = min_len;
            if (eff_ml < 2) eff_ml = 2;
        }
        dist = 1;
        n = alz_plain_match_len(d, plain, usize, pos, dist);
        elen = alz_best_encodable_len(d, 1, dist, n);
        /* [RE-DBG RLE-default GATED UHA_RLEDEFAULT=<seuil>, DEFAUT-OFF] : quantifie
         * le poids du fork RLE dans le +47 en laissant passer un run dist=1 >= seuil
         * MALGRE un min_len eleve (la config gagnante du sweep a min_len=20 > run=14).
         * N'affecte RIEN sans env. */
        {
            static int s_rld = -1;
            if (s_rld < 0) { const char *e = ((const char *)0); s_rld = e ? atoi(e) : 0; }
            if (s_rld > 0 && elen >= s_rld && elen > (int)best_len)
                eff_ml = elen;   /* abaisse le seuil pour ce run RLE uniquement */
        }
        if (s_t1min)
            eff_ml = alz_explicit_distance_min_length(dist);   /* plancher gradué (dist=1 -> 3) */
        if (elen >= eff_ml && elen > (int)best_len
            && !(s_recprio && slot_best)) {
            best_len = (uint32_t)elen;
            best_dist = dist;
            best_token = 1;
        }
    }

    /* Matcher fort (t14b) : chaines de hachage 3 octets, matches longues. */
    {
        int eff_ml2 = min_len;
        if (s_adaptive) {
            int half = (int)usize / 2;
            eff_ml2 = 2 + (int)((min_len - 2) * (int)pos / (half > 0 ? half : 1));
            if (eff_ml2 > min_len) eff_ml2 = min_len;
            if (eff_ml2 < 2) eff_ml2 = 2;
        }
        n = alz_chain_find_longest(d, plain, usize, pos, hashtab, chain, hmask, cmask,
                           &dist);
        /* [GATED UHA_T1FIRSTD, défaut-OFF] ANCRER la chaîne à la PLUS PETITE distance
         * qualifiée (n>=eff_ml2) plutôt qu'au max-longueur : miroir de la descente
         * 0x4137a0. @4608 le clone max-long prend d518 c6 là où legacy ancre d5 c5. */
        {
            static int s_t1firstd = -1;
            if (s_t1firstd < 0)
                s_t1firstd = (((const char *)0) != NULL) ? 1 : 0;
            if (s_t1firstd) {
                uint32_t fd = 0;
                uint32_t fn = alz_chain_find_first_qualifying(d, plain, usize, pos, hashtab, chain,
                                              hmask, cmask, (uint32_t)eff_ml2, &fd);
                if (fn >= 2 && fd != 0u) {
                    n = fn;
                    dist = fd;
                }
            }
        }
        /* [GATED UHA_SHRWALK, défaut-OFF] SURFACER le candidat chaîne par la VRAIE
         * descente 0x4137a0 (buckets par longueur write-if-empty + shr-walk), qui
         * élit une (len,dist) ni max-long ni min-dist. @4608 : bucket[6]=518,
         * bucket[5]=5 -> descente aboutit à len5 dist5 = `d5 c5` legacy (vs le
         * max-long d518 c6 d'`alz_chain_find_longest`). La finalisation chaîne<->récent
         * (gap/AlzSeuil) reste dévolue à UHA_REFINED. Inerte sans env. */
        {
            static int s_shrwalk = -1;
            if (s_shrwalk < 0)
                s_shrwalk = alz_promoted_feature_enabled("UHA_SHRWALK");
            if (s_shrwalk) {
                uint32_t sw_len = 0, sw_dist = 0;
                alz_chain_find_with_distance_refinement(d, plain, usize, pos, hashtab, chain, hmask, cmask,
                                  &sw_len, &sw_dist);
                if (sw_len >= 2u && sw_dist != 0u) {
                    n = sw_len;
                    dist = sw_dist;
                }
            }
        }
        if (n >= 2 && dist != best_dist) {
            elen = alz_best_encodable_len(d, 1, dist, n);
            /* [GATED UHA_T1CHAIN, défaut-OFF] plancher TOK1 gradué par DISTANCE
             * appliqué UNIQUEMENT au candidat CHAÎNE (dist>=2), JAMAIS au dist=1
             * (RLE). Différence avec UHA_T1MIN : T1MIN gradue aussi le run d1 ->
             * émet d1 partout (FP massif) ; ici on aligne les courts TOK1 positionnels
             * (ex. d18 c3 @71, bucket d15-63 -> min 3, §13.407) SANS toucher le RLE
             * (laissé à sa porte dédiée UHA_D1LASTRESORT). Non émissif sans env. */
            {
                static int s_t1chain = -1;
                if (s_t1chain < 0)
                    s_t1chain = (((const char *)0) != NULL) ? 1 : 0;
                if (s_t1min || s_t1chain)
                    eff_ml2 = alz_explicit_distance_min_length(dist);   /* plancher TOK1 gradué (distance) */
            }
            /* [finder-port GATED UHA_AGECHAIN=<row>, défaut-OFF] veto d'ÂGE sur le
             * SEUL candidat-chaîne TOK1, placé ICI (après la marche alz_chain_find_longest)
             * et non dans la marche : le legacy born APRÈS coup (0x4137a0 finalize
             * la tête de niveau, 0x413530 accepte), contrairement à UHA_AGEBOUND
             * §13.472 qui break-ait la marche plate (fd effondré 1364->71). Sens
             * fidèle (41389a jb) : rejeter la chaîne si sa distance >=
             * AlzChainAgeBound[bucket(best_len)][bucket(elen)] ; on garde alors le
             * match RÉCENT (slot) déjà gagnant. Cas 1364 : best_len=3->row 2,
             * elen=5->group 2, thr=AlzChainAgeBound[2][2]=1024, dist=1279>=1024
             * => chaîne rejetée, TOK2 len3 gardé (miroir legacy). */
            {
                static int s_agechain = -1;
                if (s_agechain < 0)
                    s_agechain = ((const char *)0) ? atoi(((const char *)0)) : -1;
                if (s_agechain >= 0 && slot_best) {
                    uint32_t prow = AlzOrderGroup[(best_len < 16u) ? best_len : 15u];
                    uint32_t pgro = AlzOrderGroup[((uint32_t)elen < 16u) ? (uint32_t)elen : 15u];
                    uint32_t thr  = AlzChainAgeBound[prow & 3u][pgro & 3u];
                    /* adv = s_agechain : ne véto-que si la chaîne n'apporte pas
                     * un gain de longueur net (elen-best_len <= adv). Le legacy
                     * garde une chaîne éloignée quand elle est nettement plus
                     * longue ; adv borne ce « nettement ». */
                    if (dist >= thr &&
                        (int)elen - (int)best_len <= s_agechain)
                        elen = 0;   /* rejet : la condition elen>best_len échoue */
                }
            }
            /* [finder-port GATED UHA_RECCHAIN=<marge>, défaut-OFF] PRIORITÉ-RÉCENCE
             * bornée par MARGE de longueur : le legacy ne laisse PAS une distance
             * EXPLICITE (chaîne TOK1, chère) écraser un match RÉCENT (TOK2/TOK3,
             * bon marché) sauf si elle est NETTEMENT plus longue (gain > marge).
             * 1364 : chaîne c5 vs récent c3 (gain2) → garder récent. 1708 : chaîne
             * d511 c10 vs récent d256 c7 (gain3) → garder récent (LEG émet TOK2 c7).
             * UHA_RECPRIO (§13.467, marge 0 = interdit en bloc) échouait car il
             * tuait AUSSI les cas où le legacy choisit bel et bien la chaîne. Ici la
             * marge préserve ces derniers. Indépendant de la table d'âge (mapping
             * longueur→niveau non résolu). */
            {
                static int s_recchain = -1;
                if (s_recchain < 0)
                    s_recchain = ((const char *)0) ? atoi(((const char *)0)) : -1;
                if (s_recchain >= 0 && slot_best &&
                    (int)elen - (int)best_len <= s_recchain)
                    elen = 0;   /* rejet : la chaîne ne bat pas le récent (gain<=marge) */
            }
            /* [GATED UHA_CANDCOST, defaut-OFF] Voie FIDELE du duel chaine<->slot-recent :
             * le legacy arbitre au COUT (0x413ea0), pas a la longueur. Une distance
             * explicite TOK1 (chaine, chere) n'ecrase un match RECENT TOK2/TOK3 (bon
             * marche) que si son cout modele est STRICTEMENT plus bas. Reproduit @1364
             * (garde TOK2 d256 c3 vs TOK1 d255 c5) SANS marge fixe (contrairement a
             * UHA_RECCHAIN). Sans env : test de longueur seul (comportement actuel). */
            {
                static int s_candcost = -1;
                if (s_candcost < 0)
                    s_candcost = (((const char *)0) != NULL) ? 1 : 0;
                if (s_candcost && slot_best && elen >= eff_ml2) {
                    uint32_t cur_c = alz_match_model_cost(d, best_token, best_dist, best_len);
                    uint32_t ch_c  = alz_match_model_cost(d, 1, dist, (uint32_t)elen);
                    if (!(ch_c < cur_c))
                        elen = 0;   /* chaine >= recent en cout : garder le recent */
                }
            }
            /* [GATED UHA_CANDTRUE, defaut-OFF] Voie FIDELE par BITS REELS (alz_measure_match_and_literal_bits,
             * émisson prouvée bit-exact) : le vrai loi legacy (0x413ea0) est un ARGMIN de
             * COUT, pas une marge fixe (RECCHAIN = proxy falsifié @3297). Le vainqueur de
             * longueur est un SLOT recent (slot_best) ; on n'admets la chaine TOK1 que si
             * ses VRAIS bits d'émission sont STRICTEMENT plus bas que ceux du récent
             * (sinon on garde le récent). N'applique AUCUN veto lit-vs-match (la porte
             * 0x413530 + le décideur 0x412c30 restent seuls juges lit/match). */
            {
                static int s_candtrue = -1;
                if (s_candtrue < 0)
                    s_candtrue = (((const char *)0) != NULL) ? 1 : 0;
                if (s_candtrue && slot_best && elen >= eff_ml2) {
                    uint64_t rc_mb = 0, rc_lb = 0, ch_mb = 0, ch_lb = 0;
                    alz_measure_match_and_literal_bits(d, plain, usize, pos, best_token, best_dist,
                                  best_len, &rc_mb, &rc_lb);
                    alz_measure_match_and_literal_bits(d, plain, usize, pos, 1, dist,
                                  (uint32_t)elen, &ch_mb, &ch_lb);
                    if (!(ch_mb < rc_mb))
                        elen = 0;   /* chaine non strictement moins chère en bits : garder récent */
                }
            }
            /* [GATED UHA_CANDMIX=<marge>, defaut-OFF] UNION : la chaine TOK1 est
             * admise contre un slot recent si elle est NETTEMENT plus longue
             * (gain > marge) OU si ses VRAIS bits d'émission sont STRICTEMENT plus
             * bas (alz_measure_match_and_literal_bits). Corrige le faux-positif RECCHAIN @3297 (legacy
             * gardait la chaine d1794c10 malgre gain 3 <= marge 4) sans retirer les
             * gardes-a-recents corrects. Sans env = inertie stricte. */
            int mix_reject = 0;
            {
                static int s_candmix = -2;
                if (s_candmix == -2) {
                    const char *e = ((const char *)0);
                    s_candmix = e ? atoi(e) : -1;
                }
                if (s_candmix >= 0 && slot_best && elen >= eff_ml2) {
                    uint64_t rc_mb = 0, rc_lb = 0, ch_mb = 0, ch_lb = 0;
                    int gain = (int)elen - (int)best_len;
                    alz_measure_match_and_literal_bits(d, plain, usize, pos, best_token, best_dist,
                                  best_len, &rc_mb, &rc_lb);
                    alz_measure_match_and_literal_bits(d, plain, usize, pos, 1, dist,
                                  (uint32_t)elen, &ch_mb, &ch_lb);
                    if (!(gain > s_candmix || ch_mb < rc_mb))
                        mix_reject = 1;   /* ni nettement plus longue, ni moins chère : garder récent */
                }
            }
            /* [GATED UHA_REFINED, défaut-OFF] PORTE DE RAFFINAGE FIDÈLE 0x4137a0
             * (INC4 SOLVED, cf alz_find_match_legacy l.2607) substituée à la marge
             * plate RECCHAIN : si la chaîne (elen) <= récent (best_len) -> garder
             * récent ; sinon gap=elen-best_len ; gap>=6 -> adopter hash ; sinon
             * bucket=AlzOrderBucket[slot] et adopter hash ssi dist<AlzRefineThr[gap*4+bucket].
             * Reproduit @1364 (garde TOK2 d256 c3 slot0 contre TOK1 d255 c5 : gap2,
             * bucket=0 -> thr=0x10, dist255>=0x10 -> garder récent) et laisse passer
             * les vraies chaînes. Sans env : inertie stricte (comportement actuel). */
            int refined_reject = 0;
            {
                static const uint8_t ROrdBucket[12] =
                    { 0, 1, 1, 2, 2, 2, 3, 3, 3, 3, 3, 3 };
                static const uint32_t RRefineThr[24] = {
                    /* gap0 */ 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
                    /* gap1 */ 0x00000004u, 0x00000008u, 0x00000080u, 0x00000400u,
                    /* gap2 */ 0x00000010u, 0x00000040u, 0x00000400u, 0x00002000u,
                    /* gap3 */ 0x00000040u, 0x00000100u, 0x00002000u, 0xffffffffu,
                    /* gap4 */ 0x00000100u, 0x00000800u, 0xffffffffu, 0xffffffffu,
                    /* gap5 */ 0x00000800u, 0xffffffffu, 0xffffffffu, 0xffffffffu
                };
                static int s_refined = -1;
                if (s_refined < 0)
                    s_refined = alz_promoted_feature_enabled("UHA_REFINED");
                if (s_refined && slot_best && elen >= eff_ml2) {
                    uint32_t gap = (uint32_t)elen - best_len;
                    if ((uint32_t)elen <= best_len) {
                        refined_reject = 1;                 /* chaîne pas plus longue */
                    } else if (gap >= 6u) {
                        /* adopter hash (laisser acceptance) */
                    } else {
                        int bucket = ROrdBucket[(best_slot >= 0 && best_slot < 12)
                                                ? best_slot : 11];
                        uint32_t thr = RRefineThr[gap * 4u + (uint32_t)bucket];
                        if (!(dist < thr))
                            refined_reject = 1;             /* 0x4138a3 garder récent */
                    }
                }
            }
            if (elen >= eff_ml2 && elen > (int)best_len
                && !(s_recprio && slot_best) && !mix_reject && !refined_reject) {
                best_len = (uint32_t)elen;
                best_dist = dist;
                best_token = 1;
            }
        }
    }

    /* [GATED UHA_D1LASTRESORT, défaut-OFF = comportement plat inchangé] Le legacy
     * n'émet un run dist=1 (RLE) qu'en DERNIER RECOURS : preuve par mesure —
     * image.raw contient ~cent runs longues (len 8..14) mais la token-trace legacy
     * ne compte qu'UNE seule émission d1, @pos 57 (len 14, ligne 0 : aucun match
     * vertical/diagonal d256 encore disponible). Ailleurs les runs sont couvertes
     * par les diagonales (d>=2) déjà trouvées par slots/chaînes. Admettre d1
     * PARTOUT (RLEDEFAULT/RLEDETECT) sur-émet ; l'admettre SEULEMENT quand AUCUNE
     * candidate récence/chaîne n'a été retenue (best_token==0) reproduit la loi
     * « dernier recours ». Longueur naturelle (min 3, §13.79). Non émissif sans env. */
    {
        static int s_d1lr = -1;
        if (s_d1lr < 0) {
            const char *e = ((const char *)0);
            s_d1lr = e ? atoi(e) : 0;   /* seuil de longueur mini de la run ; 0 = OFF */
            if (s_d1lr < 0) s_d1lr = 0;
        }
        if (s_d1lr && best_token == 0 && pos >= 1u && pos < usize &&
            plain[pos] == plain[pos - 1u]) {
            uint32_t n1 = alz_plain_match_len(d, plain, usize, pos, 1u);
            int e1 = alz_best_encodable_len(d, 1, 1u, n1);
            if (e1 >= s_d1lr) {
                best_token = 1;
                best_dist = 1u;
                best_len = (uint32_t)e1;
            }
        }
    }

    /* [GATED UHA_COSTCLASS, defaut-OFF = comportement plat inchange] selection de
     * CLASSE par COUT (argmin-de-classe 0x413ea0, SANS veto litteral) : le finder
     * par defaut choisit le match le plus LONG ; or le legacy arbitre les classes au
     * modele. Cas 1364 : recent d256 court (TOK2 c3, peu cher) vs chaine explicite
     * d1279 (TOK1 c5, cher) -> legacy emet TOK2 c3, clone (longueur) choisit TOK1 c5
     * puis le gov le litteralise = sous-match. On re-scanne les slots RECENTS, on
     * retient le MOINS CHER, et on ne l'impose au gagnant courant QUE s'il est
     * strictement moins cher au modele. Le lit-vs-match RESTE tranche par le gov
     * decide (pas de veto litteral -> RLE@57 et autres PRESERVES). Non emissif sans
     * env ; ne s'execute pas quand un autre arbitre a deja returne en amont. */
    {
        static int s_costclass = -1;
        if (s_costclass < 0)
            s_costclass = ((const char *)0) ? 1 : 0;
        if (s_costclass) {
            int rslot;
            uint32_t rcost = ~(uint32_t)0;
            int rtok = 0;
            uint32_t rdist = 0, rlen = 0;
            for (rslot = 0; rslot < ALZ_MAX_RECENT; rslot++) {
                uint32_t r = d->st.recent_distance[rslot];
                int tok = (rslot == 0) ? 2 : 3;
                int cmin = (rslot == 0) ? 2 : 4;
                int e;
                uint32_t c, nn;
                if (r == 0 || r > d->mode.dict_mask)
                    continue;
                nn = alz_plain_match_len(d, plain, usize, pos, r);
                e = alz_best_encodable_len(d, tok, r, nn);
                if (e < cmin)
                    continue;
                c = alz_match_model_cost(d, tok, r, (uint32_t)e);
                if (c != ~(uint32_t)0 && c < rcost) {
                    rcost = c; rtok = tok; rdist = r; rlen = (uint32_t)e;
                }
            }
            if (rtok != 0 && (best_token != rtok || best_dist != rdist)) {
                uint32_t bcost = alz_match_model_cost(d, best_token, best_dist,
                                                      best_len);
                if (rcost < bcost) {
                    best_token = rtok;
                    best_dist = rdist;
                    best_len = rlen;
                }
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

/* [A3, GATED UHA_A3_T1MIN4, défaut-OFF] Loi mesurée sur le BINAIRE legacy
 * (work/a3_law_shortmatch*.py, OUT/A3_law_shortmatch*.tsv) : un match de
 * CHAÎNE (TOK1, distance explicite hors RLE) n'est émis qu'à partir de 4
 * octets dès que la distance dépasse la plage des distances courtes (≤ 36 :
 * les seuls TOK1 c=3 du corpus legacy sont à d ≤ 36, et sur données
 * aléatoires il n'émet JAMAIS c=3 à d ≥ 100, alors qu'il émet c=4 — 18/18).
 * Le clone, lui, accepte un c=3 de chaîne à d≈140 sur random.bin (5 matches
 * parasites) : la distance de la coïncidence 3-gramme y vaut ~140 par
 * construction (2^24/n), ce que le legacy ne prend jamais. Refuser ce cas
 * côté finder reproduit la décision legacy sans toucher aux classes de
 * récence (TOK2/TOK3, qui portent légitimement des c=2). */
int alz_find_match(alz_dec *d, const uint8_t *plain, uint32_t usize,
                          uint32_t pos, int min_len, int tok2_min,
                          const uint32_t *hashtab, const uint32_t *chain,
                          uint32_t hmask, uint32_t cmask,
                          int *token_out,
                          uint32_t *dist_out, uint32_t *count_out)
{
    static int s_t1min4 = -1;
    int r;

    if (s_t1min4 < 0) s_t1min4 = ((const char *)0) ? 1 : 0;
    r = alz_find_match_greedy(d, plain, usize, pos, min_len, tok2_min,
                             hashtab, chain, hmask, cmask,
                             token_out, dist_out, count_out);
    if (r && s_t1min4 && *token_out == 1 && *count_out == 3 && *dist_out > 36u) {
        /* Le candidat de CHAÎNE est refusé comme le fait le legacy ; on ne
         * littéralise pas pour autant : on rejoue le finder en exigeant 4
         * octets pour la distance explicite, ce qui laisse les classes de
         * récence (TOK2/TOK3, légitimement courtes) gagner si elles matchent.
         * Sans ce repli, records.bin perd ses TOK2 c=3 (mesuré : 47 684 →
         * 61 045 positions divergentes). */
        g_lvlwalk_adopt = 0;
        if (min_len < 4)
            min_len = 4;
        return alz_find_match_greedy(d, plain, usize, pos, min_len, tok2_min,
                                    hashtab, chain, hmask, cmask,
                                    token_out, dist_out, count_out);
    }
    return r;
}

