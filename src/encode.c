#include "encode.h"
#include "archive_writer.h"
#include "progress.h"

#include <stdlib.h>
#include <string.h>

#include "lzp.h"
#include "alz.h"
#include "alz_parse_score.h"
#include "ppm.h"
#include "filter.h"
#include "rle.h"
#include "lz78.h"

/* Select compression settings, transform members, and encode their payload. */

/* Metadata uses LZP internally; keep those counters out of payload progress. */
static int wrap_with_progress(const uha_member *members, int count,
                              uint8_t family, uint8_t order,
                              const uint8_t *payload, uint32_t payload_len,
                              uint8_t **out, size_t *outlen)
{
    int rc;
    uha_progress_report("Writing metadata", 0, 0, UHA_PROGRESS_SIZE_UNKNOWN);
    uha_progress_pause();
    rc = uha_archive_wrap_payload(members, count, family, order, payload,
                                 payload_len, out, outlen);
    uha_progress_resume();
    return rc;
}

static int g_dict_kb = 0; /* 0 = default (4096 KB cap), <0 = -md- disabled, >0 = explicit KB */
static int g_nomm = -1;   /* -1 = unset, 0 = -mm+, 1 = -mm- */

void uha_set_dict_kb(int dict_kb)
{
    g_dict_kb = dict_kb;
}

int uha_get_dict_kb(void)
{
    return g_dict_kb;
}

void uha_set_nomm(int nomm)
{
    g_nomm = nomm ? 1 : 0;
}

int uha_get_nomm(void)
{
    if (g_nomm >= 0)
        return g_nomm;
    return 0;
}

/* Select the smallest window larger than the solid input, capped by -md.
 * -md- retains a 1 KiB window descriptor; ALZ separately disables matching. */
static int select_dictionary_order(uint32_t usize, int base)
{
    uint32_t cap_kb = g_dict_kb < 0 ? 1u : (g_dict_kb > 0 ? (uint32_t)g_dict_kb : 4096u);
    unsigned exponent = 0, maximum = 0;
    while ((1u << maximum) < cap_kb && maximum < 15u) maximum++;
    while ((1u << (exponent + 10)) <= usize && exponent < maximum) exponent++;
    return base + (int)exponent;
}

static void apply_member_precompression_filters(uint8_t *plain, const uha_member *members, int count,
                                  uint8_t family, int ppm_swap)
{
    uint64_t ofs = 0;
    int f;

    if (!plain || count <= 0 || family == 0)
        return;

    for (f = 0; f < count; f++) {
        uint32_t sz = members[f].size;
        if (sz >= 1024) {
            int exe_matched = 0;
            if (family & 0x01u)
                exe_matched = uha_apply_forward_filter(plain + ofs, sz, ppm_swap);
            if ((family & 0x02u) && !exe_matched)
                uha_apply_forward_multimedia(plain + ofs, sz);
        }
        ofs += sz;
    }
}

int uha_encode_store(const uha_member *members, int count,
                     uint8_t **out, size_t *outlen)
{
    uint8_t *payload;
    uint32_t usize = 0, f, ofs;
    int rc;

    if (!members || count <= 0 || !out || !outlen)
        return -2;
    *out = NULL;
    *outlen = 0;
    for (f = 0; f < (uint32_t)count; f++)
        usize += members[f].size;
    payload = malloc(usize ? usize : 1);
    if (!payload)
        return -4;
    ofs = 0;
    uha_progress_report("Storing", 0, usize, 0);
    for (f = 0; f < (uint32_t)count; f++) {
        uint32_t copied = 0;
        while (copied < members[f].size) {
            uint32_t n = members[f].size - copied;
            if (n > 65536u) n = 65536u;
            memcpy(payload + ofs, members[f].data + copied, n);
            copied += n;
            ofs += n;
            uha_progress_report("Storing", ofs, usize, ofs);
        }
    }
    rc = wrap_with_progress(members, count, 0, 0, payload, usize, out, outlen);
    free(payload);
    return rc;
}

