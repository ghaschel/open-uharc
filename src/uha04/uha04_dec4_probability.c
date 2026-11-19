/* Core-4 PPM interval decoding, exclusions and probability price accounting. */
#include "simd_kernels.h"
#define UHA04_CORE4_AUDIT_FAMILY ppm
#include "uha04_dec4_int.h"

/* sub_419970: range/PPM symbol splitter.
 * Role hypothesis: consumes one range-coded decision (45AF64 cursor minus
 * 458F98[45AF80] history), picks one of three bands: out-of-range
 * (<0x6D4250 or >=0xFEFF01) -> estimator only; mid (<0x91ADC0) -> estimator
 * + freq-divide with 459398/459BA0 adaptation; high -> direct freq-divide.
 * Logs (45AFA4/symbol/bl) into the 458778/458788/45AF50 ring at 45C690.
 * Entry: t0, t3 (t1 dummy, dead). Frame: 8 (var_1C dword, var_18 byte).
 * Returns al (=bl, decoded symbol). Calls: sub_4220B0, sub_41A360,
 * sub_419CA0.
 */
unsigned int uha04_core4_decode_ppm_symbol_by_price(dec4v_ctx *c, unsigned int eax_in, unsigned int edx_in, unsigned int ebx_in)
{
    unsigned int saved_eax;
    unsigned int saved_edx;
    unsigned int flag;
    unsigned int sym;
    unsigned int ctx;
    unsigned int af64;
    unsigned int idx;
    unsigned int price;
    unsigned int held;
    unsigned int old;
    unsigned int range;
    unsigned int code;
    unsigned int midv;
    unsigned int hiv;
    unsigned int scratch;
    int via_b51;

    (void)ebx_in;
    saved_eax = eax_in;
    saved_edx = edx_in;
    flag = (edx_in == 0x2FFU) ? 1U : 0U;
    sym = 0;
    price = 0;
    held = 0;
    via_b51 = 0;
    D4V_TBL_45AFA4_32(&c->st, 0) = saved_edx;
    idx = (D4V_TBL_45AF80_32(&c->st, 0) + 1U) & 0xFFU;
    D4V_TBL_45AF74_32(&c->st, 0) = 0;
    D4V_TBL_45AF80_32(&c->st, 0) = idx;
    af64 = (D4V_TBL_45AF64_32(&c->st, 0) - D4V_TBL_458F98_32(&c->st, idx * 4U)) & U32MASK;
    D4V_TBL_45AF64_32(&c->st, 0) = af64;
    if (af64 < 0x6D4250UL || af64 >= 0xFEFF01UL) {
        sym = uha04_core4_decode_ppm_context_symbol(c, saved_eax) & 0xFFU;
        if (D4V_CTX_B_45C68D_8(&c->st, 0) != 0)
            D4V_TBL_45AF8C_32(&c->st, 0) =
                (D4V_TBL_45AF8C_32(&c->st, 0) + D4V_TBL_45AF74_32(&c->st, 0)) & U32MASK;
    } else if (af64 < 0x91ADC0UL) {
        if (D4V_TBL_459398_32(&c->st, flag * 4U)
            < D4V_TBL_459BA0_32(&c->st, flag * 4U)) {
            D4V_TBL_45AFA4_32(&c->st, 0) = (flag + 0x300U) & U32MASK;
            sym = uha04_core4_decode_ppm_context_symbol(c, 0x200U) & 0xFFU;
            price = D4V_TBL_45AF74_32(&c->st, 0);
            if (D4V_CTX_B_45C68D_8(&c->st, 0) != 0)
                D4V_TBL_45AF8C_32(&c->st, 0) =
                    (D4V_TBL_45AF8C_32(&c->st, 0) + price) & U32MASK;
            D4V_TBL_45AF74_32(&c->st, 0) = 0;
            D4V_TBL_45AFA4_32(&c->st, 0) = saved_edx;
            (void)uha04_core4_price_ppm_symbol(c, saved_eax, sym);
            held = D4V_TBL_45AF74_32(&c->st, 0);
        } else {
            sym = uha04_core4_decode_ppm_context_symbol(c, saved_eax) & 0xFFU;
            held = D4V_TBL_45AF74_32(&c->st, 0);
            if (D4V_CTX_B_45C68D_8(&c->st, 0) != 0)
                D4V_TBL_45AF8C_32(&c->st, 0) =
                    (D4V_TBL_45AF8C_32(&c->st, 0) + held) & U32MASK;
            D4V_TBL_45AF74_32(&c->st, 0) = 0;
            D4V_TBL_45AFA4_32(&c->st, 0) = (flag + 0x300U) & U32MASK;
            (void)uha04_core4_price_ppm_symbol(c, 0x200U, sym);
            price = D4V_TBL_45AF74_32(&c->st, 0);
        }
        via_b51 = 1;
    } else {
        D4V_RSLOT_LO_32(&c->st, 0) = 0x100U;
        range = D4V_RC_RANGE_32(&c->st, 0) / 0x100U;
        D4V_RC_RANGE_32(&c->st, 0) = range;
        sym = (D4V_RC_CODE_32(&c->st, 0) / range) & 0xFFU;
        D4V_RSLOT_MID_32(&c->st, 0) = sym;
        D4V_RSLOT_HI_32(&c->st, 0) = (sym + 1U) & U32MASK;
        hiv = uha04_core4_load_range_slot(c, 8u);
        midv = uha04_core4_load_range_slot(c, 4u);
        scratch = (midv * range) & U32MASK;
        code = (D4V_RC_CODE_32(&c->st, 0) - scratch) & U32MASK;
        range = ((hiv - midv) * range) & U32MASK;
        uha04_core4_range_renormalize_with_byte(c, &code, &range, &scratch);
        D4V_RC_CODE_32(&c->st, 0) = code;
        D4V_RC_RANGE_32(&c->st, 0) = range;
        if (D4V_CTX_B_45C68D_8(&c->st, 0) != 0)
            D4V_TBL_45AF8C_32(&c->st, 0) =
                (D4V_TBL_45AF8C_32(&c->st, 0) + 0x9240UL) & U32MASK;
        (void)uha04_core4_price_ppm_symbol(c, saved_eax, sym);
    }
    if (via_b51) {
        ctx = D4V_CTX_B_45C690_8(&c->st, 0);
        D4V_TBL_45AFA4_32(&c->st, 0) = (flag + 0x300U) & U32MASK;
        D4V_TBL_458778_32(&c->st, ctx * 4U) = D4V_TBL_45AFA4_32(&c->st, 0);
        D4V_TBL_458788_32(&c->st, ctx * 4U) = 0x200U;
        D4V_CTX_B_45C690_8(&c->st, 0) = (unsigned char)(ctx + 1U);
        D4V_TBL_45AF64_32(&c->st, 0) =
            (D4V_TBL_45AF64_32(&c->st, 0) + price) & U32MASK;
        D4V_TBL_45AF50_8(&c->st, ctx) = (unsigned char)sym;
        old = D4V_TBL_459398_32(&c->st, flag * 4U);
        D4V_TBL_458F98_32(&c->st, (D4V_TBL_45AF80_32(&c->st, 0) & 0xFFU) * 4U) = price;
        D4V_TBL_459398_32(&c->st, flag * 4U) = (((old << 5) - old) >> 5) + price;
        D4V_TBL_45AF74_32(&c->st, 0) = held;
        D4V_TBL_45AFA4_32(&c->st, 0) = saved_edx;
    }
    ctx = D4V_CTX_B_45C690_8(&c->st, 0);
    D4V_TBL_458778_32(&c->st, ctx * 4U) = D4V_TBL_45AFA4_32(&c->st, 0);
    D4V_TBL_458788_32(&c->st, ctx * 4U) = saved_eax;
    D4V_TBL_45AF50_8(&c->st, ctx) = (unsigned char)sym;
    D4V_CTX_B_45C690_8(&c->st, 0) = (unsigned char)(ctx + 1U);
    if (!via_b51) {
        price = D4V_TBL_45AF74_32(&c->st, 0);
        old = D4V_TBL_459398_32(&c->st, flag * 4U);
        D4V_TBL_458F98_32(&c->st, (D4V_TBL_45AF80_32(&c->st, 0) & 0xFFU) * 4U) = price;
        D4V_TBL_45AF64_32(&c->st, 0) =
            (D4V_TBL_45AF64_32(&c->st, 0) + price) & U32MASK;
        D4V_TBL_459398_32(&c->st, flag * 4U) = (((old << 5) - old) >> 5) + price;
    }
    old = D4V_TBL_459BA0_32(&c->st, flag * 4U);
    D4V_TBL_459BA0_32(&c->st, flag * 4U) =
        (((old << 5) - old) >> 5) + D4V_TBL_45AF74_32(&c->st, 0);
    return sym & 0xFFU;
}

