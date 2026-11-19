/* UHARC 0.4 decompressor core 5 (methods 40..87) - portable C89 port.
 *
 * Ported from the UHARC04.lst disassembly of the UHARC 0.4 BETA decoder
 * (the Hex-Rays UHARC04.c output was used only as a map; control flow and
 * constants come from the listing).  The 0.4 core-5 codec is NOT the 0.3
 * core-5 codec: 0.4 uses the 0.4 range-coder family (5-byte init,
 * renormalise below 0x1000000), a 1041-context PPM model with one escape
 * weight per context, a 5-way literal/match decision model and 12-entry
 * distance classes.  The 0.6 core-5 codec is a descendant of this one
 * (same helper layout, same price heuristics, plus a length predictor).
 *
 * Original -> port mapping (UHARC04.lst):
 *   sub_40E380 (init)              -> uharc_dec5v_init
 *   sub_40EAB0 (free)              -> uharc_dec5v_free
 *   sub_40F530 (main loop)         -> uharc_dec5v_decode
 *   sub_40EB70 (block/group start) -> uha04_core5_start_block
 *   sub_40FB80 (step: match/lit)   -> uha04_core5_decode_token
 *   sub_40FDB0 (decision model)    -> uha04_core5_decode_decision
 *   sub_40F580 (distance+length)   -> uha04_core5_decode_match
 *   sub_410010 (literal)           -> uha04_core5_decode_literal
 *   sub_410130 (context literal)   -> uha04_core5_decode_context_literal
 *   sub_410440 (PPM symbol)        -> uha04_core5_decode_symbol
 *   sub_410990 (PPM price)         -> d5v_price
 *   sub_40EFE0 (count update)      -> uha04_core5_update_context
 *   sub_40EE90 (context rescale)   -> uha04_core5_rescale_context
 *   sub_40F110 (decision rescale)  -> uha04_core5_rescale_decision
 *   sub_40F190 (decision update)   -> uha04_core5_update_decision
 *   sub_40F240 (ctx update g1..g4) -> uha04_core5_update_group_history
 *   sub_40F500 (ctx update g0)     -> uha04_core5_update_order_zero_history
 *   sub_4220B0 (input byte)        -> uha04_core5_read_byte
 *   sub_4221F0 (output byte)       -> uha04_core5_emit_byte
 *   sub_422430 (output run)        -> d5v_putrun
 *   sub_426F30 (coder init)        -> uha04_core5_range_init
 *
 * Model layout (DGROUP in the original):
 *   0x4312B8  fen  1041 x 256 u16  Fenwick tree, word[0] = total
 *   0x4312BC  cnt  1041 x 256 u16  counts
 *   0x4312C4  ext  1027 u16        escape weight per context
 *   0x4312D0  lastctx 64K          low 16 bits of history -> decision ctx
 *   0x4312D8  win2 128K            predictor: predicted length symbol
 *   0x4312DC  wcnt 128K            predictor: confidence
 *   0x44C0F8  litm 396 x 6 u16     decision model (5 symbols)
 *   0x433734  mru 12 u32           recent distances
 *   0x437968  price 16K u16        16-bit log price table (prefix sums)
 *
 * Groups (byte_44D907): 0 = order-0 literal; 1..4 = per-position literal
 * contexts; 5..9 = byte-predictor groups (sub_414470 predict /
 * sub_414820 train); 10 = "reset and use group 0".
 * The 0.4 test modes (methods 43/59/75) decode in group 0 (method 43
 * first selects group 10, which resets the order-1 contexts to group 0).
 * Groups 5..9 use the 0.4 byte predictor: groups 5/6 are the short-range
 * linear predictor (one rate context, literal context 993..1000), groups
 * 7/8/9 are the long-range SSE variant with 2/2/4 interleaved rate
 * contexts (31 ints each) and literal contexts 1001..1016.  The predictor
 * state is zeroed whenever a group > 4 starts (sub_414420).
 *
 * STATUS (byte-exact for the uha04.UHA, 04_m1/m2/m3 and gmud-04m3 oracles):
 *  - The coder, the 1041-context PPM model, the 5-way decision model, the
 *    match/distance/length decoder, the 11-way group selector and the
 *    group 0..9 context selection / byte predictor are ported and compile
 *    cleanly (-std=c89 -pedantic).
 *  - uha04.UHA (method 62, ALZ:2): all 8 files / 43307 bytes match the
 *    native UHARC04.EXE extraction byte-for-byte (the stream selects
 *    groups 0, 10->0, 2 and 5).
 *  - 04_m1.uha (43), 04_m2.uha (59) and 04_m3.uha (75) each expand to the
 *    full 5840-byte corpus with all five CRCs matching; the 298 one/two
 *    byte oracles made by UHARC04.EXE and the generated 3..24 byte vectors
 *    also decode exactly.
 *  - gmud-04m3.uha (method 87, 32 MB dictionary, 44 files, 33705622 bytes):
 *    all 44 per-file CRCs OK and `x` is byte-identical to the native
 *    UHARC04.EXE extraction.  The stream selects groups 0/2/3/6/8, runs
 *    26 blocks (25 model resets) and therefore needs the container block
 *    table (see decode_b).
 *  - The distance class tables have 44 entries (classes 0..43), not 12;
 *    12 is only the range used by short/early streams.  Truncating them
 *    was the reason a first-class-12 match desynchronised the stream.
 *  - Details that matter for exactness (all verified against the original
 *    decoder under gdb):
 *      * block start zeroes fen/cnt for contexts 0..768 only, sets
 *        ext[0..768]=1, halves the 66 decision models 0..65, rescales
 *        contexts 769..1040 (which also halves the seeded uniform models
 *        1027..1040 from count 8 to 4) and sets all 256 hist410 entries to
 *        37440 (the first literal therefore stays below the uniform-mode
 *        threshold and is PPM-coded).
 *      * word_44D0F4 / word_44C8EE are nominally filled with 33/15, but
 *        later DGROUP initialisers overwrite parts of them, so the values
 *        the decoder really uses are 33 (10 for 1009..1016, 44 for
 *        1017..1026) and 15 (6 for context 768, 8 for 993..1016).  The
 *        768 / 1025 weights drive the literal escape and length models.
 *      * several tables in the executable are patched at initialisation
 *        time and differ from the raw DGROUP image: dbase = 1,2,4,8,...,
 *        drange[0]=1, mrate[0]=1, lenbase[0]=2, lenbits[24]=2 and
 *        stt[0]=0x10.
 *      * the literal decision between "direct" and "escape" coding compares
 *        the running prices p894/p890; both paths update the same two
 *        models, and the direct path also adds its context price to p880.
 *      * the group 5/6 predictor runs a six-order cost loop whose
 *        dword_445AD4[257*order] operand aliases its own running sum; the
 *        greedy comparison starts from order 0 on every call, so the order
 *        can move.  dword_431928[order] (0x7F for 0..3, 7 for 4, 3 for 5)
 *        paces the short-period order search that fills pred2a4/2a8.
 *      * sub_414420 (predictor reset) clears 0x1E40 bytes but then stores
 *        2 in dword_4452A8 and seeds the [28..30] sentinels of the four
 *        31-dword records (pred43[28..30], [59..61], [90..92], [121..123])
 *        with -1.  pred2a8 selects pred4bc[] and is live before the first
 *        order search of a block.
 *      * the long-path error accumulators pred43[23]/[24] are decayed by
 *        pred43[25]/[26] only when the whole low byte of pred43[27] is 0
 *        (`test byte ptr [edx+6Ch],0FFh`), i.e. every 256 calls; 16 is the
 *        cadence of the coefficient nudge only.
 *      * a group switch must not clear dword_4312D4 (last decided-context
 *        byte): only sub_40F190 clears it after consuming it.  Clearing it
 *        in the group switch silently loses decision-history updates.
 *
 * Blocks: sub_40EB70 advances dword_44C8A8 by 0x20000, clamps it to the
 * total, then walks the container's cumulative file-end table
 * (dword_44C8D0 / dword_44C8C0) to the first entry >= that value and makes
 * it the new block end.  uharc_dec5v_decode() keeps the old single-block
 * behaviour; uharc_dec5v_decode_b() takes that table and reproduces the
 * resets.  The container must pass it (see uharc_dec_decode_b).
 *
 * Return codes: 0 ok, 1 bad args, 2 nomem, 3 input short, 4 output error,
 * 7 data error.
 */

