/* Literal frequencies, exclusions, and Fenwick trees for LZP coding. */
#include <stdlib.h>
#include <string.h>
#include "lzp_model.h"

#if defined(__SSE2__)
#include <emmintrin.h>
#endif

/* ---- context model ---- */

static void model_seed_escape(uha_ctxmodel *m)
{
    int s, i, low_bit;

    for (s = 0; s < UHA_BYTE_COUNT; s++)
        m->freq[UHA_ESCAPE_CTX][s] = 8;

    m->tree[UHA_ESCAPE_CTX][0] = (uint16_t)(UHA_BYTE_COUNT * 8);
    for (i = 1; i < UHA_BYTE_COUNT; i++) {
        low_bit = i & -i;
        m->tree[UHA_ESCAPE_CTX][i] = (uint16_t)(low_bit * 8);
    }
}

void lzp_model_init(uha_ctxmodel *m)
{
    int c;

    memset(m->freq, 0, sizeof(m->freq));
    memset(m->tree, 0, sizeof(m->tree));
    memset(m->escape_weight, 0, sizeof(m->escape_weight));

    model_seed_escape(m);
    for (c = 0; c < UHA_SYMBOL_COUNT - 1; c++)
        m->escape_weight[c] = 1;
}

static void model_add_to_context(uha_ctxmodel *m, int ctx, int sym, int delta)
{
    uint32_t v;
    uint8_t idx;

    if (ctx < 0 || ctx >= UHA_SYMBOL_COUNT) return;
    if (sym < 0 || sym >= UHA_BYTE_COUNT) return;
    if (delta <= 0) return;

    v = (uint32_t)m->freq[ctx][sym] + (uint32_t)delta;
    if (v > 0xFFFF) v = 0xFFFF;
    m->freq[ctx][sym] = (uint16_t)v;

    idx = (uint8_t)(sym + 1);
    while (idx != 0) {
        v = (uint32_t)m->tree[ctx][idx] + (uint32_t)delta;
        if (v > 0xFFFF) v = 0xFFFF;
        m->tree[ctx][idx] = (uint16_t)v;
        idx = (uint8_t)(idx + (idx & -idx));
    }

    v = (uint32_t)m->tree[ctx][0] + (uint32_t)delta;
    if (v > 0xFFFF) v = 0xFFFF;
    m->tree[ctx][0] = (uint16_t)v;
}

static uint32_t model_total_of(uha_ctxmodel *m, int ctx, int prev)
{
    uint32_t res;

    if (ctx < 0 || ctx >= UHA_SYMBOL_COUNT)
        ctx = UHA_ESCAPE_CTX;

    res = m->tree[ctx][0];
    if (prev >= 0 && prev < UHA_BYTE_COUNT) {
        if (res > m->freq[ctx][prev])
            res -= m->freq[ctx][prev];
        else
            res = 0;
    }
    return res;
}

static int model_select_by_cumulative(uha_ctxmodel *m, int ctx, int prev,
                                      uint32_t threshold, int *symbol,
                                      uint32_t *low, uint32_t *high)
{
    int bitmask, next, idx;
    uint32_t acc, step;

    *symbol = 0;
    *low = 0;
    *high = 0;
    if (ctx < 0 || ctx >= UHA_SYMBOL_COUNT)
        return 0;

    if (prev < 0) {
        idx = 0;
        acc = 0;
        bitmask = 128;
        while (bitmask != 0) {
            next = idx + bitmask;
            if (next < UHA_BYTE_COUNT) {
                step = m->tree[ctx][next];
                if (acc + step <= threshold) {
                    idx = next;
                    acc += step;
                }
            }
            bitmask >>= 1;
        }
        if (idx >= UHA_BYTE_COUNT)
            return 0;
        *symbol = idx;
        *low = acc;
        *high = acc + m->freq[ctx][idx];
        return (*low <= threshold && threshold < *high);
    }

    acc = 0;
    for (idx = 0; idx < UHA_BYTE_COUNT; idx++) {
        if (idx == prev) continue;
        step = m->freq[ctx][idx];
        if (step == 0) continue;
        if (threshold < acc + step) {
            *symbol = idx;
            *low = acc;
            *high = acc + step;
            return 1;
        }
        acc += step;
    }
    return 0;
}

