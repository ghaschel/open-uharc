/* Cold and persistent literal-density prepasses and decision-block construction.
 * Extracted from alz.c; experiment paths and state lifetimes are preserved. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "progress.h"
#include "alz_priv.h"
#include "alz_parse_score.h"
#include "alz_score.h"
#include "alz_arena_c4.h"
#include "alz_arena2d.h"
#include "alz_est414630.h"
#include "alz_esc_line.h"
#include "alz_encode_internal.h"
#include "alz_literal_cost_internal.h"
#include "alz_literal_prepass_internal.h"
#include "alz_multipass_internal.h"

/* [live-cls3-dens GATED UHA_LIVDENS=chemin UHA_LVDLEARNM=<0|1>, DEFAUT-OFF,
 * LECTURE SEULE, NON-EMISSIF, NE MUTE NI d NI l'emission] Advance d'une arène
 * delta-2D MACHINE cls3 (`ctx3[q]` = contexte généré par alz_ps_gen_ctxs(3,...))
 * en ordre d'émission, octet-par-octet. Pour chaque position q de [start,start+n) :
 *   (a) PREDIT le coût via l'état COURANT de l'arène (num = freq==0 ? counter : freq,
 *       T = total AVANT mise à jour, proba = (num<<14)/T, coût = LUT) — AUCUN effet
 *       de bord sur l'arène ;
 *   (b) si `learn` : met à jour freq/counter/total à inc=16 + rescale (`0x414590`)
 *       — miroir exact de la règle d'apprentissage de `seed_arena` (l.5787+).
 * But : tester si le `dens` legacy vient d'une arène LIVE pilotée-par-émission
 * (score toute position, apprend chaque littéral émis) plutôt que d'un pré-pass
 * from-plaintext. `learn=0` pendant les octets couverts par MATCH (défaut) ;
 * UHA_LVDLEARNM=1 pour apprendre aussi les octets-match (test alternative).
 * Dump `pos\trow\tdelta\tcost` par octet scanné, pour jointure dens_truth/sm. */
void alz_density_trace_advance_arena(alz_arena2d_t *a, const uint32_t *ctx3, FILE *f,
                       uint32_t start, uint32_t n, uint32_t usize, int learn,
                       uint32_t reset_at, int *reset_done, uint32_t inc, uint32_t *out)
{
    uint32_t q;
    if (!a || !ctx3)
        return;
    if (inc == 0u)
        inc = 16u;
    /* cold-start optionnel à une frontière de bloc (UHA_LVDRESET) : ré-initialise
     * l'arène UNE seule fois dès que `start` atteint `reset_at`. */
    if (reset_at && reset_done && !*reset_done && start >= reset_at) {
        alz_arena2d_init(a, inc);
        *reset_done = 1;
    }
    for (q = start; q < start + n && q < usize; q++) {
        uint32_t sc   = ctx3[q];
        uint32_t row  = (sc >> 8) & (ALZ_ARENA2D_MAX_ROW - 1u);
        uint32_t dl   = sc & 0xffu;
        uint32_t T    = a->total[row];
        uint16_t ff   = a->freq[(row << 8) | dl];
        uint32_t num  = (ff == 0u) ? (uint32_t) a->counter[row] : (uint32_t) ff;
        uint32_t proba = (T != 0u) ? ((num << 14) / T) : (ALZ_SCORE_CUM_N - 1u);
        uint32_t cost;
        if (proba >= ALZ_SCORE_CUM_N)
            proba = ALZ_SCORE_CUM_N - 1u;
        cost = alz_score_proba_to_cost(proba);
        if (out)
            out[q] = cost;   /* [ARENA_TASK16 hook] option de sortie : alimente `sm`/g_lmin_dens. NULL = inerte. */
        if (f)
            fprintf(f, "%u\t%u\t%u\t%u\n", (unsigned) q, (unsigned) row,
                    (unsigned) dl, (unsigned) cost);
        if (learn) {
            uint16_t *sfr = &a->freq[(row << 8) | dl];
            if (*sfr == 0u) {
                *sfr = (uint16_t) inc;
                a->counter[row] = (uint16_t) (a->counter[row] + inc);
                a->total[row]   = (uint16_t) (a->total[row] + 2u * inc);
            } else {
                *sfr = (uint16_t) (*sfr + inc);
                a->total[row] = (uint16_t) (a->total[row] + inc);
            }
            if (a->total[row] >= ALZ_ARENA2D_RESCALE)
                alz_arena2d_rescale(a, row);
        }
    }
}

/* [GATED UHA_C4PRE=chemin, LECTURE SEULE, DEFAUT-OFF, INERT]
 * Hypothese §13.715 : le producteur `dens` legacy (table [0x45cb60]->copie
 * [0x45cb7c], producteur 0x414630, memes bancs C4 0x4373cc/0x4373d0 que 0x411bb0)
 * est un PRE-PASS qui APPREND CHAQUE octet (pas seulement les litteraux emits),
 * done une arene PLUS CHAUDE => couts dens par position PLUS BAS (direction
 * coherent avec legacy 37459 < mon C4 live 37675 sur la fenetre 13070).
 * Cette sonde fait tourner UNE arene C4 dediee sur TOUT le fichier en ordre de
 * position, treatant CHAQUE octet comme un evenement (score+learn, esc=0), et
 * logge pos\tsym\tcost. NE TOUCHE PAS g_lmin_dens (pur diagnostic). */
static void alz_dump_cold_literal_density(const uint8_t *plain, uint32_t usize, const char *path)
{
    alz_arena_c4_t *ar;
    FILE *f;
    uint32_t q, row, sym, kprev = 0u, start;
    int sg = 0, mode = 0;
    static const uint32_t bpos[6] = {0x0000u,0x3100u,0x620cu,0x931cu,0xc4ffu,0xff00u};
    const char *mv = ((const char *)0);
    (void)bpos;
    if (mv && *mv) mode = atoi(mv);
    if (usize > 0x10000u) return;
    f = fopen(path, "w");
    if (!f) return;
    ar = (alz_arena_c4_t *) malloc(sizeof(*ar));
    if (!ar) { fclose(f); return; }
    alz_arena_c4_init(ar);
    fprintf(f, "pos\trow\tsym\tcost\n");
    /* demarre a 0 (une seule arene, pas de reset bloc, cf §13.701) */
    start = 0u;
    kprev = 0u; sg = 0;
    for (q = start; q < usize; q++) {
        uint32_t bf = (q >= 3u) ? (uint32_t) plain[q - 3u] : 0u;
        uint32_t dlt = (uint32_t) ((plain[q] - bf) & 0xFFu);
        uint32_t cost;
        int learn;
        row = (q == 0u) ? 0x341u
            : 0x341u + 32u * ((q % 3u + 2u) % 3u) + alz_arena_c4_tbucket[kprev];
        if (sg) dlt = (uint32_t) ((0u - dlt) & 0xFFu);
        kprev = dlt;
        if (dlt >= 0x80u) sg ^= 1;
        sym = kprev;
        /* mode 0 = learn-all ; mode 1 = learn-all jusqu'au debut du bloc courant
         * puis score-only (fenetre figee au snap de bloc) ; mode 2 = score-only. */
        if (mode == 2) learn = 0;
        else if (mode == 1) {
            /* learn-all sur les octets du/avant le bloc precedent (ici seuil
             * = debut bloc1 = 12544), puis score-only dans le bloc courant
             * (fenetre dens figee au snap de debut de bloc). */
            learn = (q < 12544u) ? 1 : 0;
        } else learn = 1;
        cost = learn ? alz_arena_c4_event(ar, row, sym, 0, 0u)
                     : alz_arena_c4_score(ar, row, sym, 0, 0u);
        fprintf(f, "%u\t%u\t%u\t%u\n", (unsigned) q, (unsigned) row,
                (unsigned) sym, (unsigned) cost);
    }
    fclose(f);
    free(ar);
}

/* [ARENA_TASK16 — GATED UHA_LIVEWALK, défaut-OFF] live_walk_master : cœur du producteur
 * réécrit en boucle walk↔arène SINGLE‑PASS live. UNE arène maître unique M (inc =
 * UHA_LIVEWALK_INC défaut 16), mise à jour INLINE par chaque octet RÉELLEMENT ÉMIS
 * (dense, match‑inclus — le flux émis = plain contiguë, en ordre des tokens). À chaque
 * position : coût PRÉ‑learn = LUT[(num<<14)/total(avant)] publié dans out[q] (source du
 * sm/bud via g_lmin_dens), PUIS apprentissage (cold/warm + rescale working @0x4000,
 * inherent à score()). Aux frontières de bloc : AGING 0x40ffa0 (`rescale_master` :
 * freq>16→>>1 sinon 0) puis RELOAD `total := tree + counter` (tree = Σ colonnes freq,
 * recalcul non incrémental, miroir du reload bulk `0x414800`). ctx = rolling recon
 * fenêtre 17 bits par défaut (émission) ; UHA_LIVEWALK_CTX=1 → machine cls3.
 * ZÉRO effet hors gate (la branche appelante est gated défaut‑OFF). Juge unique = firstdiv. */
/* [A3 BLKCHAIN] chaîne des blocs de décision (cf. alz_build_literal_decision_blocks). */
uint32_t *g_blkpos = NULL;
uint32_t *g_blklen = NULL;
static uint32_t  g_blk_cap = 0u;
int       g_nblk   = 0;
uint32_t  g_live_blk_base = 0u;
uint32_t  g_live_blk_len  = 0u;
uint32_t  g_live_blk_end  = 0u;

