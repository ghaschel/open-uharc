/* Live literal event scoring, byte-model contexts, and literal budget state.
 * Extracted from alz.c; experiment paths and state lifetimes are preserved. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "alz_priv.h"
#include "alz_parse_score.h"
#include "alz_score.h"
#include "alz_arena_c4.h"
#include "alz_arena2d.h"
#include "alz_literal_cost_internal.h"
#include "alz_literal_live_internal.h"

/* [cost-literal-live GATED UHA_COSTLIVE, DEFAUT-OFF] Anneau budget FIFO-256-LIT
 * alimenté EN LIVE dans la boucle d'émission (une poussée par littéral émis) avec
 * le coût byte-model `a_bm = alz_bm_predict_cost` lu sur le modèle RÉELLEMENT
 * réchauffé lockstep (§13.351 : `acc` = a_bm du LITTÉRAL PRÉCÉDENT, lag-1 causal
 * car la poussée suit l'émission et la lecture gouverne la décision suivante).
 * Persistant sur tout le fichier, seed 255*37440, reset à output_pos==0. Le bloc
 * gov LIT s_cl_sum comme gin.bud (sm reste l'arène de parse dens : DEUX sources
 * distinctes). zéro effet défaut (s_costlive==0). */
uint32_t s_cl_ring[256];
uint32_t s_cl_head  = 0;
uint64_t s_cl_sum   = 0;
int      s_costlive = -1;
uint32_t s_cl_ready = 0;   /* anneau seedé */
/* [GATED UHA_CLSEED=<acc_par_entree>, DEFAUT-OFF, NON regressif] valeur de graine
 * per-entry de l'anneau budget COSTLIVE. Defaut 37440 (=comportement actuel, graine
 * 255*37440=0x91ADC0 EXACTEMENT le seuil du decideur -> branche simple). Regler SOUS
 * le seuil (ex 33736 ~ bud_legacy_pos57/255) garde le decideur en branche renorm comme
 * le legacy (bud legacy max 8.6M < 0x91ADC0). Zéro effet si env absent. */
static uint32_t s_cl_seed = 0;
/* [GATED UHA_ACCMIXLAG, DEFAUT-OFF, mesure 2026-10-20] feeder de l'anneau bud =
 * `mix` byte-model du litteral PRECEDENT (lag-1). Mesure : `mix lag-1` == GT
 * `acc_legacy` sur 12701/13179 = 96,37 % du prefixe aligne (<20792), contre 0,11 %
 * pour le cout COURANT et 0,14 % pour la poussee actuelle (arene C4). Le lag-1 de
 * 13.351/13.437 est DONC REEL (la note 13.544 qui le refutait etait fausse).
 * Ports : s_cl_mixlag_prev = mix du litteral precedent, s_cl_mixlag = valeur retenue
 * pour la poussee. Inertes hors gate. */
uint32_t s_cl_mixlag      = 37440u;
uint32_t s_cl_mixlag_prev = 37440u;
uint32_t alz_literal_budget_seed(void) {
    if (s_cl_seed == 0) {
        const char *sv = ((const char *)0);
        s_cl_seed = sv ? (uint32_t) strtoul(sv, NULL, 10) : 37440u;
        if (s_cl_seed == 0) s_cl_seed = 37440u;
    }
    return s_cl_seed;
}

/* [acclive GATED UHA_ACCLIVE, DEFAUT-OFF] Coût-littéral LIVE (`acc`) calculé dans
 * le walker d'émission par l'arène portée alz_arena_c4 (§13.620, lockstep
 * 29948/29948) et injecté dans g_lmin_dens[pos] UNIQUEMENT aux positions où le
 * clone émet un LITTÉRAL (les positions couvertes par un MATCH gardent le coût
 * `dens` — recette hybride §13.348 ; le forward-fill total = 7872 est rejeté).
 * Lois d'entrée, toutes dérivées du flot ÉMIS (§13.621, sites live
 * 0x4101d0/0x4130e3/0x4123e7/0x412441) :
 *  - cascade sur chaque octet émis q (bf = plain[q-3], miroir feed=(feed<<8)|byte,
 *    anneau 65536 -> désactivé si usize > 0x10000) :
 *      d = (plain[q]-bf)&0xff ; si sg : d = (-d)&0xff ; K[q]=d ; si d>=0x80 : sg^=1 ;
 *  - row = 0x341 + 32·((pos%3+2)%3) + T[K[pos-1]]  (pos==0 : row=0x341 initial) ;
 *  - sym = K[pos]  (l'arène apprend le Δ-signé, PAS l'octet brut) ;
 *  - escape : après chaque MATCH émis (T=pos, di=dist, ln=count), esc_flag=1 au
 *    PREMIER littéral suivant puis consommé (survie 1 événement, flag:=0 0x41240f) ;
 *    raw = plain[(pos-di+ln)&0xffff] ; esc_sym = sg ? (bf-raw)&0xff : (raw-bf)&0xff
 *    avec bf=plain[pos-3] et sg = état de cascade AVANT push de l'octet courant.
 * Résidus tolérés (non-bloquants, §13.621(2)(3)) : 6 escapes de queue (bords à
 * dist multiples de 2944, esym=raw brut) ; ~1,4 % bornes de match bf≠plain[p-3].
 * Inerte par défaut (s_acclive==0) ; g_lmin_dens NULL sans UHA_LMINLIVE -> pas
 * d'injection (auto-garde, zéro régression DEF7049/BASE7002/GATE7015/RT). */