/* ------------------------------------------------------------------------
 * Semantic name map (reading aid; no identifier is renamed).
 *
 * 0.4 core 5 (methods 40..87) is the direct ancestor of 0.6 core 5 (ALZ).
 * The concepts are the same; the names below are the 0.4 DGROUP/register
 * spellings, with the equivalent 0.6 / seb3773 ALZ name on the right.
 *
 *   code, range, ct, clo, chi       range coder: code/range and the current
 *                                    interval [clo,chi) of total `ct`
 *                                    (== 0.6 low/range, f_lo/f_hi/f_total)
 *   fen, cnt, ext, escctx           literal PPM model: Fenwick tree, counts,
 *                                    escape weight, escape/secondary context
 *   s913, s914                      single-byte exclusion flag / symbol
 *                                    (== 0.6 fc2/fc3, alz bm_flag/bm_predb)
 *   litm[], mode, st911             decision model (5 symbols), last decision
 *                                    and decision-history state
 *                                    (== 0.6 state[]/fb1, token class)
 *   group, s910, s90f               escape selector 0..10 (== 0.6 fb8),
 *                                    "selector changed" flag, channel shift
 *   fam                             method family -m1/-m2/-m3 (method/16)
 *   rep, c905, mdist                repeat count, match length, match
 *                                    distance (== 0.6 e84)
 *   mru[], c901                     recent-distance ring, MRU update selector
 *   dprob                           distance-tree probability
 *   c906, s90e, c87c, s90a,
 *   s909, s90d, c8e8[], e8e0[]      multimedia side predictor: predicted
 *                                    byte, sign, rate/channel, slot, crossover
 *                                    flag and saved state (== 0.6 fb7/fbE/p43)
 *   p880, p88c, p890, p894, seq898  running probability->cost accounting
 *                                    (== 0.6 f80a, alz_score_cum)
 *   hist4, pos, wpos, prevb/hasprev byte history, output/window positions,
 *                                    previous byte
 * ------------------------------------------------------------------------ */

