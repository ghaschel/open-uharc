/* Core-5 symbol frequencies, Fenwick trees and decision model adaptation. */
#include "uha04_dec5_int.h"

/* ------------------------------------------------------------------ */
/* PPM model                                                          */
/* ------------------------------------------------------------------ */

/* sub_40EE90: halve one context, rebuild its Fenwick tree */
void uha04_core5_rescale_context(d5v *d, unsigned ctx)
{
    unsigned short *raw = d->cnt + (size_t)ctx * 256u;
    unsigned short *fr = d->fen + (size_t)ctx * 256u;
    unsigned total = 0;
    unsigned i, k, j;
    for (i = 0; i < 256u; i++) {
        raw[i] = (unsigned short)(((unsigned)raw[i] + 1u) >> 1);
        total = (total + (unsigned)raw[i]) & 0xFFFFu;
    }
    for (i = 1; i < 256u; i++) fr[i] = raw[i - 1u];
    fr[0] = (unsigned short)total;
    for (k = 1; k < 128u; k *= 2u) {
        j = 256u - 2u * k;
        for (;;) {
            fr[j] = (unsigned short)(fr[j] + fr[j - k]);
            if (j == 2u * k) break;
            j -= 2u * k;
        }
    }
    if (ctx < 1027u)
        d->ext[ctx] = (unsigned short)(((unsigned)d->ext[ctx] >> 2) + 1u);
}

/* add 'inc' to symbol 'sym' of context 'ctx' */
static void uha04_core5_add_fenwick_count(d5v *d, unsigned ctx, unsigned sym, unsigned inc)
{
    unsigned short *fr = d->fen + (size_t)ctx * 256u;
    unsigned short *raw = d->cnt + (size_t)ctx * 256u;
    unsigned v;
    raw[sym] = (unsigned short)(raw[sym] + inc);
    v = (sym + 1u) & 0xFFu;
    while (v) {
        fr[v] = (unsigned short)(fr[v] + inc);
        v = (v + (v & (0u - v))) & 0xFFu;
    }
    fr[0] = (unsigned short)(fr[0] + inc);
}

/* DGROUP word_44D0F4 / word_44C8EE: per-context count and escape-model
 * increments.  The original tables are 1027 words filled with 33 / 15, but
 * later initialisers of adjacent DGROUP variables overwrite parts of them,
 * so the values the decoder actually sees are:                       */
static unsigned uha04_core5_symbol_increment(unsigned ctx)
{
    if (ctx >= 1017u) return 44u;
    if (ctx >= 1009u) return 10u;
    return 33u;
}

static unsigned uha04_core5_escape_increment(unsigned ctx)
{
    if (ctx >= 993u && ctx <= 1016u) return 8u;
    if (ctx == 768u) return 6u;
    return 15u;
}

/* sub_40EFE0: update context 'ctx' with symbol 'sym' */
void uha04_core5_update_context(d5v *d, unsigned sym, unsigned ctx)
{
    unsigned inc = uha04_core5_symbol_increment(ctx);
    unsigned esc = (unsigned)d->escctx;
#if U4_DEBUG
    fprintf(stderr, "    upd ctx=%u sym=%02X esc=%u out=%lu\n", ctx, sym, esc,
            d->out_tot);
#endif
    if (d->cnt[(size_t)ctx * 256u + sym] == 0) {
        unsigned w = uha04_core5_escape_increment(ctx);
        d->ext[ctx] = (unsigned short)(d->ext[ctx] + inc);
        uha04_core5_add_fenwick_count(d, esc, sym, w);
        if ((unsigned)d->fen[(size_t)esc * 256u] >= 0x4000u) uha04_core5_rescale_context(d, esc);
    }
    if (ctx != 768u) {
        uha04_core5_add_fenwick_count(d, ctx, sym, inc);
        if ((unsigned)((unsigned)d->ext[ctx] +
                       (unsigned)d->fen[(size_t)ctx * 256u]) >= 0x4000u)
            uha04_core5_rescale_context(d, ctx);
    }
}