int s_acclive = -1;
/* [GATED UHA_CM_WIRE, DEFAUT-OFF, §13.798] quand ON, l'arène LIVE alz_arena_c4 est
 * alimentée avec la row/sym FIDÈLES (loi image cls5 sym→row, engine CM persistant
 * alz_ps_cmlive_*) au lieu de la proxy cls3 (0x341+32·phase+tbucket). Défaut-OFF =>
 * zéro régression (proxy inchangée). */
int s_cmwire = -1;
/* [GATED UHA_CM_CTXROLL, défaut-OFF, §13.878] Registre `ctx` roulant sur le flux émis
 * (recon) pour la LIGNE d'émission `row=(ctx>>8)&0x1ff` (loi M11b). */
static int s_cmctxroll = -1;
static uint32_t s_cmctx = 0u;
#define ALZ_CMW_ROWBASE5 0x3e1u   /* row_base classe 5 (alz_block_arena[5]) : image.raw -m3 = cls5 partout */
/* [GATED UHA_ACCRING_C4, DEFAUT-OFF, §13.683] source du VRAI `acc` de l'arène
 * fidèle alz_arena_c4 (loi row=classe §13.621) poussé dans l'anneau bud (au lieu
 * du proxy delta-2D ACCRING / byte-model COSTLIVE). Cache `once` pour ne
 * CONSOMMER l'événement arène QU'UNE fois par pos (sinon double-apprentissage de
 * la cascade). s_acl_ev_pos==0xFFFFFFFF => aucun événement en cache. */
int s_accring_c4 = -1;
/* [GATED UHA_ACLLEARN_ALL, DEFAUT-OFF, §13.756/§13.747-D2] Le LIVE-feed legacy
 * `0x4111a0` apprend `snap_freq[row][sym]+=0x20` à CHAQUE octet ÉMIS (match-couverts
 * INCLUS), et le décideur lit la working-arène ainsi nourrie par octet (dens défini à
 * chaque position : preuve §13.753, la fenêtre sm @13070 couvre un MATCH de 11 o et
 * sm=37459!=0). Par défaut l'arène C4 du clone ne SCORER (prédiction pure) que les
 * octets de match et n'APPREND qu'aux littéraux ; ce gate la fait APPRENDRE chaque
 * octet (via alz_arena_c4_event) pour reproduire le carry LIVE. Défaut-OFF =>
 * zéro régression (E3/BEST inchangés). */
static int s_acllearn_all = -1;
uint32_t s_acl_ev_pos  = 0xFFFFFFFFu;
uint32_t s_acl_ev_cost = 0xFFFFFFFFu;


alz_acclive_st s_acl = { NULL, NULL, ACL_DONE_NONE, 0u, 0u, 0, 0, 0u, NULL, 0 };
static int s_acl_emiss_aging = -1;   /* [GATED UHA_ACL_EMISS_AGING, défaut-OFF] ✖✖✖ RÉFUTÉ (mesure 2026-10-20) : même DÉCOUPLÉ À FOND (maître d'émission avancé en side-effect seul via master_learn+aging, 1×/littéral, coût RETOURNÉ = C4 habituel donc ACCRING_C4 intact, et AUCUNE écriture g_lmin_dens), le simple fait d'activer la branche d'émission CM_EMISS fait plonger firstdiv 16685→71. ⟹ le 71 n'EST NI l'injection dens NI la diversion du coût bud : il est consubstantiel à prendre le chemin d'émission acclive. Confirme DUAL l.545 (« le single-pass ne doit PAS passer par acclive »). La production from-scratch du maître reste dans le PRODUCTEUR (alz_literal_prepass_walk_four_passes/FEEDSELF). Gate laissé défaut-OFF pour reproductibilité. */

static void alz_literal_live_advance_delta(const uint8_t *plain, uint32_t q)
{
    uint32_t bf = (q >= 3u) ? (uint32_t) plain[q - 3u] : 0u;
    uint32_t dlt = (uint32_t) ((plain[q] - bf) & 0xFFu);
    if (s_acl.sg)
        dlt = (uint32_t) ((0u - dlt) & 0xFFu);
    s_acl.kprev = dlt;
    if (dlt >= 0x80u)
        s_acl.sg ^= 1;
    s_acl.done = q;
}

/* [GATED UHA_C4DENS=chemin, LECTURE SEULE, DÉFAUT-OFF] Dump du sol `dens` candidat
 * produit par l'arène C4 foi-fide (`s_acl.ar`) : coût SCORÉ par OCTET (prédiction
 * pure sans apprentissage) sur les octets couverts par MATCH, et coût-événement
 * (score+learn) sur chaque LITTÉRAL. Loi du sol legacy §13.701. Format `pos\tsrc\tcost` */
FILE *s_c4df = NULL;
static int   s_c4df_init = 0;
static void alz_literal_live_open_density_trace(void)
{
    if (s_c4df_init)
        return;
    s_c4df_init = 1;
    {
        const char *cd = ((const char *)0);
        if (cd) {
            s_c4df = fopen(cd, "w");
            if (s_c4df)
                fprintf(s_c4df, "pos\trow\tsym\tcost\tsrc\n");
        }
    }
}