/* Core-5 context lifecycle, group/literal/match dispatch and block boundaries. */
#include "uha04_dec5_int.h"

/* group selection shared by the decision escape and the block start */
/* sub_40EB70-adjacent: apply a new escape selector / group (0..10). */
/* Group 0 is pure order-0, 1..4 are per-position literal contexts, 5..9
 * engage the byte predictor, 10 means "reset, then use group 0".  `group`
 * here is the 0.6 `fb8` escape_selector of seb3773's ALZ model. */
void uha04_core5_switch_group(d5v *d, unsigned ng)
{
    unsigned i;
#if U4_DEBUG
    fprintf(stderr, "group_switch -> %u (was %u) pos=%lu out=%lu\n",
            ng, (unsigned)d->group, d->pos, d->out_tot);
#endif
    if (ng == (unsigned)d->group) {
        d->s910 = 0;
        return;
    }
    d->s910 = (unsigned char)(ng == 10u);
    if (ng == 10u) {
        for (i = 512u; i < 768u; i++) uha04_core5_rescale_context(d, i);
        ng = 0;
    }
    d->group = (unsigned char)ng;
    d->ctx878 = d5v_mbase[ng];
    d->rate884 = d5v_mrate[ng];
    d->s90f = d5v_mshift[ng];
    d->s90e = 0;
    d->c906 = 0;
    d->c87c = 0;
    /* dword_4312D4 (last decided-context byte) is NOT cleared here in the
     * original: only sub_40F190 clears it after consuming it. */
    if (ng > 4u) uha04_core5_reset_predictor(d);
}

/* ------------------------------------------------------------------ */
/* context selection / update                                         */
/* ------------------------------------------------------------------ */

/* sub_40F500: group-0 context update (byte history only) */
static void uha04_core5_update_order_zero_history(d5v *d, unsigned sym)
{
    d->hist4 = ((d->hist4 << 8) + (sym & 0xFFu)) & D5V_M32;
    d->pos++;
}

/* sub_40F240: context update for groups 1..4 */
static void uha04_core5_update_group_history(d5v *d, unsigned sym)
{
    unsigned v1 = sym & 0xFFu;
    unsigned v2 = (unsigned char)(v1 - (unsigned)d->c906);
    unsigned v3;

    if (d->s90e) v2 = (unsigned char)(0u - v2);
    if (v2 >= 0x80u) d->s90e = (unsigned char)(d->s90e ? 0 : 1);
    if (d->group == 1u) {
        v3 = 16u * (unsigned)d5v_g1tab[((unsigned)d->ctx878 - 1u) & 0xFu]
           + (unsigned)d5v_gtab[v2] + 769u;
        d->ctx878 = v3;
    } else if (d->group == 2u) {
        d->ctx878 = 16u * d->c87c + (unsigned)d5v_gtab[v2] + 801u;
    } else if (d->group == 3u) {
        if (d->s909) {
            v2 = (unsigned char)(v1 - (d->hist4 >> 16));
            d->s90e = d->s90d;
            if (d->s90d) v2 = (unsigned char)(0u - v2);
            if (v2 >= 0x80u) d->s90e = (unsigned char)(d->s90e ? 0 : 1);
        }
        {
            unsigned idx = (unsigned)d->s90a;
            if (v1 == (unsigned)d->c8e8[idx]) d->e8e0[idx]++;
            else d->e8e0[idx] >>= 1;
        }
        d->ctx878 = 32u * d->c87c + (unsigned)d5v_g3tab[v2] + 833u;
    } else if (d->group == 4u) {
        d->ctx878 = 16u * d->c87c + (unsigned)d5v_gtab[v2] + 929u;
    } else if (d->group >= 5u) {
        uha04_core5_train_predictor(d, v1, v2);
    } else {
        d->err = 7;
        return;
    }
    {
        unsigned v4 = d->pos + 1u;
        d->hist4 = ((d->hist4 << 8) + v1) & D5V_M32;
        d->c87c = (d->pos + 1u) % d->rate884;
        d->pos++;
        d->c906 = (unsigned char)(d->hist4 >> d->s90f);
        if (d->group == 3u) {
            unsigned v8 = v4 % 6u;
            int cross;
            d->s90a = (unsigned char)v8;
            cross = (d->e8e0[v8] > 8u);
            d->c8e8[v8] = (unsigned char)(d->hist4 - (d->hist4 >> 24) + d->c906);
            d->s909 = (unsigned char)(cross && d->c84c < 5u);
            if (d->s909) {
                d->s90d = d->s90e;
                d->ctx878 = 32u * d->c87c + 849u;
                d->s90e = 0;
                d->c906 = d->c8e8[d->s90a];
            }
            if (cross) d->c84c++; else d->c84c = 0;
        } else if (d->group >= 5u) {
            uha04_core5_predict_byte(d);
        }
    }
}

