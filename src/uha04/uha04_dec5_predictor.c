/* Core-5 byte predictor with exact i386 wrapping arithmetic. */
#include "uha04_dec5_int.h"

/* ------------------------------------------------------------------ */
/* byte predictor for groups 5..9 (sub_414470 predict / 414820 train) */
/* ------------------------------------------------------------------ */

/* 32-bit helpers: the original is i386, so every int add/mul wraps */
static unsigned long uha04_core5_wrap_unsigned32(long v)
{
    return (unsigned long)v & D5V_M32;
}

static long uha04_core5_wrap_signed32(unsigned long u)
{
    u &= D5V_M32;
    if (u & 0x80000000UL) return -(long)((D5V_M32 - u) + 1UL);
    return (long)u;
}

static long uha04_core5_add_signed32(long a, long b)
{
    return uha04_core5_wrap_signed32(uha04_core5_wrap_unsigned32(a) + uha04_core5_wrap_unsigned32(b));
}

static long uha04_core5_subtract_signed32(long a, long b)
{
    return uha04_core5_wrap_signed32(uha04_core5_wrap_unsigned32(a) - uha04_core5_wrap_unsigned32(b));
}

static long uha04_core5_multiply_signed32(long a, long b)
{
    return uha04_core5_wrap_signed32(uha04_core5_wrap_unsigned32(a) * uha04_core5_wrap_unsigned32(b));
}

/* the original's divide-by-16 idiom truncates toward zero */
static long uha04_core5_divide_by_16(long v)
{
    return v / 16;
}

/* dword_4412A0: |signed 12-bit| */
static unsigned uha04_core5_absolute_signed12(long v)
{
    unsigned u = (unsigned)v & 0xFFFu;
    if (u & 0x800u) u = 0x1000u - u;
    return u;
}

/* sub_414420: zero all predictor state (called when a group > 4 starts) */
void uha04_core5_reset_predictor(d5v *d)
{
    unsigned i;
    for (i = 0; i < 124u; i++) {
        d->pred43[i] = 0;
        d->pred2bc[i] = 0;
    }
    for (i = 0; i < 6u; i++) d->predbc[i] = 0;
    for (i = 0; i < 128u; i++) d->pred4bc[i] = 0;
    for (i = 0; i < 6u * 257u; i++) d->p6cost[i] = 0;
    for (i = 0; i < 4u; i++) d->pred70dc[i] = 0;
    d->pred2a0 = 0;
    d->pred2a4 = 0;
    /* sub_414420: after the flat 0x1E40 clear it stores 2 in dword_4452A8,
     * then seeds the [28..30] sentinels of the four 31-dword predictor
     * records (offsets 0x1F0/0x7C*k, k=1..4) with -1. */
    d->pred2a8 = 2;
    d->pred2ac = 0;
    d->pred2b0 = 0;
    d->pred2b4 = 0;
    d->pred2b8 = 0;
    for (i = 0; i < 4u; i++) {
        long *v = d->pred43 + 31u * i;
        v[28] = -1L;
        v[29] = -1L;
        v[30] = -1L;
    }
}

/* shared every-16-calls coefficient nudge (inside 414820) */
static void uha04_core5_adapt_predictor_coefficients(d5v *d, long *v)
{
    unsigned long best = uha04_core5_wrap_unsigned32(v[12]);
    int sel = 0;
    int i;
    (void)d;
    v[12] = 0;
    for (i = 1; i < 11; i++) {
        long *pe = &v[12 + i];
        if (best > uha04_core5_wrap_unsigned32(*pe)) {
            best = uha04_core5_wrap_unsigned32(*pe);
            sel = i;
        }
        *pe = 0;
    }
    sel--;
    switch (sel) {
    case 0: if (v[5] > -32) v[5]--; break;
    case 1: if (v[5] < 32) v[5]++; break;
    case 2: if (v[6] > -32) v[6]--; break;
    case 3: if (v[6] < 32) v[6]++; break;
    case 4: if (v[7] > -32) v[7]--; break;
    case 5: if (v[7] < 32) v[7]++; break;
    case 6: if (v[8] > -32) v[8]--; break;
    case 7: if (v[8] < 32) v[8]++; break;
    case 8: if (v[8] > -32) v[9]--; break;
    case 9: if (v[8] < 32) v[9]++; break;
    default: break;
    }
    /* Long-path error-accumulator decay: the original tests the whole low
     * byte (`test byte ptr [edx+6Ch],0FFh`), i.e. it fires every 256 calls,
     * not at the 16-call coefficient nudge.  It is reached from that nudge,
     * so checking the byte here gives the same firing points. */
    if (!((unsigned char)uha04_core5_wrap_unsigned32(v[27]) & 0xFFu)) {
        long t;
        t = uha04_core5_subtract_signed32(v[23], v[25]);
        v[23] = t;
        v[25] = t;
        t = uha04_core5_subtract_signed32(v[24], v[26]);
        v[24] = t;
        v[26] = t;
    }
}