int uha_encode_rle(const uha_member *members, int count,
                   uint8_t **out, size_t *outlen)
{
    uint8_t *payload, *rle_buf = NULL;
    size_t rle_len = 0;
    uint32_t usize = 0, f, ofs;
    int rc;

    if (!members || count <= 0 || !out || !outlen)
        return -2;
    *out = NULL;
    *outlen = 0;
    for (f = 0; f < (uint32_t)count; f++)
        usize += members[f].size;
    if (usize == 0)
        return wrap_with_progress(members, count, 1, 0, NULL, 0, out, outlen);

    payload = malloc(usize);
    if (!payload)
        return -4;
    ofs = 0;
    for (f = 0; f < (uint32_t)count; f++) {
        if (members[f].size)
            memcpy(payload + ofs, members[f].data, members[f].size);
        ofs += members[f].size;
    }

    rc = uha_rle_encode(payload, usize, &rle_buf, &rle_len);
    if (rc != 0) {
        free(payload);
        return rc;
    }

    rc = wrap_with_progress(members, count, 0, UHA_ORDER_RLE, rle_buf, (uint32_t)rle_len, out, outlen);
    free(rle_buf);
    free(payload);
    return rc;
}

int uha_encode_lzp(const uha_member *members, int count, int order,
                   uint8_t **out, size_t *outlen)
{
    uint8_t *plain;
    uint8_t *pk = NULL;
    uint32_t *ends = NULL;
    uint32_t usize = 0, f, ofs;
    size_t pklen = 0;
    int rc;

    if (!members || count <= 0 || !out || !outlen)
        return -2;
    *out = NULL;
    *outlen = 0;
    for (f = 0; f < (uint32_t)count; f++)
        usize += members[f].size;
    order = select_dictionary_order(usize, 8);

    if (usize == 0) {
        rc = wrap_with_progress(members, count, 3, 0, NULL, 0, out, outlen);
        return rc;
    }

    plain = malloc(usize ? usize : 1);
    ends = malloc((size_t)count * sizeof(uint32_t));
    if (!plain || !ends) {
        free(plain);
        free(ends);
        return -4;
    }
    ofs = 0;
    for (f = 0; f < (uint32_t)count; f++) {
        if (members[f].size)
            memcpy(plain + ofs, members[f].data, members[f].size);
        ofs += members[f].size;
        ends[f] = ofs;
    }
    uint8_t family = uha_get_nomm() ? 1 : 3;
    apply_member_precompression_filters(plain, members, count, family, 0);
    rc = uha_lzp_encode(plain, usize, order, ends, count, &pk, &pklen);
    free(plain);
    free(ends);
    if (rc != 0)
        return rc;
    rc = wrap_with_progress(members, count, family, (uint8_t)order, pk, (uint32_t)pklen,
                        out, outlen);
    free(pk);
    return rc;
}

int uha_encode_lz78(const uha_member *members, int count,
                    uint8_t **out, size_t *outlen)
{
    uint8_t *plain, *pk = NULL;
    uint32_t usize = 0, f, ofs;
    size_t pklen = 0;
    uint32_t cap;
    uint8_t order;
    int kb, rc;

    if (!members || count <= 0 || !out || !outlen)
        return -2;
    *out = NULL;
    *outlen = 0;
    for (f = 0; f < (uint32_t)count; f++)
        usize += members[f].size;
    if (usize == 0)
        return wrap_with_progress(members, count, 3, 0, NULL, 0, out, outlen);

    plain = malloc(usize);
    if (!plain)
        return -4;
    ofs = 0;
    for (f = 0; f < (uint32_t)count; f++) {
        if (members[f].size)
            memcpy(plain + ofs, members[f].data, members[f].size);
        ofs += members[f].size;
    }
    uint8_t family = uha_get_nomm() ? 1 : 3;
    apply_member_precompression_filters(plain, members, count, family, 0);
    /* -md absent / -md4096 : cap 32 KiB. -md<pow2> : ce plafond. */
    kb = uha_get_dict_kb();
    cap = kb < 0 ? 1u : (kb > 0 ? (uint32_t)kb : 32u);
    order = uha_lz78_select_order(cap, usize);
    rc = uha_lz78_encode(plain, usize, order, NULL, 0, &pk, &pklen);
    free(plain);
    if (rc != 0)
        return rc;
    if (pklen > UINT32_MAX) {
        free(pk);
        return -2;
    }
    rc = wrap_with_progress(members, count, family, order, pk, (uint32_t)pklen, out, outlen);
    free(pk);
    return rc;
}