static int model_decode_from_context(uha_ctxmodel *m, uha_rc *rc, int ctx,
                                     int prev, uint32_t total)
{
    uint32_t threshold, low, high;
    int symbol;

    threshold = uha_rc_threshold(rc, total);
    if (model_select_by_cumulative(m, ctx, prev, threshold, &symbol, &low, &high)) {
        uha_rc_remove(rc, low, high);
        return symbol;
    }
    rc->corrupt = 1;
    return 0;
}

/*
 * Escape decode: the symbol is coded with the escape-context weights of every
 * symbol unseen in `ctx` (f[s] == 0), `prev` excluded, walking from 255 down.
 * The eligible weights are gathered once into g[] together with 16-symbol
 * block sums (branch-free, vectorizable); the top-down walk then skips whole
 * blocks and only scans the block that contains the threshold. Symbols with
 * a zero weight can never be selected by the legacy walk, so skipping them
 * gives the same symbol and the same low/high bounds.
 */
static int model_decode_excluded_escape(uha_ctxmodel *m, uha_rc *rc, int ctx, int prev)
{
    const uint16_t *f = m->freq[ctx];
    const uint16_t *e = m->freq[UHA_ESCAPE_CTX];
    uint16_t g[UHA_BYTE_COUNT];
    uint32_t bsum[UHA_BYTE_COUNT / 16];
    uint32_t total, threshold, acc;
    int s, b, j;

    total = 0;
#if defined(__SSE2__)
    {
        const __m128i zero = _mm_setzero_si128();
        (void)j;
        for (b = 0; b < UHA_BYTE_COUNT / 16; b++) {
            __m128i f0 = _mm_loadu_si128((const __m128i *)(f + b * 16));
            __m128i f1 = _mm_loadu_si128((const __m128i *)(f + b * 16 + 8));
            __m128i e0 = _mm_loadu_si128((const __m128i *)(e + b * 16));
            __m128i e1 = _mm_loadu_si128((const __m128i *)(e + b * 16 + 8));
            __m128i v0 = _mm_and_si128(_mm_cmpeq_epi16(f0, zero), e0);
            __m128i v1 = _mm_and_si128(_mm_cmpeq_epi16(f1, zero), e1);
            __m128i w;
            _mm_storeu_si128((__m128i *)(g + b * 16), v0);
            _mm_storeu_si128((__m128i *)(g + b * 16 + 8), v1);
            /* Unsigned widening sum of the 16 weights of the block. */
            w = _mm_add_epi32(_mm_add_epi32(_mm_unpacklo_epi16(v0, zero),
                                            _mm_unpackhi_epi16(v0, zero)),
                              _mm_add_epi32(_mm_unpacklo_epi16(v1, zero),
                                            _mm_unpackhi_epi16(v1, zero)));
            w = _mm_add_epi32(w, _mm_shuffle_epi32(w, 0x4E));
            w = _mm_add_epi32(w, _mm_shuffle_epi32(w, 0xB1));
            bsum[b] = (uint32_t)_mm_cvtsi128_si32(w);
            total += bsum[b];
        }
    }
#else
    for (b = 0; b < UHA_BYTE_COUNT / 16; b++) {
        uint32_t t = 0;
        for (j = 0; j < 16; j++) {
            uint16_t v = (f[b * 16 + j] == 0) ? e[b * 16 + j] : 0;
            g[b * 16 + j] = v;
            t += v;
        }
        bsum[b] = t;
        total += t;
    }
#endif
    if (prev >= 0 && prev < UHA_BYTE_COUNT && g[prev] != 0) {
        total -= g[prev];
        bsum[prev >> 4] -= g[prev];
        g[prev] = 0;
    }

    if (total == 0) {
        rc->corrupt = 1;
        return 0;
    }

    threshold = uha_rc_threshold(rc, total);
    acc = 0;
    for (b = UHA_BYTE_COUNT / 16 - 1; b >= 0; b--) {
        if (threshold >= acc + bsum[b]) {
            acc += bsum[b];
            continue;
        }
        for (s = b * 16 + 15; s >= b * 16; s--) {
            uint32_t step = g[s];
            if (threshold < acc + step) {
                uha_rc_remove(rc, acc, acc + step);
                return s;
            }
            acc += step;
        }
        break;
    }
    rc->corrupt = 1;
    return 0;
}

