/* PPM byte classification and minimum-cost block class selection. */
#include "ppm_legacy_cost.h"

/* ---------------------------------------------------------------------------
 * COUTURE OF SELECTION (path consommatrice, independante of the generateur #2).
 * Reprend there law validated 10/10 (PPM_CLASS_LAW) : cls_bloc = argmin sure
 * {seed = 0x43b2c2[cls_courant]}  {1,2,3,4} of the cost legacy ; bc = archive[40]>>7 ;
 * " 0 call if pos < threshold(=pos+window) " (hello/code.c : keeps by l'appelant).
 * L'oracle of cost is injecte via `cost_fn` : the main y branchera `ppm_legacy_cost`
 * as soon as there generation `(ctx,err,override)` (#2, MISSION_M45) is validated > 90 %.
 * --------------------------------------------------------------------------- */

/* ---------------------------------------------------------------------------
 * bc by there partition `restant = usize  Has  B  C  S`.
 *  RETRACTE (M124, 20261022) : `bc=(restant==0)` N'is NOT there law. The bancs
 * M122 montrent bc=1 with restant up to 15 799 ; there validation " 4/4 " sure some
 * files reels was has COINCIDENCE. There partition is necessary but no
 * suffisante (il manque the detecteur of langue `0x404510`). preserved only
 * as accesseur of test (injection UHA_PPM_*), never as predicat of prod.
 * --------------------------------------------------------------------------- */
uint32_t ppm_bc_from_restant(uint32_t usize)
{
    long A = 0, B = 0, C = 0, S = 0, restant;
    restant = (long)usize - A - B - C - S;
    return (restant == 0) ? 1u : 0u;
}

/* ---------------------------------------------------------------------------
 * [M122] Partition of the frame legacy `0x4047c7..0x404833` computed SINCE THE bytes.
 * Law etablie and validated 4/4 sure the values legacy (`OUT/m70_restant_*.log`) AND
 * recoupee by has grandeur internal independante of legacy - the `ratio`
 * `(S<<6)/restant` compares en `0x404871` : code.c 107 and hello.txt 1696, values
 * reproduites exactement by this computation (`OUT/m63_bc_*.log`).
 *   Has = #(byte == 0x20)  espaces
 *   B = #(byte == 0x0a)  sauts of line
 *   C = 0                 (never observe no zero : 11 inputs corpus + 35 fabriquees)
 *   S = Sigma frequency some 26 lettres Has-Z / has-z (casse repliee) = table T1[0..25]
 *   restant = usize  Has  B  C  S ;   bc = (restant == 0)
 * LIMIT ASSUMEE : there partition n'is NOT there law `bc` (retractee M124) ; the predicat
 * " texte " of the detecteur `0x404510` n'is not transcrit here, and the legacy engine emits `bc=1`
 * for the BINARY same when restant>0. measured sure the corpus : 5/11 `bc` exact
 * only. Not not promouvoir out experimentation.
 * ------------------------------------------------------------------------- */
uint32_t ppm_bc_from_bytes(const uint8_t *d, uint32_t usize)
{
    uint32_t i, A = 0, B = 0, S = 0;
    long restant;
    if (!d)
        return 0;
    for (i = 0; i < usize; i++) {
        uint8_t b = d[i];
        if (b == 0x20)
            A++;
        if (b == 0x0a)
            B++;
        if ((b >= 'A' && b <= 'Z') || (b >= 'a' && b <= 'z'))
            S++;
    }
    restant = (long)usize - (long)A - (long)B - (long)S;   /* C = 0 */
    return (restant == 0) ? 1u : 0u;
}

/* ===========================================================================
 * [GATED UHA_PPM_BCLAW, defautOFF, M159] Predicat `bc` = transcription of `0x404510`.
 *
 * Etabli by there measures :
 *  - M156 : `bc=1` is the DEFAULT, `bc=0` l'exception of has detection positive.
 *  - M157 : `bc = 0` ssi `0x404510` modifie the field class (bits 2431) of the `mode` (11/11).
 *  - M158 : predicat LOCAL measured 7/7 au site `0x4048c2` : `bc=0` ssi candidate != mode entrant.
 *
 * Corps transcrit (full.asm `0x40475c..0x404c34`) :
 *   histogramme sure min(n, 0x10000) (`0x40478f`), but `restant` sure n ENTIER (`0x404778`).
 *   `Has=h[0x20] B=h[0x0a] C=h[0x0d] S=Sigma[Has-Z]+Sigma[has-z]` ; `restant = nABCS` ;
 *   `ratio=(S<<6)/restant` (0 if restant==0) ; `ratio2=(sp2sp<<6)/(nA)` ;
 *   `textcount=#{c : BCLASS1[c]!=0}` (table `0x436d74`).
 *   DECISION = " engagement " (=> bc=0) ssi has soustraction of class has eu lieu AND all the
 *   tests passent : soustraction if `ratio>=40` (echelle 400/200/40) now `ratio2>=16` with Has!=0 ;
 *   rejet if `aa>a_na`, voyelle doublee (`ee/ii/oo/uu`), `2*esi <= edi` (`edi=#'e'`,
 *   `esi=#'e'` whose `BCLASS2[prev]>=1`, table `0x436e74`), now `rare(j,q,z,J,Q,Z) > (T+has+e+t+Has+E)>>2`.
 *
 * RESERVE measured : ~~`mixed.bin` (legacy bc=1) n'execute not the detecteur - reading short of
 * son stream has `0x4047bf`~~ -> **REFUTE M160** (run 5 : `eax == ebp` 3/3, reading FULL). There
 * true porte is l'arret of the scan has `32*textcount > n` (cf. there loop).
 * ========================================================================= */