int uha_encode_alz(const uha_member *members, int count, int method_class,
                   uint8_t **out, size_t *outlen)
{
    uint8_t *plain;
    uint8_t *pk = NULL;
    uint32_t *ends = NULL;
    uint32_t usize = 0, f, ofs;
    size_t pklen = 0;
    int order = 0;
    int rc = 0;

    if (!members || count <= 0 || !out || !outlen)
        return -2;
    *out = NULL;
    *outlen = 0;
    if (method_class < 0 || method_class > 2)
        method_class = 0;

    for (f = 0; f < (uint32_t)count; f++)
        usize += members[f].size;

    /* The order combines method class and the selected dictionary exponent. */
    order = select_dictionary_order(usize, 40 + 16 * method_class);

    if (usize == 0)
        return wrap_with_progress(members, count, 1, (uint8_t)order, NULL, 0, out, outlen);

    plain = malloc(usize ? usize : 1);
    ends = malloc((size_t)count * sizeof(uint32_t));
    if (!plain || !ends) {
        free(plain);
        free(ends);
        return -4;
    }
    ofs = 0;
    for (f = 0; f < (uint32_t)count; f++) {
        if (members[f].size)
            memcpy(plain + ofs, members[f].data, members[f].size);
        ofs += members[f].size;
        ends[f] = ofs;
    }
    apply_member_precompression_filters(plain, members, count, 1, 0);
    pk = NULL;
    pklen = 0;
    rc = uha_alz_encode(plain, usize, order, ends, count,
                        0, 2, 2, 1, &pk, &pklen);
    free(plain);
    free(ends);
    if (rc != 0) {
        free(pk);
        return rc;
    }
    if (!pk)
        return -4;
    rc = wrap_with_progress(members, count, 1, (uint8_t)order, pk, (uint32_t)pklen,
                        out, outlen);
    free(pk);
    return rc;
}