/*
 * Direct-context literal search.
 *
 * The legacy walk accumulates frequencies from symbol 255 down to 0
 * (skipping the excluded symbol `prev`) and returns the first symbol s with
 *     low(s) = sum_{k > s, k != prev} f[k] <= threshold < low(s) + f[s].
 * With T = direct_total and P(s) = sum_{k < s, k != prev} f[k], one has
 * low(s) = T - P(s) - f[s], so the condition is equivalent to
 *     P(s) <= T - 1 - threshold < P(s) + f[s],
 * i.e. a plain prefix search, done here in 8 steps on the Fenwick tree that
 * the model already maintains (tree[i] = sum of f[i - lowbit(i) .. i - 1]).
 * The exclusion of `prev` is applied on the fly to every candidate prefix.
 * Totals stay below the 16384 rescale limit, so the 16-bit tree never
 * saturates and its sums are exact. Returns the symbol (and low/high in the
 * legacy top-down orientation), or -1 when the search finds no symbol
 * (corrupt stream, same outcome as the legacy walk).
 * Build with -DUHA_CHECK_LZP_FENWICK to cross-check every decision against
 * the legacy walk.
 */
static int model_select_direct(const uha_ctxmodel *m, int ctx, int prev,
                               uint32_t total, uint32_t threshold,
                               uint32_t *low, uint32_t *high)
{
    const uint16_t *tree = m->tree[ctx];
    const uint16_t *freq = m->freq[ctx];
    uint32_t target = total - 1u - threshold;
    uint32_t fprev = 0, acc = 0, p, f;
    unsigned idx = 0, bitmask, next;
    /* prev < 0 never matches: use an index above every symbol. */
    unsigned pv = (prev >= 0 && prev < UHA_BYTE_COUNT) ? (unsigned)prev : 0x1000u;

    if (pv < UHA_BYTE_COUNT)
        fprev = freq[pv];
    for (bitmask = 128; bitmask != 0; bitmask >>= 1) {
        uint32_t v, ex;
        next = idx + bitmask;
        v = acc + tree[next];
        ex = (pv < next) ? fprev : 0u;
        if (v - ex <= target) {
            idx = next;
            acc = v;
        }
    }
    p = acc - ((pv < idx) ? fprev : 0u);
    f = freq[idx];
    if (idx == pv || f == 0 || p > target || target >= p + f)
        return -1;
    *low = total - p - f;
    *high = total - p;
    return (int)idx;
}

#ifdef UHA_CHECK_LZP_FENWICK
#include <stdio.h>
static void model_check_direct(const uha_ctxmodel *m, int ctx, int prev,
                               uint32_t threshold, int sym, uint32_t lo, uint32_t hi)
{
    uint32_t low = 0, high;
    int s;

    for (s = UHA_BYTE_COUNT - 1; s >= 0; s--) {
        if (s == prev) continue;
        high = low + m->freq[ctx][s];
        if (threshold < high) {
            if (s != sym || low != lo || high != hi) {
                fprintf(stderr, "UHA_CHECK_LZP_FENWICK: mismatch\n");
                abort();
            }
            return;
        }
        low = high;
    }
    if (sym != -1) {
        fprintf(stderr, "UHA_CHECK_LZP_FENWICK: mismatch (corrupt)\n");
        abort();
    }
}
#endif

int lzp_model_decode_symbol(uha_ctxmodel *m, uha_rc *rc, int ctx, int prev)
{
    uint32_t direct_total, combined_total, threshold;
    uint32_t low = 0, high = 0;
    int s;

    if (ctx < 0 || ctx >= UHA_SYMBOL_COUNT)
        ctx = UHA_ESCAPE_CTX;

    direct_total = model_total_of(m, ctx, prev);

    if (ctx == UHA_ESCAPE_CTX) {
        if (direct_total == 0)
            direct_total = m->tree[UHA_ESCAPE_CTX][0];
        return model_decode_from_context(m, rc, UHA_ESCAPE_CTX, prev, direct_total);
    }

    if (direct_total != 0) {
        combined_total = direct_total + m->escape_weight[ctx];
        threshold = uha_rc_threshold(rc, combined_total);
        if (threshold < direct_total) {
            s = model_select_direct(m, ctx, prev, direct_total, threshold, &low, &high);
#ifdef UHA_CHECK_LZP_FENWICK
            model_check_direct(m, ctx, prev, threshold, s, low, high);
#endif
            if (s < 0) {
                rc->corrupt = 1;
                return 0;
            }
            uha_rc_remove(rc, low, high);
            return s;
        }
        uha_rc_remove(rc, direct_total, combined_total);
    }

    return model_decode_excluded_escape(m, rc, ctx, prev);
}