/* sub_414820: train the predictor with output byte 'sym' and delta 'dlt' */
void uha04_core5_train_predictor(d5v *d, unsigned sym, unsigned dlt)
{
    unsigned g = (unsigned)d->group;
    unsigned rate = (unsigned)d->c87c;
    unsigned sb = sym & 0xFFu;
    unsigned db = dlt & 0xFFu;
    long sym_bias, pred_next, pred_bias;

    if (g >= 7u) {
        long *v = d->pred43 + 31u * rate;

        d->pred70dc[rate] = d->s90e;
        if (g < 8u) sym_bias = (long)sb - 128;
        else sym_bias = (long)(signed char)sb;

        pred_bias = (long)(signed char)((unsigned char)uha04_core5_wrap_unsigned32(d->predbc[0])
                                  - (unsigned char)sym_bias) * 16;
        v[12] += (long)uha04_core5_absolute_signed12(pred_bias);
        v[13] += (long)uha04_core5_absolute_signed12(uha04_core5_subtract_signed32(pred_bias, v[0]));
        v[14] += (long)uha04_core5_absolute_signed12(uha04_core5_add_signed32(pred_bias, v[0]));
        v[15] += (long)uha04_core5_absolute_signed12(uha04_core5_subtract_signed32(pred_bias, v[1]));
        v[16] += (long)uha04_core5_absolute_signed12(uha04_core5_add_signed32(pred_bias, v[1]));
        v[17] += (long)uha04_core5_absolute_signed12(uha04_core5_subtract_signed32(pred_bias, v[2]));
        v[18] += (long)uha04_core5_absolute_signed12(uha04_core5_add_signed32(pred_bias, v[2]));
        v[19] += (long)uha04_core5_absolute_signed12(uha04_core5_subtract_signed32(pred_bias, v[3]));
        v[20] += (long)uha04_core5_absolute_signed12(uha04_core5_add_signed32(pred_bias, v[3]));
        v[21] += (long)uha04_core5_absolute_signed12(uha04_core5_subtract_signed32(pred_bias, d->pred2b4));
        v[22] += (long)uha04_core5_absolute_signed12(uha04_core5_add_signed32(pred_bias, d->pred2b4));

        v[23] += (long)d5v_t433140[(unsigned char)(
            (unsigned char)uha04_core5_wrap_unsigned32(d->predbc[0]) - (unsigned char)sym_bias)];
        v[24] += (long)d5v_t433140[(unsigned char)(
            (unsigned char)uha04_core5_wrap_unsigned32(v[10]) - (unsigned char)sym_bias)];

        v[11] = (long)(signed char)((unsigned char)sym_bias
                                    - (unsigned char)uha04_core5_wrap_unsigned32(v[10]));
        d->pred2b4 = v[11];
        v[27] = uha04_core5_add_signed32(v[27], 1);
        v[10] = sym_bias;
        if (!((unsigned char)uha04_core5_wrap_unsigned32(v[27]) & 0x0Fu)) uha04_core5_adapt_predictor_coefficients(d, v);

        if (g == 9u) {
            long t = d->pred2b4;
            d->pred2b4 = d->pred2b8;
            d->pred2b8 = t;
        }
        v[28] = uha04_core5_add_signed32(uha04_core5_wrap_unsigned32(v[28]) << 8, (long)db);
        if (g == 7u) {
            v[29] = uha04_core5_add_signed32(uha04_core5_wrap_unsigned32(v[29]) << 8,
                              (long)d5v_t432540[db]);
            v[30] = uha04_core5_add_signed32(uha04_core5_wrap_unsigned32(v[30]) << 8,
                              (long)d5v_t432D40[db]);
        }
        return;
    }

    /* groups 5 and 6: the short-range linear predictor */
    if (g == 6u) sym_bias = (long)(signed char)sb;
    else sym_bias = (long)sb - 128;
    pred_next = uha04_core5_subtract_signed32(sym_bias, d->pred2ac);
    pred_bias = (long)(signed char)((unsigned char)uha04_core5_wrap_unsigned32(d->predbc[3])
                              - (unsigned char)sym_bias) * 16;

    d->pred43[12] += (long)uha04_core5_absolute_signed12(pred_bias);
    d->pred43[13] += (long)uha04_core5_absolute_signed12(uha04_core5_subtract_signed32(pred_bias, d->pred43[0]));
    d->pred43[14] += (long)uha04_core5_absolute_signed12(uha04_core5_add_signed32(pred_bias, d->pred43[0]));
    d->pred43[15] += (long)uha04_core5_absolute_signed12(uha04_core5_subtract_signed32(pred_bias, d->pred43[1]));
    d->pred43[16] += (long)uha04_core5_absolute_signed12(uha04_core5_add_signed32(pred_bias, d->pred43[1]));
    d->pred43[17] += (long)uha04_core5_absolute_signed12(uha04_core5_subtract_signed32(pred_bias, d->pred43[2]));
    d->pred43[18] += (long)uha04_core5_absolute_signed12(uha04_core5_add_signed32(pred_bias, d->pred43[2]));
    d->pred43[19] += (long)uha04_core5_absolute_signed12(uha04_core5_subtract_signed32(pred_bias, d->pred43[3]));
    d->pred43[20] += (long)uha04_core5_absolute_signed12(uha04_core5_add_signed32(pred_bias, d->pred43[3]));
    d->pred43[21] += (long)uha04_core5_absolute_signed12(uha04_core5_subtract_signed32(pred_bias, d->pred43[4]));
    d->pred43[22] += (long)uha04_core5_absolute_signed12(uha04_core5_add_signed32(pred_bias, d->pred43[4]));

    d->pred43[11] = (long)(signed char)((unsigned char)sym_bias
                                        - (unsigned char)uha04_core5_wrap_unsigned32(d->pred43[10]));
    d->pred43[27] = uha04_core5_add_signed32(d->pred43[27], 1);
    d->pred43[10] = sym_bias;
    if (!((unsigned char)uha04_core5_wrap_unsigned32(d->pred43[27]) & 0x0Fu))
        uha04_core5_adapt_predictor_coefficients(d, d->pred43);

    /* dword_4454BC history, indexed by the low 7 bits of pos */
    d->pred4bc[(unsigned)d->pos & 0x7Fu] = pred_next;

    /* order search every N bytes; the mask depends on the previous call's
     * order (dword_431928: 0x7F for 0..3, 7 for 4, 3 for 5) */
    {
        static const unsigned char osearch[6] = { 0x7F, 0x7F, 0x7F, 0x7F, 7, 3 };
        unsigned prevord = (unsigned)d->pred2a0;
        if (!((unsigned)d->pos
              & (unsigned)osearch[prevord > 5u ? 0u : prevord])) {
            unsigned long v28 = 0xFFFFUL;
            unsigned long cost_idx;
            d->pred2a4 = 2;
            d->pred2a8 = 2;
            for (cost_idx = 2; cost_idx < 0x7Cu; cost_idx++) {
                unsigned long p = (unsigned)d->pos;
                unsigned long a, b, c, v31;
                a = uha04_core5_absolute_signed12(d->pred4bc[(p - 1u) & 0x7Fu]
                              - d->pred4bc[(p - 1u - cost_idx) & 0x7Fu]);
                b = uha04_core5_absolute_signed12(d->pred4bc[p & 0x7Fu]
                              - d->pred4bc[(p - cost_idx) & 0x7Fu]);
                c = uha04_core5_absolute_signed12(d->pred4bc[(p - 2u) & 0x7Fu]
                              - d->pred4bc[(p - 2u - cost_idx) & 0x7Fu]);
                v31 = a + b + c;
                d->pred2bc[cost_idx] = (long)(v31
                    + ((13UL * (unsigned long)d->pred2bc[cost_idx]) >> 4));
                if ((unsigned long)d->pred2bc[cost_idx]
                    < (unsigned long)d->pred2bc[d->pred2a4])
                    d->pred2a4 = (long)cost_idx;
                if (v31 < v28) {
                    v28 = v31;
                    d->pred2a8 = (long)cost_idx;
                }
            }
        }
    }

    /* Six-order cost loop.  dword_445AD4[257*order] in the original is a
     * mis-scaled view of the same running sum at [order*257+256], but the
     * comparison is against the current best order's sum, so the order
     * does move (greedy, first minimum wins).  dword_4452A0 is reset to 0
     * before the loop. */
    {
        unsigned char idx = (unsigned char)((unsigned)d->pos & 0xFFu);
        long diff[6];
        unsigned o;
        diff[0] = uha04_core5_subtract_signed32(sym_bias, d->predbc[0]);
        diff[1] = uha04_core5_subtract_signed32(sym_bias, d->predbc[1]);
        diff[2] = uha04_core5_subtract_signed32(sym_bias, d->predbc[2]);
        diff[3] = uha04_core5_subtract_signed32(sym_bias, d->predbc[3]);
        diff[4] = uha04_core5_subtract_signed32(pred_next, d->predbc[4]);
        diff[5] = uha04_core5_subtract_signed32(pred_next, d->predbc[5]);
        d->pred2a0 = 0;
        for (o = 0; o < 6u; o++) {
            long *cw = d->p6cost + (size_t)o * 257u;
            long cost_val;
            cw[256] = uha04_core5_subtract_signed32(cw[256], cw[(unsigned)idx]);
            cost_val = (long)d5v_t431940[(unsigned long)diff[o] & 0x1FFUL];
            cw[(unsigned)idx] = cost_val;
            cw[256] = uha04_core5_add_signed32(cw[256], cost_val);
#if U4_DEBUG
            fprintf(stderr, "    ord o=%u sum=%ld cmp=%ld diff=%ld cost_val=%ld -> ",
                    o, cw[256], d->p6cost[(size_t)d->pred2a0 * 257u + 256u],
                    diff[o], cost_val);
#endif
            if (cw[256]
                < d->p6cost[(size_t)d->pred2a0 * 257u + 256u])
                d->pred2a0 = (long)o;
#if U4_DEBUG
            fprintf(stderr, "ord=%ld\n", d->pred2a0);
#endif
        }
    }

    d->pred2b0 = d->pred2ac;
    d->pred2ac = sym_bias;
    d->pred43[28] = uha04_core5_add_signed32(uha04_core5_wrap_unsigned32(d->pred43[28]) << 8, (long)db);
    d->pred43[29] = uha04_core5_add_signed32(uha04_core5_wrap_unsigned32(d->pred43[29]) << 8,
                              (long)d5v_t432140[db]);
    d->pred43[30] = uha04_core5_add_signed32(uha04_core5_wrap_unsigned32(d->pred43[30]) << 8,
                              (long)d5v_t432940[db]);
}