static const uint8_t BCLASS1[256] = {
      0,   1,   1,   1,   1,   1,   1,   1,   0,   0,   0,   1,   1,   0,   1,   1,
      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   0,   1,   1,   1,   1,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      1,   0,   1,   1,   0,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,
      1,   1,   1,   1,   0,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,
      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,
      0,   0,   1,   0,   1,   1,   1,   1,   1,   1,   0,   1,   1,   1,   1,   1,
      1,   1,   1,   1,   0,   1,   1,   1,   1,   1,   1,   1,   1,   0,   1,   1,
      1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   0,   0,   1,   1,   0,
      1,   0,   1,   1,   0,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,
      1,   1,   1,   1,   1,   1,   0,   1,   1,   1,   1,   1,   0,   1,   0,   1
};
static const uint8_t BCLASS2[256] = {
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   2,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      2,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   2,   0,
      2,   2,   2,   2,   2,   2,   2,   2,   2,   2,   0,   0,   0,   0,   0,   0,
      0,   0,   2,   0,   2,   2,   0,   2,   2,   2,   0,   0,   2,   2,   2,   0,
      0,   0,   2,   2,   2,   0,   2,   2,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   1,   0,   1,   1,   0,   1,   1,   1,   0,   0,   1,   1,   1,   0,
      0,   0,   1,   1,   1,   0,   1,   1,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0
};

/* `bc` predit by there transcription (0 = detection positive, 1 = default). */
uint32_t ppm_bc_law(const uint8_t *d, uint32_t usize)
{
    uint32_t h[256];
    uint32_t i, n = usize, scan, prev = 0;
    uint32_t A, B, Cr, S = 0, textcount = 0, edi = 0, esi = 0, sp2sp = 0;
    uint32_t a_eq = 0, a_ne = 0, i_eq = 0, i_ne = 0, e_eq = 0, e_ne = 0;
    uint32_t o_eq = 0, o_ne = 0, u_eq = 0, u_ne = 0;
    uint32_t rare, commun, ratio, ratio2, restant, sub;
    if (!d)
        return 1u;
    for (i = 0; i < 256u; i++)
        h[i] = 0;
    scan = n;                                      /* scan entire buffer (legacy reads 64KB chunks until n) */
    for (i = 0; i < scan; i++) {
        uint32_t c = d[i];
        h[c]++;
        if (BCLASS1[c]) {
            textcount++;
            /* [M160] PORTE measured (run 5, 0x404993) : `ecx = textcount<<5` ; `cmp ecx,ebx(n)`
             * `jbe` otherwise output of the scan. The scan avorte some `32*textcount > n` ; `[esp+0x734]`
             * (remainder) n'is then never decremente -> `0x4047c7 jne 0x4048c2` = commit without
             * echelle = `bc` 1. C'is there porte which manquait : `mixed.bin` counts 1 094 bytes
             * of class no zero for n = 35 003 (1 094 > 1 093,84) -> bc=1 ; `hello.txt` en
             * counts 0 -> echelle -> bc=0. rule of CONTENU, not state of stream. */
            if (32u * textcount > n)
                return 1u;
        }
        if (c == 0x65u) {                          /* 'e' : single voyelle which alimente esi/edi */
            edi++;
            if (BCLASS2[prev] >= 1u)
                esi++;
            if (prev == 0x65u) e_eq++; else e_ne++;
        } else if (c == 0x61u) { if (prev == 0x61u) a_eq++; else a_ne++; }
        else if (c == 0x69u) { if (prev == 0x69u) i_eq++; else i_ne++; }
        else if (c == 0x6fu) { if (prev == 0x6fu) o_eq++; else o_ne++; }
        else if (c == 0x75u) { if (prev == 0x75u) u_eq++; else u_ne++; }
        if (i != 0u && c == 0x20u && prev == 0x20u)
            sp2sp++;
        prev = c;
    }
    A = h[0x20]; B = h[0x0a]; Cr = h[0x0d];
    for (i = 'A'; i <= 'Z'; i++) S += h[i];
    for (i = 'a'; i <= 'z'; i++) S += h[i];
    restant = n - A - B - Cr - S;                  /* n ENTIER less counters bounds */
    ratio = restant ? ((S << 6) / restant) : 0u;
    ratio2 = (n - A) ? ((sp2sp << 6) / (n - A)) : 0u;
    if (ratio <= 300u && !((n >> 6) > textcount))
        return 1u;                                 /* 0x404ad3 -> 0x4048c2 : commit unchanged */
    if (ratio >= 400u)
        sub = 4u;
    else if (ratio >= 200u)
        sub = 3u;
    else if (ratio >= 40u)
        sub = 2u;
    else if (ratio2 >= 16u)
        sub = A ? 1u : 0u;
    else
        sub = 0u;                                  /* no soustraction -> bc remainder 1 */
    if (sub == 0u)
        return 1u;
    if (a_eq > a_ne)
        return 1u;
    if (e_eq > e_ne || i_eq > i_ne || o_eq > o_ne || u_eq > u_ne)
        return 1u;
    if (!(2u * esi > edi))
        return 1u;
    rare = h['j'] + h['q'] + h['z'] + h['J'] + h['Q'] + h['Z'];
    commun = h['T'] + h['a'] + h['e'] + h['t'] + h['A'] + h['E'];
    if (rare > (commun >> 2))
        return 1u;
    return 0u;                                     /* engagement : bc = 0 */
}