static uint16_t model_rescaled_frequency(uint16_t f)
{
    return f == 0 ? 0 : (uint16_t)(((uint32_t)f + 1) >> 1);
}

static void model_rebuild_tree(uha_ctxmodel *m, int ctx)
{
    int i, s, start, low_bit;
    uint32_t sum;

    if (ctx < 0 || ctx >= UHA_SYMBOL_COUNT) return;

    sum = 0;
    for (s = 0; s < UHA_BYTE_COUNT; s++)
        sum += m->freq[ctx][s];
    if (sum <= 0xFFFF) {
        /*
         * No partial sum can saturate: build every node from the running
         * prefix sums, tree[i] = pre[i] - pre[i - lowbit(i)] (O(256) instead
         * of O(256 log 256), identical values).
         */
        uint32_t pre[UHA_BYTE_COUNT + 1];
        pre[0] = 0;
        for (s = 0; s < UHA_BYTE_COUNT; s++)
            pre[s + 1] = pre[s] + m->freq[ctx][s];
        m->tree[ctx][0] = (uint16_t)sum;
        for (i = 1; i < UHA_BYTE_COUNT; i++)
            m->tree[ctx][i] = (uint16_t)(pre[i] - pre[i - (i & -i)]);
        return;
    }

    memset(m->tree[ctx], 0, sizeof(m->tree[ctx]));
    if (sum > 0xFFFF) sum = 0xFFFF;
    m->tree[ctx][0] = (uint16_t)sum;

    for (i = 1; i < UHA_BYTE_COUNT; i++) {
        low_bit = i & -i;
        start = i - low_bit;
        sum = 0;
        for (s = start; s < i; s++)
            sum += m->freq[ctx][s];
        if (sum > 0xFFFF) sum = 0xFFFF;
        m->tree[ctx][i] = (uint16_t)sum;
    }
}

static void model_rescale_context(uha_ctxmodel *m, int ctx)
{
    int s;

    if (ctx < 0 || ctx >= UHA_SYMBOL_COUNT) return;

    for (s = 0; s < UHA_BYTE_COUNT; s++)
        m->freq[ctx][s] = model_rescaled_frequency(m->freq[ctx][s]);

    if (ctx < UHA_ESCAPE_CTX)
        m->escape_weight[ctx] = (uint16_t)((m->escape_weight[ctx] >> 2) + 1);

    model_rebuild_tree(m, ctx);
}

void lzp_model_update_symbol(uha_ctxmodel *m, int ctx, int sym)
{
    if (ctx < 0 || ctx >= UHA_SYMBOL_COUNT) return;
    if (sym < 0 || sym >= UHA_BYTE_COUNT) return;

    if (ctx != UHA_ESCAPE_CTX && m->freq[ctx][sym] == 0) {
        m->escape_weight[ctx] = (uint16_t)(m->escape_weight[ctx] + 32);
        model_add_to_context(m, UHA_ESCAPE_CTX, sym, 16);
        if (m->tree[UHA_ESCAPE_CTX][0] >= UHA_MODEL_LIMIT)
            model_rescale_context(m, UHA_ESCAPE_CTX);
    }

    model_add_to_context(m, ctx, sym, 32);
    if ((uint32_t)m->tree[ctx][0] + m->escape_weight[ctx] >= UHA_MODEL_LIMIT)
        model_rescale_context(m, ctx);
}

static uint32_t model_prefix_sum(uha_ctxmodel *m, int ctx, int sym)
{
    uint32_t sum = 0;
    uint8_t idx = (uint8_t)sym;

    while (idx != 0) {
        sum += m->tree[ctx][idx];
        idx = (uint8_t)(idx - (idx & -idx));
    }
    return sum;
}