/* ------------------------------------------------------------------ */
/* literal decode                                                     */
/* ------------------------------------------------------------------ */

/* sub_410130: decode one literal symbol (raw, before delta adjustment) */
static unsigned uha04_core5_decode_context_literal(d5v *d, unsigned ctx, unsigned model)
{
    unsigned char var18;
    unsigned f20 = 1, f1c = 1;
    unsigned char saved_s913 = d->s913;

    d->seq898 = (d->seq898 + 1u) & 0xFFu;
    d->p880 = (d->p880 - d->hist410[d->seq898]) & D5V_M32;
    d->p88c = 0;
    d->escctx = model;
#if U4_DEBUG
    fprintf(stderr, "  litin out=%lu ctx=%u model=%u p880=%lu p890=%lu p894=%lu s913=%u s914=%02X hasprev=%u\n",
            d->out_tot, ctx, model, d->p880, d->p890, d->p894,
            (unsigned)d->s913, (unsigned)d->s914, (unsigned)d->hasprev);
#endif

    if (d->p880 < 0x6D4250UL || d->p880 >= 0xFEFF01UL) {
        var18 = (unsigned char)uha04_core5_decode_symbol(d, ctx);
        goto store;
    }
    if (d->p880 >= 0x91ADC0UL) {
        unsigned sym;
        d->ct = 256u;
        d->range /= 256u;
        if (d->range == 0) { d->err = 7; return 0; }
        sym = (unsigned)((d->code / d->range) & 0xFFu);
        d->clo = sym;
        d->chi = sym + 1u;
        uha04_core5_range_apply_interval(d);
        if (d->err) return 0;
        uha04_core5_accumulate_symbol_price(d, ctx, sym);
        var18 = (unsigned char)sym;
        goto store;
    }
    if (d->p894 >= d->p890) {
        /* direct: decode from the literal context, price in model 0x300 */
        unsigned raw = uha04_core5_decode_symbol(d, ctx);
        unsigned ebp = d->p88c;
        unsigned edi;
        unsigned char sym_byte;
        if (d->err) return 0;
        d->p88c = 0;
        d->escctx = 1029u;
        d->s913 = 0;
        if (d->hasprev)
            sym_byte = d->s90e ? (unsigned char)(d->prevb - raw)
                         : (unsigned char)(d->prevb + raw);
        else sym_byte = (unsigned char)raw;
#if U4_DEBUG
        fprintf(stderr, "    direct raw=%u prevb=%02X s90e=%u sym_byte=%02X\n",
                raw, (unsigned)d->prevb, (unsigned)d->s90e, (unsigned)sym_byte);
#endif
        uha04_core5_accumulate_symbol_price(d, 0x300u, (unsigned)sym_byte);
        edi = d->p88c;
        var18 = (unsigned char)raw;
        f20 = 1;
        d->escctx = 1029u;
        d->p88c = ebp;
        uha04_core5_update_context(d, (unsigned)sym_byte, 0x300u);
        d->p894 = ((d->p894 * 31u) >> 5) + edi;
        d->escctx = model;
        f1c = 0;
        goto store;
    }
    {
        /* escape: decode from model 0x300 and price in the literal context */
        unsigned raw, ebp, edi;
        d->s913 = 0;
        d->escctx = 1029u;
        raw = uha04_core5_decode_symbol(d, 0x300u);
        if (d->err) return 0;
        f20 = 0;
        edi = d->p88c;
        d->p880 = (d->p880 + edi) & D5V_M32;
        d->hist410[d->seq898] = edi;
        if (d->hasprev) {
            if (d->s90e) var18 = (unsigned char)(d->prevb - raw);
            else var18 = (unsigned char)(raw - d->prevb);
        } else {
            var18 = (unsigned char)raw;
        }
        d->s913 = saved_s913;
        d->escctx = model;
        d->p88c = 0;
        uha04_core5_accumulate_symbol_price(d, ctx, (unsigned)var18);
        ebp = d->p88c;
        d->escctx = 1029u;
        d->p88c = ebp;
        uha04_core5_update_context(d, (unsigned)raw, 0x300u);
        d->p894 = ((d->p894 * 31u) >> 5) + edi;
        d->escctx = model;
        f1c = 0;
    }
store:
    uha04_core5_update_context(d, (unsigned)var18, ctx);
    if (f20) {
        d->hist410[d->seq898] = d->p88c;
        d->p880 = (d->p880 + d->p88c) & D5V_M32;
    }
    if (f1c) d->p894 = ((d->p894 * 31u) >> 5) + d->p88c;
    d->p890 = ((d->p890 * 31u) >> 5) + d->p88c;
    return (unsigned)var18;
}

/* sub_410010: decode and emit one literal */
/* Routes the literal through the side predictor's context when a group
 * 5..9 is active (== 0.6 d5_litdec / seb3773 alz_side_decode_literal),
 * otherwise through uha04_core5_decode_symbol()/uha04_core5_decode_context_literal() of the plain byte model. */