/* Decode one PPM symbol from context eax_in. Returns the symbol byte. */
static void uha04_core4_range_apply_slots(dec4v_ctx *c)
{
    unsigned int mid;
    unsigned int hi;
    unsigned int range;
    unsigned int code;
    unsigned int scratch;

    hi = uha04_core4_load_range_slot(c, 8u);
    mid = uha04_core4_load_range_slot(c, 4u);
    range = D4V_RC_RANGE_32(&c->st, 0);
    scratch = mid * range;
    range = (hi - mid) * range;
    code = D4V_RC_CODE_32(&c->st, 0) - scratch;
    uha04_core4_range_renormalize_with_byte(c, &code, &range, &scratch);
    D4V_RC_CODE_32(&c->st, 0) = code;
    D4V_RC_RANGE_32(&c->st, 0) = range;
}

static void uha04_core4_price_range_slots(dec4v_ctx *c)
{
    unsigned int hi;
    unsigned int mid;
    unsigned int lo;
    unsigned int price;

    hi = D4V_RSLOT_HI_32(&c->st, 0);
    mid = D4V_RSLOT_MID_32(&c->st, 0);
    lo = D4V_RSLOT_LO_32(&c->st, 0);
    price = ((hi - mid) << 14) / lo;
    price = (unsigned int)D4V_TBL_PRICE_SUM_16(&c->st, (price & 0xFFFFU) * 2U) & 0xFFFFU;
    D4V_TBL_45AF74_32(&c->st, 0) += price;
    uha04_core4_range_apply_slots(c);
}