/* sub_410440: decode one symbol from context 'ctx' (PPM with escape) */
/* The ALZ literal byte model, equivalent to 0.6 d5_ppmdec() / seb3773
 * alz_bm_decode_literal().  A non-zero s913 excludes symbol s914; on an
 * escape the symbol is re-decoded in the secondary context `escctx` with
 * the symbols of `ctx` excluded. */
unsigned uha04_core5_decode_symbol(d5v *d, unsigned ctx)
{
    unsigned short *fen = d->fen + (size_t)ctx * 256u;
    unsigned short *cnt = d->cnt + (size_t)ctx * 256u;
    unsigned vctx = ctx;
    unsigned total, point, rem, sym, step;

#if U4_DEBUG
    fprintf(stderr, "sym ctx=%u fen0=%u ext=%u esc=%u p880=%lu p890=%lu p894=%lu\n",
            ctx, (unsigned)fen[0], ctx < 1027u ? (unsigned)d->ext[ctx] : 0u,
            d->escctx, d->p880, d->p890, d->p894);
#endif
    total = fen[0];
    if (d->s913) total = (unsigned)((total - cnt[d->s914]) & 0xFFFFu);
#if U4_DEBUG
    if (ctx == 1016u) {
        unsigned q;
        fprintf(stderr, "    ctx1016 total=%u: ", total);
        for (q = 0; q < 256u; q++) if (cnt[q]) fprintf(stderr, "%02X=%u ", q, cnt[q]);
        fprintf(stderr, "\n");
    }
#endif
    if (total == 0) {
        vctx = (unsigned)d->escctx;
        fen = d->fen + (size_t)vctx * 256u;
        cnt = d->cnt + (size_t)vctx * 256u;
        total = fen[0];
        if (d->s913) total = (unsigned)((total - cnt[d->s914]) & 0xFFFFu);
#if U4_DEBUG
        fprintf(stderr, "  escape-to ctx=%u total=%u\n", vctx, total);
#endif
        if (total == 0) { d->err = 7; return 0; }
        d->ct = total;
        d->range /= total;
        if (d->range == 0) { d->err = 7; return 0; }
        point = (unsigned)((d->code / d->range) & 0xFFFFu);
        rem = (total - point) & 0xFFFFu;
        goto search;
    }
    d->ct = (total + (unsigned)d->ext[ctx]) & 0xFFFFu;
    d->range /= d->ct;
    if (d->range == 0) { d->err = 7; return 0; }
    point = (unsigned)((d->code / d->range) & 0xFFFFu);
    if (point < total) {
        rem = (total - point) & 0xFFFFu;
        goto search;
    }
    /* escape interval [total, ct) */
    d->clo = total;
    d->chi = d->ct;
    {
        unsigned idx = (unsigned)(((d->ct - total) << 14) / d->ct);
        if (idx > 16383u) idx = 16383u;
        d->p88c = (d->p88c + (unsigned long)d5v_price[idx]) & D5V_M32;
    }
    uha04_core5_range_apply_interval(d);
    if (d->err) return 0;
    {
        unsigned esc = (unsigned)d->escctx;
        unsigned short *efen = d->fen + (size_t)esc * 256u;
        unsigned short *ecnt = d->cnt + (size_t)esc * 256u;
        unsigned sum, t;

        sum = uha_sum16_where_nonzero(cnt, ecnt);
        if (d->s913 && cnt[d->s914] == 0)
            sum = (sum + (unsigned)ecnt[d->s914]) & 0xFFFFu;
        t = (unsigned)((efen[0] - sum) & 0xFFFFu);
#if U4_DEBUG
        fprintf(stderr, "    escctx=%u efen0=%u sum=%u t=%u\n",
                esc, (unsigned)efen[0], sum, t);
#endif
        if (t == 0) { d->err = 7; return 0; }
        d->ct = t;
        d->range /= t;
        if (d->range == 0) { d->err = 7; return 0; }
        point = (unsigned)((d->code / d->range) & 0xFFFFu);
        {
            /* Descending walk over the symbols absent from ctx, s914
             * excluded when s913 is set (see uha_desc_search_zero). */
            uint32_t acc;
            int s = uha_desc_search_zero(cnt, ecnt, d->s913 ? (int)d->s914 : -1, point, &acc);
            if (s < 0) { d->err = 7; return 0; }
            sym = (unsigned)s;
            sum = acc;
        }
        d->chi = sum;
        d->clo = (unsigned)((sum - (unsigned)ecnt[sym]) & 0xFFFFu);
        {
            unsigned idx = (unsigned)(((d->chi - d->clo) << 14) / d->ct);
            if (idx > 16383u) idx = 16383u;
            d->p88c = (d->p88c + (unsigned long)d5v_price[idx]) & D5V_M32;
        }
        uha04_core5_range_apply_interval(d);
        if (d->err) return 0;
        return sym;
    }

search:
    if (!d->s913) {
        step = 128u;
        sym = 0;
        do {
            if (rem > (unsigned)fen[sym + step]) {
                rem -= (unsigned)fen[sym + step];
                sym += step;
            }
            step >>= 1;
        } while (step);
    } else {
        unsigned excl = (unsigned)d->s914;
        unsigned v43 = (unsigned)cnt[excl];
        int nofc = 0;
        step = 128u;
        sym = 0;
        do {
            unsigned cand = sym + step;
            if (nofc || cand <= excl) {
                if (rem > (unsigned)fen[cand]) {
                    rem -= (unsigned)fen[cand];
                    sym = cand;
                }
            } else if ((unsigned)fen[cand] < (v43 + rem)) {
                unsigned t = (unsigned)fen[cand];
                sym = cand;
                nofc = 1;
                rem -= t - v43;
            }
            step >>= 1;
        } while (step);
    }
    rem = (rem + point) & 0xFFFFu;
    d->chi = rem;
    d->clo = (unsigned)((rem - (unsigned)cnt[sym]) & 0xFFFFu);
    {
        unsigned idx = (unsigned)(((d->chi - d->clo) << 14) / d->ct);
        if (idx > 16383u) idx = 16383u;
        d->p88c = (d->p88c + (unsigned long)d5v_price[idx]) & D5V_M32;
    }
    uha04_core5_range_apply_interval(d);
    return sym;
}