static void uha04_core5_decode_literal(d5v *d)
{
    unsigned sym;
    unsigned char prevbyte = 0;

    d->hasprev = 0;
    if (d->group) {
        unsigned model = 0x405u + (unsigned)d->group;
        prevbyte = d->c906;
        if (d->s913) {
            if (d->s90e) d->s914 = (unsigned char)(prevbyte - d->s914);
            else d->s914 = (unsigned char)(d->s914 - prevbyte);
        }
        d->hasprev = 1;
        d->prevb = prevbyte;
        sym = uha04_core5_decode_context_literal(d, (unsigned)d->ctx878, model);
        if (d->err) return;
        sym = d->s90e ? (unsigned char)(prevbyte - sym)
                      : (unsigned char)(prevbyte + sym);
    } else {
        unsigned v = (unsigned char)d->hist4;
        if (d->s910) v += 0x200u;
        else if ((v & 0xC0u) == ((unsigned)(d->hist4 >> 8) & 0xC0u)) v += 0x100u;
        sym = uha04_core5_decode_context_literal(d, v, 0x403u);
        if (d->err) return;
        sym &= 0xFFu;
    }
    uha04_core5_emit_byte(d, sym);
    if (d->group) uha04_core5_update_group_history(d, sym);
    else uha04_core5_update_order_zero_history(d, sym);
    d->s913 = 0;
    d->dict[d->wpos] = (unsigned char)sym;
    d->wpos = (d->wpos + 1u) & d->dictmask;
#if U4_DEBUG
    fprintf(stderr, "lit pos=%lu grp=%u sym=%02X\n", d->out_tot, (unsigned)d->group,
            (unsigned)sym);
#endif
}

/* ------------------------------------------------------------------ */
/* match decode                                                       */
/* ------------------------------------------------------------------ */

/* sub_40F580: decode distance and length of a match */
/* Walks the 12-bit distance tree (dprob, mru[], dbase/drange/dbase12) into
 * `mdist`, then the length model into `c905`.  Equivalent to 0.6
 * d5_matchdist() plus its length decode. */