/* Score l'événement littéral de position `pos` du flot émis ; renvoie le coût
 * (0xFFFFFFFF = gated inactif/contrat violé). pos==0 ré-initialise l'instance
 * (une arène par fichier/passe, cf §13.618 : PAS de reset par bloc). */
/* [port in‑encode] bm du byte‑model live (pour escape `bm[0x402+sel]`) exposé à alz_literal_live_score_event (qui
 * n'a pas `d`). Posé par la boucle d'émission avant l'appel ; nul hors gate. */
uint16_t (*g_bm_freq)[256] = NULL; uint16_t (*g_bm_tree)[256] = NULL; int g_bm_sel = 0;
static uint32_t alz_literal_live_score_event(const uint8_t *plain, uint32_t usize, uint32_t pos)
{
    uint32_t row, sym, flag, esym, bf, raw, cost, q, start;
    uint32_t acfc0 = 0u;                    /* fc AVANT learn dans emiss (froid si 0), portée fonction */
    if (usize > 0x10000u)
        return 0xFFFFFFFFu;
    /* [GATED UHA_ACLDUMP_PERM=<fichier>] dump UNE fois l'état COMPLET du maître d'émission
     * INLINE du clone (`s_acl.mem`) au 1er pos>=12544 (= fin d'émission bloc0) →
     * "row total freqsum nonzero", à diff (dual_diff.py) contre ref_hot_b1.tsv de #17.
     * Test décisif : le maître inline du clone correspond‑il DÉJÀ à l'oracle legacy ? */
    {
        const char *dp = ((const char *)0);
        static int acl_dumped = 0;
        static uint32_t s_maxpos = 0; static int s_diag = 0;
        if (pos > s_maxpos) s_maxpos = pos;
        if (dp && *dp && !s_diag && pos >= 12544u) {   /* diag one‑shot au franchissement */
            s_diag = 1;
            fprintf(stderr, "[ACLDIAG] acclive_event pos=%u s_acl.mem=%p emiss=%d maxpos_prec=%u\n",
                    (unsigned)pos, (void*)s_acl.mem, (int)s_acl.emiss, (unsigned)(s_maxpos-pos));
        }
        if (dp && *dp && pos >= 12544u && !acl_dumped && s_acl.mem) {
            FILE *F = fopen(dp, "w"); acl_dumped = 1;
            if (F) {
                uint32_t rr;
                fprintf(F, "# s_acl.mem maître inline clone @pos=%u (fin émission b0)\n", (unsigned)pos);
                for (rr = 0u; rr < ALZ_ARENA2D_MAX_ROW; rr++) {
                    uint32_t cc, fsum = 0u, fnz = 0u;
                    for (cc = 0u; cc < 256u; cc++) { uint32_t fq = s_acl.mem->freq[(rr<<8)|cc]; if (fq) { fsum += fq; fnz++; } }
                    fprintf(F, "%u\t%u\t%u\t%u\n", rr, (unsigned)s_acl.mem->total[rr], fsum, fnz);
                }
                fclose(F);
            }
        }
    }
    if (!s_acl.ar) {
        s_acl.ar = (alz_arena_c4_t *) malloc(sizeof(alz_arena_c4_t));
        if (!s_acl.ar)
            return 0xFFFFFFFFu;
    }
    /* [init paresseuse gated] lit UHA_CM_EMISS UNE fois (flag local, indépendant de pos ;
     * le sentinel `<0` échouait car static→0) et alloue le maître inline `s_acl.mem`.
     * Sans effet hors gate (emiss=0 si env absent). */
    {
        static int s_emiss_once = 0;
        if (!s_emiss_once) {
            s_emiss_once = 1;
            if (s_acl.emiss < 0) s_acl.emiss = (((const char *)0) != NULL) ? 1 : 0;
            else s_acl.emiss = (((const char *)0) != NULL) ? 1 : s_acl.emiss;
            if (s_acl_emiss_aging < 0) s_acl_emiss_aging = (((const char *)0) != NULL) ? 1 : 0;   /* [défaut-OFF] */
        }
    }
    if (s_acl.emiss && !s_acl.mem) {
        s_acl.mem = (alz_arena2d_t *) malloc(sizeof(alz_arena2d_t));
        if (s_acl.mem) { alz_arena2d_init(s_acl.mem, 32u); s_acl.mem->aging_on = s_acl_emiss_aging; }
    }
    if (pos == 0u) {
        alz_arena_c4_init(s_acl.ar);
        s_acl.done = ACL_DONE_NONE;
        s_acl.kprev = 0u;
        s_acl.sg = 0;
        s_acl.esc_wait = 0;
        if (s_cmwire < 0)
            s_cmwire = (((const char *)0) != NULL) ? 1 : 0;
        if (s_cmwire)
            alz_ps_cmlive_reset(0u);   /* début section 0 : registres+engine frais */
        if (s_cmctxroll < 0)
            s_cmctxroll = (((const char *)0) != NULL) ? 1 : 0;
        s_cmctx = 0u;                  /* reset du contexte roulant à la section */
        if (s_cmctxroll) {
            if (!s_acl.ar2) s_acl.ar2 = (alz_arena2d_t *) malloc(sizeof(alz_arena2d_t));
            if (s_acl.ar2) alz_arena2d_init(s_acl.ar2, 32u);
        }
        if (s_acl.emiss < 0)
            s_acl.emiss = (((const char *)0) != NULL) ? 1 : 0;   /* [GATED défaut-OFF] */
        s_acl.ctx = 0u;
        if (s_acl.emiss) {
            if (!s_acl.mem) s_acl.mem = (alz_arena2d_t *) malloc(sizeof(alz_arena2d_t));
            if (s_acl.mem) { alz_arena2d_init(s_acl.mem, 32u); s_acl.mem->aging_on = s_acl_emiss_aging; }   /* maître persistant, rescale working ; [aging_on défaut-OFF] */
        }
    }
    /* [GATED UHA_CM_EMISS, défaut-OFF] rescale du maître aux FRONTIÈRES de bloc (taille
     * structurelle dcac, env UHA_CM_EMISS_BS défaut 12544) : le scribe recharge/ré-échelle
     * `M` par bloc, pas d'un bloc à l'autre en continu → refroidit le block1. */
    if (s_acl.emiss && s_acl.mem && pos > 0u) {
        static uint32_t s_bs = 0u;
        if (s_bs == 0u) { const char *e = ((const char *)0);
            s_bs = e ? (uint32_t) strtoul(e, NULL, 10) : 12544u; }
        if (s_bs && (pos % s_bs) == 0u) {
            uint32_t r; for (r = 0u; r < ALZ_ARENA2D_MAX_ROW; r++) alz_arena2d_rescale(s_acl.mem, r);
        }
        /* [GATED UHA_ACLDUMP_PERM] dump une fois le maître s_acl.mem au 1er pos>=12544,
         * à confronter au PERM legacy 0xf80230 (row68 Σ~13134 / row37=0). LECTURE seule. */
        if (((const char *)0) && pos >= 12544u) {
            static int s_dumped = 0;
            if (!s_dumped) {
                uint32_t rr; s_dumped = 1;
                {   /* [DIAG] counter[row]/total du maître live à l'entrée b1 vs LEG (row5 LEG≈25/11741 ; row29 ≈? ; row68 ≈4/11134) */
                    static const uint32_t dr[4] = {5u,29u,67u,68u}; uint32_t k;
                    for (k = 0u; k < 4u; k++)
                        fprintf(stderr, "[ACLCNT] s_acl.mem row%u counter=%u total=%u\n",
                                (unsigned)dr[k], (unsigned)s_acl.mem->counter[dr[k]], (unsigned)s_acl.mem->total[dr[k]]);
                }
                for (rr = 0u; rr < 2u; rr++) {
                    uint32_t row = rr ? 37u : 68u, c, sum = 0u, nz = 0u; char first[128]; int o = 0;
                    for (c = 0u; c < 256u; c++) { uint32_t f = s_acl.mem->freq[(row<<8)|c]; if (f) { sum+=f; if(nz<6 && o<(int)sizeof(first)-8) o+=snprintf(first+o,sizeof(first)-o,"%u:%u,",c,f); nz++; } }
                    fprintf(stderr, "[ACLPERM] s_acl.mem row%u T=%u fsum=%u nz=%u [%s]\n",
                            row, (unsigned)s_acl.mem->total[row], (unsigned)sum, (unsigned)nz, first);
                }
            }
        }
    }
    /* 1. avancer la cascade jusqu'à pos-1 inclus (octets copiés par MATCHs inclus,
     *    le flot émis = plaine contiguë). [GATED UHA_C4DENS, LECTURE SEULE] pour
     *    chaque octet de MATCH couvert q in [start,pos), SCORER (prédiction pure,
     *    sans apprentissage) le coût dens avec l'arène C4 COURANTE (déjà foi-fide
     *    via ACCRING_C4) puis logger `q\tcost`. C'est la loi du sol legacy §13.701
     *    (dens SCORÉ par OCTET, appris par LITTÉRAL). Sans UHA_C4DENS : 0 effet. */
    {
        alz_literal_live_open_density_trace();
        if (s_acllearn_all < 0)
            s_acllearn_all = (((const char *)0) != NULL) ? 1 : 0;
        start = (s_acl.done == ACL_DONE_NONE) ? 0u : s_acl.done + 1u;
        for (q = start; q < pos; q++) {
            uint32_t rowq = 0x341u + 32u * ((q % 3u + 2u) % 3u) + alz_arena_c4_tbucket[s_acl.kprev];
            uint32_t cq, cq_cost;
            alz_literal_live_advance_delta(plain, q);
            cq = s_acl.kprev;
            if (s_cmctxroll) {   /* [GATED UHA_CM_CTXROLL] ctx roule sur le SYM dir-flip (M11b/§13.883), match-inclu */
                s_cmctx = ((s_cmctx << 8) | (cq & 0xffu)) & 0xffffffffu;
                rowq = (s_cmctx >> 8) & 0x1ffu;
            }
            if (s_cmctxroll && s_acl.ar2) {
                cq_cost = alz_arena2d_score(s_acl.ar2, rowq, cq & 0xffu, NULL);
            } else if (s_cmwire && !s_cmctxroll) {
                uint32_t frow, fsym;
                if (alz_ps_cmlive_symrow(plain, q, ALZ_CMW_ROWBASE5, &frow, &fsym) == 0) {
                    rowq = frow; cq = fsym;
                }
            }
            if (s_acl.emiss && s_acl.mem) {   /* [GATED UHA_CM_EMISS] émetteur fidèle : ctx roule le RECON brut (plain[q]), fenêtre 17 bits, arena2d maître persistant (rescale working) */
                uint32_t erow;
                static int s_livepromo = -1;
                uint32_t lp_learn = 0u;
                if (s_livepromo < 0)
                    s_livepromo = (((const char *)0) != NULL) ? 1 : 0;   /* [GATED défaut-OFF §14.039] */
                s_acl.ctx = ((s_acl.ctx << 8) | ((uint32_t) plain[q] & 0xffu)) & 0x1FFFFu;
                erow = (s_acl.ctx >> 8) & 0x1FFu;
                /* [DIAG gated UHA_EMISS_ROWQ, isolat, défaut‑OFF] apprendre le maître
                 * delta‑2D sur la ligne de CLASSE `relrow = rowq‑base[3]` (base+affinité,
                 * clusters {0‑4,32‑36,64‑68}) — la loi du feed #18 — au lieu du recon‑lag
                 * `erow`. Le recon ne chevauche pas les lignes réelles (diff 0 overlap).
                 * Zéro effet hors gate (mrow=erow). */
                {
                    static int s_erowq = -1; uint32_t mrow;
                    static int s_tok = -1;
                    if (s_erowq < 0) s_erowq = ((const char *)0) ? 1 : 0;
                    if (s_tok < 0) s_tok = ((const char *)0) ? 1 : 0;
                    mrow = s_erowq ? ((rowq - 0x341u) & 0x1FFu) : erow;
                    /* [GATED UHA_A3_CTX3DUMP=<chemin>, LECTURE SEULE, DEFAUT-OFF, NON-EMISSIF,
                     * lane ALZ -m3 §13.76x] dump de la MACHINE ctx3 cls3 (`alz_ps_gen_ctxs(3)`)
                     * à CHAQUE position : `q  row  delta`. Instrument d'analyse hors ligne de la
                     * loi d'écriture du maître PERM (`work/a3_m18_law.py`). Une seule fois, aucune
                     * modification d'état (buffer local libéré). */
                    {
                        static int s_a3cx = -1;
                        if (s_a3cx < 0) {
                            const char *cx3 = ((const char *)0);
                            s_a3cx = 0;
                            if (cx3 && *cx3 && usize > 0u && usize <= 0x1000000u) {
                                uint32_t *ct = (uint32_t *) calloc(usize, sizeof(uint32_t));
                                if (ct) {
                                    FILE *cf = fopen(cx3, "w");
                                    alz_ps_gen_ctxs(3, plain, usize, ct);
                                    if (cf) {
                                        uint32_t qq;
                                        for (qq = 0; qq < (uint32_t) usize; qq++)
                                            fprintf(cf, "%u\t%u\t%u\n", qq, (ct[qq] >> 8) & 0x1FFu, ct[qq] & 0xFFu);
                                        fclose(cf);
                                    }
                                    free(ct);
                                }
                            }
                        }
                    }
                    /* [GATED UHA_ACL_GENCTX3, in‑encode] loi de row du maître = `gen_ctxs(3)` (la
                     * vraie, visites 1358/1358 & freqF prouvés), en ORDRE D'ÉMISSION (s_acl.mem
                     * avancé une fois par octet émis, pas un re‑scan). C'est le bourrin warmed‑live :
                     * doit donner counter[5]→29 et le dens chaud exact. Zéro effet hors gate. */
                    {
                        static int s_genx = -1; static uint32_t *g_c3 = NULL; static uint32_t g_c3n = 0;
                        if (s_genx < 0) {
                            s_genx = ((const char *)0) ? 1 : 0;
                            if (s_genx && usize <= 0x10000u) {
                                g_c3 = (uint32_t *) calloc(usize, sizeof(uint32_t));
                                if (g_c3) { alz_ps_gen_ctxs(3, plain, usize, g_c3); g_c3n = usize; }
                                else s_genx = 0;
                            }
                        }
                        if (s_genx && g_c3 && q < g_c3n) {
                            uint32_t sc = g_c3[q]; mrow = (sc >> 8) & 0x1FFu; cq = sc & 0xFFu;
                            if (mrow >= ALZ_ARENA2D_MAX_ROW) mrow = ALZ_ARENA2D_MAX_ROW - 1u;
                        }
                    }
                acfc0 = s_acl.mem->freq[(mrow<<8)|(cq & 0xffu)];   /* fc AVANT learn (froid si 0) — gate UHA_ACL_INTEGRATE */
                if (s_acl_emiss_aging) {
                    /* [UHA_ACL_EMISS_AGING] boucle = octets COUVERTS par un MATCH : le maître
                     * d'émission legacy (`0x41216d`) apprend 1× par LITTÉRAL émis (un jeton =
                     * 1 écriture), PAS par octet couvert (sinon sur-apprentissage ×1,5). On
                     * n'avance donc PAS `s_acl.mem` ici ; seul le branchement littéral (plus
                     * bas) apprend. cq_cost non utilisé (dens non écrit, voie bank intacte). */
                    cq_cost = 0u;
                } else if (s_tok) {
                    /* [gated UHA_EMISS_TOKEN] dans le span (octets de match) : LIRE le coût
                     * depuis s_acl.mem SANS apprendre (learn réservé au site littéral = 1/token),
                     * pour ne pas sur‑compter le maître (feed #18 = 7554/‑bloc0). */
                    uint32_t Tc = s_acl.mem->total[mrow], fc = s_acl.mem->freq[(mrow<<8)|(cq & 0xffu)];
                    uint32_t num = (fc == 0u) ? (uint32_t)s_acl.mem->counter[mrow] : fc;
                    uint32_t p = (Tc != 0u) ? ((num<<14)/Tc) : (ALZ_SCORE_CUM_N-1u);
                    if (p >= ALZ_SCORE_CUM_N) p = ALZ_SCORE_CUM_N-1u;
                    cq_cost = alz_score_proba_to_cost(p);
                } else if (s_livepromo) {
                    cq_cost = alz_arena2d_score(s_acl.mem, mrow, cq & 0xffu, &lp_learn);
                } else {
                    cq_cost = alz_arena2d_score(s_acl.mem, mrow, cq & 0xffu, NULL);
                }
                /* [DIAG gated UHA_ACL_CTRDUMP] trajectoire du counter du MAITRE d'émission
                 * (acclive, ordre réel) par ligne : valide si s_acl.mem->counter[mrow] rejoint
                 * les `work_tot` LEG (row5→29, row67→11, row29→33). Si OUI → le maître d'acclive
                 * fournit le bon counter (mais son dens chaud est faux) → ne prendre QUE le counter. */
                {
                    static FILE *s_cd = NULL; static int s_cdi = -1;
                    if (s_cdi < 0) { const char *ce = ((const char *)0); s_cdi = (ce && *ce) ? 1 : 0; if (s_cdi) s_cd = fopen(ce, "w"); }
                    if (s_cd) fprintf(s_cd, "%u\t%u\t%u\t%u\t%u\n", (unsigned)q, (unsigned)mrow,
                        (unsigned)s_acl.mem->counter[mrow], (unsigned)s_acl.mem->total[mrow], (unsigned)(cq & 0xffu));
                }
                {   /* re‑route du learn‑log sur la ligne réellement apprise */
                    static FILE *s_alz2 = NULL; static int s_alz2_init = -1;
                    if (s_alz2_init < 0) {
                        const char *al2 = ((const char *)0);
                        s_alz2_init = (al2 && *al2) ? 1 : 0;
                        if (s_alz2_init) s_alz2 = fopen(al2, "w");
                    }
                    if (s_alz2 && q < 12544u)
                        fprintf(s_alz2, "%u\t%u\t%u\n", (unsigned)q, (unsigned)mrow, (unsigned)(cq & 0xffu));
                }
                }
                /* [GATED UHA_LIVEGOV §14.043] publier le coût LIVE dans g_lmin_live pour la
                 * 2ᵉ itération (point‑fixe) ; alloc lazy, défaut‑OFF (alz_live_master_cost_enabled() pilote la lecture). */
                if (s_livepromo && alz_live_master_cost_enabled()) {
                    if (!g_lmin_live) g_lmin_live = (uint32_t *) calloc(0x10000u, sizeof(uint32_t));
                    if (g_lmin_live && q < 0x10000u) g_lmin_live[q] = cq_cost;
                    g_lmin_live_ready = 1;
                }
                if (q < 0x10000u && !s_acl_emiss_aging) {   /* [UHA_ACL_EMISS_AGING] learn-only : ne PAS écrire g_lmin_dens (découplage du chaud → pas 71) */
                    static int s_integ = -1;
                    if (s_integ < 0) s_integ = ((const char *)0) ? 1 : 0;
                    if (s_integ) {
                        /* [port in‑encode] acclive n'écrase le dens QUE des cellules FROIDES (les
                         * chaudes gardent COSTSNAP correct) + ajoute l'ESCAPE `bm[0x402+sel][delta]`.
                         * secondaire = cq_cost (counter d'ordre d'émission), escape = LUT[g_bm_freq[row][cq]<<14/g_bm_tree[row][0]]. */
                        if (acfc0 == 0u) {
                            uint32_t dval = cq_cost;
                            if (g_bm_freq && g_bm_tree) {
                                uint32_t erow = (uint32_t)(0x402 + g_bm_sel);
                                uint32_t fen = g_bm_tree[erow][0], fm = g_bm_freq[erow][cq & 0xffu];
                                uint32_t ep = (fen != 0u) ? ((fm << 14) / fen) : (ALZ_SCORE_CUM_N-1u);
                                if (ep >= ALZ_SCORE_CUM_N) ep = ALZ_SCORE_CUM_N-1u;
                                dval += alz_score_proba_to_cost(ep);
                            }
                            g_lmin_dens[q] = dval;
                        }
                    } else {
                        /* [SOUS-GATE `UHA_A3_DENSVAL`, DÉFAUT-OFF, TOUR 106] VALEUR de la cellule.
                         * Loi lue dans le ASM (`0x4148ed..0x414997`, magasin du modèle) :
                         *   ax = freq(row,sym) ; si freq==0 -> esi = LUT[(esc<<14)/esc_total]
                         *   (et la ligne est mise à jour : +0x20) ;
                         *   puis eax = (freq<<14)/total ; esi += LUT[eax] ; modele[off] = esi.
                         * Donc cellule = LUT[(freq<<14)/total] [+ LUT escape si le symbole
                         * n'était pas encore dans la ligne]. Notre port écrivait le coût
                         * de l'ARÈNE C4 (`cq_cost`), ce qui donne des paliers (37440 x11,
                         * 4785 x4) la ou le legacy a 58 valeurs distinctes sur [0,64)
                         * (M43 : dens[i] = modele[base+i] à 1,0078 près, mais valeur grossière).
                         * LUT = `0x43f154` = alz_score_proba_to_cost (déjà validée 100 %).
                         * Sans env : valeur inchangée. */
                        static int s_dval = -1;
                        if (s_dval < 0)
                            s_dval = ((const char *)0) ? 1 : 0;
                        if (s_dval) {
                            uint32_t f = 0u, t = 0u, cost = 0u;
                            if (g_bm_freq && g_bm_tree) {
                                f = g_bm_freq[rowq & 0x1ffu][cq & 0xffu];
                                t = g_bm_tree[rowq & 0x1ffu][0];
                            }
                            if (t != 0u) {
                                uint32_t p = (f << 14) / t;
                                if (p >= ALZ_SCORE_CUM_N) p = ALZ_SCORE_CUM_N - 1u;
                                cost = alz_score_proba_to_cost(p);
                            }
                            if (f == 0u && g_bm_freq && g_bm_tree) {
                                uint32_t erow = 0x402u + (uint32_t) g_bm_sel;
                                uint32_t fen = g_bm_tree[erow][0];
                                uint32_t fm = g_bm_freq[erow][cq & 0xffu];
                                uint32_t ep = (fen != 0u) ? ((fm << 14) / fen)
                                                          : (ALZ_SCORE_CUM_N - 1u);
                                if (ep >= ALZ_SCORE_CUM_N) ep = ALZ_SCORE_CUM_N - 1u;
                                cost += alz_score_proba_to_cost(ep);
                            }
                            g_lmin_dens[q] = cost;
                        } else
                        g_lmin_dens[q] = cq_cost;
                    }
                }
            }
            if (s_acllearn_all) {
                /* LIVE-feed 0x4111a0 : LEARN +=0x20 à chaque octet émis (match-inclu) */
                cq_cost = alz_arena_c4_event(s_acl.ar, rowq, cq, 0, 0u);
            } else {
                cq_cost = alz_arena_c4_score(s_acl.ar, rowq, cq, 0, 0u);
            }
            /* [GATED UHA_ACLIVE_SMFEED, défaut-OFF, §14.070] Feed cohérent single‑pass :
             * publier le coût CHAUD arena_c4 de l'acclive dans g_lmin_live[q] (pour q < pos,
             * match‑inclus), INDÉPENDAMMENT du bloc EMISS corruptif. Couplé à UHA_SM_LIVE
             * (near‑tie block≥1) : block0 garde COSTSNAP exact, block1 lit le sm chaud.
             * Défaut‑OFF = zéro effet (g_lmin_live non écrit par cette voie). */
            {
                static int s_smfeed = -1;
                if (s_smfeed < 0) s_smfeed = ((const char *)0) ? 1 : 0;
                if (s_smfeed && q < 0x10000u) {
                    if (!g_lmin_live) g_lmin_live = (uint32_t *) calloc(0x10000u, sizeof(uint32_t));
                    if (g_lmin_live) { g_lmin_live[q] = cq_cost; g_lmin_live_ready = 1; }
                }
            }
            if (s_c4df)
                fprintf(s_c4df, "%u\t%u\t%u\t%u\tM\n", (unsigned) q, (unsigned) rowq,
                        (unsigned) cq, (unsigned) cq_cost);
        }
        /* dens du LITTÉRAL pos = coût de l'événement (score+learn), loggé plus bas. */
        (void) start;
    }
    /* 2. row (K[pos-1] courant ; pos==0 -> init). */
    row = (pos == 0u) ? 0x341u
        : 0x341u + 32u * ((pos % 3u + 2u) % 3u) + alz_arena_c4_tbucket[s_acl.kprev];
    /* 3. escape (sg = état à l'événement, avant push de l'octet courant). */
    flag = 0u; esym = 0u;
    if (s_acl.esc_wait) {
        bf = (pos >= 3u) ? (uint32_t) plain[pos - 3u] : 0u;
        raw = (uint32_t) plain[s_acl.rawidx & 0xFFFFu];
        flag = 1u;
        esym = s_acl.sg ? ((bf - raw) & 0xFFu) : ((raw - bf) & 0xFFu);
        s_acl.esc_wait = 0;
    }
    /* 4. sym = K[pos]. */
    alz_literal_live_advance_delta(plain, pos);
    sym = s_acl.kprev;
    if (s_cmctxroll) {           /* [GATED] avancer ctx du `sym` courant puis row=(ctx>>8)&0x1ff */
        s_cmctx = ((s_cmctx << 8) | (sym & 0xffu)) & 0xffffffffu;
        row = (s_cmctx >> 8) & 0x1ffu;
    } else if (s_cmwire) {
        uint32_t frow, fsym;
        if (alz_ps_cmlive_symrow(plain, pos, ALZ_CMW_ROWBASE5, &frow, &fsym) == 0) {
            row = frow; sym = fsym;
        }
    }
    if (s_acl.emiss && s_acl.mem) {           /* [GATED UHA_CM_EMISS] littéral courant : avancer ctx du RECON brut + score/learn maître persistant */
        uint32_t erow;
        static int s_erowq_lit = -1;
        uint32_t lrow;
        if (s_erowq_lit < 0) s_erowq_lit = ((const char *)0) ? 1 : 0;
        s_acl.ctx = ((s_acl.ctx << 8) | ((uint32_t) plain[pos] & 0xffu)) & 0x1FFFFu;
        erow = (s_acl.ctx >> 8) & 0x1FFu;
        /* [gated UHA_EMISS_ROWQ] ligne delta‑2D du littéral = 32·phase + affinité(base[3] retiré) */
        lrow = 32u * ((pos % 3u + 2u) % 3u) + alz_arena_c4_tbucket[s_acl.kprev];
        if (s_acl_emiss_aging) {
            /* [UHA_ACL_EMISS_AGING, découplage ACCRING_C4] avancer le maître d'émission par-
             * émission AVEC la double porte aging (`master_learn`, 1×/littéral = cadence
             * `0x41216d`) EN SIDE-EFFECT SEUL, puis RENDRE le coût C4 habituel (`alz_arena_c4_event`,
             * qui apprend l'arène C4 nourrissant le bud ACCRING_C4) afin que la voie productive
             * reste intacte → pas de corruption 71. `row` n'est PAS rebranché : il garde sa valeur
             * delta-2D complète (0x341..) = exactement ce que consomme le C4 dans la voie bank. */
            uint32_t mrow = s_erowq_lit ? (lrow & 0x1FFu) : erow;
            if (mrow >= ALZ_ARENA2D_MAX_ROW) mrow = ALZ_ARENA2D_MAX_ROW - 1u;
            alz_arena2d_master_learn(s_acl.mem, mrow, sym & 0xffu);
            cost = alz_arena_c4_event(s_acl.ar, row, sym, (int) flag, esym);
        } else {
            row = s_erowq_lit ? (lrow & 0x1FFu) : erow;
            cost = alz_arena2d_score(s_acl.mem, row, sym & 0xffu, NULL);
        }
    } else
    cost = (s_cmctxroll && s_acl.ar2)
              ? alz_arena2d_score(s_acl.ar2, row, sym & 0xffu, NULL)
              : alz_arena_c4_event(s_acl.ar, row, sym, (int) flag, esym);
    if (s_c4df)
        fprintf(s_c4df, "%u\t%u\t%u\t%u\tL\n", (unsigned) pos, (unsigned) row,
                (unsigned) sym, (unsigned) cost);
    return cost;
}