/* sub_410990: add the price of symbol 'sym' in context 'ctx' */
void uha04_core5_accumulate_symbol_price(d5v *d, unsigned ctx, unsigned sym)
{
    unsigned short *cnt = d->cnt + (size_t)ctx * 256u;
    unsigned short *fen = d->fen + (size_t)ctx * 256u;
    unsigned short *ovl = 0;    /* original ctx counts, for the overlap case */
    unsigned v = cnt[sym];
    unsigned total;

    if (v == 0) {
        unsigned t = fen[0];
        if (d->s913) t = (unsigned)((t - cnt[d->s914]) & 0xFFFFu);
        if (t != 0) {
            unsigned e = (unsigned)d->ext[ctx];
            d->p88c = (d->p88c + (unsigned long)d5v_price[
                ((e << 14) / (t + e)) & 0x3FFFu]) & D5V_M32;
            ovl = cnt;
        }
        ctx = (unsigned)d->escctx;
        cnt = d->cnt + (size_t)ctx * 256u;
        fen = d->fen + (size_t)ctx * 256u;
        v = cnt[sym];
    }
    total = fen[0];
    if (ctx < 0x403u) {
        total = (total + (unsigned)d->ext[ctx]) & 0xFFFFu;
        if (d->s913) total = (unsigned)((total - cnt[d->s914]) & 0xFFFFu);
    } else if (!ovl) {
        if (d->s913) total = (unsigned)((total - cnt[d->s914]) & 0xFFFFu);
    } else {
        total = (unsigned)((total - uha_sum16_where_nonzero(ovl, cnt)) & 0xFFFFu);
        if (d->s913 && ovl[d->s914] == 0)
            total = (unsigned)((total - cnt[d->s914]) & 0xFFFFu);
    }
    if (total == 0) return;
    d->p88c = (d->p88c + (unsigned long)d5v_price[
        (((unsigned)v << 14) / total) & 0x3FFFu]) & D5V_M32;
}

/* ------------------------------------------------------------------ */
/* decision model (5 symbols + escape)                                */
/* ------------------------------------------------------------------ */