static void uha04_core5_decode_match(d5v *d)
{
    unsigned sym = 0;
    unsigned model;
    unsigned pred = 0;

    if (d->mode == 2u) {
        d->c901 = 0;
        d->mdist = d->mru[0];
    } else {
        model = (d->mode != 1u) ? 1018u : 1017u;
        d->escctx = 1040u;
        sym = uha04_core5_decode_symbol(d, model);
        if (d->err) return;
        sym &= 0xFFu;
#if U4_DEBUG
        fprintf(stderr, "  distsym out=%lu mode=%u model=%u sym=%u total=%u\n",
                d->out_tot, (unsigned)d->mode, model, sym, d->ct);
#endif
        uha04_core5_update_context(d, sym, model);
        if (d->mode != 1u) {
            d->c901 = (unsigned char)sym;
            if (sym >= 12u) { d->err = 7; return; }
            d->mdist = d->mru[sym];
        } else {
            unsigned long off = 0;
            unsigned long rng2;
            int flag = -1;
            if (sym >= 44u) { d->err = 7; return; }
            d->mdist = d5v_dbase[sym];
            if (sym != 0) {
                unsigned long dist = d->mdist;
                rng2 = d5v_drange[sym];
                if (dist + rng2 - 1u > d->pos) rng2 = d->pos - dist + 1u;
                if (rng2 >= 4u) {
                    unsigned point;
                    d->ct = 4096u;
                    d->range /= 4096u;
                    if (d->range == 0) { d->err = 7; return; }
                    point = (unsigned)((d->code / d->range) & 0xFFFFu);
                    flag = (point >= d->dprob) ? 1 : 0;
                    if (flag) {
                        d->chi = 4096u;
                        d->clo = d->dprob;
                        d->dprob -= d->dprob >> 6;
                    } else {
                        d->chi = d->dprob;
                        d->clo = 0;
                        d->dprob += (4096u - d->dprob) >> 6;
                    }
                    uha04_core5_range_apply_interval(d);
                    if (d->err) return;
                    rng2 >>= 1;
                }
                if (rng2 > 0x800u) {
                    unsigned long t2 = ((rng2 - 1u) >> 11) + 1u;
                    unsigned point;
                    d->ct = t2;
                    d->range /= t2;
                    if (d->range == 0) { d->err = 7; return; }
                    point = (unsigned)((d->code / d->range) & 0xFFFFu);
                    d->clo = point;
                    d->chi = point + 1u;
                    uha04_core5_range_apply_interval(d);
                    if (d->err) return;
                    off += (unsigned long)point << 11;
                    if ((unsigned long)point + 1u != t2) rng2 = 0x800u;
                    else rng2 -= (unsigned long)point << 11;
                }
                if (rng2 >= 2u) {
                    unsigned point;
                    d->ct = rng2;
                    d->range /= rng2;
                    if (d->range == 0) { d->err = 7; return; }
                    point = (unsigned)((d->code / d->range) & 0xFFFFu);
                    d->clo = point;
                    d->chi = point + 1u;
                    uha04_core5_range_apply_interval(d);
                    if (d->err) return;
                    off += point;
                }
                if (flag != -1) off = (unsigned long)flag + 2u * off;
                d->mdist = (dist + off) & D5V_M32;
                d->c901 = 0xFFu;
            } else {
                d->c901 = 0xFFu;
            }
        }
    }
    /* length model */
    if (d->mode == 1u) {
        unsigned long dd = d->mdist;
        if (dd < 0x100UL) model = 0x3FBu;
        else if (dd < 0x1000UL) model = 0x3FCu;
        else if (dd < 0x10000UL) model = 0x3FDu;
        else if (dd < 0x100000UL) model = 0x3FEu;
        else model = 0x3FFu;
    } else {
        model = 0x400u + (d->rep != 0 ? 1u : 0u) + (d->rep > 2u ? 1u : 0u);
    }
    if (model <= 0x400u) {
        unsigned long dd = d->mdist;
        if (dd > 1u) {
            unsigned c;
            c = (unsigned)d->dict[(d->wpos - dd) & d->dictmask] << 8;
            c += (unsigned)d->dict[(d->wpos - dd + 1u) & d->dictmask];
            if (model == 0x400u) c += 0x10000u;
            d->pred = d->win2 + c;
            d->predc = d->wcnt + c;
            pred = 1;
            if (*d->predc <= 0x32u) {
                unsigned point;
                d->ct = 256u;
                d->range /= 256u;
                if (d->range == 0) { d->err = 7; return; }
                point = (unsigned)((d->code / d->range) & 0xFFFFu);
                if (point < (unsigned)*d->predc) {
                    d->clo = 0;
                    d->chi = *d->predc;
                    d->s913 = 1;
                    d->s914 = *d->pred;
                    uha04_core5_range_apply_interval(d);
                    if (d->err) return;
                } else {
                    sym = (unsigned)*d->pred;
                    d->clo = *d->predc;
                    d->chi = 256u;
                    uha04_core5_range_apply_interval(d);
                    if (d->err) return;
                    model = 0;   /* do not decode from the model */
                    d->s913 = 0;
                    pred = 2;    /* predicted, no model decode */
                }
            }
        }
    }
    if (pred != 2) {
        if (model != 0) {
            d->escctx = 1039u;
            sym = uha04_core5_decode_symbol(d, model);
            if (d->err) return;
            uha04_core5_update_context(d, sym, model);
        }
    }
    if (pred) {
        unsigned ok = ((unsigned)*d->pred == sym) ? 1u : 0u;
        *d->predc = d5v_ptab[64u * ok + (unsigned)*d->predc];
        *d->pred = (unsigned char)sym;
    }
    d->c905 = d5v_lenbase[sym & 0xFFu];
    {
        unsigned nb = d5v_lenbits[sym & 0xFFu];
        if (nb) {
            unsigned point;
            d->ct = nb;
            d->range /= nb;
            if (d->range == 0) { d->err = 7; return; }
            point = (unsigned)((d->code / d->range) & 0xFFFFu);
            d->clo = point;
            d->chi = point + 1u;
            uha04_core5_range_apply_interval(d);
            if (d->err) return;
            d->c905 = (unsigned char)(d->c905 + point);
        }
    }
}

/* sub_40FB80: one coded step (match or literal) */
/* sub_40FB80: one step — decode the decision and emit a match, or report
 * a literal for the caller to decode with uha04_core5_decode_literal().  Returns 1 for a
 * match, 0 for a literal.  `s913`/`s914` carry the following literal's
 * excluded byte (0.6 fc2/fc3). */
