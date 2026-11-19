/* Decode ALZ tokens, rebuild member models, and manage the public decode entry point.
 * Extracted from alz.c; experiment paths and state lifetimes are preserved. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "alz.h"
#include "alz_priv.h"

int alz_decode_item(alz_dec *d)
{
    int token, escape_count;
    uint8_t b, tail;
    uint32_t dist, count, win_before;
    /* [RE-TRACE t18] sonde temporaire : dump (pos, token, dist, count)
     * appliquee aux deux archives (legacy + notre) -> flux comparables. */
    static int s_tr = -1;
    int tr;
    uint32_t tpos = d->st.output_pos;
    if (s_tr < 0)
        s_tr = ((const char *)0) != NULL ? 1 : 0;
    tr = s_tr;

    escape_count = 0;
    for (;;) {
        token = alz_decode_token_class(d);
        if (d->rc.corrupt)
            return 0;
        if (token != 0)
            break;
        { extern int g_a3_esc_src; g_a3_esc_src = 2; }
        alz_handle_escape(d);
        escape_count++;
        if (escape_count > 64) {
            d->rc.corrupt = 1;
            return 0;
        }
        if (d->rc.corrupt)
            return 0;
    }

    if (token == 4) {
        b = d->st.escape_selector ? alz_side_decode_literal(d)
                                  : alz_decode_literal(d);
        d->bm_flag = 0;
        if (d->rc.corrupt)
            return 0;
        if (d->st.output_pos >= d->outlen) {
            d->rc.corrupt = 1;
            return 0;
        }
        alz_put_byte(d, b);
        if (d->st.escape_selector != 0) {
            alz_side_post_update(d, b);
            if (d->rc.corrupt)
                return 0;
        }
        d->st.repeat_run = 0;
        if (tr)
            fprintf(stderr, "[T] %u LIT %02X\n", tpos, b);
        return 1;
    }

    if (!alz_m_decode_match(d, token, &dist, &count))
        return 0;
    if (tr)
        fprintf(stderr, "[T] %u TOK%d d%u c%u\n", tpos, token, dist, count);
    if (count > d->outlen - d->st.output_pos) {
        d->rc.corrupt = 1;
        return 0;
    }
    win_before = d->st.window_pos;
    alz_copy_match(d, dist, count);
    if (count != 255)
        tail = alz_src_after_match(d, dist, count, win_before);
    else
        tail = 0;
    if (count != 255) {
        d->st.match_flag_byte = 1;
        d->st.last_match_tail = tail;
    } else {
        d->st.match_flag_byte = 0;
    }
    d->bm_flag = d->st.match_flag_byte;
    if (d->st.match_flag_byte != 0)
        d->bm_predb = d->st.last_match_tail;
    if (count == 255)
        d->st.repeat_run++;
    else
        d->st.repeat_run = 0;
    return 1;
}

static int alz_decode_until_size(alz_dec *d, uint32_t usize,
                         const uint32_t *member_ends, int nmembers)
{
    uint32_t next_boundary, target;
    int member;

    member = 0;
    next_boundary = 0;
    if (usize - next_boundary > 0x20000)
        target = next_boundary + 0x20000;
    else
        target = usize;
    while (member < nmembers && member_ends[member] < target)
        member++;
    if (member < nmembers)
        next_boundary = member_ends[member];
    else
        next_boundary = usize;

    if (d->outlen < usize)
        return 3;

    while (d->st.output_pos < usize) {
        if (d->st.output_pos >= next_boundary) {
            alz_rebuild_block_model(d);
            if (usize - next_boundary > 0x20000)
                target = next_boundary + 0x20000;
            else
                target = usize;
            while (member < nmembers && member_ends[member] < target)
                member++;
            if (member < nmembers)
                next_boundary = member_ends[member];
            else
                next_boundary = usize;
            if (d->rc.corrupt)
                break;
        }
        if (!alz_decode_item(d))
            break;
        if (d->rc.corrupt)
            break;
    }
    if (d->rc.corrupt || d->st.output_pos != usize)
        return 2;
    return 0;
}

int uha_alz_decode(const uint8_t *src, size_t srclen,
                   int order, uint32_t usize,
                   const uint32_t *member_ends, int nmembers,
                   uint8_t *out, size_t outlen)
{
    alz_dec *d;
    int rc;

    if (!(order >= 40 && order <= 87))
        return 1;
    if (!src || !out)
        return 2;

    uha_alz_gen_tables();

    d = calloc(1, sizeof(*d));
    if (!d)
        return 4;
    d->out = out;
    d->outlen = outlen;

    if (order >= 40 && order <= 55)
        d->mode.method_class = ALZ_FAST;
    else if (order >= 56 && order <= 71)
        d->mode.method_class = ALZ_NORMAL;
    else
        d->mode.method_class = ALZ_BEST;

    d->mode.dict_size = 1u << (((order - 40) % 16) + 10);
    if (d->mode.dict_size < 1024)
        d->mode.dict_size = 1024;
    d->mode.dict_mask = d->mode.dict_size - 1;
    d->mode.rebuild_period = usize;

    d->window = calloc(d->mode.dict_size + 4096, 1);
    if (!d->window) {
        free(d);
        return 4;
    }

    alz_state_reset(&d->st);
    d->st.side_primary = 1;
    d->st.side_secondary = 0;
    alz_reset_models(d);
    uha_rc_init(&d->rc, src, srclen);
    alz_handle_escape(d);

    rc = alz_decode_until_size(d, usize, member_ends, nmembers);
    free(d->window);
    free(d);
    return rc;
}