unsigned int uha04_core4_decode_ppm_context_symbol(dec4v_ctx *c, unsigned int eax_in)
{
    unsigned int t1;
    unsigned int t4;
    unsigned int t5;
    unsigned int v30;
    unsigned int v28;
    unsigned int v2c;
    unsigned int v34;
    unsigned int v38;
    unsigned int i;
    unsigned int sym;
    unsigned int word;
    unsigned int total;
    unsigned int scaled;
    unsigned int count;
    unsigned char v1C;
    unsigned char *b14;
    unsigned char *b15;
    unsigned char *b17;
    uint32_t b14b;
    uint32_t b15b;
    uint32_t b17b;
    unsigned int c4[256];
    unsigned short cw[257];

    /* c4[0..count) and cw[1..count] are written before they are read:
     * no initialisation needed. */
    b14 = c->blk14;
    b14b = c->blk14_base;
    b15 = c->blk15;
    b15b = c->blk15_base;
    b17 = c->blk17;
    b17b = c->blk17_base;
    t1 = D4V_CTX_B_45C68A_8(&c->st, 0);
    count = t1 & 0xFFU;
    v30 = eax_in;
    t4 = D4V_BLK_PTR_14_32(&c->st, 0) + (eax_in << 9);
    v28 = (D4V_BLK_PTR_14_32(&c->st, 0) & 0xFFFF0000UL)
        | uha04_core4_load_block_u16(b14, b14b, (uint32_t)t4);
    scaled = eax_in << 8;
    v1C = 0;
    for (i = 0; i < count; i++) {
        sym = D4V_CTX_B_45C65E_8(&c->st, i);
        sym = sym + scaled;
        word = (D4V_BLK_PTR_15_32(&c->st, 0) & 0xFFFF0000UL)
            | uha04_core4_load_block_u16(b15, b15b,
                (uint32_t)((sym + sym) + D4V_BLK_PTR_15_32(&c->st, 0)));
        v28 = v28 - word;
    }
    D4V_CTX_B_45C68A_8(&c->st, 0) = (unsigned char)count;
    if ((v28 & 0xFFFFU) == 0U) {
        v30 = D4V_TBL_45AFA4_32(&c->st, 0);
        t4 = D4V_BLK_PTR_14_32(&c->st, 0) + (v30 << 9);
        scaled = v30 << 8;
        v28 = (D4V_BLK_PTR_14_32(&c->st, 0) & 0xFFFF0000UL)
            | uha04_core4_load_block_u16(b14, b14b, (uint32_t)t4);
        for (i = 0; i < count; i++) {
            sym = D4V_CTX_B_45C65E_8(&c->st, i);
            sym = sym + scaled;
            word = (D4V_BLK_PTR_15_32(&c->st, 0) & 0xFFFF0000UL)
                | uha04_core4_load_block_u16(b15, b15b,
                    (uint32_t)((sym + sym) + D4V_BLK_PTR_15_32(&c->st, 0)));
            v28 = v28 - word;
        }
        total = v28 & 0xFFFFU;
        D4V_RSLOT_LO_32(&c->st, 0) = total;
        word = D4V_RC_RANGE_32(&c->st, 0) / total;
        D4V_RC_RANGE_32(&c->st, 0) = word;
        v2c = D4V_RC_CODE_32(&c->st, 0) / word;
    } else {
        word = uha04_core4_load_block_u16(b17, b17b,
            (uint32_t)(D4V_BLK_PTR_17_32(&c->st, 0) + v30 * 2U));
        total = (v28 & 0xFFFFU) + word;
        D4V_RSLOT_LO_32(&c->st, 0) = total;
        sym = D4V_RC_RANGE_32(&c->st, 0) / total;
        D4V_RC_RANGE_32(&c->st, 0) = sym;
        v2c = D4V_RC_CODE_32(&c->st, 0) / sym;
        if ((v2c & 0xFFFFU) >= (v28 & 0xFFFFU)) {
            unsigned int plane15;
            unsigned int acc;
            D4V_RSLOT_MID_32(&c->st, 0) = v28 & 0xFFFFU;
            D4V_RSLOT_HI_32(&c->st, 0) = D4V_RSLOT_LO_32(&c->st, 0);
            uha04_core4_price_range_slots(c);
            plane15 = D4V_BLK_PTR_15_32(&c->st, 0) + (v30 << 9);
            total = uha04_core4_load_block_u16(b14, b14b,
                (uint32_t)(D4V_BLK_PTR_14_32(&c->st, 0)
                    + (D4V_TBL_45AFA4_32(&c->st, 0) << 9))) & 0xFFFFU;
            scaled = D4V_TBL_45AFA4_32(&c->st, 0) << 8;
            {
                /*
                 * Reference: a symbol is "taken" when its plane15 word is
                 * non-zero or it is in the exclusion list; the total is
                 * total - sum of P[s] over the taken symbols (32-bit), and
                 * the symbol is found by a descending walk 255, 254, ...
                 * (wrapping) over the symbols that are not taken,
                 * acc = (acc + P[s]) & 0xFFFF, until acc > point.
                 * g[] holds P[s] for the symbols that are not taken (0
                 * otherwise), so taken = sum(P) - sum(g).
                 */
                uint16_t pl[256], pw[256], g[256];
                uint32_t gsum, wsum, point, acc32;
                int s;
                memcpy(pl, b15 + ((uint32_t)plane15 - b15b), sizeof(pl));
                memcpy(pw, b15 + ((uint32_t)(D4V_BLK_PTR_15_32(&c->st, 0) + scaled * 2U) - b15b),
                    sizeof(pw));
                uha_mask_where_zero(pl, pw, g, &gsum, &wsum);
                for (i = 0; i < count; i++) {
                    unsigned int e = (unsigned int)D4V_CTX_B_45C65E_8(&c->st, i);
                    gsum -= g[e];
                    g[e] = 0;
                }
                total = (total - (wsum - gsum)) & U32MASK;
                D4V_RSLOT_LO_32(&c->st, 0) = total;
                if (total == 0U || gsum == 0U) {
                    c->err = 4;
                    return 0U;
                }
                word = D4V_RC_RANGE_32(&c->st, 0) / total;
                D4V_RC_RANGE_32(&c->st, 0) = word;
                if (word == 0U) {
                    c->err = 4;
                    return 0U;
                }
                v2c = D4V_RC_CODE_32(&c->st, 0) / word;
                point = v2c & 0xFFFFU;
                if (point == 0xFFFFU) {
                    c->err = 4;
                    return 0U;
                }
                acc32 = 0;
                /* a pass that does not stop wraps around (as the legacy
                 * byte counter does); bound passes so corrupt inputs cannot hang */
                {
                    unsigned int passes = 0U;
                    while ((s = uha_desc_search_g(g, point, &acc32)) < 0) {
                        if (++passes > 65536U) {
                            c->err = 4;
                            return 0U;
                        }
                    }
                }
                v1C = (unsigned char)s;
                acc = acc32;
            }
            word = uha04_core4_load_block_u16(b15, b15b,
                (uint32_t)(D4V_BLK_PTR_15_32(&c->st, 0)
                    + ((D4V_TBL_45AFA4_32(&c->st, 0) << 8) + (unsigned int)v1C) * 2U));
            D4V_RSLOT_HI_32(&c->st, 0) = acc & 0xFFFFU;
            D4V_RSLOT_MID_32(&c->st, 0) = (acc & 0xFFFFU) - (word & 0xFFFFU);
            uha04_core4_price_range_slots(c);
            return (unsigned int)v1C;
        }
    }
    count = D4V_CTX_B_45C68A_8(&c->st, 0);
    t1 = count;
    if (count == 0U) {
        unsigned int bit;
        unsigned int origin;
        unsigned int probe;
        origin = t4;
        v28 = v28 - v2c;
        bit = 0x80U;
        while (bit != 0U) {
            probe = bit * 2U + t4;
            word = uha04_core4_load_block_u16(b14, b14b, (uint32_t)probe);
            if ((word & 0xFFFFU) < (v28 & 0xFFFFU)) {
                t4 = probe;
                v28 = v28 - word;
            }
            bit >>= 1;
        }
        v28 = v28 + v2c;
        D4V_CTX_B_45C68A_8(&c->st, 0) = 0;
        sym = (unsigned int)(((int)(t4 - origin)) >> 1);
    } else {
        unsigned int bit;
        unsigned int seen;
        v34 = t4;
        v38 = v30 << 8;
        i = 0;
        t5 = 0;
        sym = 0;
        while (i < count) {
            word = D4V_CTX_B_45C65E_8(&c->st, i);
            c4[sym >> 2] = word + word + t4;
            word = D4V_CTX_B_45C65E_8(&c->st, i) + v38;
            t5 += 2U;
            sym += 4U;
            i++;
            cw[t5 >> 1] = (unsigned short)uha04_core4_load_block_u16(b15, b15b,
                (uint32_t)(word + word + D4V_BLK_PTR_15_32(&c->st, 0)));
        }
        v28 = v28 - v2c;
        bit = 0x80U;
        while (bit != 0U) {
            seen = 0;
            i = 0;
            sym = 0;
            word = 0;
            while (word < count) {
                if ((bit + bit + t4) > c4[i >> 2])
                    seen += (unsigned int)cw[(sym + 2U) >> 1];
                i += 4U;
                sym += 2U;
                word++;
            }
            total = uha04_core4_load_block_u16(b14, b14b, (uint32_t)(t4 + bit * 2U));
            if (total < ((v28 & 0xFFFFU) + seen)) {
                i = 0;
                sym = 0;
                while (sym < count) {
                    if ((bit + bit + t4) > c4[i >> 2])
                        c4[i >> 2] = 0xFFFFFFFFUL;
                    i += 4U;
                    sym++;
                }
                t4 = t4 + bit * 2U;
                word = uha04_core4_load_block_u16(b14, b14b, (uint32_t)t4);
                v28 = v28 - (word - seen);
            }
            bit >>= 1;
        }
        v28 = v28 + v2c;
        D4V_CTX_B_45C68A_8(&c->st, 0) = (unsigned char)count;
        sym = (unsigned int)(((int)(t4 - v34)) >> 1);
    }
    D4V_RSLOT_HI_32(&c->st, 0) = v28 & 0xFFFFU;
    word = uha04_core4_load_block_u16(b15, b15b,
        (uint32_t)(D4V_BLK_PTR_15_32(&c->st, 0) + ((v30 << 8) + (sym & 0xFFU)) * 2U))
        & 0xFFFFU;
    D4V_RSLOT_MID_32(&c->st, 0) = (v28 & 0xFFFFU) - word;
    uha04_core4_price_range_slots(c);
    return sym & 0xFFU;
}