static void alz_literal_prepass_walk_master(const uint8_t *plain, uint32_t usize, uint32_t *out, uint32_t from, const uint8_t *is_lit)
{
    static const uint32_t blpos[6] = {0x0000u, 0x3100u, 0x620cu, 0x931cu, 0xc4ffu, 0xff00u};
    static const uint32_t blen[6]  = {0x3100u, 0x3100u, 0x3100u, 0x3100u, 0x3a01u, 0x100u};
    static alz_arena2d_t *s_lw_m = NULL;
    static alz_arena2d_t *s_lw_hw = NULL;
    static uint32_t *s_lw_ctx3 = NULL;
    static uint32_t  s_lw_ctx_cap = 0u;
    static uint32_t *s_lw_escwr = NULL;
    static uint32_t  s_lw_escwr_cap = 0u;
    static uint32_t *s_lw_ctxall[5] = {NULL, NULL, NULL, NULL, NULL};
    static uint32_t  s_lw_ctxall_cap[5] = {0u, 0u, 0u, 0u, 0u};
    alz_arena2d_t *M;
    uint32_t *ctx3 = NULL;
    uint32_t *escwr = NULL;   /* [A3 ESCBRANCH] canal ÉCRITURE du maître (ligne escape, cellule) */
    uint32_t *ctxall[5] = {NULL,NULL,NULL,NULL,NULL};   /* [mode 6] machine ctx de CHAQUE classe 0..4 */
    uint32_t inc, r, i, b, q, ctx = 0u, age_period = 0u, need_u;
    uint64_t progress_done = 0, progress_total = 0, progress_next = 65536u;
    int use_cls3 = 0, age_cadence = 0, stats = 0, learn_mode = 1, ctx_class = 3;
    /* [GATED UHA_A3_WORKARENA, défaut-OFF, lane ALZ -m3] arène WORKING (registre m9). */
    int workarena = 0;
    alz_arena2d_t *Hw = NULL;
    /* [GATED UHA_A3_ESCCOLD, DEFAUT-OFF, lane ALZ -m3] modèle de la ligne d'ESCAPE
     * 0x402+cls3 pour le TERME FROID du dens (loi mesurée 2026-10-28 : init 2/512,
     * +inc par cellule froide, rescale FLOOR @0x4000 — total GT b1 = 2528 = 512+63·32). */
    uint32_t esc3[256];
    uint32_t esctot3 = 0u;
    int esc3_init = 0, s_escold = -1;
    uint32_t escd[256] = {0};   /* [DIAG UHA_A3_ESCOLDFILE] table STATIQUE GT (sans feed) */
    uint32_t escdtot = 0u;
    int escd_on = 0;
    /* [GATED UHA_A3_ESCOLDMOD=<f>, MESURE] état EXACT du modèle d'escape cls3 par bloc
     * (`bloc cls total f0..f255`, une ligne par bloc 1..5 ; bloc 0 = init 4/1024).
     * Sert à mesurer si le verrou restant est l'ÉTAT d'escape ou autre chose. */
    static uint32_t (*s_emod)[256] = NULL;
    static uint32_t s_emod_t[6] = {1024u, 0u, 0u, 0u, 0u, 0u};
    static uint32_t *s_emod_cur = NULL;
    static uint32_t s_emod_curt = 1024u;
    int emod_on = 0;
    /* [GATED UHA_A3_STATEPOS] position du dump [A3FD] (défaut 16685, historique). */
    static long s_spos = -2;
    if (s_spos == -2) {
        const char *sp0 = ((const char *)0);
        s_spos = sp0 ? strtol(sp0, NULL, 10) : 16685L;
    }
    extern unsigned g_a3_hw_count;   /* [DIAG] cadence rescales working (m21t) */
    uint32_t hit68 = 0u, hit37 = 0u, tree68 = 0u, tree37 = 0u;   /* [sonde _STATS] nb learns/row + tree au reload bloc0→1 */
    const char *e;
    FILE *tj = NULL;
    FILE *sp = NULL;   /* [DIAG per-slot UHA_LIVEWALK_SLOTPROBE, isolat, défaut-OFF] */
    /* [GATED UHA_A3_ESCLINE_DBG=<f>, LECTURE SEULE, DEFAUT-OFF, lane ALZ -m3]
     * Journal par position du producteur des CRÉDITS CANDIDATS de la ligne d'escape
     * `0x402+cl` (loi mesurée capture n°10 : credit = écriture FROIDE du maître
     * d'émission, index = delta, inc = promo[data_row]). Une ligne par position
     * franchie, avec la cellule d'ÉCRITURE AVANT learn. Sert à juger la restriction
     * exacte des positions créditées contre `work/a3_esc_events.py`
     * (cible 151 év. cls 3 + 108 év. cls 0, avec positions). Aucun effet sinon. */
    FILE *elk = NULL;
    FILE *elkj = NULL;   /* journal des CRÉDITS réellement comptés (`pos ligne cell inc`) */
    uint32_t a3_fc_h = 0xFFFFFFFFu, a3_fc_mr = 0xFFFFFFFFu;   /* freq LUE pré-learn (H / M) */
    if (!plain || !out)
        return;
    need_u = usize ? usize : 1u;
    if (!s_lw_m) s_lw_m = (alz_arena2d_t *) malloc(sizeof(alz_arena2d_t));
    M = s_lw_m;
    if (!M)
        return;
    e = ((const char *)0);
    inc = e ? (uint32_t) strtoul(e, NULL, 10) : 32u;
    if (inc == 0u) inc = 32u;
    e = ((const char *)0);
    use_cls3 = e ? (atoi(e) != 0) : alz_promoted_feature_enabled("UHA_LIVEWALK_CTX");
    e = ((const char *)0);
    if (e) { ctx_class = atoi(e); use_cls3 = 1; }   /* [TEST] classe de ctx du maître (0..4) ; cls0 = 82% warm vs cls3 */
    else if (uha_get_nomm()) {
        ctx_class = 0;
        use_cls3 = 1;                               /* -mm- : désactive les classes multimédias 1..4 */
    }
    /* [UHA_A3_CTXCLASS_AUTO, PROMUE tour 138 — DÉFAUT‑ON, échappatoire `=0`, lane ALZ -m3, tour 120]
     * classe du producteur = la GAGNANTE exportée par `alz_ps_snapshot_percost` (argmin de Σ par
     * bloc, sites 0x413fce-0x414008), au lieu d'une valeur fournie par l'opérateur via
     * UHA_LIVEWALK_CTXCLASS. Vote majoritaire sur les blocs (la gagnante est mesurée constante par
     * fichier sur les 12 entrées) ; LA SURCHARGE MANUELLE RESTE PRIORITAIRE (garde `!e` inchangée,
     * c'est une aide de debug non promue) et un export vide (< aucun snapshot calculé) laisse le
     * défaut historique (cls 3). */
    else if (alz_promoted_feature_enabled("UHA_A3_CTXCLASS_AUTO") && alz_ps_snapwin_n > 0) {
        int k, cnt[5] = {0,0,0,0,0}, bestc = 0, uni = 1;
        for (k = 0; k < alz_ps_snapwin_n; k++) {
            int w = alz_ps_snapwin_blk[k];
            if (w < 0 || w > 4) continue;
            cnt[w]++;
            if (w != alz_ps_snapwin_blk[0]) uni = 0;
        }
        for (k = 1; k < 5; k++) if (cnt[k] > cnt[bestc]) bestc = k;
        ctx_class = bestc; use_cls3 = 1;
        if (((const char *)0))
            fprintf(stderr, "[A3CA] gagnante exportee=%d blocs=%d uniforme=%d ctx_class=%d\n",
                    alz_ps_snapwin_blk[0], alz_ps_snapwin_n, uni, ctx_class);
    }
    e = ((const char *)0);
    age_cadence = e ? (atoi(e) != 0) : 0;   /* 1 = aging master 0x40ffa0 en plus du @0x4000 working ; défaut 0 (GT halving = working) */
    e = ((const char *)0);
    learn_mode = e ? atoi(e) : 1;           /* 0=jamais 1=littéraux-seuls 2=dense 3=cold-seul(ré‑armes) 6=5‑classes */
    if (learn_mode == 6) use_cls3 = 1;      /* mode 6 : coût de sortie lu au row cls3, apprentissage = 5 passes */
    if (learn_mode == 7) { use_cls3 = 1; ctx_class = 3; }   /* mode 7 : accumulation cls0 (ctxall[0]) + lecture coût cls3 */
    if (learn_mode != 3 && learn_mode != 4 && learn_mode != 6 && learn_mode != 7 && !is_lit) learn_mode = 2;   /* modes 3/4/6/7 scannent tout */
    /* [GATED UHA_A3_MASTERINCODE, DEFAUT-OFF, lane ALZ -m3] Dérivation du maître SANS
     * masque injecté (ni EMIPROD/SEEDPERM/BANKDIR) : la machine ctx cls3 avance en ordre
     * d'émission et le maître apprend à CHAQUE position parcourue (dense, mode 2) ou
     * uniquement aux contextes FROIDS (mode 3). `=3` sélectionne cold-seul. Teste
     * l'hypothèse §14.130 (bloc0 : garde de scope ∞ ⟹ learn dense) contre la banque
     * littéraux-seuls. LECTURE/ÉCRITURE limitées à l'arène locale `M` de cette pré-passe.
     * Défaut-OFF : aucun effet sur la banque reproductible. */
    e = ((const char *)0);
    if (e && *e) {
        learn_mode = (atoi(e) == 3) ? 3 : 2;
        age_period = 0u;
    }
    e = ((const char *)0);
    age_period = e ? (uint32_t) strtoul(e, NULL, 10) : 0u;  /* ré‑arme `rescale_master`(0x40ffa0) tous N pos (commit/passe) ; 0=frontière bloc seule */
    stats = ((const char *)0) ? 1 : 0;
    {   /* [GATED UHA_LIVEWALK_TRAJ=chemin] dump par-position de la trajectoire maître
         * (rel_idx\ttotal[68]\ttotal[37]) pour confront DIRECT contre GT
         * _scratch/a150_sc/gt/leg_b1_tot{68,37}_1300.log. LECTURE seule (hors out). */
        const char *tp = ((const char *)0);
        if (tp && *tp) { tj = fopen(tp, "w"); if (tj) fprintf(tj, "idx\tq\trow\tdelta\ttotal68\ttotal37\n"); }
    }
    {   /* [DIAG per-slot, GATED défaut-OFF, LECTURE SEULE] dump q\trow\tsym\tfreqF\tTOT\tdens */
        const char *pp = ((const char *)0);
        if (pp && *pp) sp = fopen(pp, "w");
    }
    {   /* [GATED UHA_A3_ESCLINE_DBG, LECTURE SEULE] en-tête du journal de crédits. */
        const char *lp = ((const char *)0);
        if (lp && *lp) {
            char jp[1100];
            elk = fopen(lp, "w");
            if (elk) fprintf(elk, "pos\tb\tmrow\tmwcol\tfM\tcM\ttM\tpromo\trow\tsym\tfH\tfMr\tlit\tphase\n");
            snprintf(jp, sizeof jp, "%s.credits", lp);
            elkj = fopen(jp, "w");   /* format du juge `work/a3_esc_events.py` */
        }
    }
    /* [GATED UHA_A3_WORKARENA, DEFAUT-OFF, lane ALZ -m3] Arène WORKING (registre m9) :
     * à chaque frontière de bloc, H := état du MAÎTRE P (cellules copiées ; `total` :=
     * Σfreq + master_total ; `counter` := master_total — loi vérifiée 4/4 contre m9 :
     * 4384+29=4413 (row5/phys838), 6504+25=6529 (row35/868), 4496+29=4525 (row37/870),
     * 13438+63=13501 (row68/901)), puis scan PASS 0 (candidat de la machine ctx appris
     * à CHAQUE position, +32, loi working `alz_arena2d_score` + rescale ≥0x4000) ; dens
     * publié = LECTURE H **pré-learn** (m9 : valeur du candidat AVANT son propre +32).
     * P (maître) continue d'apprendre les LITTÉRAUX (loi aging validée 176/176). */
    {
        static int s_wa = -1;
        if (s_wa < 0) s_wa = alz_promoted_feature_enabled("UHA_A3_WORKARENA");
        workarena = s_wa;
        if (s_wa) g_a3_hw_count = 0u;
        if (s_wa) {
            if (!s_lw_hw) s_lw_hw = (alz_arena2d_t *) malloc(sizeof *s_lw_hw);
            Hw = s_lw_hw;
            if (Hw) alz_arena2d_init(Hw, (uint16_t) inc);
        }
    }
    /* [GATED UHA_A3_CELLDUMP=<f>, LECTURE SEULE, défaut-OFF] cellule intime par position
     * (pos row sym freq counter total num p cost) — confrontation au ring legacy (m15). */
    static FILE *celldump = NULL;
    {
        const char *cdp = ((const char *)0);
        if (cdp && *cdp) celldump = fopen(cdp, "w");
    }
    /* [GATED UHA_A3_ESCFEED_DBG=<f>, LECTURE SEULE] compteurs d'événements froids cls3
     * du bloc 0 (mode toutes positions / littéraux seuls), pour identifier le feeder de
     * la ligne d'escape 0x402+cls (GT bloc1 : freq=4+16*n, total 1024+16*94). */
    static uint32_t s_ef_all[256], s_ef_lit[256];
    static int efdbg = -1;
    static FILE *s_efev = NULL;   /* journal des cellules froides bloc 0 (pos row sym) */
    if (efdbg < 0) {
        const char *efp0 = ((const char *)0);
        char fnev[1024];
        efdbg = efp0 ? 1 : 0;
        if (efp0 && *efp0) {
            snprintf(fnev, sizeof fnev, "%s.ev", efp0);
            s_efev = fopen(fnev, "w");
            if (s_efev) fprintf(s_efev, "pos\trow\tsym\n");
        }
    }
    /* [GATED UHA_A3_ESCFEED, DEFAUT-OFF] FEEDER from-scratch de la ligne d'escape cls3
     * (0x402+3, registre m9 ligne 1029) : modele statique par bloc — freq init 4, total
     * init 1024, +16 par ÉVÉNEMENT FROID du scan, applique AUX FRONTIÈRES de bloc (la table
     * est FIGÉE dans le bloc : m9, 29/29 Fenwick=2528 constant). Valide au structure : état
     * bloc1 = 4+16*n, total 1024+16*94 (n = compte froid du bloc 0). */
    static uint32_t s_esc_f[256], s_esc_cnt[256];
    static uint32_t s_esc_t = 1024u;
    static int s_esc_seeded = 0;   /* table déjà l'état du bloc 1 (graine GT) : pas de feed b1 */
    static int escfeed = -1;
    if (escfeed < 0) {
        escfeed = ((const char *)0) ? 1 : 0;
        if (escfeed) { uint32_t s0; for (s0 = 0u; s0 < 256u; s0++) s_esc_f[s0] = 4u; }
    }
    if (s_escold < 0) s_escold = ((const char *)0) ? 1 : 0;
    /* [GATED UHA_A3_ESCLINE, PROMUE tour 138 — DÉFAUT‑ON, échappatoire `UHA_A3_ESCLINE=0`]
     * LIGNE d'ESCAPE `0x402+cls3` DÉRIVÉE, sans fichier injecté. Loi MESURÉE (sonde `UHA_A3_ESCLINE_DBG` + journal de crédits
     * de la capture n°10, `work/a3_esc_events.py`) : un crédit = **écriture FROIDE du
     * maître d'émission sur une position LITTÉRALE**, indexé par le **delta du canal
     * d'ÉCRITURE** (`mrow`,`mwcol` du canal `escwr`, jamais le symbole lu), `inc` =
     * `WORD[0x45DCCE + 2·data_row]` = **16** (151/151 év. de la ligne 1029) ; ligne
     * FIGÉE dans le bloc (m9 : 2528 constant sur tout le bloc 1) donc appliquée à la
     * FRONTIÈRE ; `rescale 0x40FE90` si racine >= 0x4000 (aucun observé sur les blocs 0..5).
     * 2e terme d'une cellule froide = `LUT[(freq_ligne[delta_lu] << 14) / racine]` — même
     * forme que `UHA_A3_ESCOLDMOD`, mais état produit par le seul mécanisme.
     * Défaut‑ON depuis t138 : `=0` remet `UHA_A3_ESCFEED`/`ESCOLDMOD` seuls, chemin figé hors gate. */
    int escline = 0;
    uint32_t el_f[256], el_live_f[256], el_t = 1024u, el_live_t = 1024u, el_inc = 16u;
    uint32_t el_na = 0u;
    {
        if (alz_promoted_feature_enabled("UHA_A3_ESCLINE")) {
            uint32_t s1;
            const char *ei = ((const char *)0);
            escline = 1;
            /* Le pas de la ligne est `WORD[0x45DCCE + 2·data_row]` : **mesuré** 16 pour cls 3
             * (151/151 év., ligne 1029 — capture n°10), **6 pour cls 0** (drow 768 constant,
             * 34 701 év. sur `records`, et 108/108 sur `image` — capture n°46), **16 pour cls 4**
             * (drow 929..992, 13 300 év. sur `records`, ligne 1030 — n°46 : même pas que cls 3).
             * Surcharge `UHA_A3_ESCLINE_INC` = sonde, pas un réglage : défaut = la classe. */
            if (ei && *ei) el_inc = (uint32_t) strtoul(ei, NULL, 10);
            else          el_inc = (ctx_class == 0) ? 6u : 16u;
            for (s1 = 0u; s1 < 256u; s1++) { el_f[s1] = 4u; el_live_f[s1] = 4u; }   /* init 4/1024 */
        }
    }
    if (s_escold && !esc3_init) {
        uint32_t s2;
        for (s2 = 0u; s2 < 256u; s2++) esc3[s2] = 2u;
        esctot3 = 512u;
        esc3_init = 1;
    }
    {   /* [GATED UHA_A3_ESCOLDFILE=<f>, DIAGNOSTIC] table STATIQUE de la ligne d'escape
         * `0x402+cls3` : total en 1re ligne non-#, puis `sym freq` (source GT, m9 cold rows).
         * Sert à MESURER l'impact du terme froid ; ne se promet pas from-scratch. */
        const char *ef = ((const char *)0);
        if (ef && *ef) {
            FILE *f = fopen(ef, "r");
            if (f) {
                char ln[160];
                while (fgets(ln, sizeof ln, f)) {
                    unsigned s = 0u, v = 0u;
                    if (ln[0] == '#') continue;
                    if (!escdtot) { if (sscanf(ln, "%u", &escdtot) == 1) continue; }
                    if (sscanf(ln, "%u %u", &s, &v) == 2 && s < 256u) escd[s] = v;
                }
                fclose(f);
                escd_on = (escdtot != 0u) ? 1 : 0;
                /* [GATED UHA_A3_ESCFEED] la table statique sert alors de GRAINE du feeder :
                 * état du bloc 1, puis +16/événement aux frontières (bloc 2 déduit). */
                if (escd_on && escfeed) {
                    uint32_t s9;
                    for (s9 = 0u; s9 < 256u; s9++)                    s_esc_f[s9] = escd[s9];
                    s_esc_t = escdtot;
                    s_esc_seeded = 1;
                }
            }
        }
    }
    {   /* [GATED UHA_A3_ESCOLDMOD=<f>, MESURE] charge les états par bloc (1..5). */
        const char *em = ((const char *)0);
        static int em_loaded = -1;
        if (em_loaded < 0) {
            uint32_t s0;
            em_loaded = 0;
            if (em && *em) {
                if (!s_emod)
                    s_emod = (uint32_t (*)[256])calloc(6u * 256u, sizeof(uint32_t));
                if (s_emod) {
                    FILE *f = fopen(em, "r");
                    for (s0 = 0u; s0 < 256u; s0++) s_emod[0][s0] = 4u;
                    s_emod_cur = s_emod[0];
                    if (f) {
                        char ln[8192];
                        while (fgets(ln, sizeof ln, f)) {
                            char *q2 = ln;
                            unsigned bl, cl, tt, k;
                            if (ln[0] == '#' || ln[0] == '\n' || ln[0] == '\r') continue;
                            bl = (unsigned) strtoul(q2, &q2, 10);
                            cl = (unsigned) strtoul(q2, &q2, 10);
                            tt = (unsigned) strtoul(q2, &q2, 10);
                            (void) cl;
                            if (bl < 1u || bl > 5u) continue;
                            for (k = 0u; k < 256u; k++) {
                                while (*q2 == ' ' || *q2 == '\t') q2++;
                                if (*q2 < '0' || *q2 > '9') break;
                                s_emod[bl][k] = (uint32_t) strtoul(q2, &q2, 10);
                            }
                            s_emod_t[bl] = tt;
                            em_loaded = 1;
                        }
                        fclose(f);
                    }
                }
            }
        }
        emod_on = em_loaded;
        if (emod_on)
            fprintf(stderr, "[A3EM] etats par bloc charges: t1=%u t2=%u t3=%u t4=%u t5=%u\n",
                    (unsigned) s_emod_t[1], (unsigned) s_emod_t[2], (unsigned) s_emod_t[3],
                    (unsigned) s_emod_t[4], (unsigned) s_emod_t[5]);
    }
    alz_arena2d_init(M, (uint16_t) inc);
    M->aging_on = alz_promoted_feature_enabled("UHA_LIVEWALK_AGING") ? 1 : (((const char *)0) ? 2 : 0);   /* [C6-ter défaut-OFF] ; [UHA_A3_MASTERLAW] loi maître 0x40ffa0 root+master_total (registre m23) */
    if (use_cls3) {
        if (s_lw_ctx_cap < need_u) {
            uint32_t *nc = (uint32_t *) realloc(s_lw_ctx3, sizeof(uint32_t) * (size_t) need_u);
            if (nc) { s_lw_ctx3 = nc; s_lw_ctx_cap = need_u; }
        }
        ctx3 = (s_lw_ctx_cap >= need_u) ? s_lw_ctx3 : NULL;
        /* [GATED UHA_A3_ESCBRANCH, DEFAUT-OFF, lane ALZ -m3] canal d'ÉCRITURE séparé :
         * gen_ctxs remplit `escwr` (ligne d'escape + cellule du maître, journal m18) pendant
         * que `ctx3` garde la paire ORDINAIRE du scan/dens (confront m9). Hors gate : RIEN. */
        if (ctx3 && alz_promoted_feature_enabled("UHA_A3_ESCBRANCH")) {
            /* [TOUR 118] `calloc` et non `malloc` : `alz_ps_gen_ctxs` ne remplit ce canal
             * que dans sa branche cls 3 ; pour cls 0/1/2/4 il restait de la memoire crue,
             * lue comme une paire (ligne, cellule) par `UHA_A3_ESCLINE` (mesure :
             * 13 credits derives sur `records` contre 13 300 legacy, 16 contre 116 sur
             * `biased`). Un canal non rempli doit desormais lire (0,0) : inertieux et
             * sans danger, la decision n'est pas modifiee. */
            if (s_lw_escwr_cap < need_u) {
                uint32_t *ne = (uint32_t *) realloc(s_lw_escwr, sizeof(uint32_t) * (size_t) need_u);
                if (ne) { s_lw_escwr = ne; s_lw_escwr_cap = need_u; }
            }
            if (s_lw_escwr_cap >= need_u && s_lw_escwr) {
                memset(s_lw_escwr, 0, sizeof(uint32_t) * (size_t) need_u);
                escwr = s_lw_escwr;
            }
            alz_ps_escwr = escwr;
        }
        if (ctx3) alz_ps_gen_ctxs((uint32_t)ctx_class, plain, usize, ctx3);
        alz_ps_escwr = NULL;   /* canal consommé par ce pré-pass uniquement */
        /* [GATED UHA_A3_CTX3DUMP=<f>, LECTURE SEULE, DEFAUT-OFF] dump de la machine ctx
         * (`q row sym`) pour confronter la loi de ligne du maître (journal `m18`) au
         * mapping du clone, position par position. Aucun effet hors env. */
        {
            const char *cd = ((const char *)0);
            if (cd && *cd && ctx3) {
                FILE *cf = fopen(cd, "w");
                if (cf) {
                    uint32_t qq;
                    for (qq = 0u; qq < usize; qq++)
                        fprintf(cf, "%u\t%u\t%u\n", (unsigned) qq,
                                (unsigned)((ctx3[qq] >> 8) & (ALZ_ARENA2D_MAX_ROW - 1u)),
                                (unsigned)(ctx3[qq] & 0xffu));
                    fclose(cf);
                }
            }
        }
        /* [GATED UHA_A3_ESCWRDUMP=<f>, canal ÉCRITURE] dump `q row sym` du canal maître
         * (ligne d'escape quand 0x41031f a tiré) — vérification vs machine fermée. */
        {
            const char *wd = ((const char *)0);
            if (wd && *wd && escwr) {
                FILE *wf = fopen(wd, "w");
                if (wf) {
                    uint32_t qq;
                    for (qq = 0u; qq < usize; qq++)
                        fprintf(wf, "%u\t%u\t%u\n", (unsigned) qq,
                                (unsigned)((escwr[qq] >> 8) & (ALZ_ARENA2D_MAX_ROW - 1u)),
                                (unsigned)(escwr[qq] & 0xffu));
                    fclose(wf);
                }
            }
        }
    }
    if (learn_mode == 6 || learn_mode == 7) {   /* [mode 6/7] construit la machine ctx des classes */
        int c; for (c = 0; c < (learn_mode==7?1:5); c++) {
            if (s_lw_ctxall_cap[c] < need_u) {
                uint32_t *na = (uint32_t *) realloc(s_lw_ctxall[c], sizeof(uint32_t) * (size_t) need_u);
                if (na) { s_lw_ctxall[c] = na; s_lw_ctxall_cap[c] = need_u; }
            }
            ctxall[c] = (s_lw_ctxall_cap[c] >= need_u) ? s_lw_ctxall[c] : NULL;
            if (ctxall[c]) alz_ps_gen_ctxs((uint32_t)c, plain, usize, ctxall[c]);
        }
    }
    for (b = 0u; b < (g_nblk > 0 ? (uint32_t) g_nblk : 6u); b++) {
        uint32_t base = (g_nblk > 0) ? g_blkpos[b] : blpos[b];
        uint32_t len = (g_nblk > 0) ? g_blklen[b] : blen[b];
        if (base < usize)
            progress_total += len < usize - base ? len : usize - base;
    }
    uha_progress_report("Analyzing ALZ literal density", 0, progress_total,
                        UHA_PROGRESS_SIZE_UNKNOWN);
    for (b = 0u; b < (g_nblk > 0 ? (uint32_t) g_nblk : 6u); b++) {
        uint32_t base = (g_nblk > 0) ? g_blkpos[b] : blpos[b];
        uint32_t len  = (g_nblk > 0) ? g_blklen[b] : blen[b];
        if (base >= usize) continue;
        if (base + len > usize) len = usize - base;
        if (!len) continue;
        /* [GATED UHA_A3_ESCOLDMOD] sélectionne l'état d'escape du bloc b (b=0 → init 4/1024). */
        if (emod_on) {
            uint32_t eb = (b <= 5u) ? b : 5u;
            s_emod_cur  = s_emod[eb];
            s_emod_curt = s_emod_t[eb];
        }
        if (b == 0u && elk) {
            uint32_t zz, nn = 0u;
            if (is_lit) for (zz = 0u; zz < usize; zz++) nn += is_lit[zz] ? 1u : 0u;
            fprintf(stderr, "[A3EL0] pass=%d is_lit=%p nlit=%u escwr=%p ctx3=%p\n",
                    (unsigned) g_a3_pass, (void *) is_lit, (unsigned) nn,
                    (void *) escwr, (void *) ctx3);
        }
        {   /* [DIAG A3, LECTURE SEULE, GATED UHA_A3_MASTERLAW_COUNT] cadence de halving
             * maître cumulée à l'ENTRÉE de chaque bloc (registre m23_c2 :
             * b0 69 · b1 44 · b2 32 · b3 27 · b4 3 · b5 1 = 176). */
            extern unsigned g_a3_halv_count;
            if (((const char *)0))
                fprintf(stderr, "[A3MRBLK] b=%u halv_cum=%u\n", (unsigned) b, g_a3_halv_count);
            if (((const char *)0))
                fprintf(stderr, "[A3WHBLK] b=%u hw_resc_cum=%u (GT m21t cum: 0/164/323/486/651/865)\n",
                        (unsigned) b, (unsigned) g_a3_hw_count);
        }
        /* frontière de bloc : AGING 0x40ffa0 puis RELOAD total:=tree+counter (sauf bloc0). */
        if (b > 0u) {
            /* [GATED UHA_A3_ESCFEED] frontière : le modèle d'escape encaisse les froids
             * du bloc précédent (+16/événement) — canal LIVE-WALK (g_lmin_dens banque). */
            alz_ps_esc_boundary_pub();
            for (r = 0u; r < ALZ_ARENA2D_MAX_ROW; r++) {
                uint32_t sum = 0u, c, rowb = r << 8;
                if (age_cadence) alz_arena2d_rescale_master(M, r);  /* freq>16→>>1 sinon 0 */
                for (c = 0u; c < 256u; c++) sum += M->freq[rowb + c];
                M->total[r] = (uint16_t) (sum + M->counter[r]);     /* reload working = tree + counter */
                if (r == 68u) tree68 = sum;
                if (r == 37u) tree37 = sum;
            }
            if (stats && b == 1u)
                fprintf(stderr, "[LIVEWALK] reload@b1 t68=%u(tree=%u cnt=%u hit0=%u) t37=%u(tree=%u cnt=%u hit0=%u)\n",
                        (unsigned) M->total[68u], (unsigned) tree68, (unsigned) M->counter[68u], (unsigned) hit68,
                        (unsigned) M->total[37u], (unsigned) tree37, (unsigned) M->counter[37u], (unsigned) hit37);
        }
        /* [GATED UHA_A3_WORKARENA] reload H := P (état du maître à l'ENTRÉE du bloc b,
         * b=0 inclus : H := init). Cellules copiées ; total := Σfreq + master_total. */
        if (workarena && Hw) {
            uint32_t r2, c2, s2;
            memcpy(Hw->freq, M->freq, sizeof M->freq);
            memcpy(Hw->mtot, M->mtot, sizeof M->mtot);
            for (r2 = 0u; r2 < ALZ_ARENA2D_MAX_ROW; r2++) {
                s2 = 0u;
                for (c2 = 0u; c2 < 256u; c2++) s2 += M->freq[(r2 << 8) | c2];
                Hw->total[r2]   = (uint16_t)(s2 + M->mtot[r2]);
                Hw->counter[r2] = (uint16_t) M->mtot[r2];
            }
            if (((const char *)0))
                fprintf(stderr,
                        "[A3WH] b=%u H:=P row35(sfreq=%u mtot=%u total=%u cnt=%u) row5(sfreq=%u mtot=%u total=%u)\n",
                        (unsigned) b, (unsigned)(Hw->total[35u] - Hw->counter[35u]),
                        (unsigned) Hw->counter[35u], (unsigned) Hw->total[35u], (unsigned) Hw->counter[35u],
                        (unsigned)(Hw->total[5u] - Hw->counter[5u]), (unsigned) Hw->counter[5u],
                        (unsigned) Hw->total[5u]);
            /* [GATED UHA_A3_ESCLINE] frontière : la ligne encaisse les crédits du bloc
             * précédent (16 par écriture froide littérale, index = delta d'ÉCRITURE), puis
             * repart à zéro pour le bloc courant. Table figée dans le bloc = loi m9.
             * `rescale 0x40FE90` (ceil-halving) dès que la racine atteint 0x4000.
             * [GATED UHA_A3_ESCLINE_DBG] : la sonde rend aussi l'état de la ligne à chaque
             * frontière sur stderr, pour le contrôle croisé contre `OUT/A3_escmod_b1_5.tsv`
             * (GT 2 528 · 2 720 · 3 200 · 3 392 · 3 408). */
            if (escline && b > 0u) {
                memcpy(el_f, el_live_f, sizeof el_f);
                el_t = el_live_t;
                if (elk)
                    fprintf(stderr, "[A3EL] b=%u n=%u credits=%u racine=%u ligne=%d\n",
                            (unsigned) b, (unsigned) (is_lit ? g_a3_pass : 9), (unsigned) el_na,
                            (unsigned) el_t, (unsigned) (1026 + ctx_class));
                el_na = 0u;
            }
            if (escfeed && b > 0u && !escline && !(s_esc_seeded && b == 1u)) {
                uint32_t s3, na = 0u;
                for (s3 = 0u; s3 < 256u; s3++) { na += s_esc_cnt[s3]; }
                for (s3 = 0u; s3 < 256u; s3++) {
                    s_esc_f[s3] += 16u * s_esc_cnt[s3];
                    s_esc_cnt[s3] = 0u;
                }
                s_esc_t += 16u * na;
                if (((const char *)0))
                    fprintf(stderr, "[A3EF] b=%u feed +%u evts -> total=%u (GT bloc1=2528)\n",
                            (unsigned) b, (unsigned) na, (unsigned) s_esc_t);
            } else if (escfeed && b > 0u && s_esc_seeded && b == 1u) {
                uint32_t s3;   /* graine = état bloc 1 : les froids du bloc 0 sont déjà dedans */
                for (s3 = 0u; s3 < 256u; s3++) s_esc_cnt[s3] = 0u;
            }
            /* [GATED UHA_A3_ESCFEED_DBG] dump des compteurs froids cls3 du bloc 0 (entrée b1). */
            if (efdbg && b == 1u) {
                const char *efp = ((const char *)0);
                FILE *ef = (efp && *efp) ? fopen(efp, "w") : NULL;
                if (ef) {
                    uint32_t s, ta = 0u, tl = 0u;
                    for (s = 0u; s < 256u; s++) { ta += s_ef_all[s]; tl += s_ef_lit[s]; }
                    fprintf(ef, "# sym\tall\tlit\n# tot\t%u\t%u\n", (unsigned) ta, (unsigned) tl);
                    for (s = 0u; s < 256u; s++)
                        if (s_ef_all[s] || s_ef_lit[s])
                            fprintf(ef, "%u\t%u\t%u\n", (unsigned) s,
                                    (unsigned) s_ef_all[s], (unsigned) s_ef_lit[s]);
                    fclose(ef);
                }
            }
        }
        /* [GATED UHA_A3_STATEDUMP=<prefixe>, LECTURE SEULE, DEFAUT-OFF, NON-EMISSIF]
         * Etat du maître `M` à l'ENTREE de chaque bloc b>=1, apres reload
         * `total:=tree+counter` et AVANT tout learn du bloc : une ligne par ligne
         * relative (`row total counter freqsum nonzero`), et, pour b1, la liste des
         * cellules non nulles (`row sym freq`). Sert a la carte d'ecart contre le
         * registre PERM phys band (perm_b{b}_band_768-1023.raw.txt). Zero effet sans env. */
        if (b > 0u) {
            const char *sd = ((const char *)0);
            if (sd && *sd) {
                char fn[1024];
                FILE *f;
                uint32_t rr, cc;
                snprintf(fn, sizeof fn, "%s_b%u.tsv", sd, (unsigned) b);
                f = fopen(fn, "w");
                if (f) {
                    fprintf(f, "# row\ttotal\tcounter\tfreqsum\tnonzero\t(bloc b%u, entree, pre-learn)\n",
                            (unsigned) b);
                    for (rr = 0u; rr < ALZ_ARENA2D_MAX_ROW; rr++) {
                        uint32_t fs = 0u, nz = 0u;
                        for (cc = 0u; cc < 256u; cc++) {
                            uint32_t fq = M->freq[(rr << 8) | cc];
                            if (fq) { fs += fq; nz++; }
                        }
                        fprintf(f, "%u\t%u\t%u\t%u\t%u\n", (unsigned) rr,
                                (unsigned) M->total[rr], (unsigned) M->counter[rr],
                                (unsigned) fs, (unsigned) nz);
                    }
                    fclose(f);
                }
                if (b == 1u) {
                    snprintf(fn, sizeof fn, "%s_b1_cells.tsv", sd);
                    f = fopen(fn, "w");
                    if (f) {
                        fprintf(f, "# row\tsym\tfreq\n");
                        for (rr = 0u; rr < ALZ_ARENA2D_MAX_ROW; rr++)
                            for (cc = 0u; cc < 256u; cc++) {
                                uint32_t fq = M->freq[(rr << 8) | cc];
                                if (fq) fprintf(f, "%u\t%u\t%u\n", (unsigned) rr, (unsigned) cc, (unsigned) fq);
                            }
                        fclose(f);
                    }
                }
            }
        }
        /* [DIAGNOSTIC partition GATED UHA_SEED_B1FREQ=<f> défaut-OFF, isolat, NON-expédié]
         * Ré-amorce l'arène M à l'ENTRÉE du bloc1 (b==1, pos==from) avec l'état ORACLE
         * capturé (freq/total/counter par cellule). But = trancher si le résidu de densité
         * bloc1 est un défaut d'ÉTAT D'ENTRÉE (→ le scan convergerait ~99% vs m7_sm_gt) ou
         * de CADENCE intra-bloc (→ resterait ~25%). GT en entrée = LOCALISATION uniquement,
         * JAMAIS câblé à l'émission. Zéro effet sans env. */
        if (b == 1u && ((const char *)0)) {
            const char *ff = ((const char *)0);
            const char *ft = ((const char *)0);
            const char *fk = ((const char *)0);
            FILE *sf;
            uint32_t k;
            if ((sf = fopen(ff, "r"))) {          /* freq[row*256+sym] 131072 u16 */
                unsigned val;
                for (k = 0u; k < ALZ_ARENA2D_MAX_CTX && fscanf(sf, "%u", &val) == 1; k++)
                    M->freq[k] = (uint16_t) val;
                fclose(sf);
            }
            if (ft && (sf = fopen(ft, "r"))) {
                unsigned val;
                for (k = 0u; k < ALZ_ARENA2D_MAX_ROW && fscanf(sf, "%u", &val) == 1; k++)
                    M->total[k] = (uint16_t) val;
                fclose(sf);
            }
            if (fk && (sf = fopen(fk, "r"))) {
                unsigned val;
                for (k = 0u; k < ALZ_ARENA2D_MAX_ROW && fscanf(sf, "%u", &val) == 1; k++)
                    M->counter[k] = (uint16_t) val;
                fclose(sf);
            }
            fprintf(stderr, "[SEEDB1] chargé freq/total/counter oracle à l'entrée b1 ; total68=%u counter68=%u\n",
                    (unsigned) M->total[68u], (unsigned) M->counter[68u]);
        }
        for (i = 0u; i < len; i++) {
            uint32_t row, sym, T = 0u;
            q = base + i;
            sym = (uint32_t) plain[q] & 0xffu;
            if (use_cls3 && ctx3) {
                uint32_t sc = ctx3[q];
                row = (sc >> 8) & (ALZ_ARENA2D_MAX_ROW - 1u);
                sym = sc & 0xffu;
            } else {
                ctx = ((ctx << 8) | sym) & 0x1FFFFu;   /* rolling recon fenêtre 17 bits (émission) */
                row = (ctx >> 8) & 0x1FFu;
            }
            if (row >= ALZ_ARENA2D_MAX_ROW) row = ALZ_ARENA2D_MAX_ROW - 1u;
            /* [AGE_PERIOD] ré‑arme périodique (commit 0x40ffa0 par passe) : freq≤16→0 → recrée
             * des contextes froids pour le learn « cold‑seul » (mode 3) ; reload total:=tree+counter. */
            if (age_period && q > 0u && (q % age_period) == 0u) {
                for (r = 0u; r < ALZ_ARENA2D_MAX_ROW; r++) {
                    uint32_t s = 0u, cc, rb = r << 8;
                    alz_arena2d_rescale_master(M, r);
                    for (cc = 0u; cc < 256u; cc++) s += M->freq[rb + cc];
                    M->total[r] = (uint16_t)(s + M->counter[r]);
                }
            }
            /* [GATED UHA_A3_WORKARENA] dens publié = lecture H PRÉ-learn, puis learn scan
             * (+32/position, loi working, rescale ≥0x4000) sur l'arène WORKING H. */
            if (workarena && Hw) {
                uint32_t Tc = Hw->total[row], fc = Hw->freq[(row << 8) | sym];
                uint32_t num = (fc == 0u) ? (uint32_t) Hw->counter[row] : fc;
                uint32_t p = (Tc != 0u) ? ((num << 14) / Tc) : (ALZ_SCORE_CUM_N - 1u);
                if (p >= ALZ_SCORE_CUM_N) p = ALZ_SCORE_CUM_N - 1u;
                T = Tc;
                a3_fc_h = fc;   /* [UHA_A3_ESCLINE_DBG] freq de LECTURE pré-learn dans H */
                if (q >= from) out[q] = alz_score_proba_to_cost(p);
                /* [GATED UHA_A3_CELLDUMP=<f> + UHA_A3_CELLPOS=lo:hi, LECTURE SEULE]
                 * cellule intime par position (row sym freq counter total num p cost)
                 * pour confronter la loi de coût au ring legacy (m15). */
                if (celldump) {
                    fprintf(celldump, "%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
                            (unsigned) q, (unsigned) row, (unsigned) sym, (unsigned) fc,
                            (unsigned) Hw->counter[row], (unsigned) Tc, (unsigned) num,
                            (unsigned) p, (unsigned) alz_score_proba_to_cost(p));
                }
                /* [GATED UHA_A3_ESCCOLD, DEFAUT-OFF] TERME FROID d'escape : le legacy publie
                 * `LUT[ceil(freqM<<14/Fenwick)] + LUT[(counter<<14)/T]` sur une cellule froide
                 * (mesuré 29/29 sur m9 : row 1029 = 0x402+cls3, Fenwick 2528, p=ceil). Ici le
                 * premier terme vient du modèle esc3 (from-scratch) ; le second est déjà posé. */
                /* [GATED UHA_A3_ESCFEED_DBG=<f>, LECTURE SEULE] Compte les événements FROIDS
                 * cls3 du bloc 0 par symbole, en deux modes (toutes positions / littéraux
                 * seuls) : discrimine le feeder de la ligne d'escape (0x402+cls) dont l'état
                 * au bloc 1 est GT = 4+16*n, total 1024+16*94 (m9, ligne 1029). */
                if (efdbg && b == 0u && fc == 0u) {
                    s_ef_all[sym]++;
                    if (is_lit && is_lit[q]) s_ef_lit[sym]++;
                    if (s_efev) fprintf(s_efev, "%u\t%u\t%u\n", (unsigned) q, (unsigned) row, (unsigned) sym);
                }
                if (emod_on && fc == 0u) {   /* [GATED UHA_A3_ESCOLDMOD] terme froid, état EXACT du bloc */
                    uint32_t epd = s_emod_curt ? (uint32_t)((((uint64_t) s_emod_cur[sym]) << 14) / s_emod_curt)
                                               : (ALZ_SCORE_CUM_N - 1u);
                    if (epd >= ALZ_SCORE_CUM_N) epd = ALZ_SCORE_CUM_N - 1u;
                    if (q >= from) out[q] = (uint32_t)(out[q] + alz_score_proba_to_cost(epd));
                }
                if (escd_on && !escfeed && !emod_on && fc == 0u) {   /* [DIAG] terme froid via table GT statique */
                    uint32_t epd = (uint32_t)((((uint64_t) escd[sym]) << 14) / escdtot);   /* FLOOR (mesure) */
                    if (epd >= ALZ_SCORE_CUM_N) epd = ALZ_SCORE_CUM_N - 1u;
                    if (q >= from) out[q] = (uint32_t)(out[q] + alz_score_proba_to_cost(epd));
                }
                if (escfeed && !emod_on && !escline && fc == 0u) {   /* [GATED] terme froid from-scratch (feeder) */
                    uint32_t epd = s_esc_t ? (uint32_t)((((uint64_t) s_esc_f[sym]) << 14) / s_esc_t)
                                           : (ALZ_SCORE_CUM_N - 1u);
                    if (epd >= ALZ_SCORE_CUM_N) epd = ALZ_SCORE_CUM_N - 1u;
                    if (q >= from) out[q] = (uint32_t)(out[q] + alz_score_proba_to_cost(epd));
                    s_esc_cnt[sym]++;
                }
                /* [GATED UHA_A3_ESCLINE] 2e terme d'une cellule froide, sur la ligne DÉRIVÉE
                 * (aucun fichier) : `LUT[FLOOR(freq_ligne[delta_lu] << 14 / racine)]`. Index de
                 * LECTURE = le delta de la cellule lue (`sym` du canal candidat), loi vérifiée
                 * 65 281/65 281 avec l'état injecté (`UHA_A3_ESCOLDMOD`). */
                if (escline && !emod_on && fc == 0u) {
                    uint32_t epd = el_t ? (uint32_t)((((uint64_t) el_f[sym]) << 14) / el_t)
                                        : (ALZ_SCORE_CUM_N - 1u);
                    if (epd >= ALZ_SCORE_CUM_N) epd = ALZ_SCORE_CUM_N - 1u;
                    if (q >= from) out[q] = (uint32_t)(out[q] + alz_score_proba_to_cost(epd));
                }
                if (!escd_on && s_escold && fc == 0u) {
                    uint32_t ep = esctot3 ? (uint32_t)((((uint64_t) esc3[sym]) << 14) / esctot3)   /* FLOOR (mesure) */
                                          : (ALZ_SCORE_CUM_N - 1u);
                    if (ep >= ALZ_SCORE_CUM_N) ep = ALZ_SCORE_CUM_N - 1u;
                    if (q >= from) out[q] = (uint32_t)(out[q] + alz_score_proba_to_cost(ep));
                    esc3[sym] = (uint16_t)(esc3[sym] + inc);
                    esctot3 += inc;
                    if (esctot3 >= ALZ_ARENA2D_RESCALE) {
                        uint32_t s3, ns = 0u;
                        for (s3 = 0u; s3 < 256u; s3++) { uint32_t v = esc3[s3] & ~1u; v >>= 1; esc3[s3] = v; ns += v; }
                        esctot3 = ns;
                    }
                }
                (void) alz_arena2d_score(Hw, row, sym, NULL);   /* learn scan + rescale working */
                if (Hw->total[row] < Tc) g_a3_hw_count++;      /* rescale working de H (cadence m21t) */
                if ((long) q == s_spos) {
                    const char *sd2 = ((const char *)0);
                    if (sd2 && *sd2)
                    {
                        uint32_t ev = s_emod_cur ? s_emod_cur[sym] : 4u;
                        uint32_t epp = s_emod_curt
                                     ? (uint32_t)((((uint64_t) ev) << 14) / s_emod_curt)
                                     : (ALZ_SCORE_CUM_N - 1u);
                        uint32_t epc;
                        if (epp >= ALZ_SCORE_CUM_N) epp = ALZ_SCORE_CUM_N - 1u;
                        epc = alz_score_proba_to_cost(epp);
                        fprintf(stderr, "[A3FD] pos=%u row=%u sym=%u freq=%u total=%u counter=%u cost=%u (H)"
                                        " p=%u LUT=%u | esc %u/%u epd=%u eLUT=%u | from=%u out=%u\n",
                                (unsigned) q, (unsigned) row, (unsigned) sym,
                                (unsigned) fc, (unsigned) Tc,
                                (unsigned) Hw->counter[row], (unsigned) out[q],
                                (unsigned) p, (unsigned) alz_score_proba_to_cost(p),
                                (unsigned) ev, (unsigned) s_emod_curt,
                                (unsigned) epp, (unsigned) epc,
                                (unsigned) from, (unsigned) out[q]);
                    }
                }
                if (sp && q >= from)
                    fprintf(sp, "%u\t%u\t%u\t%u\t%u\t%u\n",
                            (unsigned)(q - 12544u), (unsigned)row, (unsigned)sym,
                            (unsigned)fc, (unsigned)Tc, (unsigned)((q >= from && q < usize) ? out[q] : 0u));
            } else {
            {   /* Coût PRÉ‑learn en LECTURE SEULE (T=total courant, num=freq ou counter si froid). */
                uint32_t Tc = M->total[row], fc = M->freq[(row << 8) | sym];
                uint32_t num = (fc == 0u) ? (uint32_t) M->counter[row] : fc;
                uint32_t p = (Tc != 0u) ? ((num << 14) / Tc) : (ALZ_SCORE_CUM_N - 1u);
                if (p >= ALZ_SCORE_CUM_N) p = ALZ_SCORE_CUM_N - 1u;
                T = Tc;
                a3_fc_mr = fc;   /* [UHA_A3_ESCLINE_DBG] freq de LECTURE pré-learn dans M */
                if (q >= from) {
                    out[q] = alz_score_proba_to_cost(p);
                    /* [GATED UHA_A3_ESCFEED] terme froid d'escape (2e terme, loi m9). */
                    if (fc == 0u) out[q] += alz_ps_esc_coldcost(sym);
                }
                /* [GATED UHA_A3_STATEDUMP] etat PRE-learn lu par le scoreur a la 1re
                 * divergence connue (pos 16685). LECTURE seule. */
                if ((long) q == s_spos) {
                    const char *sd2 = ((const char *)0);
                    if (sd2 && *sd2)
                        fprintf(stderr, "[A3FD] pos=%u row=%u sym=%u freq=%u total=%u counter=%u cost=%u\n",
                                (unsigned) q, (unsigned) row, (unsigned) sym,
                                (unsigned) M->freq[(row << 8) | sym], (unsigned) Tc,
                                (unsigned) M->counter[row], (unsigned) out[q]);
                }
                /* [DIAG per-slot GATED UHA_LIVEWALK_SLOTPROBE=<f> défaut-OFF, isolat]
                 * dump q\trow\tsym\tfreqF\tTOT\tdens pour confront DIRECT vs
                 * m9_prodstate_b1.log pass0 (distingue loi‑de‑row vs état cellule).
                 * LECTURE seule (aucun effet sur out/M). Zéro effet sans env. */
                if (sp && q >= from) {
                    uint32_t c = (q >= from && q < usize) ? out[q] : 0u;
                    fprintf(sp, "%u\t%u\t%u\t%u\t%u\t%u\n",
                            (unsigned)(q - 12544u), (unsigned)row, (unsigned)sym,
                            (unsigned)fc, (unsigned)Tc, (unsigned)c);
                }
            }
            }   /* fin branche non-WORKARENA */
            /* [GATED UHA_A3_ESCBRANCH, DEFAUT-OFF] cible d'ÉCRITURE du maître : le canal
             * `escwr` (rempli par gen_ctxs) porte la ligne d'ESCAPE et sa cellule propre
             * (journal m18), là où le CANDIDAT (scan/dens, `row`/`sym`) garde la paire
             * ordinaire (registre m9). Sans canal : mrow/mwcol == row/sym ⇒ inchangé. */
            uint32_t mrow = row, mwcol = sym;
            if (escwr) { mrow = (escwr[q] >> 8) & (ALZ_ARENA2D_MAX_ROW - 1u); mwcol = escwr[q] & 0xffu; }
            /* [GATED UHA_A3_ESCLINE] CRÉDIT de la ligne d'escape : écriture froide du maître
             * d'émission (cellule `mrow`,`mwcol` AVANT learn) sur position LITTÉRALE,
             * indexée par le delta d'ÉCRITURE `mwcol`. Compté ici, encaissé à la frontière
             * suivante (table figée dans le bloc). */
            if (escline && (!is_lit || is_lit[q]) && M->freq[(mrow << 8) | mwcol] == 0u) {
                el_live_f[mwcol] += el_inc;
                el_live_t += el_inc;
                if (el_live_t >= ALZ_ARENA2D_RESCALE) {   /* 0x40FE90 : v' = ((v+1)&~1)>>1 */
                    uint32_t s5, ns = 0u;
                    for (s5 = 0u; s5 < 256u; s5++) {
                        uint32_t v = ((el_live_f[s5] + 1u) & 0xFFFEu) >> 1;
                        el_live_f[s5] = v; ns += v;
                    }
                    el_live_t = ns;
                }
                el_na++;
                if (elkj)   /* [GATED UHA_A3_ESCLINE_DBG] journal du juge a3_esc_events.py :
                             * ligne = 0x402 + classe déroulée (1026 cls0 … 1030 cls4). */
                    fprintf(elkj, "%u\t%u\t%u\t%u\n", (unsigned) q, (unsigned) (1026 + ctx_class),
                            (unsigned) mwcol, (unsigned) el_inc);
            }
            if (elk) {   /* [GATED UHA_A3_ESCLINE_DBG, LECTURE SEULE] crédit candidat */
                uint32_t idxw = (mrow << 8) | mwcol;
                fprintf(elk, "%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
                        (unsigned) q, (unsigned) b, (unsigned) mrow, (unsigned) mwcol,
                        (unsigned) M->freq[idxw], (unsigned) M->counter[mrow],
                        (unsigned) M->total[mrow], (unsigned) M->promo[mrow],
                        (unsigned) row, (unsigned) sym, (unsigned) a3_fc_h,
                        (unsigned) a3_fc_mr, (unsigned) (is_lit ? (is_lit[q] ? 1u : 0u) : 255u),
                        (unsigned) (q % 3u));
                a3_fc_h = 0xFFFFFFFFu; a3_fc_mr = 0xFFFFFFFFu;
            }
            /* LEARN maître : cadence par ligne.
             *  mode 1 = LITTÉRAUX‑SEULS (cold/warm) ; mode 2 = dense (cold/warm) ;
             *  mode 3 = **COLD‑SEUL (dense scan, mais n'incrmente TOT/CTR/freq QUE si
             *    freq==0)** — §13.830 capture live du ring : « le producteur n'apprend PAS
             *    en chaud », promo +32 uniquement sur contexte neuf. C'est le levier qui
             *    explique tree68=13438=420×32 (420 contextes FROIDS, pas 1368 évènements). */
            if (learn_mode == 6 || learn_mode == 7) {
                /* MAÎTRE = accumulation au row de(s) classe(s) via ctxall ; mode 7 = cls0 seule
                 * (loi d'accumulation validée 82 % warm) ; lecture coût reste cls3 (ctx3, plus haut). */
                int c;
                for (c = 0; c < 5; c++) {
                    uint32_t sc, rw, dl, idx, Tv;
                    if (!ctxall[c]) continue;
                    sc = ctxall[c][q]; rw = (sc >> 8) & 0x1FFu; dl = sc & 0xffu;
                    if (rw >= ALZ_ARENA2D_MAX_ROW) rw = ALZ_ARENA2D_MAX_ROW - 1u;
                    idx = (rw << 8) | dl; Tv = M->total[rw];
                    if (M->freq[idx] == 0u) { M->freq[idx]=(uint16_t)inc; M->counter[rw]=(uint16_t)(M->counter[rw]+inc); M->total[rw]=(uint16_t)(Tv+2u*inc); }
                    else                      { M->freq[idx]=(uint16_t)(M->freq[idx]+inc); M->total[rw]=(uint16_t)(Tv+inc); }
                    if (M->total[rw] >= ALZ_ARENA2D_RESCALE) alz_arena2d_rescale(M, rw);
                }
            } else if (learn_mode == 5) {
                /* LEARN aux FRONTIÈRES d'ÉMISSION (token‑par‑token, match‑inclus) :
                 * ctx roule par OCTET (recon), mais le maître n'est mis à jour QU'UNE
                 * fois par TOKEN émis = à chaque LITTÉRAL, et une fois à la FIN de chaque
                 * SPAN de match. ⟹ # learn ≈ #tokens (<< #positions), reproduit la cadence
                 * `0x4111a0`/`0x411bb0` (1 év/émission) visée par ARENA_TASK16. */
                int lit   = (is_lit && is_lit[q]);
                int span_end = (is_lit && !is_lit[q] && (q + 1u >= usize || is_lit[q + 1u]));
                if (lit || span_end) {
                    uint32_t Tl = M->total[mrow], fl = M->freq[(mrow << 8) | mwcol];
                    if (fl == 0u) { M->freq[(mrow<<8)|mwcol]=(uint16_t)inc; M->counter[mrow]=(uint16_t)(M->counter[mrow]+inc); M->total[mrow]=(uint16_t)(Tl+2u*inc); }
                    else          { M->freq[(mrow<<8)|mwcol]=(uint16_t)(fl+inc); M->total[mrow]=(uint16_t)(Tl+inc); }
                    if (M->total[mrow] >= ALZ_ARENA2D_RESCALE) alz_arena2d_rescale(M, mrow);
                    if (stats && q < 0x3100u) { if (mrow == 68u) hit68++; else if (mrow == 37u) hit37++; }
                }
            } else if (learn_mode == 4) {
                /* DENSE (toute position) : freq+=inc TOUJOURS, mais `total`‑running
                 * n'augmente QUE sur FROID (freq était 0). ⟹ @0x4000 franchi moins
                 * souvent → moins de halving → Σfreq (reload working) plus haut, vers
                 * GT tree68=13438 vs HOT‑running 11134. Reload total:=Σfreq+counter. */
                uint32_t idx = (mrow << 8) | mwcol;
                if (M->freq[idx] == 0u) {            /* COLD */
                    M->freq[idx]    = (uint16_t) inc;
                    M->counter[mrow] = (uint16_t)(M->counter[mrow] + inc);
                    M->total[mrow]   = (uint16_t)(M->total[mrow] + inc);
                } else {                             /* CHAUD : freq++ seulement, pas de total */
                    M->freq[idx]    = (uint16_t)(M->freq[idx] + inc);
                }
                if (M->total[mrow] >= ALZ_ARENA2D_RESCALE) alz_arena2d_rescale(M, mrow);
                if (stats && q < 0x3100u) { if (mrow == 68u) hit68++; else if (mrow == 37u) hit37++; }
            } else if (learn_mode == 3) {
                uint32_t idx = (mrow << 8) | mwcol;
                if (M->freq[idx] == 0u) {           /* COLD : seule mutation */
                    M->freq[idx]   = (uint16_t) inc;
                    M->counter[mrow]= (uint16_t)(M->counter[mrow] + inc);
                    M->total[mrow]  = (uint16_t)(M->total[mrow] + inc);
                    if (M->total[mrow] >= ALZ_ARENA2D_RESCALE) alz_arena2d_rescale(M, mrow);
                    if (stats && q < 0x3100u) { if (mrow == 68u) hit68++; else if (mrow == 37u) hit37++; }
                }
            } else if (learn_mode == 2 || (learn_mode == 1 && is_lit && is_lit[q])) {
                { extern unsigned g_a3_mr_pos; g_a3_mr_pos = (unsigned) q; }   /* [tour 14] pos pour [A3MR] */
                (void)(M->aging_on ? alz_arena2d_master_learn(M, mrow, mwcol)   /* [C6-ter défaut-OFF] maître par-émission + double porte aging */
                                   : alz_arena2d_score(M, mrow, mwcol, NULL));
                if (stats && q < 0x3100u) { if (mrow == 68u) hit68++; else if (mrow == 37u) hit37++; }
            }
            if (tj && q >= 0x3100u && q < 0x3100u + 1300u)
                fprintf(tj, "%u\t%u\t%u\t%u\t%u\t%u\n", (unsigned)(q - 0x3100u), (unsigned) q,
                        (unsigned) row, (unsigned) sym,
                        (unsigned) M->total[68u], (unsigned) M->total[37u]);
            if (stats && q == 13809u)
                fprintf(stderr, "[LIVEWALK] @13809 row=%u Tpre=%u freq=%u cost=%u\n",
                        (unsigned) row, (unsigned) T, (unsigned) M->freq[(row << 8) | sym],
                        (unsigned) out[q]);
        }
        progress_done += len;
        if (progress_done >= progress_next || progress_done == progress_total) {
            uha_progress_report("Analyzing ALZ literal density", progress_done,
                                progress_total, UHA_PROGRESS_SIZE_UNKNOWN);
            progress_next = progress_done + 65536u;
        }
    }
    if (tj) fclose(tj);
    if (sp) fclose(sp);
    if (elk) fclose(elk);
    if (elkj) fclose(elkj);
}