/* sub_40F110: rescale one 5-symbol decision model */
void uha04_core5_rescale_decision(unsigned short *e)
{
    unsigned v1 = e[2], v3 = e[3], v5 = e[4];
    unsigned v2 = (v1 - e[1] + 1) >> 1;
    unsigned v4 = (v3 - v1 + 1) >> 1;
    unsigned v6 = (e[5] - v5 + 1) >> 1;
    v2 = (unsigned short)(e[1] + v2);
    e[2] = (unsigned short)v2;
    v4 = (unsigned short)(v2 + v4);
    e[3] = (unsigned short)v4;
    {
        unsigned v7 = (unsigned short)(v4 + ((v5 - v3 + 1) >> 1));
        e[4] = (unsigned short)v7;
        e[5] = (unsigned short)(v7 + v6);
    }
}

/* sub_40F190: update the decision model with symbol 1..4 */
static void uha04_core5_update_decision(d5v *d, unsigned ctx, unsigned sym)
{
    unsigned short *e = d->litm + (size_t)ctx * 6u;
    unsigned v4 = sym - 1u;
    if (sym < 2u) e[2] = (unsigned short)(e[2] + 88u);
    if (sym < 3u) e[3] = (unsigned short)(e[3] + 88u);
    if (sym < 4u) e[4] = (unsigned short)(e[4] + 88u);
    e[5] = (unsigned short)(e[5] + 88u);
    if (e[5] >= 0x4000u) uha04_core5_rescale_decision(e);
    if (d->lastptr) {
        unsigned char *p = d->lastptr;
        unsigned cur = (unsigned)*p;   /* byte, zero-extended like the original */
        if ((cur >> 6) == (unsigned)v4) {
            if ((*p & 0x3Fu) != 0x3Fu) ++*p;
        } else {
            *p = (unsigned char)(v4 << 6);
        }
        d->lastptr = 0;
    }
    d->st911 = d5v_stt[32u * v4 + (unsigned)d->st911];
#if U4_DEBUG
    fprintf(stderr, "  dec ctx=%u sym=%u e=%u,%u,%u,%u,%u\n", ctx, sym,
            (unsigned)e[0], (unsigned)e[1], (unsigned)e[2], (unsigned)e[3],
            (unsigned)e[4]);
#endif
}

/* sub_40FDB0: decode the 5-way decision (0 = escape -> group switch) */
/* Top of the ALZ stream loop (== 0.6 d5_step, seb3773 alz_decode_token_class).
 * Returns 4 for a literal, 1..3 for a match, or 0 after an escape which
 * switches the group via an 11-way uniform selector. */
unsigned uha04_core5_decode_decision(d5v *d, unsigned ctx)
{
    unsigned short *e = d->litm + (size_t)ctx * 6u;
    unsigned total = e[5];
    unsigned point, bl;

#if U4_DEBUG
    fprintf(stderr, "decision ctx=%u total=%u out=%lu\n", ctx, total, d->out_tot);
#endif
    d->ct = total;
    if (total == 0) { d->err = 7; return 4; }
    d->range /= total;
    if (d->range == 0) { d->err = 7; return 4; }
    point = (unsigned)((d->code / d->range) & 0xFFFFu);
    bl = 5u;
    do {
        bl--;
    } while (point < (unsigned)e[bl] && bl);
    d->clo = e[bl];
    d->chi = e[bl + 1u];
    uha04_core5_range_apply_interval(d);
    if (d->err) return 4;
    if (bl != 0) {
        uha04_core5_update_decision(d, ctx, bl);
        d->mode = (unsigned char)bl;
        return bl;
    }
    /* escape: 11-way uniform group selector */
    d->ct = 11u;
    d->range /= 11u;
    if (d->range == 0) { d->err = 7; return 4; }
    point = (unsigned)((d->code / d->range) & 0xFFu);
    d->clo = point;
    d->chi = point + 1u;
    uha04_core5_range_apply_interval(d);
    if (d->err) return 4;
    uha04_core5_switch_group(d, point & 0xFFu);
    d->mode = (unsigned char)uha04_core5_decode_decision(d, ctx);
    return d->mode;
}