/* sub_41A360: freq-divide helper.
 * Role hypothesis: given a table selector in t0 and a symbol byte in dl,
 * subtracts the mapped word frequencies ([433B7C] via byte_45C65E order,
 * plus the 256-slot scan when the direct slot is empty and bh!=0), does
 * the 0x437968 price lookup ((freq<<14)/total), and accumulates into
 * 45AF74. Used by 419970/41AD60/41AE30 after they set 45AFA4/45AF74.
 * Entry: t0, dl. Frame: 8 (var_1C dword, var_18 byte). Returns leftover
 * t0 (price remnant; callers ignore -> effectively void).
 */
unsigned int uha04_core4_price_ppm_symbol(dec4v_ctx *c, unsigned int eax_in, unsigned int edx_in)
{
    unsigned int count;
    unsigned int index;
    unsigned int sym;
    unsigned int plane;
    unsigned int old_plane;
    unsigned int total;
    unsigned int i;
    unsigned int excl;
    unsigned int word;
    unsigned int den;
    unsigned int quot;
    unsigned int price;
    unsigned char *b14;
    unsigned char *b15;
    unsigned char *b17;
    uint32_t b14b;
    uint32_t b15b;
    uint32_t b17b;

    b14 = c->blk14; b14b = c->blk14_base;
    b15 = c->blk15; b15b = c->blk15_base;
    b17 = c->blk17; b17b = c->blk17_base;
    count = D4V_CTX_B_45C68A_8(&c->st, 0);
    index = eax_in;
    sym = edx_in & 0xFFU;
    plane = (D4V_BLK_PTR_15_32(&c->st, 0) + (eax_in << 9)) & U32MASK;
    old_plane = 0;
    if (uha04_core4_load_block_or_arena_u16(c, b15, b15b, 0x61A00u, (uint32_t)((plane + sym * 2U) & U32MASK)) == 0U) {
        total = uha04_core4_load_block_or_arena_u16(c, b14, b14b, 0x61A00u,
            (uint32_t)((D4V_BLK_PTR_14_32(&c->st, 0) + (eax_in << 9)) & U32MASK));
        for (i = 0; i < count; i++) {
            excl = D4V_CTX_B_45C65E_8(&c->st, i);
            word = uha04_core4_load_block_or_arena_u16(c, b15, b15b, 0x61A00u,
                (uint32_t)((plane + excl * 2U) & U32MASK));
            total = (total - word) & U32MASK;
        }
        if ((total & 0xFFFFU) != 0U) {
            unsigned int slot;
            slot = uha04_core4_load_block_or_arena_u16(c, b17, b17b, 0x5FEu,
                (uint32_t)((D4V_BLK_PTR_17_32(&c->st, 0) + ((index + index) & U32MASK)) & U32MASK));
            den = (slot + (total & 0xFFFFU)) & U32MASK;
            quot = ((slot & 0xFFFFU) << 14) / den;
            price = D4V_TBL_PRICE_SUM_16(&c->st, (quot & 0xFFFFU) * 2U) & 0xFFFFU;
            D4V_TBL_45AF74_32(&c->st, 0) =
                (D4V_TBL_45AF74_32(&c->st, 0) + price) & U32MASK;
            old_plane = plane;
        }
        index = D4V_TBL_45AFA4_32(&c->st, 0);
        plane = (D4V_BLK_PTR_15_32(&c->st, 0) + (index << 9)) & U32MASK;
    }
    total = uha04_core4_load_block_or_arena_u16(c, b14, b14b, 0x61A00u,
        (uint32_t)((D4V_BLK_PTR_14_32(&c->st, 0) + (index << 9)) & U32MASK));
    if (index < 0x2FFU) {
        word = uha04_core4_load_block_or_arena_u16(c, b17, b17b, 0x5FEu,
            (uint32_t)((D4V_BLK_PTR_17_32(&c->st, 0) + ((index + index) & U32MASK)) & U32MASK));
        total = ((total & 0xFFFFU) + word) & 0xFFFFU;
        for (i = 0; i < count; i++) {
            excl = D4V_CTX_B_45C65E_8(&c->st, i);
            word = uha04_core4_load_block_or_arena_u16(c, b15, b15b, 0x61A00u,
                (uint32_t)((plane + excl * 2U) & U32MASK));
            total = (total - word) & U32MASK;
        }
    } else if (count == 0U) {
        if (old_plane != 0U) {
            for (i = 0; i < 256U; i++) {
                if (uha04_core4_load_block_or_arena_u16(c, b15, b15b, 0x61A00u,
                        (uint32_t)((old_plane + i * 2U) & U32MASK)) != 0U) {
                    word = uha04_core4_load_block_or_arena_u16(c, b15, b15b, 0x61A00u,
                        (uint32_t)((plane + i * 2U) & U32MASK));
                    total = (total - word) & U32MASK;
                }
            }
        }
    } else if (old_plane == 0U) {
        for (i = 0; i < count; i++) {
            excl = D4V_CTX_B_45C65E_8(&c->st, i);
            word = uha04_core4_load_block_or_arena_u16(c, b15, b15b, 0x61A00u,
                (uint32_t)((plane + excl * 2U) & U32MASK));
            total = (total - word) & U32MASK;
        }
    } else {
        for (i = 0; i < 256U; i++) {
            int take;
            take = uha04_core4_load_block_or_arena_u16(c, b15, b15b, 0x61A00u,
                (uint32_t)((old_plane + i * 2U) & U32MASK)) != 0U;
            if (!take) {
                unsigned int k;
                take = 0;
                for (k = 0; k < count; k++) {
                    if (i == (unsigned int)D4V_CTX_B_45C65E_8(&c->st, k)) {
                        take = 1;
                        break;
                    }
                }
            }
            if (take) {
                word = uha04_core4_load_block_or_arena_u16(c, b15, b15b, 0x61A00u,
                    (uint32_t)((plane + i * 2U) & U32MASK));
                total = (total - word) & U32MASK;
            }
        }
    }
    word = uha04_core4_load_block_or_arena_u16(c, b15, b15b, 0x61A00u,
        (uint32_t)((plane + sym * 2U) & U32MASK)) & 0xFFFFU;
    den = total & 0xFFFFU;
    quot = (word << 14) / den;
    price = D4V_TBL_PRICE_SUM_16(&c->st, (quot & 0xFFFFU) * 2U) & 0xFFFFU;
    D4V_TBL_45AF74_32(&c->st, 0) =
        (D4V_TBL_45AF74_32(&c->st, 0) + price) & U32MASK;
    D4V_CTX_B_45C68A_8(&c->st, 0) = (unsigned char)count;
    return price;
}