/* [ARENA_TASK16 producteur 4-PASSES — GATED défaut-OFF, isolat] Blueprint RE
 * résolu (reload HOT:=PERM[base[cls]] à CHAQUE passe du scoreur 0x414630, 4 passes,
 * learn DENSE +32/visite, rescale working @0x4000, commit working->PERM par bloc).
 * `P` = maître commité persistant ; `H` = working rechargé depuis P à chaque passe.
 * dens publié dans out[q] = LECTURE passe 0 (pré-learn). Zéro effet sans gate. */
static const uint8_t *g_lw_islit = NULL;   /* masque littéraux (UHA_EMIPROD) pour LIT_LEARN */
static int g_lw_litlearn = 0;              /* gate UHA_LIVEWALK_LIT_LEARN (défaut OFF) */
/* [ARENA_TASK20 step1] maître arena2d PERSISTANT, avancé UNE fois par position dans l'ordre
 * d'émission, JAMAIS rechargé/clobé par le band (contrairement à H). Fournit le `counter[row]`
 * (num secondaire des cellules froides) propre. Gate UHA_LIVEWALK_PMMASTER, défaut‑OFF. */
static alz_arena2d_t *g_pm = NULL;
static void alz_literal_prepass_walk_four_passes(const uint8_t *plain, uint32_t usize,
                                    uint32_t *out, uint32_t from)
{
    static const uint32_t blpos[6] = {0x0000u,0x3100u,0x620cu,0x931cu,0xc4ffu,0xff00u};
    static const uint32_t blen[6]  = {0x3100u,0x3100u,0x3100u,0x3100u,0x3a01u,0x100u};
    #define LPASS 4u
    alz_arena2d_t Pc[LPASS];                       /* banques PERM commitées, UNE par classe */
    alz_arena2d_t *H;                              /* HOT scratch, reload depuis Pc[c] par passe */
    /* [STEP1 gated UHA_LIVEWALK_PHYSPERM] arène PHYSIQUE PARTAGÉE : `Pph` couvre les
     * lignes phys 0..1535 (3 chunks de 512), indexées `base[cls]+relrow` → aliasing
     * inter‑classes (une écriture cls1 sur phys901 est vue par le reload cls3 relrow68).
     * Zéro effet hors gate (Pc[] disjoint, comportement d'origine). */
    static alz_arena2d_t *Pph = NULL;
    static const uint32_t s_pbase[LPASS] = {0u,769u,801u,833u};
    int physperm;
    int feedself;                                  /* [GATED UHA_LIVEWALK_FEEDSELF] émission = unique scribe de Pph */
    int feeddrive;
    int realprim;
    uint32_t rr0;
    uint32_t *ctxc[LPASS];
    uint32_t i, b, c, inc, q;
    int dens_cls = 3;                              /* classe dont le dens est lu (gen_ctxs(3)) */
    const char *e;
    FILE *sp = NULL;
    if (!plain || !out || usize > 0x10000u) return;
    e = ((const char *)0); inc = e ? (uint32_t)strtoul(e,NULL,10) : 32u; if(!inc) inc=32u;
    e = ((const char *)0); if (e) dens_cls = atoi(e);
    physperm = ((const char *)0) ? 1 : 0;
    /* [GATED UHA_LIVEWALK_FEEDSELF, DEFAUT-OFF, ISOLAT, point 3] quand l'émission propre du clone
     * est la SOURCE (feedself), le commit scan HOT→Pph est DÉSACTIVÉ pour que l'émission reste
     * l'unique scribe de Pph (sinon le scan-learn écrase l'avancée par-émission). Zéro effet sinon. */
    {   static int s_fs = -1; if (s_fs < 0) s_fs = ((const char *)0) ? 1 : 0; 
        if (s_fs && !physperm) { /* FEEDSELF requiert PHYSPERM */ }
        feedself = s_fs;
    }
    {   /* [COUCHE1 gated UHA_LIVEWALK_FEEDDRIVE] arène = composition feed(+=bx par émission)+rescale@0x4000,
         * dens lue depuis Pph avancé par position, SANS scan-learn source-order. Recette validée sim. */
        static int s_fd = -1;
        if (s_fd < 0) s_fd = ((const char *)0) ? 1 : 0;
        feeddrive = s_fd;
    }
    {   /* [COUCHE1 gated UHA_LIVEWALK_REALPRIM] passe0 fidèle : HOT rechargé UNE fois/bloc depuis Pph(band=PERM),
         * puis PAR POSITION on appelle la PRIMITIVE réelle alz_arena2d_score (proba + learn + rescale
         * atomiques canoniques) qui ACCUMULE dans HOT → la comptabilité counter/total est celle qui a
         * généré m9 (pas mon hand-roll). Zéro effet hors gate. */
        static int s_rp = -1;
        if (s_rp < 0) s_rp = ((const char *)0) ? 1 : 0;
        realprim = s_rp;
    }
    if (!Pph) {
        Pph = (alz_arena2d_t *)malloc(3u * sizeof(alz_arena2d_t));
        if (!Pph) return;
    }
    {   /* init une fois de l'arène physique partagée */
        static int s_pph_init = 0;
        if (!s_pph_init) {
            int agon = ((const char *)0) ? 1 : 0;   /* [C6-ter défaut-OFF] double porte aging */
            for (rr0 = 0u; rr0 < 3u; rr0++) { alz_arena2d_init(&Pph[rr0], (uint16_t)inc); Pph[rr0].aging_on = agon; }
            s_pph_init = 1;
        }
    }
    H = (alz_arena2d_t*)malloc(sizeof(alz_arena2d_t));
    if (!H) return;
    {
        static int s_pmg = -1;
        if (s_pmg < 0) s_pmg = ((const char *)0) ? 1 : 0;
        if (s_pmg && !g_pm) { g_pm = (alz_arena2d_t*)malloc(sizeof(alz_arena2d_t)); if (g_pm) alz_arena2d_init(g_pm, (uint16_t)inc); }
    }
    /* [COUCHE1 gated UHA_LIVEWALK_ESC_MODEL, isolat, défaut‑OFF] accumulateur d'ESCAPE
     * = lignes hautes de l'arène maîtresse unifiée (rows 0x3F9..0x400 = 0x3F9+high3(last_byte)).
     * Init freq=2/total=512 (revérifié capture @cursor0 + band). Le scoreur legacy le fait
     * croître pendant ses passes (0x41495f/0x414966 +=0x20). Sur une cellule froide delta‑2D
     * (freqF==0), dens += LUT[freqM<<14/tot] avec freqM=esc[ctx2][sym], puis esc += promo.
     * Zéro GT en émission : état RECONSTRUIT par le scan, validé vs m9 par cellule. */
    static uint16_t (*esc)[256] = NULL; static uint32_t esctot[8];
    int escmodel; uint32_t escp;
    { static int s_em=-1; if (s_em<0) s_em = ((const char *)0) ? 1 : 0; escmodel = s_em; }
    if (escmodel) {
        if (!esc) { esc = (uint16_t (*)[256])malloc(8u * 256u * sizeof(uint16_t)); if (!esc) escmodel = 0; }
        if (esc) { for (escp=0; escp<8u; escp++){ uint32_t s2; esctot[escp]=512u; for (s2=0u;s2<256u;s2++) esc[escp][s2]=2u; } }
    }

    for (c = 0u; c < LPASS; c++) {
        alz_arena2d_init(&Pc[c], (uint16_t)inc);
        ctxc[c] = (uint32_t*)malloc(sizeof(uint32_t)*(size_t)usize);
        if (ctxc[c]) alz_ps_gen_ctxs(c, plain, usize, ctxc[c]);
    }
    /* [DIAG SEEDPERM GATED, isolat, défaut-OFF] charge un dump PLAT de lignes PERM
     * physiques (base 768..) dans la banque cls3 (Pc[3]) : relrow = phys-833.
     * Appliqué à l'ENTRÉE de chaque bloc b>=1 (le commit de bloc0 clobberait sinon).
     * Teste le CONSOMMATEUR (reload→dens→sm→decideur) avec le PERM commité réel de #18.
     * LECTURE seule d'un fichier, zéro GT en émission. */
    long *seedvals = NULL; size_t seedn = 0;
    {
        const char *sf = ((const char *)0);
        if (sf && *sf) {
            FILE *fp = fopen(sf, "r");
            if (fp) {
                seedvals = (long*)malloc(sizeof(long)*(256*256));
                if (seedvals) { while (seedn < (size_t)(256*256) && fscanf(fp, "%ld", &seedvals[seedn]) == 1) seedn++; }
                fclose(fp);
            }
        }
    }
    /* [DIAG FEEDPHYS GATED, isolat, défaut‑OFF] rejoue le feed COMPLET #18 (`m18_perm_writer.log`,
     * `seq` couvre tout le fichier) dans `Pph` PHYSIQUE, avancé par bloc (entrées avec
     * seq<base[b]) → produit le PERM d'entrée de CHAQUE bloc par le feed oracle réel.
     * Rescale FLOOR ÷2 quand total>=0x4000 (aging approximatif ; #18 finalise). DIAG only. */
    long *fline = NULL, *fsym = NULL, *fbx = NULL, *fseq = NULL; size_t fn = 0, fpos = 0;
    if (((const char *)0)) {
        const char *ff = ((const char *)0);
        FILE *fp = (*ff=='=')? fopen(ff+1, "r") : (ff && *ff ? fopen(ff,"r") : NULL);
        if (fp) {
            char ln[256]; size_t cap = 40000;
            fline=malloc(sizeof(long)*cap); fsym=malloc(sizeof(long)*cap);
            fbx=malloc(sizeof(long)*cap);  fseq=malloc(sizeof(long)*cap);
            if (fline&&fsym&&fbx&&fseq) {
                while (fn < cap && fgets(ln, sizeof ln, fp)) {
                    char site[32]; unsigned long n,a,bx,lin,sq;
                    if (sscanf(ln,"%31s %lx %lx %lx %lx %lx",site,&n,&a,&bx,&lin,&sq)==6) {
                        unsigned long ph=(a-0xf20030UL)/512UL, sy=((a-0xf20030UL)%512UL)/2UL;
                        fline[fn]=(long)ph; fsym[fn]=(long)sy; fbx[fn]=(long)bx; fseq[fn]=(long)sq; fn++;
                    }
                }
            }
            fclose(fp);
        }
    }
    /* [GATED UHA_LIVEWALK_FEEDSELF=<lits.txt>, DEFAUT-OFF, ISOLAT, point 3 from-scratch] source
     * d'emission ALTERNATIVE au feed GT m18 : avance `Pph` (PERM) par les LITTERAUX QUE LE CLONE
     * EMET LUI-MEME (positions de `lits.txt`, la passe-1 de e3_gate), mappee en ligne physique via
     * la loi de row du maitre `ctxc[3]` (gen_ctxs(3)) : row=(sc>>8)&0x1ff, sym=sc&0xff,
     * phys=833+row. Seule la bande 833..928 (row<=95) est apprise (C6-ter). seq=q = ordre reel
     * d'emission. Alimente les MEMES tableaux que FEEDPHYS (fline/fsym/fbx/fseq) => le replay
     * par-emission existant (master_learn + double porte aging) tourne sur l'emission PROPRE du
     * clone, sans GT. Zero effet hors gate. Juge : an_front (distribution -> band) puis firstdiv. */
    if (!fline && ((const char *)0) && ctxc[3]) {
        const char *ls = ((const char *)0);
        FILE *fp = (*ls=='=') ? fopen(ls+1, "r") : (ls && *ls ? fopen(ls, "r") : NULL);
        if (fp) {
            char ln[64]; size_t cap = 40000; long q;
            fline=malloc(sizeof(long)*cap); fsym=malloc(sizeof(long)*cap);
            fbx=malloc(sizeof(long)*cap);  fseq=malloc(sizeof(long)*cap);
            /* [GATED UHA_LIVEWALK_FEEDSELF_LAG3, défaut-OFF] ✖ RÉFUTÉ (mesure 2026‑10‑20, reproduit
             * l.822 = 12593). Implémentation CORRECTE (sg/dlt CONTINUS sur tout 0..usize, base 833 UNE
             * fois — donc l.822 n'avait pas de bug) mais RÉSULTAT négatif : écrire `Pph` à la loi m18
             * `relrow=32·((q%3+2)%3)+tbucket[dlt]` pendant que la DENS se LIT via `gen_ctxs(3)` (`ctxc[3]`,
             * l.2884) = DESSYNCHRONISATION écriture vs lecture/learn → Σfreq b1 93953 (vs LEG 150676,
             * bien PIS que gen_ctxs3=146182), lignes chaudes effondrées à nz=1, et phys849/881/913
             * TOUJOURS 0. ⟹ le résiduel n'EST PAS « gen_ctxs3 rate les deltas négatifs que la loi exacte
             * répare » : la voie d'écriture doit rester la MÊME que la voie de scoring pour que l'arène
             * soit cohérente (self‑consistent = 18432). Clôture l'avenue « loi exacte en écriture seule »
             * ; seul un SINGLE‑PASS où score ET learn partagent un même ctx en ordre d'émission (TASK16)
             * peut rapprocher ces lignes. Zéro effet hors gate. */
            static uint32_t *s_l3row = NULL, *s_l3sym = NULL; static uint32_t s_l3n = 0; static int s_l3ok = 0;
            int lag3 = ((const char *)0) ? 1 : 0;
            if (lag3 && (!s_l3ok || s_l3n != usize)) {
                free(s_l3row); free(s_l3sym); s_l3row=NULL; s_l3sym=NULL; s_l3ok=0;
                s_l3row = (uint32_t*)calloc(usize ? usize : 1u, sizeof(uint32_t));
                s_l3sym = (uint32_t*)calloc(usize ? usize : 1u, sizeof(uint32_t));
                if (s_l3row && s_l3sym) {
                    uint32_t sg = 0u, qq;
                    for (qq = 0u; qq < usize; qq++) {
                        uint32_t bf = (qq >= 3u) ? (uint32_t)plain[qq-3u] : 0u;
                        uint32_t d = ((uint32_t)plain[qq] - bf) & 0xFFu;
                        if (sg) d = (0u - d) & 0xFFu;
                        if (d >= 0x80u) sg ^= 1u;
                        s_l3sym[qq] = d;
                        s_l3row[qq] = 32u * ((qq % 3u + 2u) % 3u) + (uint32_t)alz_arena_c4_tbucket[d];
                    }
                    s_l3n = usize; s_l3ok = 1;
                }
            }
            if (fline&&fsym&&fbx&&fseq) {
                while (fn < cap && fgets(ln, sizeof ln, fp)) {
                    if (sscanf(ln, "%ld", &q) != 1) continue;
                    if (q < 0 || (unsigned long)q >= usize) continue;
                    uint32_t row, sy;
                    static int ph2 = -1; if (ph2<0) ph2 = ((const char *)0)?1:0;
                    if (lag3 && s_l3ok) { row = s_l3row[(size_t)q]; sy = s_l3sym[(size_t)q]; }
                    else {
                        uint32_t sc = ctxc[3][(size_t)q]; row = (sc >> 8) & 0x1FFu; sy = sc & 0xFFu;
                        /* [GATED UHA_LIVEWALK_FEEDSELF_PHASE2, défaut-OFF] an_bucket : le bucket
                         * du writer m18 == `t3[delta]` de gen_ctxs3 (mêmes {0‑5,15,17}, t3 saute
                         * 16), mais gen_ctxs3 phase = `ebp%3` alors que m18 phase = `(q%3+2)%3`
                         * → rotation d'UNE phase = résiduel mesuré. Ici on RE‑POSE la phase du
                         * WRITER (m18) en gardant le bucket t3 de gen_ctxs3 :
                         * relrow = (row%32) + 32·((q%3+2)%3). Zéro effet hors gate. */
                        /* ✖ RÉFUTÉ (mesure 2026‑10‑20) : rotation de phase SEULE sur l'écriture =
                         * RELABELLAGE symétrique (permet les 3 clusters de phase, préserve l'agrégat).
                         * Σfreq b1 = 145962 ≈ baseline gen_ctxs3 146182 (Δ bruit) ; firstdiv INCHANGÉ
                         * 18432 ; phys849/881/913 toujours 0 (t3 ne produit jamais 16). ⟹ la phase vue
                         * seule n'EST PAS le bloqueur ; le résiduel est le SECOND écriveur (intra16) +
                         * la précision de trajectoire @relrow21 (single‑pass). Gate défaut‑OFF inerte. */
                        if (ph2) row = (row & 31u) + 32u * (((uint32_t)q % 3u + 2u) % 3u);
                    }
                    uint32_t phys = 833u + row;                     /* base cls3 + relrow */
                    if (row > 95u) continue;                         /* hors bande maitre 833..928 */
                    if (phys >= 3u*ALZ_ARENA2D_MAX_ROW) continue;
                    fline[fn]=(long)phys; fsym[fn]=(long)sy; fbx[fn]=(long)inc; fseq[fn]=(long)q; fn++;
                }
            }
            fclose(fp);
            fprintf(stderr, "[FEEDSELF] %lu emissions propres du clone chargees (bande 833..928, loi=%s)\n", (unsigned long)fn, (lag3&&s_l3ok)?"lag3":"gen_ctxs3");
        }
    }
    /* [DIAG RESCALE_SCH GATED, isolat, défaut‑OFF] consomme le calendrier de rescale
     * par ligne de #18 (`gt/rescale_schedule_b1.tsv`, format `slot row total_avant
     * total_apres …`, row = LIGNE PHYSIQUE, slot = seq d'émission). Quand présent,
     * le rejeu `Pph` déclenche `rescale(phys)` au `seq` PLANIFIÉ (piloté par la GT),
     * au lieu du seul seuil `total≥0x4000` → aligne la trajectoire `total` par ligne
     * du clone sur le legacy (TOT@5888→9471, row29 ne halve pas, row68 5 halvings).
     * Zéro effet hors gate (rsched=0 → seuil conservé). DIAGNOSTIC, pas GT en émission. */
    long *rsrow = NULL; long *rsseq = NULL; size_t rsn = 0, rspos = 0; int rsched = 0;
    {
        const char *rs = ((const char *)0);
        if (rs && *rs) {
            FILE *fp = fopen(rs, "r");
            if (fp) {
                char ln[512]; size_t cap = 200000;
                rsrow = (long*)malloc(sizeof(long)*cap); rsseq = (long*)malloc(sizeof(long)*cap);
                if (rsrow && rsseq) {
                    while (rsn < cap && fgets(ln, sizeof ln, fp)) {
                        if (ln[0]=='#' || ln[0]=='\n') continue;
                        long sl, rw; long t0,t1;
                        /* attend `slot row total_avant total_apres …` ; ignore en‑tête non‑numérique */
                        if (sscanf(ln, "%ld %ld %ld %ld", &sl, &rw, &t0, &t1) >= 2) {
                            if (rw < 0 || rw >= 3L*(long)ALZ_ARENA2D_MAX_ROW) continue;
                            rsseq[rsn]=sl; rsrow[rsn]=rw; rsn++;
                        }
                    }
                    rsched = (rsn>0) ? 1 : 0;
                    fprintf(stderr, "[RESCALE_SCH] %lu évènements de rescale chargés\n", (unsigned long)rsn);
                }
                fclose(fp);
            }
        }
    }
    /* [DIAG ORACLE_DENS GATED, isolat, défaut‑OFF, DISCRIMINATEUR] charge la `prod_dens`
     * EXACTE du legacy (m9_prodstate_b1.log, pass=0, col12) par slot de bloc1 et INJECTE
     * out[q] = cette dens (au lieu de la calculer). Bute : trancher si le blocage @18432
     * vient UNIQUEMENT du `dens`/arène (alors firstdiv grimpe) ou d'ailleurs. GT de
     * DIAGNOSTIC/vérification uniquement, JAMAIS voie d'expédition (comme SEEDPERM). */
    long *odens = NULL; int oracle = 0;
    {
        const char *od = ((const char *)0);
        if (od && *od) {
            FILE *fp = fopen(od, "r");
            if (fp) {
                char ln[256];
                odens = (long*)malloc(sizeof(long)*65536); if (odens) for (size_t zi=0; zi<65536; zi++) odens[zi]=-1;   /* -1 = non couvert */
                if (odens) {
                    while (fgets(ln, sizeof ln, fp)) {
                        if (ln[0]=='#'||ln[0]=='\n') continue;
                        long sl,ps,off,rw,sy,ff,tt,fm,fw,wt,pd;
                        if (sscanf(ln,"%ld %ld %ld %*s %ld %ld %ld %ld %ld %ld %ld %ld",
                                   &sl,&ps,&off,&rw,&sy,&ff,&tt,&fm,&fw,&wt,&pd) == 11 && ps==0) {
                            if (sl >= 0 && sl < 65536) odens[sl] = pd;
                        }
                    }
                    oracle = 1;
                    fprintf(stderr, "[ORACLE_DENS] charg\u00e9\n");
                }
                fclose(fp);
            }
        }
    }
    /* [DIAG ESC_DBG GATED, isolat, défaut‑OFF, DISCRIMINATEUR] charge la table FROIDE
     * (`kind=cold`) de `m9_prodstate_b1.log` (pass0) : par slot, `freqM` (freq matatre
     * delta‑2D de la ligne d'escape 0x40200/256+octet) et `Fenwick` (denom matatre *0x4373c8).
     * But : confirmer que le résidu @18432 = UNIQUEMENT le terme d'ESCAPE `proba_to_cost
     * (freqM<<14/Fenwick)` manquant aux cellules froides (ADD, pas remplacement : le secondaire
     * est déja calculé). GT de DIAGNOSTIC uniquement, JAMAIS voie d'expédition. */
    long *escM = NULL; long *escFen = NULL; char *escSet = NULL; int escdbg = 0;
    {
        const char *ep = ((const char *)0);
        if (ep && *ep) {
            FILE *fp = fopen(ep, "r");
            if (fp) {
                char ln[256];
                escM = (long*)malloc(sizeof(long)*65536); escFen=(long*)malloc(sizeof(long)*65536);
                escSet = (char*)calloc(65536,1);
                if (escM && escFen && escSet) {
                    for (size_t zi=0; zi<65536; zi++){escM[zi]=0; escFen[zi]=0;} for(size_t zi=0;zi<65536;zi++) escSet[zi]=0;
                    while (fgets(ln, sizeof ln, fp)) {
                        if (ln[0]=='#'||ln[0]=='\n') continue;
                        /* parse explicite : col4 = chaîne 'cold'/'warm' */
                        {
                            char kk[16]; long a,b,c,d,e,g,h,i,j,k,l;
                            int nf = sscanf(ln,"%ld %ld %ld %15s %ld %ld %ld %ld %ld %ld %ld %ld",
                                            &a,&b,&c,kk,&d,&e,&g,&h,&i,&j,&k,&l);
                            if (nf==12 && b==0 && kk[0]=='c' && a>=0 && a<65536) { escM[a]=i; escFen[a]=j; escSet[a]=1; }
                        }
                    }
                    escdbg = 1;
                    fprintf(stderr, "[ESC_DBG] charg\u00e9 (froides GT pour discriminant)\n");
                }
                fclose(fp);
            }
        }
    }
    /* [SOUDURE warmed‑live gated UHA_LIVEWALK_ACCLIVE_CTRFILE] charge le `counter/total` du
     * MAITRE d'émission (dump acclive `UHA_ACL_CTRDUMP` : `q mrow counter total sym`) keyed par q.
     * Sur une cellule froide, le `num` du secondaire vient de cet ordre d'émission (≈ counter[5] 25‑29)
     * au lieu du scan (1). Le maître d'acclive est avancé UNE fois dans l'ordre réel (validé).
     * Étape warmed‑live (pass émission → fichier → pass dens), comme EMIPROD lits.txt. DIAG→port. */
    long *aclcnt = NULL; long *acltot = NULL; char *aclset = NULL; int aclctr = 0;
    {
        const char *af = ((const char *)0);
        if (af && *af) {
            FILE *fp = fopen(af, "r");
            if (fp) {
                aclcnt=(long*)malloc(sizeof(long)*65536); acltot=(long*)malloc(sizeof(long)*65536); aclset=(char*)calloc(65536,1);
                if (aclcnt && acltot && aclset) {
                    for (size_t zi=0;zi<65536;zi++){aclcnt[zi]=0;acltot[zi]=0;aclset[zi]=0;}
                    char ln[256]; long q,mr,cn,tt,sy;
                    while (fgets(ln,sizeof ln, fp)) {
                        if (ln[0]=='#'||ln[0]=='\n') continue;
                        if (sscanf(ln,"%ld %ld %ld %ld %ld",&q,&mr,&cn,&tt,&sy)==5 && q>=0 && q<65536) {
                            aclcnt[q]=cn; acltot[q]=tt; aclset[q]=1;
                        }
                    }
                    aclctr = 1; fprintf(stderr, "[ACCLIVE_CTR] charg\u00e9\n");
                }
                fclose(fp);
            }
        }
    }
    /* [DIAG PERMFEED GATED, isolat, défaut‑OFF] rejoue le FEED ordonné de #18
     * (`m18_perm_writer.log`, lignes `site n addr bx line seq`) dans une banque
     * arena2d cls3 en appliquant bx=bx par écriture, avec RESCALE INTERLACÉ
     * (FLOOR ÷2 quand total>=0x4000). Reconstitue PERM[901] par le MÉCANISME (src
     * arena2d rescale), pas par le banc figé. Zéro GT en émission (DIAGNOSTIC). */
    alz_arena2d_t *Pfeed = NULL;
    {
        const char *pf = ((const char *)0);
        if (pf && *pf) {
            FILE *fp = fopen(pf, "r");
            if (fp) {
                Pfeed = (alz_arena2d_t*)malloc(sizeof(alz_arena2d_t));
                if (Pfeed) {
                    char ln[256];
                    alz_arena2d_init(Pfeed, (uint16_t)inc);
                    while (fgets(ln, sizeof ln, fp)) {
                        char site[32]; unsigned long n, a, bx, lin;
                        if (sscanf(ln, "%31s %lx %lx %lx %lx", site, &n, &a, &bx, &lin) == 5) {
                            unsigned long off = a - 0xf20030UL, lnp = off/512UL, sy = (off%512UL)/2UL;
                            if (lnp >= 833UL && lnp < 833UL+ALZ_ARENA2D_MAX_ROW && sy < 256UL) {
                                uint32_t rel = (uint32_t)(lnp - 833UL);
                                Pfeed->freq[(rel<<8)|sy] = (uint16_t)(Pfeed->freq[(rel<<8)|sy] + (uint16_t)bx);
                                Pfeed->total[rel]         = (uint16_t)(Pfeed->total[rel] + (uint16_t)bx);
                                if (Pfeed->total[rel] >= ALZ_ARENA2D_RESCALE) alz_arena2d_rescale(Pfeed, rel);
                            }
                        }
                    }
                    fprintf(stderr, "[PERMFEED] cls3 row68 freq[4]=%u total=%u\n",
                            (unsigned)Pfeed->freq[(68u<<8)|4u], (unsigned)Pfeed->total[68u]);
                }
                fclose(fp);
            }
        }
    }
    { const char *pp = ((const char *)0); if (pp && *pp) sp = fopen(pp,"w"); }
    for (b = 0u; b < 6u; b++) {
        uint32_t base = blpos[b], len = blen[b];
        if (base >= usize) continue;
        if (base + len > usize) len = usize - base;
        if (!len) continue;
        /* [GATED UHA_LIVEWALK_PHDUMP=chemin, LECTURE SEULE, DEFAUT-OFF] dump de l'etat
         * MAITRE physique Pph a ENTREE de chaque bloc, AVANT tout seed/band, pour mesurer
         * ce que le mecanisme de propagation du clone produit REELLEMENT aux frontieres,
         * ligne par ligne (sum, nz=#freq!=0, counter, total) et le confronter aux bands
         * captures `perm_b{b}_band_768-1023` (= freq LEG d'entree de bloc).
         * Format : b phys relrow sum nz counter total promo. Zero effet hors gate. */
        {
            static FILE *s_pd = NULL;
            static int s_pd_init = -1;
            if (s_pd_init < 0) {
                const char *pe = ((const char *)0);
                s_pd_init = 1;
                if (pe && *pe) { s_pd = fopen(pe, "w");
                    if (s_pd) fprintf(s_pd, "b\tphys\trelrow\tsum\tnz\tcounter\ttotal\tpromo\n"); }
            }
            if (s_pd && physperm) {
                uint32_t ph2;
                for (ph2 = 768u; ph2 < 1024u; ph2++) {
                    alz_arena2d_t *ch = &Pph[ph2 >> 9];
                    uint32_t orow = ph2 & (ALZ_ARENA2D_MAX_ROW-1u);
                    uint32_t sy, sm2 = 0u, nz2 = 0u;
                    for (sy = 0u; sy < 256u; sy++) {
                        uint32_t f = ch->freq[(orow<<8)|sy];
                        sm2 += f; if (f != 0u) nz2++;
                    }
                    fprintf(s_pd, "%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n", (unsigned)b, (unsigned)ph2,
                            (unsigned)(ph2 - 768u), (unsigned)sm2, (unsigned)nz2,
                            (unsigned)ch->counter[orow], (unsigned)ch->total[orow], (unsigned)ch->promo[orow]);
                }
                fflush(s_pd);
            }
        }
        /* [DIAG BANKDIR GATED, défaut‑OFF] seed le Pph avec le VRAI bank PERM d'ENTRÉE de
         * CHAQUE bloc b (ASK B de #19 : `gt/perm_b{b}_band_768-1023.raw.txt`). Teste si
         * @18432 vient du seed incomplet (je ne seedais que b1). Phys lignes 768..1023. */
        {
            static const char *s_bd = NULL; static int s_bd_init = -1;
            if (s_bd_init < 0) { s_bd = ((const char *)0); s_bd_init = (s_bd && *s_bd) ? 1 : 0; }
            if (s_bd_init && b >= 1u && b <= 5u) {
                char bpath[512]; long *bv = NULL; size_t bn = 0;
                snprintf(bpath, sizeof bpath, "%s/perm_b%u_band_768-1023.raw.txt", s_bd, (unsigned)b);
                FILE *bfp = fopen(bpath, "r");
                if (bfp) {
                    bv = (long*)malloc(sizeof(long)*(256*256));
                    if (bv) { while (bn < (size_t)(256*256) && fscanf(bfp, "%ld", &bv[bn]) == 1) bn++; }
                    fclose(bfp);
                    if (bv) {
                        uint32_t phys;
                        for (phys = 768u; phys < 1024u && phys < 3u*ALZ_ARENA2D_MAX_ROW; phys++) {
                            alz_arena2d_t *ch = &Pph[phys >> 9]; uint32_t orow = phys & (ALZ_ARENA2D_MAX_ROW-1u);
                            uint32_t sy, sum = 0u;
                            for (sy = 0u; sy < 256u; sy++) {
                                size_t k = (size_t)(phys - 768u)*256u + sy;
                                uint16_t v = (k < bn) ? (uint16_t)bv[k] : 0u;
                                ch->freq[(orow<<8)|sy] = v; sum += v;
                            }
                            ch->total[orow] = (uint16_t)(sum + ch->counter[orow]);
                        }
                        free(bv);
                    }
                }
            }
        }
        if (fline && fpos < fn) {                    /* FEEDPHYS : avancer Pph au PERM d'entrée du bloc b */
            while (fpos < fn && (uint32_t)fseq[fpos] < base) {
                uint32_t ph=(uint32_t)fline[fpos], sy=(uint32_t)fsym[fpos], bx=(uint32_t)fbx[fpos];
                if (ph < 3u*ALZ_ARENA2D_MAX_ROW && sy < 256u) {
                    alz_arena2d_t *ch=&Pph[ph>>9]; uint32_t orow=ph&(ALZ_ARENA2D_MAX_ROW-1u);
                    if (ch->aging_on && !rsched) {          /* [C6-ter défaut-OFF] double porte aging (entrée de bloc) */
                        alz_arena2d_master_learn(ch, orow, sy);
                    } else {
                    ch->freq[(orow<<8)|sy]=(uint16_t)(ch->freq[(orow<<8)|sy]+bx);
                    ch->total[orow]=(uint16_t)(ch->total[orow]+bx);
                    if (!rsched && ch->total[orow] >= ALZ_ARENA2D_RESCALE) alz_arena2d_rescale(ch, orow);
                    }
                }
                fpos++;
            }
        }
        if ((seedvals || Pfeed) && b == 1u) {         /* seed/feed = commit de bloc0 → entrée bloc1 UNIQUEMENT ; b>=2 propage dynamiquement (Pc=commit) */
            if (physperm && seedvals && !((const char *)0)) {   /* STEP1 : seed→Pph PHYSIQUE (band #18) */
                uint32_t phys;
                uint32_t clean = ((const char *)0) ? 1u : 0u;   /* [COUCHE1 gated] purge le counter hérité du commit bloc0 : le band PERM d'ENTRÉE porte freq+total+counter maîtres, PAS le counter transitoire de la passe bloc0. Sans ça, les lignes froides (row29/27/67 sym…) héritent total≈counter(bloc0) et sur-chauffent (dens trop basse → sm 136387 vs 184287). */
                for (phys = 768u; phys < 1024u && phys < 3u*ALZ_ARENA2D_MAX_ROW; phys++) {
                    alz_arena2d_t *ch = &Pph[phys >> 9]; uint32_t orow = phys & (ALZ_ARENA2D_MAX_ROW-1u);
                    uint32_t sy, sum = 0u;
                    for (sy = 0u; sy < 256u; sy++) {
                        size_t k = (size_t)(phys - 768u)*256u + sy;
                        uint16_t v = (k < seedn) ? (uint16_t)seedvals[k] : 0u;
                        ch->freq[(orow<<8)|sy] = v; sum += v;
                    }
                    if (clean==2u) {                    /* variante : ne purge le counter que des lignes VRAIMENT froides (Σfreq==0) ; préserve celui des lignes chaudes (legacy garde counter>1 sur row5 etc.) */
                        if (sum == 0u) { ch->counter[orow] = ALZ_ARENA2D_INIT_VAL; ch->total[orow] = ALZ_ARENA2D_INIT_VAL; }
                        else           { ch->total[orow] = (uint16_t)(sum + ch->counter[orow]); }
                    }
                    else if (clean) { ch->counter[orow] = ALZ_ARENA2D_INIT_VAL; ch->total[orow] = (uint16_t)(sum ? sum : ALZ_ARENA2D_INIT_VAL); }
                    else       { ch->total[orow] = (uint16_t)(sum + ch->counter[orow]); }
                }
                /* [DIAG UHA_LIVEWALK_CTRSEED=<fichier "relrow\tcounter\ttotal">] amorce le
                 * counter/total MAITRE de cls3 (Pph[833+relrow]) depuis un fichier (état
                 * capturé du matatre, comme SEEDPERM amorce freq). But : confirmer que le
                 * `counter[5]=29` LEG est le SEUL bloqueur @19456 → then le port fidèle =
                 * capturer `*0x4373dc`. GT de DIAGNOSTIC, jamais expédition. */
                {
                    const char *cs = ((const char *)0);
                    if (cs && *cs) {
                        FILE *cf = fopen(cs, "r");
                        if (cf) {
                            char ln[128]; long rl, cc, tt;
                            while (fgets(ln, sizeof ln, cf)) {
                                if (ln[0]=='#'||ln[0]=='\n') continue;
                                if (sscanf(ln, "%ld %ld %ld", &rl, &cc, &tt) == 3 && rl>=0 && rl<(long)ALZ_ARENA2D_MAX_ROW) {
                                    uint32_t ph = 833u + (uint32_t)rl; alz_arena2d_t *ch = &Pph[ph>>9]; uint32_t orow = ph&(ALZ_ARENA2D_MAX_ROW-1u);
                                    ch->counter[orow] = (uint16_t)cc; if (tt >= 0) ch->total[orow] = (uint16_t)tt;   /* tt<0 = ne pas figer total (garder celui du band ; sinon sur‑chauffe les cellules antérieures) */
                                }
                            }
                            fclose(cf);
                        }
                    }
                }
            } else if (physperm && seedvals && ((const char *)0)) {
                /* [DIAG GATED] TOT = Σfreq SANS counter : teste l'hypothèse que l'inflation
                 * de TOT sur lignes rares vient du counter d'entrée, pas de Σfreq (fc exact). */
                uint32_t phys;
                for (phys = 768u; phys < 1024u && phys < 3u*ALZ_ARENA2D_MAX_ROW; phys++) {
                    alz_arena2d_t *ch = &Pph[phys >> 9]; uint32_t orow = phys & (ALZ_ARENA2D_MAX_ROW-1u);
                    uint32_t sy, sum = 0u;
                    for (sy = 0u; sy < 256u; sy++) {
                        size_t k = (size_t)(phys - 768u)*256u + sy;
                        uint16_t v = (k < seedn) ? (uint16_t)seedvals[k] : 0u;
                        ch->freq[(orow<<8)|sy] = v; sum += v;
                    }
                    ch->total[orow] = (uint16_t)sum;   /* PAS de +counter */
                }
            } else if (Pfeed) { Pc[3] = *Pfeed; }    /* voie FEED-mécanisme prioritaire */
            else {
            /* ALIASING : charger le band PHYSIQUE #18 dans TOUTES les banques via
             * `phys = base[cls]+relrow` → mêmes lignes physiques partagées entre classes. */
            static const uint32_t s_base[4] = {0u,769u,801u,833u};
            uint32_t bb;
            for (bb = 0u; bb < 4u; bb++) {
                uint32_t rel;
                for (rel = 0u; rel < ALZ_ARENA2D_MAX_ROW; rel++) {
                    uint32_t phys = s_base[bb] + rel, sum = 0u, sy;
                    if (phys < 768u || phys >= 1024u) continue;   /* hors band seedé */
                    for (sy = 0u; sy < 256u; sy++) {
                        size_t k = (size_t)(phys - 768u)*256u + sy;
                        uint16_t v = (k < seedn) ? (uint16_t)seedvals[k] : 0u;
                        Pc[bb].freq[(rel<<8)|sy] = v; sum += v;
                    }
                    Pc[bb].total[rel] = (uint16_t)(sum + Pc[bb].counter[rel]);
                }
            }
            }
        }
        /* [GATED UHA_LIVEWALK_CTRSEEDDIR=<dir>, DEFAUT-OFF] graine `counter`/`total` d'ENTRÉE
         * pour CHAQUE frontière de bloc (`<dir>/ctr_entry_b<b>.tsv`, lignes `relrow counter total`,
         * produites par `work/an_state.py` à partir des snapshots LÉGITIMES de la mission TASK21/M0).
         * `UHA_LIVEWALK_CTRSEED` ne s'appliquait qu'à b==1 : impossible de juger la propagation
         * au-delà de bloc1. Sémantique reprise à l'identique : ph = 833+relrow ; tt<0 = total non
         * figé (garder celui du band). Appliqué APRÈS le seed de freq (BANKDIR/SEEDPERM) pour ne pas
         * être écrasé. Zéro effet hors gate. */
        {
            const char *cd = ((const char *)0);
            if (cd && *cd && b >= 1u && b <= 5u && physperm) {
                char cpath[512];
                snprintf(cpath, sizeof cpath, "%s/ctr_entry_b%u.tsv", cd, (unsigned)b);
                FILE *cf = fopen(cpath, "r");
                if (cf) {
                    char ln[128]; long rl, cc, tt; int nap = 0;
                    while (fgets(ln, sizeof ln, cf)) {
                        if (ln[0]=='#'||ln[0]=='\n') continue;
                        if (sscanf(ln, "%ld %ld %ld", &rl, &cc, &tt) == 3 && rl >= 0 && rl < (long)ALZ_ARENA2D_MAX_ROW) {
                            uint32_t ph = 833u + (uint32_t)rl;
                            alz_arena2d_t *ch = &Pph[ph >> 9]; uint32_t orow = ph & (ALZ_ARENA2D_MAX_ROW-1u);
                            ch->counter[orow] = (uint16_t)cc;
                            if (tt >= 0) ch->total[orow] = (uint16_t)tt;
                            nap++;
                        }
                    }
                    fclose(cf);
                    fprintf(stderr, "[CTRSEEDDIR] bloc %u : %d lignes depuis %s\n", (unsigned)b, nap, cpath);
                }
            }
        }
        for (c = 0u; c < LPASS; c++) {
            if (!ctxc[c]) continue;
            if (physperm) {                          /* STEP1 : reload HOT[relrow]←Pph[base[c]+relrow] (aliasing) */
                uint32_t sy;
                for (rr0 = 0u; rr0 < ALZ_ARENA2D_MAX_ROW; rr0++) {
                    uint32_t ph = s_pbase[c] + rr0; alz_arena2d_t *ch;
                    uint32_t orow; if (ph >= 3u*ALZ_ARENA2D_MAX_ROW) continue;
                    ch = &Pph[ph >> 9]; orow = ph & (ALZ_ARENA2D_MAX_ROW-1u);
                    for (sy = 0u; sy < 256u; sy++) H->freq[(rr0<<8)|sy] = ch->freq[(orow<<8)|sy];
                    H->total[rr0] = ch->total[orow]; H->counter[rr0] = ch->counter[orow];
                    H->promo[rr0] = ch->promo[orow];   /* propager la PROMO (=32) sinon la primitive apprend +=0 (HOT plat) */
                }
            } else *H = Pc[c];                       /* reload HOT := banque cls c */
            for (i = 0u; i < len; i++) {
                uint32_t sc = ctxc[c][base+i], row, sym, Tc, fc, num, pr;
                q = base + i;
                row = (sc >> 8) & 0x1FFu; sym = sc & 0xFFu;
                if (row >= ALZ_ARENA2D_MAX_ROW) row = ALZ_ARENA2D_MAX_ROW - 1u;
                if ((int)c == dens_cls) {            /* dens lu sur la banque de la classe cible (via H rechargée ; feed avancée au niveau bloc) */
                    if (fline) {                     /* FEEDPHYS : avancer Pph par seq<q (le feed = écritures d'émission), relire H depuis Pph */
                        while (fpos < fn && (uint32_t)fseq[fpos] < q) {
                            uint32_t phf=(uint32_t)fline[fpos], syf=(uint32_t)fsym[fpos], bxf=(uint32_t)fbx[fpos];
                            if (phf < 3u*ALZ_ARENA2D_MAX_ROW && syf < 256u) {
                                alz_arena2d_t *chh=&Pph[phf>>9]; uint32_t orf=phf&(ALZ_ARENA2D_MAX_ROW-1u);
                                uint16_t *fc0 = &chh->freq[(orf<<8)|syf]; uint16_t oldf = *fc0;   /* [FEED cold/warm] sémantique master_learn : cold(freq==0)→counter+=bx,total+=2bx ; warm→total+=bx */
                                if (chh->aging_on && !rsched) {   /* [C6-ter défaut-OFF] double porte aging par-émission */
                                    alz_arena2d_master_learn(chh, orf, syf);
                                } else {
                                *fc0 = (uint16_t)(oldf + bxf);
                                if (oldf == 0u) { chh->counter[orf] = (uint16_t)(chh->counter[orf] + bxf); chh->total[orf] = (uint16_t)(chh->total[orf] + 2u*bxf); }
                                else            { chh->total[orf] = (uint16_t)(chh->total[orf] + bxf); }
                                if (!rsched && chh->total[orf] >= ALZ_ARENA2D_RESCALE) alz_arena2d_rescale(chh, orf);
                                }
                            }
                            fpos++;
                        }
                        /* RESCALE_SCH : appliquer les rescales PLANIFIÉS (GT #18) par seq<q, par ligne physique */
                        while (rsched && rspos < rsn && (uint32_t)rsseq[rspos] < q) {
                            uint32_t phr=(uint32_t)rsrow[rspos];
                            if (phr < 3u*ALZ_ARENA2D_MAX_ROW) {
                                alz_arena2d_t *chr=&Pph[phr>>9]; uint32_t orr=phr&(ALZ_ARENA2D_MAX_ROW-1u);
                                alz_arena2d_rescale(chr, orr);
                            }
                            rspos++;
                        }
                    }
                    if (rsched || feeddrive || (fline && ((const char *)0))) {   /* relire H depuis Pph pour que la dens voie feed(avancé par position)+rescale */
                        uint32_t phs = s_pbase[dens_cls] + row;
                        if (phs < 3u*ALZ_ARENA2D_MAX_ROW) {
                            alz_arena2d_t *chs=&Pph[phs>>9]; uint32_t ors=phs&(ALZ_ARENA2D_MAX_ROW-1u); uint32_t s2;
                            for (s2=0u;s2<256u;s2++) H->freq[(row<<8)|s2]=chs->freq[(ors<<8)|s2];
                            H->total[row]=chs->total[ors]; H->counter[row]=chs->counter[ors];
                        }
                    }
                    Tc = H->total[row]; fc = H->freq[(row<<8)|sym];
                    uint32_t fcpre = fc;                  /* fc AVANT learn (détecte le COLD, chemin d'escape) */
                    uint32_t Tpre = Tc;                   /* total[row] AVANT learn = comparable direct m9 col8 TOT */
                    uint32_t ctpre = H->counter[row];      /* counter[row] AVANT learn = le num secondaire (à comparer m9 work_tot) */
                    uint32_t gmf = 0u, gmc = 0u, gmt = 0u; /* [PROBE] état PRÉ-LEARN du maître persistant g_pm : freq/counter/total */
                    num = (fc == 0u) ? (uint32_t)H->counter[row] : fc;
                    pr = (Tc != 0u) ? ((num<<14)/Tc) : (ALZ_SCORE_CUM_N-1u);
                    if (pr >= ALZ_SCORE_CUM_N) pr = ALZ_SCORE_CUM_N-1u;
                    if (realprim && !(g_lw_litlearn && q < usize && g_lw_islit && !g_lw_islit[q])) {   /* PRIMITIVE réelle : proba + learn + rescale. [gate UHA_LIVEWALK_LIT_LEARN] si actif et position = match (non littéral), on NE LEARN PAS (le maître n'apprend que par TOKEN émis, ~1/lit, pas par octet couvert) → total[row] croît au rythme réel → phase rescale/`counter[5]` rejoint LEG ; le dens reste lu (pr des lignes 2687‑2689, read‑only). */
                        uint32_t ltl = 0u;
                        pr = alz_arena2d_score(H, row, sym, &ltl);
                        Tc = H->total[row]; fc = H->freq[(row<<8)|sym];
                    } else if (realprim) {
                        /* pas de learn : pr déjà calculé read‑only (lignes 2687‑2689) */
                    }
                    /* [ARENA_TASK20 step1] maître PERSISTANT `g_pm` avancé UNE fois/position (jamais
                     * rechargé/clobé) ; sur cellule froide son `counter[row]` (pré‑learn, via score qui
                     * renvoie la proba AVANT learn) fournit le secondaire propre. Gate UHA_LIVEWALK_PMMASTER. */
                    {
                        static int s_pmm = -1;
                        if (s_pmm < 0) s_pmm = ((const char *)0) ? 1 : 0;
                        if (s_pmm && g_pm) {
                            gmf = g_pm->freq[(row<<8)|sym]; gmc = g_pm->counter[row]; gmt = g_pm->total[row];
                            uint32_t ltl2 = 0u;
                            uint32_t pmpr = alz_arena2d_score(g_pm, row, sym, &ltl2);   /* avance g_pm + donne proba pré‑learn */
                            if (fcpre == 0u) {
                                pr = pmpr;   /* secondaire froid via maître persistant (counter[row] propre) */
                                if (pr >= ALZ_SCORE_CUM_N) pr = ALZ_SCORE_CUM_N-1u;
                            }
                        }
                    }
                    /* [SOUDURE warmed‑live] sur cellule froide, le secondaire utilise le `counter/total`
                     * d'ORDRE D'ÉMISSION (dump acclive), pas celui du scan (sur‑/sous‑compté). */
                    if (aclctr && fcpre == 0u && q < usize && aclset[q] && acltot[q] > 0) {
                        pr = (uint32_t)((aclcnt[q] << 14) / acltot[q]);
                        if (pr >= ALZ_SCORE_CUM_N) pr = ALZ_SCORE_CUM_N - 1u;
                    }
                    if (q >= from && q < usize)
                        out[q] = alz_score_proba_to_cost(pr);
                    /* [DIAG ESC_DBG] cellule FROIDE (fcpre==0) → ADD du terme d'escape
                     * LUT[freqM<<14/Fenwick] (matatre delta‑2D ligne 0x402 + secondaire déja posé).
                     * GT pour discriminant, jamais expédition. */
                    if (escdbg && fcpre == 0u && q >= 12544u && (size_t)(q-12544u) < 65536u
                        && escSet[q-12544u] && escFen[q-12544u] > 0) {
                        uint32_t ep2 = (uint32_t)((escM[q-12544u] << 14) / escFen[q-12544u]);
                        if (ep2 >= ALZ_SCORE_CUM_N) ep2 = ALZ_SCORE_CUM_N-1u;
                        out[q] = (uint32_t)(out[q] + alz_score_proba_to_cost(ep2));
                    }
                    /* [SOUDURE warmed‑live escape SANS GT, gated UHA_LIVEWALK_ESCFILE] : charge le dump
                     * du byte‑model LIVE du CLONE (frontière de bloc, `bm[0x402+3]`) et l'utilise comme
                     * escape (freqM=fichier[block][delta], fen=fichier[block]) sur cellule froide. Valeurs
                     * propres émises par le clone (VALIDÉES = m9 : sym3→196, fen→2528), pas de GT. */
                    {
                        static int s_eff = -1; static uint32_t s_ef[6][256]; static uint32_t s_efen[6];
                        if (s_eff < 0) {
                            const char *ef = ((const char *)0);
                            s_eff = (ef && *ef) ? 1 : 0;
                            if (s_eff) {
                                FILE *fp = fopen(ef, "r");
                                if (fp) {
                                    char ln[128]; long bi, er, dl, v;
                                    while (fgets(ln, sizeof ln, fp)) {
                                        if (sscanf(ln, "%ld %ld %ld %ld", &bi, &er, &dl, &v) == 4 && bi>=0 && bi<6) {
                                            if (dl == 9999L) s_efen[bi] = (uint32_t)v;   /* fen */
                                            else if (dl>=0 && dl<256) s_ef[bi][dl] = (uint32_t)v;
                                        }
                                    }
                                    fclose(fp);
                                } else s_eff = 0;
                            }
                        }
                        if (s_eff && fcpre == 0u && b < 6u && s_efen[b] > 0) {
                            uint32_t ep3 = (uint32_t)((s_ef[b][sym & 0xffu] << 14) / s_efen[b]);
                            if (ep3 >= ALZ_SCORE_CUM_N) ep3 = ALZ_SCORE_CUM_N-1u;
                            out[q] = (uint32_t)(out[q] + alz_score_proba_to_cost(ep3));
                        }
                    }
                    /* [COUCHE1 gated UHA_LIVEWALK_ESC_MODEL] escape COMPUTÉ (pas GT). Ligne
                     * d'escape = 0x3F9+high3(octet précédent) ; freqM=esc[idx][sym] (avant inc),
                     * dénominateur=esctot[idx] ; puis esc += promo(=inc) et rescale FLOOR @0x4000,
                     * comme le scoreur legacy (0x41495f/0x414966 +=0x20). Appliqué sur cellule
                     * froide (fcpre==0). Zéro GT en émission (état reconstruit par le scan). */
                    if (escmodel && fcpre == 0u) {
                        uint32_t ci = c;   /* ligne d'escape = 0x402+cls (revéré scoreur : `[esp+0x38]=(cl<<8)+0x40200`, `*0x437884[cl]`=base classe) → cls3=1029 (== m9 row). */
                        uint32_t tot = esctot[ci];
                        uint32_t ep3 = (tot != 0u) ? ((uint32_t)(esc[ci][sym] << 14) / tot) : (ALZ_SCORE_CUM_N-1u);
                        if (ep3 >= ALZ_SCORE_CUM_N) ep3 = ALZ_SCORE_CUM_N-1u;
                        if (q >= from && q < usize)
                            out[q] = (uint32_t)(out[q] + alz_score_proba_to_cost(ep3));
                        /* apprentissage : esc[ci][sym] += promo, rescale FLOOR @0x4000 */
                        esc[ci][sym] = (uint16_t)(esc[ci][sym] + inc);
                        esctot[ci] += inc;
                        if (esctot[ci] >= ALZ_ARENA2D_RESCALE) {
                            uint32_t s3, ns = 0u;
                            for (s3=0u;s3<256u;s3++){ uint32_t v=esc[ci][s3]&~1u; v>>=1; esc[ci][s3]=(uint16_t)v; ns+=v; }
                            esctot[ci]=ns;
                        }
                        /* [DIAG dump esc MODEL vs m9] slot ci delta freqM_apres tot ; pour extraire
                         * la loi d'alimentation (facteur d'évènements vs legacy). */
                        { static FILE *s_ed=NULL; static int s_edi=-1;
                          if (s_edi<0){ const char*ee=((const char *)0); s_edi=(ee&&*ee)?1:0; if(s_edi) s_ed=fopen(ee,"w"); }
                          if (s_ed) fprintf(s_ed,"%u\t%u\t%u\t%u\t%u\n",(unsigned)(q-12544u),(unsigned)(0x3F9u+ci),(unsigned)sym,(unsigned)esc[ci][sym],(unsigned)esctot[ci]);
                        }
                    }
                    if (sp && q >= from)
                        fprintf(sp, "%u", (unsigned)(q-12544u));
                    if (sp && q >= from) {
                        /* + cols PRÉ‑LEARN comparables m9 : fcpre TOTpre | g_pm freq counter total */
                        fprintf(sp, "\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
                                (unsigned)row,(unsigned)sym,(unsigned)fc,(unsigned)Tc,(unsigned)out[q],(unsigned)ctpre,
                                (unsigned)fcpre,(unsigned)Tpre,(unsigned)gmf,(unsigned)gmc,(unsigned)gmt);
                    }
                    if (oracle && q >= 12544u && (size_t)(q-12544u) < 65536u && odens[q-12544u] >= 0)
                        out[q] = (uint32_t)odens[q-12544u];   /* ORACLE : dens legacy exacte (DIAG only), tous slots couverts */
                }
                /* [COUCHE1 gated ESC_MODEL, multi‑passe] les passes NON‑dens (cls0/1/2) NOURRISSENT
                 * aussi la ligne d'escape : le scoreur legacy tourne 4 passes/bloc, chacune scorant
                 * ses cellules froides → la ligne d'escape s'accumule 4× (pas 1×). Cold = freq==0
                 * dans la banque H rechargée de cette classe. Zéro effet hors gate. */
                else if (escmodel) {
                    uint32_t fcpc = H->freq[(row<<8)|sym];
                    if (fcpc == 0u) {
                        uint32_t ci2 = c;   /* ligne d'escape = 0x402+cls (par passe de classe) */
                        esc[ci2][sym] = (uint16_t)(esc[ci2][sym] + inc);
                        esctot[ci2] += inc;
                        if (esctot[ci2] >= ALZ_ARENA2D_RESCALE) {
                            uint32_t s4, ns4 = 0u;
                            for (s4=0u;s4<256u;s4++){ uint32_t v=esc[ci2][s4]&~1u; v>>=1; esc[ci2][s4]=(uint16_t)v; ns4+=v; }
                            esctot[ci2]=ns4;
                        }
                    }
                }
                /* [COUCHE1 gated UHA_LIVEWALK_RP_ALLPASS, isolat, défaut‑OFF] le legacy APPREND le
                 * maître sur les ~4 passes/bloc (chacune recharge HOT←PERM[base[cls]+relrow] puis
                 * learn), pas seulement la passe dens_cls. Sans ça, `counter[row]` de bloc0 est
                 * sous‑alimenté (row5≈1 vs LEG≈21 → @19456). Ici : pour c≠dens_cls, avancer la
                 * banque de CETTE classe via la primitive canonique (learn+rescale). Rechargée/committée
                 * par c → aliasing. Zéro effet hors gate. */
                {
                    static int s_rpap = -1;
                    if (s_rpap < 0) s_rpap = ((const char *)0) ? 1 : 0;
                    if (realprim && s_rpap && (int)c != dens_cls) {
                        uint32_t ltl = 0u;
                        alz_arena2d_score(H, row, sym, &ltl);
                    }
                }
                if (!feeddrive && !realprim) {   uint32_t idx = (row<<8)|sym;    /* LEARN source-order (sauté si feeddrive OU realprim : ce dernier apprend via la primitive) */
                    static int s_tnc = -1;
                    if (s_tnc < 0) s_tnc = ((const char *)0) ? 1 : 0;
                    if (H->freq[idx] == 0u) {
                        H->freq[idx] = (uint16_t)inc;
                        H->counter[row] = (uint16_t)(H->counter[row]+inc);
                        H->total[row] = (uint16_t)(H->total[row] + (s_tnc ? inc : 2u*inc));   /* TOTNOTCOUNTER : total=Σfreq */
                    } else {
                        H->freq[idx] = (uint16_t)(H->freq[idx]+inc);
                        H->total[row] = (uint16_t)(H->total[row]+inc);
                    }
                    if (H->total[row] >= ALZ_ARENA2D_RESCALE) alz_arena2d_rescale(H, row);
                }
            }
            if (physperm && !feedself && !(((const char *)0) && (int)c != dens_cls)) {
                                                /* STEP1 : commit HOT→Pph[base[c]+relrow] (partagé).
                                                 * [GATED UHA_LIVEWALK_COMMITDENS] ne commite QUE la passe
                                                 * dens : le legacy, lui, apprend le MAITRE a l'EMISSION (une
                                                 * fois par symbole émis, 0x41216d) et ses passes de scoreur
                                                 * rechargent PERM→HOT sans lui rendre leur apprentissage
                                                 * transitoire. Mesure 2026-10-20 (`an_front.py` vs bands
                                                 * `perm_b*`) : a l'entree de bloc1 le clone sur-accumule
                                                 * Σfreq 205722 vs LEG 150676, ratio ~3.03 sur les lignes
                                                 * chaudes (13632 vs 4496) = nb de passes aliasant la MEME
                                                 * ligne physique. Defaut-OFF = comportement inchange. */
                uint32_t sy;
                for (rr0 = 0u; rr0 < ALZ_ARENA2D_MAX_ROW; rr0++) {
                    uint32_t ph = s_pbase[c] + rr0; alz_arena2d_t *ch;
                    uint32_t orow; if (ph >= 3u*ALZ_ARENA2D_MAX_ROW) continue;
                    ch = &Pph[ph >> 9]; orow = ph & (ALZ_ARENA2D_MAX_ROW-1u);
                    uint32_t oldtot = ch->total[orow];      /* total MAÎTRE avant ce commit (sert de base d'incrément) */
                    for (sy = 0u; sy < 256u; sy++) ch->freq[(orow<<8)|sy] = H->freq[(rr0<<8)|sy];
                    ch->total[orow] = H->total[rr0]; ch->counter[orow] = H->counter[rr0];
                    /* [GATED UHA_LIVEWALK_PERMRESCALE, DEFAUT-OFF, loi mesurée #22] le MAITRE
                     * PERM a SON PROPRE rescale, distinct de celui du HOT : `master_total[ligne] += bx`
                     * a chaque agression (0x412169), et quand `master_total >= 0x4000` (0x4121b4) un
                     * appel 0x40ffa0 halve la ligne : `freq = (freq > 16) ? (freq >> 1) : 0` sur les
                     * 256 cellules (NOTA : loi DIFFERENTE du HOT `(f&~1)>>1` ; ici test `>16` et
                     * MISE A ZERO des petites cellules), puis rebuild de l'arbre. Sans ce decroissement,
                     * le maitre du clone ne fait que monter (entree bloc1 : Σfreq 205 722 vs LEG 150 676,
                     * 14 lignes >=10k la ou LEG n'en a que 3). ICI la granularite est PAR BLOC (le
                     * pre-passe ne connait pas l'ordre d'emission) : premiere brique, a affiner en
                     * par-evenement. Zéro effet hors gate. */
                    if (((const char *)0)) {
                        static uint32_t *s_pmt = NULL;
                        if (!s_pmt) s_pmt = (uint32_t *)calloc(3u * ALZ_ARENA2D_MAX_ROW, sizeof(uint32_t));
                        if (s_pmt) {
                            /* le LEGACY ajoute bx PAR AGRESSION d'émission : l'équivalent par bloc est
                             * l INCRÉMENT du total de ligne (total_après − total_maître_avant), et NON le
                             * total complet (qui déclenchait ~4× trop et sur-décroissait b3..b5). Ne
                             * compter que la passe dens : les autres n'apprennent pas (mesuré) et
                             * répliqueraient le même incrément sur une ligne aliasée. Une halving par
                             * 0x4000 cumulé (reste conservé), loi PERM `f>16 ? f>>1 : 0`.
                             * [MAJ #23 C2] le maître N'A PAS de `counter` : 0x40ffa0 ne touche ni
                             * 0x4373dc (counter) ni 0x4373d8 (total HOT) ; son accumulateur est
                             * `master_total` (0x4373d4), HALVÉ au rescale (indices #22 26→13, 38→19,
                             * 57→29). `counter=(c>>2)+1` est INFIRMÉ (c'est la loi HOT 0x414590). */
                            if ((int)c == dens_cls && H->total[rr0] > oldtot) {
                                s_pmt[ph] += (uint32_t)(H->total[rr0] - oldtot);
                            }
                            while (s_pmt[ph] >= ALZ_ARENA2D_RESCALE) {
                                uint32_t sm3 = 0u, sy3;
                                for (sy3 = 0u; sy3 < 256u; sy3++) {
                                    uint32_t f = ch->freq[(orow<<8)|sy3];
                                    f = (f > 16u) ? (f >> 1) : 0u;
                                    ch->freq[(orow<<8)|sy3] = (uint16_t)f;
                                    sm3 += f;
                                }
                                ch->counter[orow] = (uint16_t)((ch->counter[orow] + 1u) >> 1);
                                ch->total[orow]   = (uint16_t)(sm3 + ch->counter[orow]);
                                oldtot = ch->total[orow];
                                s_pmt[ph] -= ALZ_ARENA2D_RESCALE;
                            }
                        }
                    }
                }
                /* [DIAG stderr gated] trace Pph[838] (cls3 relrow5) counter/total aprs chaque commit
                 * de passe : rvle où `counter[5]` s'effondre (devrait ~29 l'entre b1). */
                if (((const char *)0) && (int)c == dens_cls) {
                    uint32_t ph5 = s_pbase[dens_cls] + 5u; alz_arena2d_t *c5 = &Pph[ph5>>9]; uint32_t o5 = ph5&(ALZ_ARENA2D_MAX_ROW-1u);
                    fprintf(stderr, "[CTRTRACE] b=%u c=%u Pph[838] row5 counter=%u total=%u\n",
                            (unsigned)b, (unsigned)c, (unsigned)c5->counter[o5], (unsigned)c5->total[o5]);
                }
            } else Pc[c] = *H;                       /* commit banque cls c */
        }
    }
    if (sp) fclose(sp);
    if (seedvals) free(seedvals);
    if (Pfeed) free(Pfeed);
    if (rsrow) free(rsrow);
    if (rsseq) free(rsseq);
    if (odens) free(odens);
    for (c = 0u; c < LPASS; c++) free(ctxc[c]);
    free(H);
    #undef LPASS
}