/* sub_414470: produce byte_44D906 (predicted byte), byte_44D90E (sign)
 * and dword_44C878 (literal context) for groups 5..9 */
void uha04_core5_predict_byte(d5v *d)
{
    unsigned g = (unsigned)d->group;
    unsigned rate = (unsigned)d->c87c;
    unsigned ctx;
    unsigned char pb;

    if (g >= 7u) {
        long *v = d->pred43 + 31u * rate;
        unsigned long acc;
        long pred;

        v[3] = v[2];
        v[2] = v[1];
        v[1] = uha04_core5_subtract_signed32(v[11], v[0]);
        v[0] = v[11];
        acc = uha04_core5_wrap_unsigned32(uha04_core5_multiply_signed32(v[3], v[8]));
        acc += uha04_core5_wrap_unsigned32(uha04_core5_multiply_signed32(v[2], v[7]));
        acc += uha04_core5_wrap_unsigned32(uha04_core5_multiply_signed32(v[1], v[6]));
        acc += uha04_core5_wrap_unsigned32(uha04_core5_multiply_signed32(v[0], v[5]));
        acc += 16UL * uha04_core5_wrap_unsigned32(v[10]);
        acc += uha04_core5_wrap_unsigned32(uha04_core5_multiply_signed32(d->pred2b4, v[9]));
        pred = uha04_core5_divide_by_16(uha04_core5_wrap_signed32(acc));
        d->predbc[0] = pred;
        if ((unsigned long)uha04_core5_wrap_unsigned32(v[23])
            <= (unsigned long)uha04_core5_wrap_unsigned32(v[24]))
            pb = (unsigned char)uha04_core5_wrap_unsigned32(pred);
        else
            pb = (unsigned char)uha04_core5_wrap_unsigned32(v[10]);
        d->c906 = pb;
        if (g == 7u) {
            d->c906 = (unsigned char)(d->c906 + 0x80u);
            ctx = rate + 1001u;
            if (v[28]) {
                if (v[29]) {
                    if (!v[30]) ctx += 6u;
                } else ctx += 4u;
            } else ctx += 2u;
        } else if (g == 8u) {
            ctx = (v[28] ? rate : 2u) + 1009u;
        } else {
            ctx = (v[28] ? rate : 4u) + 1012u;
        }
        d->s90e = d->pred70dc[rate];
        d->ctx878 = ctx;
#if U4_DEBUG
        fprintf(stderr, "  predg%u out=%lu rate=%u ctx=%u pb=%02X s90e=%u b23=%ld b24=%ld\n",
                g, d->out_tot, rate, ctx, (unsigned)d->c906,
                (unsigned)d->s90e, v[23], v[24]);
#endif
        return;
    }

    /* groups 5 and 6 */
    {
        long *v = d->pred43;
        unsigned long acc;
        unsigned t;

        d->predbc[0] = 0;
        d->predbc[1] = d->pred2ac;
        t = ((unsigned)d->pos - (unsigned)d->pred2a4) & 0x7Fu;
        d->predbc[2] = uha04_core5_subtract_signed32((long)(2UL * uha04_core5_wrap_unsigned32(d->pred2ac)),
                                 d->pred2b0);
        v[4] = d->pred4bc[t];
        v[3] = v[2];
        v[2] = v[1];
        v[1] = uha04_core5_subtract_signed32(v[11], v[0]);
        v[0] = v[11];
        acc = uha04_core5_wrap_unsigned32(uha04_core5_multiply_signed32(v[3], v[8]));
        acc += uha04_core5_wrap_unsigned32(uha04_core5_multiply_signed32(v[2], v[7]));
        acc += uha04_core5_wrap_unsigned32(uha04_core5_multiply_signed32(v[1], v[6]));
        acc += uha04_core5_wrap_unsigned32(uha04_core5_multiply_signed32(v[0], v[5]));
        acc += 16UL * uha04_core5_wrap_unsigned32(v[10]);
        acc += uha04_core5_wrap_unsigned32(uha04_core5_multiply_signed32(v[4], v[9]));
        d->predbc[3] = uha04_core5_divide_by_16(uha04_core5_wrap_signed32(acc));
        d->predbc[4] = d->pred4bc[t];
        d->predbc[5] = d->pred4bc[
            ((unsigned)d->pos - (unsigned)d->pred2a8) & 0x7Fu];

        pb = (unsigned char)uha04_core5_wrap_unsigned32(d->predbc[d->pred2a0 & 7]);
        if (d->pred2a0 >= 4)
            pb = (unsigned char)(pb + (unsigned char)d->pred2ac);
        d->c906 = pb;
#if U4_DEBUG
        fprintf(stderr, "  predg%u out=%lu ord=%ld ac=%ld b0=%ld b1=%ld b2=%ld b3=%ld b4=%ld b5=%ld pb=%02X s90e=%u\n",
                g, d->out_tot, d->pred2a0, d->pred2ac, d->predbc[0],
                d->predbc[1], d->predbc[2], d->predbc[3], d->predbc[4],
                d->predbc[5], (unsigned)pb, (unsigned)d->s90e);
#endif
        if (g == 5u) d->c906 = (unsigned char)(d->c906 + 0x80u);
        ctx = (g == 5u) ? 993u : 997u;
        if (v[28]) {
            if (v[29]) {
                if (!v[30]) ctx += 3u;
            } else ctx += 2u;
        } else ctx += 1u;
        d->ctx878 = ctx;
    }
}