/* sub_41AD60: tiny dispatch to 41A360.
 * Role hypothesis: zeroes 45AF74, runs the freq-divide helper with
 * (t0, bl) after stashing t3 into 45AFA4, logs (45AFA4/symbol/bl) into
 * the 458778/458788/45AF50 ring, then adapts the 459398 + 459BA0 slots
 * selected by (entry_edx == 0x2FF).
 * Entry: t0, t3, bl. Void. No frame.
 */
/* Blend one frequency counter: old*31/32 plus the price just stored
 * in 45AF74. slot is 1 when the caller passed the 0x2FF sentinel. */
static unsigned int uha04_core4_blend_context_price(dec4v_ctx *c, unsigned int slot)
{
    unsigned int old;
    unsigned int mixed;
    old = D4V_TBL_459398_32(&c->st, (slot & 0xFFUL) * 4UL);
    mixed = ((old << 5) - old) >> 5;
    return mixed + D4V_TBL_45AF74_32(&c->st, 0);
}

void uha04_core4_record_context_price(dec4v_ctx *c, unsigned int eax_in, unsigned int edx_in, unsigned int ebx_in)
{
    unsigned int ctx;
    unsigned int slot;
    unsigned int price;
    unsigned int old;

    D4V_TBL_45AF74_32(&c->st, 0) = 0;
    D4V_TBL_45AFA4_32(&c->st, 0) = edx_in;
    (void)uha04_core4_price_ppm_symbol(c, eax_in, ebx_in & 0xFFUL);
    ctx = (unsigned int)D4V_CTX_B_45C690_8(&c->st, 0);
    price = D4V_TBL_45AFA4_32(&c->st, 0);
    D4V_TBL_458778_32(&c->st, (ctx & 0xFFUL) * 4UL) = price;
    D4V_TBL_458788_32(&c->st, (ctx & 0xFFUL) * 4UL) = eax_in;
    D4V_TBL_45AF50_8(&c->st, ctx & 0xFFUL) = (unsigned char)(ebx_in & 0xFFUL);
    D4V_CTX_B_45C690_8(&c->st, 0) = (unsigned char)((ctx + 1UL) & 0xFFUL);
    slot = (edx_in == 0x2FFUL) ? 1UL : 0UL;
    D4V_TBL_459398_32(&c->st, (slot & 0xFFUL) * 4UL) = uha04_core4_blend_context_price(c, slot);
    old = D4V_TBL_459BA0_32(&c->st, (slot & 0xFFUL) * 4UL);
    D4V_TBL_459BA0_32(&c->st, (slot & 0xFFUL) * 4UL) =
        (((old << 5) - old) >> 5) + D4V_TBL_45AF74_32(&c->st, 0);
}