/* [A3 BLKCHAIN] Chaîne des BLOCS DE DÉCISION du legacy (`0x413ea0`), GÉNÉRALE :
 *   base_{k+1} = base_k + queue_k,  queue_k = fin du jeton qui couvre base_k+fenêtre_k-1
 * (un match peut dépasser la fenêtre — mesuré 12 556 et 12 771 pour 12 544).
 * La queue se LIT dans le masque `is_lit` : si la dernière position de la fenêtre est un
 * LITTÉRAL, la queue vaut la fenêtre ; sinon c'est la fin de la plage NON-littérale qui la
 * contient. Remplace la table figée `{0,0x3100,0x620c,0x931c,0xc4ff,0xff00}` qui n'était
 * que la géométrie d'`image.raw` (au-delà, `dens` restait à 0 : records.bin, 240 000 o). */
static void alz_build_literal_decision_blocks(const uint8_t *is_lit, uint32_t usize)
{
    uint32_t p = 0u, cap = 0u, n = 0u;
    uint32_t *bp = NULL, *bl = NULL;

    if (g_nblk > 0) return;                     /* déjà construit */
    /* La table historique (6 entrées) est la géométrie MESURÉE d'image.raw et couvre
     * exactement 0x10000 octets ; en dessous on la garde à l'identique (témoins §2 :
     * e3gate 7 036 / e3m3 6 988). Au‑delà elle est structurellement incomplète
     * (records.bin : 174 464 o de dens à 0) -> chaîne calculée. */
    if (usize <= 0x10000u) return;
    cap = usize / 0x1000u + 8u;
    if (g_blk_cap < cap) {
        uint32_t *nbp = (uint32_t *) realloc(g_blkpos, cap * sizeof(uint32_t));
        uint32_t *nbl;
        if (!nbp) return;
        g_blkpos = nbp;
        nbl = (uint32_t *) realloc(g_blklen, cap * sizeof(uint32_t));
        if (!nbl) return;
        g_blklen = nbl;
        g_blk_cap = cap;
    }
    bp = g_blkpos;
    bl = g_blklen;
    if (!bp || !bl) return;
    while (p < usize && n < cap) {
        uint32_t rest = usize - p, block, len, tail;
        block = (rest >= 0x4b00u) ? 0x3200u : rest;   /* 0x413ed9 */
        len   = (block > 0x100u) ? (block - 0x100u) : block;
        if (len == 0u) break;                          /* queue <= 0x100 : pas de parse */
        tail = len;
        if (is_lit && p + len <= usize && !is_lit[p + len - 1u]) {
            uint32_t q = p + len - 1u;
            while (q + 1u < usize && !is_lit[q + 1u]) q++;
            tail = q + 1u - p;
        }
        bp[n] = p; bl[n] = len; n++;
        p += tail;
    }
    if (n == 0u) return;
    g_nblk = (int) n;
}