/* table seed some candidates 0x43b2c2 (extracted UHARC.EXE, DISK : cf DUAL M45) */
static const uint8_t PPM_SEED[16] = {
    0, 1, 2, 3, 4, 1, 1, 2, 2, 4, 0, 0, 0, 0, 1, 0
};

/* selects there class of the block by argmin-cost sure {seed}{1,2,3,4}. cls_courant = class of the
 * block previous (0 au start). returns there class selectionnee ; *out_cost = cost winner. */
uint32_t ppm_legacy_cost_select_class(const uint8_t *win, size_t len, uint32_t cls_courant,
                                      ppm_cost_fn cost_fn, uint64_t *out_cost)
{
    uint32_t cands[5];
    uint64_t costs[5];
    uint32_t seed, n, k, best;
    if (!cost_fn || len == 0) { if (out_cost) *out_cost = 0; return 0; }
    seed = PPM_SEED[cls_courant & 15];
    /* enumeration exact of legacy : {seed} then 0,1,2,3,4 (without doublon).
     * [M198 CORRECTION mesuree by M197] L'old forme n'enumerait that {seed} U {1..4} :
     * with seed != 0, the candidate 0 was ABSENT of the loop, then that there captures of the master has
     * there frontier 1 071 003 montre l'order d'writing some costs `esi = 3, 0, 1, 2, 4` (GT
     * `OUT/m197_frontier_costs.tsv`, sites 0x421cbe/0x421ce7) : 0 is well evaluates. The cas seed = 0
     * (all nos GT closes : 22/22, 15/15, 12/12 mono) is strictement inchange : [0,1,2,3,4]. */
    n = 0;
    cands[n++] = seed;
    for (k = 0; k <= 4; k++) {
        uint32_t j, dup = 0;
        for (j = 0; j < n; j++) if (cands[j] == k) { dup = 1; break; }
        if (!dup) cands[n++] = k;
    }
    best = 0;
    /* seed evaluates without elagage (incumbent 0xffffffff), then candidates vs meilleur current */
    {
        uint64_t inc = 0xffffffffull;
        for (k = 0; k < n; k++) {
            uint64_t c = cost_fn(win, len, cands[k], inc);
            costs[k] = c;
            if (c < inc) { inc = c; best = k; }
        }
    }
    if (out_cost) *out_cost = costs[best];
    return cands[best];
}

/* bc emis = MSB(byte of payload of the range-coder) = archive[40]>>7 - CONFIRME by
 * M124(B) : il n'y has no emission " uniforme/2 " separee, `bc` is the first
 * symbole ordinaire of the stream (writes au curseur 1 by `0x41dba9`). The MSB n'is therefore
 * only to  OBSERVABLE : il not dit nothing of the facon whose the legacy engine SELECTS `bc`. */
int ppm_legacy_bc_from_payload(const uint8_t *payload /* = archive+40 */)
{
    return (payload[0] >> 7) & 1;
}