static unsigned uha04_core5_decode_token(d5v *d)
{
    unsigned ctx;
    unsigned len, dl;
    unsigned long src;

    if (d->rep) ctx = (d->rep > 2u ? 0x41u : 0x40u);
    else ctx = (unsigned)d->st911;
    if (ctx <= 0x0Fu) {
        unsigned char *p = d->lastctx + (unsigned)(d->hist4 & 0xFFFFu);
        d->lastptr = p;
        if (*p & 0x38u) ctx = (unsigned)(*p >> 3) + 0x20u;
    }
    ctx &= 0xFFu;
    if (uha04_core5_decode_decision(d, ctx) == 4u) {
        d->rep = 0;
        return 0;
    }
    if (d->err) return 1;
    d->s913 = 0;
    uha04_core5_decode_match(d);
    if (d->err) return 1;
    len = (unsigned)d->c905;
    src = (d->wpos - d->mdist) & d->dictmask;
    if (d->mdist > 1u) {
        unsigned char b = d->c901;
#if U4_DEBUG
        fprintf(stderr, "  mru b=%u mdist=%lu mode=%u\n", (unsigned)b,
                d->mdist, (unsigned)d->mode);
#endif
        if (b) {
            unsigned k = (b == 0xFFu) ? 11u : (unsigned)b;
            for (;;) {
                k = (k - 1u) & 0xFFu;
                if (k == 0xFFu) break;
                d->mru[k + 1u] = d->mru[k];
            }
            d->mru[0] = d->mdist;
        }
    }
    d->s913 = (unsigned char)(len != 0xFFu);
    if (len == 0xFFu) d->rep++;
    else d->rep = 0;
    {
        unsigned long end = src + (unsigned long)len;
        unsigned long dst = d->wpos + (unsigned long)len;
        unsigned long s914pos = (src + (unsigned long)len) & d->dictmask;
#if U4_DEBUG
        fprintf(stderr, "  preout err=%d len=%u src=%lu dst=%lu mask=%lu grp=%u c901=%u mode=%u\n",
                d->err, len, src, dst, d->dictmask, (unsigned)d->group,
                (unsigned)d->c901, (unsigned)d->mode);
#endif
        if (end > d->dictmask || dst > d->dictmask) {
            dl = (unsigned char)len;
            while (dl) {
                unsigned char b = d->dict[src];
                uha04_core5_emit_byte(d, b);
                if (d->group) uha04_core5_update_group_history(d, b);
                else uha04_core5_update_order_zero_history(d, b);
                d->dict[d->wpos] = b;
                src = (src + 1u) & d->dictmask;
                d->wpos = (d->wpos + 1u) & d->dictmask;
                dl--;
            }
        } else {
            unsigned long n = len;
            unsigned char *s = d->dict + src;
            unsigned char *t = d->dict + d->wpos;
            d->wpos = (d->wpos + (unsigned long)len) & d->dictmask;
            if (d->group) {
                while (n--) {
                    unsigned char b = *s++;
                    *t++ = b;
                    uha04_core5_update_group_history(d, b);
                }
            } else {
                d->pos += (unsigned long)len;
                while (n--) {
                    unsigned char b = *s++;
                    *t++ = b;
                    d->hist4 = ((d->hist4 << 8) + (unsigned long)b) & D5V_M32;
                }
            }
            uha04_core5_emit_bytes(d, d->dict + src, (unsigned long)len);
            d->out_tot += (unsigned long)len;
#if U4_DEBUG
            fprintf(stderr, "  postput err=%d out_tot=%lu fill=%u\n",
                    d->err, d->out_tot, d->out_fill);
#endif
        }
        if (d->s913)
            d->s914 = d->dict[s914pos];
    }
#if U4_DEBUG
    fprintf(stderr, "match pos=%lu m=%u dist=%lu len=%u c901=%u err=%d\n",
            d->out_tot, (unsigned)d->mode, d->mdist, len, (unsigned)d->c901,
            d->err);
#endif
    return 1;
}