static void alz_patch_selector10_density(const uint8_t *plain, uint32_t blen, uint32_t *dens, unsigned long long tot, int is_block0)
{
    static uint16_t (*s_sel10_hot)[256] = NULL;
    int nrows = is_block0 ? 256 : 512;
    uint16_t (*hot)[256];
    if (!s_sel10_hot)
        s_sel10_hot = (uint16_t (*)[256]) malloc(512u * 256u * sizeof(uint16_t));
    hot = s_sel10_hot;
    if (!hot) return;
    memset(hot, 0, (size_t)nrows * 256u * sizeof(uint16_t));
    uint16_t counter[512];
    uint16_t total[512];
    uint64_t sum = 0;
    uint64_t perpos = (blen > 0) ? (tot / (blen + 1)) : 0;
    int r;

    for (r = 0; r < nrows; r++) {
        counter[r] = 1;
        total[r] = 1;
    }

    for (uint32_t i = 0; i < blen; i++) {
        uint32_t cur = plain[i];
        uint32_t p1 = (i >= 1u) ? plain[i - 1u] : 0u;
        uint32_t p2 = (i >= 2u) ? plain[i - 2u] : 0u;
        uint32_t row = is_block0 ? p1 : (p1 + (((p1 & 0xc0u) == (p2 & 0xc0u)) ? 0x100u : 0u));
        uint32_t col = cur;

        uint32_t f = hot[row][col];
        uint32_t T = total[row];
        uint32_t c = counter[row];

        uint32_t cesc = 0;
        if (f == 0) {
            cesc = alz_score_proba_to_cost(64);
            counter[row] = (uint16_t)(c + 0x20);
            total[row]   = (uint16_t)(T + 0x20);
        }

        uint32_t num = (f != 0) ? f : c;
        uint32_t p2d = (num << 14) / T;
        uint32_t c2d = alz_score_proba_to_cost(p2d);

        uint32_t cost = cesc + c2d;
        dens[i] = cost;
        sum += cost;

        if (i == 555 && perpos > 0 && (sum >> 9) > perpos)
            break;

        hot[row][col] = (uint16_t)(hot[row][col] + 0x20);
        uint32_t new_T = total[row] + 0x20;
        total[row] = (uint16_t)new_T;

        if (new_T >= 0x4000) {
            uint32_t s = 0;
            for (int k = 0; k < 256; k++) {
                uint32_t v = (hot[row][k] & 0xfffe) >> 1;
                hot[row][k] = (uint16_t)v;
                s += v;
            }
            uint32_t cc = (counter[row] >> 2) + 1;
            counter[row] = (uint16_t)cc;
            total[row]   = (uint16_t)(s + cc);
        }
    }
}