/* Enveloppe `once` : renvoie l'`acc` de l'événement littéral de `pos`, en
 * CALCULANT une seule fois par pos (la cascade arène a un effet de bord
 * d'apprentissage : deux appels sur le même pos double-learning => faux).
 * Utilisé à la fois par la poussée anneau (UHA_ACCRING_C4) et par l'injection
 * dens (UHA_ACCLIVE) dans la MÊME itération ; le premier appel calcule, le second
 * réutilise. pos monotone (un fichier = une passe). */
uint32_t alz_literal_live_score_once(const uint8_t *plain, uint32_t usize, uint32_t pos)
{
    if (s_acl_ev_pos == pos && s_acl_ev_cost != 0xFFFFFFFFu)
        return s_acl_ev_cost;
    {
        uint32_t c = alz_literal_live_score_event(plain, usize, pos);
        s_acl_ev_pos  = pos;
        s_acl_ev_cost = c;
        return c;
    }
}

/* Dérive (ctx,ctx2,sym) du littéral courant à d->st.output_pos, miroir exact
 * d'alz_encode_literal (§13.351, bloc ACCDUMP). Partagé par alz_literal_byte_model_predict_cost et
 * la poussée fidèle `mixc` de l'anneau bud (UHA_BUDDMIX, §13.647). */