static int model_encode_from_context(uha_ctxmodel *m, uha_rcw *w, int ctx,
                                     int prev, uint32_t total, int sym)
{
    uint32_t low, high, acc, step;
    int idx;

    if (total == 0)
        return -1;

    if (prev < 0) {
        low = model_prefix_sum(m, ctx, sym);
        high = low + m->freq[ctx][sym];
        if (high <= low)
            return -1;
        return uha_rcw_encode(w, low, high, total);
    }

    /*
     * Cumulative frequency below `sym`, skipping `prev`. Zero frequencies add
     * nothing, so this is a plain prefix sum (vectorizable) minus the
     * contribution of `prev` when it lies below `sym`. Same result as the
     * original symbol-by-symbol walk.
     */
    if (sym < 0 || sym >= UHA_BYTE_COUNT || sym == prev)
        return -1;
    step = m->freq[ctx][sym];
    if (step == 0)
        return -1;
    acc = 0;
    {
        const uint16_t *f = m->freq[ctx];
        for (idx = 0; idx < sym; idx++)
            acc += f[idx];
        if (prev < sym)
            acc -= f[prev];
    }
    (void)low;
    (void)high;
    return uha_rcw_encode(w, acc, acc + step, total);
}

static int model_encode_excluded_escape(uha_ctxmodel *m, uha_rcw *w,
                                        int ctx, int prev, int sym)
{
    int s;
    uint32_t total, acc, step;

    /*
     * Branch-free (vectorizable) form of the original walks: `total` sums the
     * escape weights of every symbol unseen in `ctx` except `prev`; `acc`
     * sums those strictly above `sym` (the original walk goes from 255 down).
     */
    {
        const uint16_t *f = m->freq[ctx];
        const uint16_t *e = m->freq[UHA_ESCAPE_CTX];
        uint32_t above = 0;
        int prev_unseen = (prev >= 0 && prev < UHA_BYTE_COUNT && f[prev] == 0);

        if (sym < 0 || sym >= UHA_BYTE_COUNT)
            return -1;
        total = 0;
        for (s = 0; s < UHA_BYTE_COUNT; s++)
            total += (f[s] == 0) ? (uint32_t)e[s] : 0u;
        for (s = sym + 1; s < UHA_BYTE_COUNT; s++)
            above += (f[s] == 0) ? (uint32_t)e[s] : 0u;
        if (prev_unseen) {
            total -= e[prev];
            if (prev > sym)
                above -= e[prev];
        }
        if (total == 0)
            return -1;
        if (sym == prev || f[sym] != 0)
            return -1;
        step = e[sym];
        acc = above;
        return uha_rcw_encode(w, acc, acc + step, total);
    }
}

int lzp_model_encode_symbol(uha_ctxmodel *m, uha_rcw *w, int ctx,
                               int prev, int sym)
{
    uint32_t direct_total, combined;
    uint32_t low, high;
    int s;
    int can_direct;

    if (ctx < 0 || ctx >= UHA_SYMBOL_COUNT)
        ctx = UHA_ESCAPE_CTX;

    direct_total = model_total_of(m, ctx, prev);

    if (ctx == UHA_ESCAPE_CTX) {
        if (direct_total == 0)
            direct_total = m->tree[UHA_ESCAPE_CTX][0];
        return model_encode_from_context(m, w, UHA_ESCAPE_CTX, prev,
                                         direct_total, sym);
    }

    can_direct = (sym != prev) && (m->freq[ctx][sym] != 0) && (direct_total != 0);
    if (direct_total != 0) {
        combined = direct_total + m->escape_weight[ctx];
        if (can_direct) {
            /* Sum of the frequencies above `sym` (walk order is 255 down),
             * skipping `prev`: vectorizable suffix sum, identical result. */
            const uint16_t *f = m->freq[ctx];
            low = 0;
            for (s = sym + 1; s < UHA_BYTE_COUNT; s++)
                low += f[s];
            if (prev > sym && prev < UHA_BYTE_COUNT)
                low -= f[prev];
            high = low + f[sym];
            return uha_rcw_encode(w, low, high, combined);
        }
        if (uha_rcw_encode(w, direct_total, combined, combined) != 0)
            return -1;
    }
    return model_encode_excluded_escape(m, w, ctx, prev, sym);
}