/* sub_40EB70: block start (one block per stream here) */
static int uha04_core5_start_block(d5v *d)
{
    unsigned i;
    memset(d->fen, 0, 0x60200u);
    memset(d->cnt, 0, 0x60200u);
    for (i = 0; i <= 768u; i++) d->ext[i] = 1;
    for (i = 0; i < 66u; i++) uha04_core5_rescale_decision(d->litm + (size_t)i * 6u);
    for (i = 769u; i < D5V_NCTX; i++) uha04_core5_rescale_context(d, i);
    for (i = 0; i < 256u; i++) d->hist410[i] = 37440UL;
    d->p880 = 9547200UL;
    d->p894 = 0;
    d->p890 = 0;
    d->seq898 = 255u;
    /* Advance the block end (tail of sub_40EB70): +0x20000 clamped to the
     * total, then snap forward to the first container file end that is
     * >= that value.  Without the table the whole stream is one block. */
    if (d->cum && d->ncum) {
        unsigned long next = d->blockend + 0x20000UL;
        if (next > d->out_len) next = d->out_len;
        while (d->cum_idx < d->ncum && d->cum[d->cum_idx] < next)
            d->cum_idx++;
        if (d->cum_idx < d->ncum) d->blockend = d->cum[d->cum_idx];
        else d->blockend = d->out_len;
    } else {
        d->blockend = d->out_len;
    }
    /* 11-way uniform group selector */
    d->ct = 11u;
    d->range /= 11u;
    if (d->range == 0) { d->err = 7; return 7; }
    {
        unsigned point = (unsigned)((d->code / d->range) & 0xFFu);
        d->clo = point;
        d->chi = point + 1u;
        uha04_core5_range_apply_interval(d);
        if (d->err) return d->err;
        uha04_core5_switch_group(d, point);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* public API                                                         */
/* ------------------------------------------------------------------ */

int uharc_dec5v_init(void **pctx, int method)
{
    d5v *d;
    unsigned long dictsz;
    unsigned i;

    if (!pctx) return 1;
    *pctx = 0;
    uha04_core5_initialize_prices();
    if (method < 40 || method > 87) return 1;
    dictsz = 1UL << (((method - 40) % 16) + 10);

    d = (d5v *)calloc(1, sizeof(*d));
    if (!d) return 2;
    d->method = method;
    d->fam = (unsigned char)(method <= 55 ? 1 : (method <= 71 ? 2 : 3));
    d->dictsz = dictsz;
    d->dictmask = dictsz - 1UL;
    d->dict = (unsigned char *)calloc(1, (size_t)(dictsz + 256UL));
    d->fen = (unsigned short *)calloc(1, (size_t)D5V_NCTX * 512u);
    d->cnt = (unsigned short *)calloc(1, (size_t)D5V_NCTX * 512u);
    d->win2 = (unsigned char *)calloc(1, 0x20000u);
    d->wcnt = (unsigned char *)calloc(1, 0x20000u);
    if (!d->dict || !d->fen || !d->cnt || !d->win2 || !d->wcnt) {
        uharc_dec5v_free(d);
        return 2;
    }
    /* contexts 1027..1040: uniform 8 (initialised once) */
    for (i = 1027u; i < D5V_NCTX; i++) {
        unsigned short *f = d->fen + (size_t)i * 256u;
        unsigned short *c = d->cnt + (size_t)i * 256u;
        unsigned k;
        f[0] = 2048u;
        c[0] = 8u;
        for (k = 1; k < 256u; k++) {
            c[k] = 8u;
            f[k] = (unsigned short)(8u * (k & (0u - k)));
        }
    }
    for (i = 769u; i < 1027u; i++) d->ext[i] = 1;
    memset(d->wcnt, 0x3F, 0x20000u);
    for (i = 0; i < 396u; i++) {
        const unsigned short *src;
        if (i < 64u) src = d5v_lseed0;
        else if (i < 66u) src = d5v_lseed1;
        else break;
        d->litm[i * 6u + 0u] = src[0];
        d->litm[i * 6u + 1u] = src[1];
        d->litm[i * 6u + 2u] = src[2];
        d->litm[i * 6u + 3u] = src[3];
        d->litm[i * 6u + 4u] = src[4];
        d->litm[i * 6u + 5u] = src[5];
    }
    for (i = 0; i < 12u; i++) d->mru[i] = D5V_M32;
    d->mdist = D5V_M32;
    d->dprob = 2048u;
    d->mode = 1;
    d->group = 0;
    d->c901 = 0xFFu;
    d->escctx = 1029u;
    d->ctx878 = 769u;
    d->rate884 = 0;
    d->p880 = 9547200UL;
    d->seq898 = 255u;
    d->lastptr = 0;
    d->hasprev = 0;
    d->prevb = 0;
    *pctx = d;
    return 0;
}

void uharc_dec5v_free(void *ctx)
{
    d5v *d = (d5v *)ctx;
    if (!d) return;
    free(d->dict);
    free(d->fen);
    free(d->cnt);
    free(d->win2);
    free(d->wcnt);
    free(d);
}

int uharc_dec5v_decode_b(void *ctx, const unsigned long *cum,
                         unsigned long ncum,
                         uharc_dec_read_cb rcb, void *rctx,
                         uharc_dec_write_cb wcb, void *wctx,
                         unsigned long out_len)
{
    d5v *d = (d5v *)ctx;
    int err;

    if (!d || !rcb || !wcb) return 1;
    if (ncum == 0UL) cum = 0;
    d->cum = cum;
    d->ncum = cum ? ncum : 0UL;
    d->cum_idx = 0UL;
    d->blockend = 0UL;
    if (out_len == 0) return 0;
    d->inb = (unsigned char *)malloc(65536UL);
    d->outb = (unsigned char *)malloc(65536UL);
    if (!d->inb || !d->outb) {
        free(d->inb); free(d->outb);
        d->inb = 0; d->outb = 0;
        return 2;
    }
    d->rcb = rcb; d->rctx = rctx;
    d->wcb = wcb; d->wctx = wctx;
    d->in_cap = 65536u;
    d->out_cap = 65536u;
    d->in_pos = 0; d->in_avail = 0;
    d->out_fill = 0;
    d->out_tot = 0;
    d->out_len = out_len;
    d->in_tot = 0;
    d->err = 0;
    uha04_core5_range_init(d);
    while (d->out_tot < d->out_len && !d->err) {
#if U4_DEBUG
        fprintf(stderr, "loop out=%lu err=%d grp=%u\n", d->out_tot, d->err,
                (unsigned)d->group);
#endif
        if (d->out_tot >= d->blockend) {
            if (uha04_core5_start_block(d) != 0) break;
        }
        if (!uha04_core5_decode_token(d)) {
            uha04_core5_decode_literal(d);
        }
    }
    err = d->err;
#if U4_DEBUG
    fprintf(stderr, "decode end err=%d out_tot=%lu out_len=%lu blockend=%lu in_tot=%lu\n",
            err, d->out_tot, d->out_len, d->blockend, d->in_tot);
#endif
    if (err == 0 && d->out_fill) {
        if (wcb(wctx, d->outb, d->out_fill) != 0) err = 4;
    }
    free(d->inb);
    free(d->outb);
    d->inb = 0;
    d->outb = 0;
    return err;
}

/* single-block entry: no container file-end table */
int uharc_dec5v_decode(void *ctx, uharc_dec_read_cb rcb, void *rctx,
                       uharc_dec_write_cb wcb, void *wctx,
                       unsigned long out_len)
{
    return uharc_dec5v_decode_b(ctx, 0, 0UL, rcb, rctx, wcb, wctx, out_len);
}