void alz_literal_byte_model_context(alz_dec *d, const uint8_t *plain, int *octx, int *octx2,
                       int *osym)
{
    uint8_t lb0 = plain[d->st.output_pos];
    int ctx, ctx2, sym;
    if (d->st.escape_selector != 0) {
        uint8_t bias = d->st.side_bias;
        ctx  = (int) d->st.side_secondary;
        ctx2 = 0x402 + (int) d->st.escape_selector;
        sym  = (int) ((d->st.side_dir == 0) ? (uint8_t)(lb0 - bias)
                                            : (uint8_t)(bias - lb0));
    } else if (!d->st.escape_changed) {
        int last = (int) d->st.last_byte;
        int prev = (int) d->st.prev_byte;
        ctx = last;
        if ((last & 0xC0) == (prev & 0xC0))
            ctx += 0x100;
        ctx2 = ((last & 0xE0) >> 5) + 0x3F9;
        sym = (int) lb0;
    } else {
        ctx  = (int) d->st.last_byte + 0x200;
        ctx2 = 0x401;
        sym  = (int) lb0;
    }
    *octx = ctx; *octx2 = ctx2; *osym = sym;
}

/* Coût byte-model prédictif (lecture seule, ne MAJ rien) de l'octe à
 * d->st.output_pos, sur le modèle RÉELLEMENT réchauffé par les émissions
 * passées. ctx/ctx2/sym = miroirs exacts d'alz_encode_literal (cf §13.351,
 * bloc ACCDUMP). Sert à alimenter l'esi/mean live du décideur. */
uint32_t alz_literal_byte_model_predict_cost(alz_dec *d, const uint8_t *plain)
{
    int ctx, ctx2, sym;
    alz_literal_byte_model_context(d, plain, &ctx, &ctx2, &sym);
    return alz_bm_predict_cost(d, ctx, ctx2, sym);
}