int uha_encode_ppm(const uha_member *members, int count, int order,
                   uint8_t **out, size_t *outlen)
{
    uint8_t *plain;
    uint8_t *pk = NULL;
    uint32_t *ends = NULL;
    uint32_t usize = 0, f, ofs;
    size_t pklen = 0;
    int rc;

    if (!members || count <= 0 || !out || !outlen)
        return -2;
    *out = NULL;
    *outlen = 0;

    for (f = 0; f < (uint32_t)count; f++)
        usize += members[f].size;

    order = select_dictionary_order(usize, 24);

    plain = malloc(usize ? usize : 1);
    ends = malloc((size_t)count * sizeof(uint32_t));
    if (!plain || !ends) {
        free(plain);
        free(ends);
        return -4;
    }
    ofs = 0;
    for (f = 0; f < (uint32_t)count; f++) {
        if (members[f].size)
            memcpy(plain + ofs, members[f].data, members[f].size);
        ofs += members[f].size;
        ends[f] = ofs;
    }
    apply_member_precompression_filters(plain, members, count, 1, 1);
    /* t12g/t14d - politique of selection PPM.
     * bc1 (ring binary some l'en-tete) is tente en more of bc0 (path sure),
     * but N'is retenu that if it pass has auto-verification roundtrip bit-has-bit
     * via NOTRE decodeur faithful (uha_ppm_decode) AND qu'il is more short.
     * t14d : en MORE of the byte_class, there class LZP (flag3934, 0..9) is desormais
     * choisie ALSO. Elle was figee has 0, this which empechait wp_class_selected ->
     * the window predictor not s'armait never (ratio image24 = 186x). There class
     * is EMISE in the stream (block reset) therefore lue by the decodeur : all cls
     * is decodable. cls=0 remainder candidate -> no input not peut regresser. */
    {
        extern int uharc_ppm_class;
        extern uint32_t ppm_legacy_cost_select_class(const uint8_t *, size_t, uint32_t,
                                                     uint64_t (*)(const uint8_t *, size_t, uint32_t, uint64_t),
                                                     uint64_t *);
        extern uint64_t ppm_legacy_cost(const uint8_t *win, size_t len, uint32_t cls, uint64_t inc);
        extern void ppm_cost_set_avail(size_t n);
        extern uint32_t ppm_bc_law(const uint8_t *d, uint32_t usize);

        uint8_t *best = NULL;
        size_t bestlen = 0;
        int have = 0;
        int bc_lo = 0, bc_hi = 1, cls_lo = 0, cls_hi = 0;
        const size_t FEN = 0x3100;               /* window legacy 12544 */

        ppm_cost_set_avail((size_t)usize);
        uint32_t first_sz = (uint32_t)usize;
        if (count > 0 && ends) {
            for (int mi = 0; mi < count; mi++) {
                uint32_t msz = mi ? (ends[mi] - ends[mi - 1]) : ends[mi];
                if (msz > 0) {
                    first_sz = msz;
                    break;
                }
            }
        }
        uint32_t e0 = 0u;
        int i, hdr_bc = -1;
        for (i = 0; i < count; i++) {
            uint32_t b;
            if (members[i].size == 0u)
                continue;
            b = ppm_bc_law(members[i].data, members[i].size);
            if (hdr_bc < 0) {
                hdr_bc = (int)b;
                if (b) { e0 = 0xFFFFFFFFu; break; }
            }
            if (b) break;
            e0 = ends[i];
        }
        if (hdr_bc < 0) hdr_bc = 0;
        if (e0 == 0u && hdr_bc == 0) e0 = usize;
        bc_lo = bc_hi = hdr_bc;
        uha_ppm_set_e0law(1, e0);

        /* -mm- disables initial multimedia class selection as well as the
         * later block classifier in ppm_encode.c. */
        if (hdr_bc == 0 || uha_get_nomm()) {
            cls_lo = cls_hi = 0;
        } else if ((size_t)first_sz >= FEN) {
            uint64_t sel_cost = 0;
            uint32_t sel_cls = ppm_legacy_cost_select_class(
                    plain, (size_t)usize < FEN ? (size_t)usize : FEN, 0,
                    ppm_legacy_cost, &sel_cost);
            cls_lo = cls_hi = (int)sel_cls;
        } else {
            cls_lo = cls_hi = 0;
        }

        for (int bc = bc_lo; bc <= bc_hi; bc++) {
            for (int cls = cls_lo; cls <= cls_hi; cls++) {
                uint8_t *pkx = NULL;
                size_t lx = 0;
                uharc_ppm_class = cls;
                if (uha_ppm_encode(plain, usize, order, bc, ends, count,
                                   &pkx, &lx) != 0 || !pkx) {
                    free(pkx);
                    continue;
                }
                int ok = 0;
#if !defined(NDEBUG) || defined(UHA_PPM_VERIFY_ROUNDTRIP)
                uint8_t *chk = malloc(usize ? (size_t)usize : 1);
                if (chk) {
                    int drc = uha_ppm_decode(pkx, lx, order, usize,
                                             ends, count, chk, usize);
                    ok = (drc == 0 && memcmp(chk, plain, usize) == 0);
                    free(chk);
                }
#else
                ok = 1;
#endif
                if (ok && (!have || lx < bestlen)) {
                    free(best);
                    best = pkx;
                    bestlen = lx;
                    have = 1;
                } else {
                    free(pkx);
                }
            }
        }
        uharc_ppm_class = 0;
        pk = best;
        pklen = bestlen;
        rc = have ? 0 : -1;
    }
    free(plain);
    free(ends);
    if (rc != 0)
        return rc;
    rc = wrap_with_progress(members, count, 1, (uint8_t)order, pk, (uint32_t)pklen,
                        out, outlen);
    free(pk);
    return rc;
}