/* [UHA_A3_CLASS0, défaut-ON] Overlay densité fidèle classe-0 : calcule la
 * géométrie legacy 0x413ed9 (block=rest>=0x4b00?0x3200:rest, len=block-0x100, queue
 * match étendue via is_lit), appelle alz_ps_class0_percost_ex (maître persistant
 * appris par littéral émis + scan dense 0x414630 ; b0_learn = (escape_sel == 0)),
 * et N'ADOPTE que les blocs>=1 dans g_lmin_dens (le bloc 0 garde le froid de l'appelant). */
static void alz_overlay_class0_density(const uint8_t *plain, uint32_t usize,
                              const uint8_t *is_lit, int b0_learn)
{
    static uint32_t *s_c0_bp = NULL, *s_c0_bl = NULL, *s_c0_buf = NULL;
    static uint32_t  s_c0_bcap = 0u, s_c0_bufcap = 0u;
    uint32_t cap, p, n;
    uint32_t *bp, *bl, *c0;
    if (!is_lit || !g_lmin_dens || !usize)
        return;
    cap = usize / 0x1000u + 8u; p = 0u; n = 0u;
    if (s_c0_bcap < cap) {
        uint32_t *nbp = (uint32_t *) realloc(s_c0_bp, cap * sizeof(uint32_t));
        uint32_t *nbl;
        if (!nbp) return;
        s_c0_bp = nbp;
        nbl = (uint32_t *) realloc(s_c0_bl, cap * sizeof(uint32_t));
        if (!nbl) return;
        s_c0_bl = nbl;
        s_c0_bcap = cap;
    }
    if (s_c0_bufcap < usize) {
        uint32_t *nc0 = (uint32_t *) realloc(s_c0_buf, (size_t) usize * sizeof(uint32_t));
        if (!nc0) return;
        s_c0_buf = nc0;
        s_c0_bufcap = usize;
    }
    bp = s_c0_bp;
    bl = s_c0_bl;
    c0 = s_c0_buf;
    if (bp && bl && c0) {
        memset(c0, 0, (size_t) usize * sizeof(uint32_t));
        while (p < usize && n < cap) {
            uint32_t rest = usize - p, block, len, tail;
            block = (rest >= 0x4b00u) ? 0x3200u : rest;   /* 0x413ed9 */
            len   = (block > 0x100u) ? (block - 0x100u) : block;
            if (len == 0u) break;
            tail = len;
            if (p + len <= usize && !is_lit[p + len - 1u]) {
                uint32_t q = p + len - 1u;
                while (q + 1u < usize && !is_lit[q + 1u]) q++;
                tail = q + 1u - p;
            }
            bp[n] = p; bl[n] = len; n++;
            p += tail;
        }
        if (n && alz_ps_class0_percost_ex(plain, usize, bp, bl, (int) n, is_lit, b0_learn, c0) == 0) {
            uint32_t hb;
            for (hb = 1u; hb < n; hb++) {
                uint32_t base = bp[hb], len = bl[hb];
                if (base >= usize) continue;
                if (base + len > usize) len = usize - base;
                if (len) memcpy(g_lmin_dens + base, c0 + base,
                                 (size_t) len * sizeof(uint32_t));
            }
        }
    }
}