/* sub_41AE30: tiny context-index shim.
 * Role hypothesis: stashes t3 into 45AFA4, zeroes 45AF74, runs the
 * freq-divide helper with passthrough t0 + bl, then adapts the 45AF60
 * counter (old*31/32 + 45AF74).
 * Entry: t0 (passthrough), t3, bl. Void. No frame.
 */
void uha04_core4_update_predictor_price(dec4v_ctx *c, unsigned int eax_in, unsigned int edx_in, unsigned int ebx_in)
{
    unsigned int old;

    D4V_TBL_45AFA4_32(&c->st, 0) = edx_in;
    D4V_TBL_45AF74_32(&c->st, 0) = 0;
    (void)uha04_core4_price_ppm_symbol(c, eax_in, ebx_in & 0xFFUL);
    old = D4V_TBL_45AF60_32(&c->st, 0);
    D4V_TBL_45AF60_32(&c->st, 0) =
        (((old << 5) - old) >> 5) + D4V_TBL_45AF74_32(&c->st, 0);
}

/* sub_41AE70: tiny shim (freq scale).
 * Role hypothesis: scaled frequency step: t1 = tab[1]*t3; t4 = tab[0];
 * t0 = t1/t4 (min 1); t0 += t3; saturate at 0xFF.
 * Entry: t0 = tab (arena pointer: tab[0], tab[1] bytes), t3. Frame: none.
 * Returns t0.
 */
unsigned int uha04_core4_scale_frequency_step(dec4v_ctx *c, unsigned int tab, unsigned int edx_in)
{
    unsigned char *p;
    unsigned int lo;
    unsigned int hi;
    unsigned int step;

    p = uha04_core4_resolve_contiguous_span(c, (uint32_t)tab, 2);
    if (p) {
        lo = p[0];
        hi = p[1];
    } else {
        lo = (unsigned int)(*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)tab));
        hi = (unsigned int)(*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(tab + 1UL)));
    }
    step = (hi * edx_in) / lo;
    if (step == 0U)
        step = 1U;
    step += edx_in;
    if (step > 0xFFUL)
        step = 0xFFUL;
    return step;
}

/* sub_41AEB0: tiny shim (2-byte counter with halve on saturate).
 * Role hypothesis: increments tab[1] (flag==0) or tab[0] (flag!=0); if
 * either reaches >=0xFE, stores (x+1)>>1 back into both bytes.
 * Entry: t0 = tab (arena pointer), dl = flag. Void. No frame.
 */
void uha04_core4_update_binary_counts(dec4v_ctx *c, unsigned int tab, unsigned int flag_in)
{
    unsigned char *p;
    unsigned char tmp[2];
    int local;
    p = uha04_core4_resolve_contiguous_span(c, (uint32_t)tab, 2);
    local = 0;
    if (!p) {
        tmp[0] = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)tab);
        tmp[1] = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(tab + 1UL));
        p = tmp;
        local = 1;
    }
    if ((flag_in & 0xFFUL) != 0U)
        p[0] = (unsigned char)(p[0] + 1U);
    else
        p[1] = (unsigned char)(p[1] + 1U);
    if (p[0] >= 0xFEU || p[1] >= 0xFEU) {
        p[0] = (unsigned char)(((unsigned int)p[0] + 1U) >> 1);
        p[1] = (unsigned char)(((unsigned int)p[1] + 1U) >> 1);
    }
    if (local) {
        *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)tab) = tmp[0];
        *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(tab + 1UL)) = tmp[1];
    }
}