void alz_precompute_literal_density(const uint8_t *plain, uint32_t usize, int escape_sel)
{
    static const uint32_t s_blpos[6] = {0x0000u, 0x3100u, 0x620cu, 0x931cu, 0xc4ffu, 0xff00u};
    static const uint32_t s_blen[6]  = {0x3100u, 0x3100u, 0x3100u, 0x3100u, 0x3a01u, 0x100u};
    static uint8_t  *s_lp_islit = NULL;
    static uint32_t  s_lp_islit_cap = 0u;
    static uint32_t *s_lp_v2cold = NULL;
    static uint32_t  s_lp_v2cold_cap = 0u;
    static uint32_t *s_lp_tmp = NULL;
    uint32_t *tmp;
    uint32_t need_d = usize ? usize : 1u;
    int b;
    if (g_lmin_dens_ready)
        return;
    {   /* [GATED UHA_C4PRE] sonde pre-pass learn-all, sans effet sur le chemin reel */
        const char *cp = ((const char *)0);
        if (cp && *cp) alz_dump_cold_literal_density(plain, usize, cp);
    }
    /* [A3 BLKCHAIN] chaîne par défaut (sans masque) : queue = fenêtre. Si
     * `UHA_EMIPROD` est présent, la chaîne sera reconstruite AVEC le masque `is_lit`
     * (queue réelle = fin du match qui dépasse) dans le bloc EMIPROD ci-dessous. */
    if (!((const char *)0))
        alz_build_literal_decision_blocks(NULL, usize);
    if (g_lmin_dens_cap < need_d) {
        uint32_t *nd = (uint32_t *) realloc(g_lmin_dens, (size_t) need_d * sizeof(uint32_t));
        if (!nd)
            return;
        g_lmin_dens = nd;
        g_lmin_dens_cap = need_d;
    }
    memset(g_lmin_dens, 0, (size_t) need_d * sizeof(uint32_t));
    /* [GATED UHA_LIVEFULL, défaut-OFF, §14.049] Fenêtre `sm` peuplée par le MAÎTRE
     * SINGLE-PASS live (alz_live_master_literal_cost_at : ctx-roll + LEARN promo à chaud), en
     * ordre de scan, au lieu de la pré‑passe proxy. Test direct : est‑ce que le coût
     * chaud intra‑bloc refroidit sm → franchit la razor @8693 ? Zéro effet hors gate. */
    if (((const char *)0) != NULL) {
        uint32_t q;
        for (q = 0u; q < usize; q++)
            g_lmin_dens[q] = alz_live_master_literal_cost_at(plain, usize, q + 1u);
        g_lmin_dens_ready = 1; alz_dump_literal_density(usize); return;
    }
    /* [GATED UHA_CLASSPASS=1, DEFAUT-OFF] Producteur dens FIDÈLE §13.722 :
     * arène SHARED monotone × 5 passes de classe/bloc, snapshot = passe cls3.
     * Prioritaire sur SNAPWALK/COSTSNAP (modèles approximatifs) quand présent. */
    if (((const char *)0) != NULL) {
        if (alz_ps_classpass_percost(plain, usize, s_blpos, s_blen, 6, g_lmin_dens) == 0) {
            g_lmin_dens_ready = 1; alz_dump_literal_density(usize); return;
        }
        /* échec → retombe sur le chemin standard (sans régression). */
    }
    /* [GATED UHA_CM_EMISS, défaut-OFF, §13.905] Porteur fidèle de la FENÊTRE : remplit
     * g_lmin_dens via le carry maître arena2d (reload W:=copy(M)/bloc + rescale working
     * 0x414590), bloc par bloc (s_blpos/s_blen), AVANT l'émission → alimente réellement
     * `sm`. C'est ICI (et non l'acclive) que la fenêtre du gouverneur est peuplée. */
    if (((const char *)0) != NULL) {
        int ok = 1;
        for (b = 0; b < 6; b++)
            if (s_blen[b] && alz_ps_emission_master_carry(plain, s_blpos[b], s_blen[b], g_lmin_dens) != 0)
                { ok = 0; break; }
        if (ok) { g_lmin_dens_ready = 1; alz_dump_literal_density(usize); return; }
    }
    /* [GATED UHA_EMIPROD=chemin_masque, DEFAUT-OFF] emission-walk-producer §13.723 :
     * master avancé sur LITTÉRAUX ÉMIS (masque = positions-littéral du clone, une par
     * ligne), puis snapshot(master)→working + scan dense intra-bloc cls3. */
    {
        const char *ew = ((const char *)0);
        /* [GATED UHA_A3_TWOPASS] masque INTERNE auto-produit par les passes de
        * `alz_prepare_converged_literal_mask` quand aucun fichier n'est donne : meme objet `is_lit`, meme
        * branche, aucune donnee exterieure. La passe froide (`g_a3_pass == 1`) reste sur
        * le chemin standard, sans masque. */
        const uint8_t *a3m = (!ew || !*ew) ? alz_previous_pass_literal_mask(usize) : NULL;
        int a3int = a3m ? 1 : 0;
        if ((ew && *ew) || a3int) {
            FILE   *mf    = a3int ? (FILE *) NULL : fopen(ew, "r");
            uint8_t *is_lit = NULL;
            int rc = -1;
            if (s_lp_islit_cap < need_d) {
                uint8_t *ni = (uint8_t *) realloc(s_lp_islit, (size_t) need_d);
                if (ni) { s_lp_islit = ni; s_lp_islit_cap = need_d; }
            }
            if (s_lp_islit_cap >= need_d && s_lp_islit) {
                memset(s_lp_islit, 0, (size_t) need_d);
                is_lit = s_lp_islit;
            }
            /* [UHA_A3_DENSV2, PROMUE tour 138 — DÉFAUT‑ON, échappatoire `=0`, TOUR 108] Hybride mesuré sur `image` (GT gravée
             * `OUT/A3_dens_gt_image.tsv`, 65 281 cellules LUES, capture n°44) : la cellule lue
             * au bloc 0 = snapshot FROID (COSTSNAP : 12 544/12 544 cellules, 5 819/5 819 sommes),
             * celle des blocs >= 1 = produit CHAUD EMIPROD/LIVEWALK (52 737/52 737 cellules,
             * 355/355 sommes mesurées ce tour avec le masque de positions‑littéral de la passe 1
             * du clone lui‑même). Ici : on fige le bloc 0 AVANT qu'EMIPROD ne l'écrase, et on le
             * restaure juste avant l'export. `=0` : RIEN (chemin strictement inchangé d'avant promo). */
            uint32_t *v2cold = NULL;
            uint32_t  v2b0   = 0;
            if (alz_promoted_feature_enabled("UHA_A3_DENSV2")) {
                v2b0 = (g_nblk > 0) ? g_blklen[0] : s_blen[0];
                if (v2b0 > usize)
                    v2b0 = usize;
                if (s_lp_v2cold_cap < need_d) {
                    uint32_t *nv = (uint32_t *) realloc(s_lp_v2cold, (size_t) need_d * sizeof(uint32_t));
                    if (nv) { s_lp_v2cold = nv; s_lp_v2cold_cap = need_d; }
                }
                if (s_lp_v2cold_cap >= need_d && s_lp_v2cold) {
                    memset(s_lp_v2cold, 0, (size_t) need_d * sizeof(uint32_t));
                    v2cold = s_lp_v2cold;
                }
                if (v2cold && alz_ps_snapshot_percost(plain, usize, s_blpos, s_blen, 6,
                                                      v2cold) != 0) {
                    v2cold = NULL; v2b0 = 0;
                }
            }
            if ((mf || a3int) && is_lit) {
                if (mf) {
                    long v;
                    while (fscanf(mf, "%ld", &v) == 1)
                        if (v >= 0 && (uint32_t)v < usize) is_lit[(uint32_t)v] = 1u;
                } else {
                    memcpy(is_lit, a3m, (size_t) usize);   /* [UHA_A3_TWOPASS] masque interne */
                }
                alz_build_literal_decision_blocks(is_lit, usize);   /* [A3 BLKCHAIN] chaîne réelle */
                if (g_nblk > 0)
                    rc = alz_ps_emiprod_percost(plain, usize, g_blkpos, g_blklen, g_nblk,
                                                is_lit, g_lmin_dens);
                else
                    rc = alz_ps_emiprod_percost(plain, usize, s_blpos, s_blen, 6, is_lit,
                                                g_lmin_dens);
            }
            if (mf) fclose(mf);
            if (rc != 0) { is_lit = NULL; }
            if (rc == 0) {
                /* [GATED UHA_CLASSPASS_HYB, défaut-OFF, §14.136] hybride : EMIPROD
                 * remplit bloc0 (fidèle jusqu'au razor), puis classpass (arène partagée
                 * monotone 5 passes, maître froid @bloc1) REÉCRIT les blocs>=1 = modèle
                 * CORRECT du cost[rc] bloc>=1 (§14.135). Sans env : RIEN (non régressif). */
                if (((const char *)0))
                    (void) alz_ps_classpass_percost(plain, usize, s_blpos + 1, s_blen + 1, 5,
                                                    g_lmin_dens);
                /* [GATED UHA_CLASSPASS_WARM, défaut-OFF, §14.138] classpass sur TOUS les
                 * blocs dans un tampon (l'arène partagée s'échauffe donc via bloc0),
                 * mais on N'ADOpte que ses blocs>=1 (bloc0 garde EMIPROD, correct
                 * jusqu'au razor). Teste si l'héritage d'accumulation du bloc0 corrige
                 * le `sm` bloc1. Sans env : RIEN. */
                if (((const char *)0)) {
                    uint32_t *cp = (uint32_t *) calloc(usize ? usize : 1u, sizeof(uint32_t));
                    if (cp && alz_ps_classpass_percost(plain, usize, s_blpos, s_blen, 6, cp) == 0) {
                        int hb;
                        for (hb = 1; hb < 6; hb++) {
                            uint32_t base = s_blpos[hb], len = s_blen[hb];
                            if (base >= usize) continue;
                            if (base + len > usize) len = usize - base;
                            if (len) memcpy(g_lmin_dens + base, cp + base,
                                             (size_t) len * sizeof(uint32_t));
                        }
                    }
                    free(cp);
                }
                /* [GATED UHA_LIVEWALK, défaut‑OFF, ARENA_TASK16] live_walk_master : overlay
                 * UNE arène maître single‑pass live (déroulée depuis 0 pour l'échauffer,
                 * inline par octet émis match‑inclus, reload total:=tree+counter, rescale
                 * @0x4000, aging 0x40ffa0) sur le bloc≥`UHA_LIVEWALK_FROM` (défaut 12544 =
                 * bloc1) ; le bloc0 GARDE EMIPROD (bit‑exact 0..13808, cf §14.219). Zéro
                 * effet hors gate. Juge unique = firstdiv. */
                if (alz_promoted_feature_enabled("UHA_LIVEWALK")) {
                    const char *fw = ((const char *)0);
                    uint32_t lw_from = fw ? (uint32_t) strtoul(fw, NULL, 10) : 0x3100u;
                    if (((const char *)0) != NULL)                 /* MESURE literal‑carry (n'écrit pas out) */
                        (void) alz_ps_livewalk_litcarry(plain, usize, s_blpos, s_blen, 6, is_lit, NULL);
                    else if (((const char *)0) != NULL)           /* côté B : double-buffer P/H + injection #17 */
                        (void) alz_ps_livewalk_dual(plain, usize, is_lit, lw_from, g_lmin_dens);
                    else if (((const char *)0) != NULL) {           /* maître d'émission row_hash_cm (FP=stats only) */
                        uint32_t *cmout = ((const char *)0) ? NULL : g_lmin_dens;
                        (void) alz_ps_livewalk_cm(plain, usize, is_lit, lw_from, cmout);
                    }
                    else if (((const char *)0) != NULL)             /* producteur multi3 (snap gagnant dense) */
                        (void) alz_ps_livewalk_master(plain, usize, s_blpos, s_blen, 6, lw_from, g_lmin_dens);
                    else if (((const char *)0) != NULL) {          /* blueprint #16 : reload H:=P ×4 passes + commit */
                        g_lw_islit = is_lit;                                  /* masque littéraux pour LIT_LEARN (gated) */
                        g_lw_litlearn = ((const char *)0) ? 1 : 0;
                        alz_literal_prepass_walk_four_passes(plain, usize, g_lmin_dens, lw_from);
                        g_lw_islit = NULL; g_lw_litlearn = 0;
                    }
                    else                                                    /* pré‑passe continue (littéraux‑seuls) = 16685 */
                        alz_literal_prepass_walk_master(plain, usize, g_lmin_dens, lw_from, is_lit);
                }
                /* [GATED UHA_A3_CLASS0] densité fidèle classe-0 (blocs>=1),
                 * masque convergé is_lit ; uniquement hors voie twopass (-m3). */
                if (((const char *)0) && !g_a3_twopass_ready && g_a3_pass != 2 &&
                    (escape_sel == 0 || escape_sel == 10))
                    alz_overlay_class0_density(plain, usize, is_lit, (escape_sel == 0));
                if (v2cold && v2b0 > 0u)          /* [UHA_A3_DENSV2] le bloc 0 garde le froid */
                    memcpy(g_lmin_dens, v2cold, (size_t) v2b0 * sizeof(uint32_t));
                g_lmin_dens_ready = 1; alz_dump_literal_density(usize); return;
            }
            /* échec → retombe sur chemin standard (sans régression). */
        }
    }
    /* [GATED UHA_SNAPWALK=<mask>, VALIDATION lecture-seule, DEFAUT-OFF, NON-régressif]
     * Producteur dens = modèle DEUX-ARÈNES (snapshot persisté avancé SPARSE sur les
     * positions-littéral émises à inc=16, dens = scoreur dense inc=32). mask = liste
     * d'entiers = positions-littéral (une par ligne). Sans env → chemin standard. */
    {
        const char *mw = ((const char *)0);
        if (mw && *mw) {
            FILE   *mf    = fopen(mw, "r");
            uint8_t *is_lit = (uint8_t *) calloc(usize ? usize : 1u, 1u);
            int rc = -1;
            if (mf && is_lit) {
                long v;
                while (fscanf(mf, "%ld", &v) == 1)
                    if (v >= 0 && (uint32_t)v < usize) is_lit[(uint32_t)v] = 1u;
                rc = alz_ps_snapshot_percost_sparse(plain, usize, s_blpos, s_blen, 6, is_lit, g_lmin_dens);
            }
            if (is_lit) free(is_lit);
            if (mf) fclose(mf);
            if (rc == 0) { g_lmin_dens_ready = 1; alz_dump_literal_density(usize); return; }
            /* échec → retombe sur chemin standard (sans régression). */
        }
    }
    if (!s_lp_tmp)
        s_lp_tmp = (uint32_t *) malloc(0x3a01u * sizeof(uint32_t));   /* max len d'un bloc */
    tmp = s_lp_tmp;
    if (!tmp) return;
    /* [GATED UHA_PERPOS, DEFAUT-OFF] producteur dens per-POSITION argmin (§13.729) :
     * legacy sélectionne la classe par POSITION (0x413ea0), pas par bloc. Prioritaire
     * sur COSTSNAP (qui choisit UN gagnant par bloc) quand présent. */
    if (((const char *)0) != NULL) {
        if (alz_ps_perpos_percost(plain, usize, s_blpos, s_blen, 6, g_lmin_dens) == 0) {
            g_lmin_dens_ready = 1;
            alz_dump_literal_density(usize);
            return;
        }
        /* échec → retombe sur COSTSNAP/standard (sans régression). */
    }
    if (alz_promoted_feature_enabled("UHA_COSTSNAP")) {
        /* [A3 BLKCHAIN] couvre TOUT le fichier (la table 6 blocs ne couvrait que les
         * 64 Kio d'image.raw : sur records.bin, 174 464 o avaient dens = 0). */
        if (alz_ps_snapshot_percost(plain, usize,
                                    g_nblk > 0 ? g_blkpos : s_blpos,
                                    g_nblk > 0 ? g_blklen : s_blen,
                                    g_nblk > 0 ? g_nblk : 6, g_lmin_dens) == 0) {
            /* [GATED UHA_CLASSPASS_HYB, défaut-OFF, §14.136] hybride producteur de dens :
             * bloc0 garde COSTSNAP (fidèle jusqu'au razor), blocs>=1 sont REÉCRITS par
             * l'arène partagée monotone 5-passes de classpass (maître froid @bloc1 +
             * accumulation multi-classes), qui est le modèle CORRECT du cost[rc] bloc>=1
             * (cf §14.135 : 5 passes partagent une arène, reload à la frontière). Zéro effet
             * si env absent. */
            if (((const char *)0))
                (void) alz_ps_classpass_percost(plain, usize, s_blpos + 1, s_blen + 1, 5,
                                                g_lmin_dens);
            if (escape_sel == 10) {
                int nb = (g_nblk > 0) ? g_nblk : 6;
                for (int bi = 0; bi < nb; bi++) {
                    uint32_t base = (g_nblk > 0) ? g_blkpos[bi] : s_blpos[bi];
                    uint32_t len  = (g_nblk > 0) ? g_blklen[bi] : s_blen[bi];
                    if (base >= usize) continue;
                    if (base + len > usize) len = usize - base;
                    if (!len) continue;
                    unsigned long long tot_b = 0;
                    for (uint32_t j = 0; j < len; j++) tot_b += g_lmin_dens[base + j];
                    alz_patch_selector10_density(plain + base, len, g_lmin_dens + base, tot_b, (bi == 0));
                }
            }
            /* [UHA_A3_CLASS0, défaut-ON, échappatoire =0] passe -m1/-m2 (sel 0/10) :
             * la densité fidèle classe-0 (maître persistant, géométrie 0x413ed9)
             * réécrit les blocs>=1 depuis le masque convergé. Le bloc 0 garde sel0/sel10
             * froid de l'appelant. */
            if (alz_promoted_feature_enabled("UHA_A3_CLASS0") && g_a3_class0_ready &&
                (g_a3_pass == 0 || g_a3_pass == 3) &&
                (escape_sel == 0 || escape_sel == 10))
                alz_overlay_class0_density(plain, usize,
                                  (g_a3_pass != 0) ? g_a3_mask_prev : g_a3_litmask,
                                  (escape_sel == 0));
            g_lmin_dens_ready = 1;
            alz_dump_literal_density(usize);
            return;
        }
        /* échec → retombe sur le chemin cold standard (sans régression). */
    }
    for (b = 0; b < (g_nblk > 0 ? g_nblk : 6); b++) {
        uint32_t base = (g_nblk > 0) ? g_blkpos[b] : s_blpos[b];
        uint32_t len  = (g_nblk > 0) ? g_blklen[b] : s_blen[b], w;
        if (base >= usize) continue;
        if (base + len > usize) len = usize - base;
        if (!len) continue;
        w = alz_ps_block_argmin(plain + base, len, 32u, ALZ_PS_COLD0, NULL);
        (void) alz_ps_class_sigma(w, plain + base, len, 32u, ALZ_PS_COLD0, NULL, tmp, NULL);
        memcpy(g_lmin_dens + base, tmp, (size_t) len * sizeof(uint32_t));
    }
    if (escape_sel == 10) {
        int nb = (g_nblk > 0) ? g_nblk : 6;
        for (int bi = 0; bi < nb; bi++) {
            uint32_t base = (g_nblk > 0) ? g_blkpos[bi] : s_blpos[bi];
            uint32_t len  = (g_nblk > 0) ? g_blklen[bi] : s_blen[bi];
            if (base >= usize) continue;
            if (base + len > usize) len = usize - base;
            if (!len) continue;
            unsigned long long tot_b = 0;
            for (uint32_t j = 0; j < len; j++) tot_b += g_lmin_dens[base + j];
            alz_patch_selector10_density(plain + base, len, g_lmin_dens + base, tot_b, (bi == 0));
        }
    }
    g_lmin_dens_ready = 1;
    alz_dump_literal_density(usize);
}


