/* Core-4 predictor candidate cost and order selection. */
#include "simd_kernels.h"
#define UHA04_CORE4_AUDIT_FAMILY ppm
#include "uha04_dec4_int.h"


/* ---- workers: S4a cluster (from draft_s4a.c) ---- */
unsigned int uha04_core4_score_predictor_candidate(dec4v_ctx *c, unsigned int a, unsigned int d,
    unsigned int e, unsigned int b)
{
    unsigned int t0 = 0, t1 = 0, t2 = 0, t3 = 0, t4 = 0, t5 = 0, t6 = 0;
    unsigned int v20 = 0, v24 = 0, v28 = 0, v2c = 0, v30 = 0, v34 = 0, v40 = 0;
    unsigned int v44 = 0, v50 = 0, v54 = 0, v58 = 0, v5c = 0;
    unsigned char v10 = 0, v14 = 0, v18 = 0;
    unsigned char alb = 0, ahb = 0, clb = 0, chb = 0, dlb = 0;
    /* prologue: 0x41D540 push t4; 0x41D541 push t5; 0x41D542 push t6;
     * 0x41D543 sub esp,50h */
    t6 = D4V_TBL_45AF54_32(&c->st, 0);
    v30 = a;
    v58 = d;
    v40 = b;
    v14 = (unsigned char)(e & 0xFFU);
    t3 = 0;
    clb = v14; /* entry cl */
    t3 = clb;
    t2 = d4v_t4342C4[(unsigned int)(t3) & 0xFFU];
    t0 = d4v_t4342EC[(unsigned int)(t3) & 0xFFU];
    v24 = t2;
    v50 = t0;
    t3 <<= 8;
    t0 = D4V_DICT_CURSOR_32(&c->st, 0);
    t2 = 0;
    t3 += 0x30200U;
    v44 = t2;
    v20 = t0;
    alb = v14;
    v28 = t2;
    ahb = D4V_CTX_B_45C67D_8(&c->st, 0);
    v54 = t3;
    if (alb == ahb)
        t1 = D4V_TBL_45AF3C_32(&c->st, 0) - v24;
    else
        t1 = 0;
    t0 = D4V_TBL_45AF38_32(&c->st, 0);
    v2c = t0;
    alb = D4V_CTX_B_45C67B_8(&c->st, 0);
    v18 = alb;
    t0 = 0;
    t0 = v14;
    dlb = v14;
    alb = d4v_t434314[(unsigned int)(t0) & 0xFFU];
    D4V_TBL_45AF54_32(&c->st, 0) = t6;
    v10 = alb;
    if (dlb == 0) {
    /* 0x400 bytes, globals 0x4593A0 -> 0x4597A0 and 0x458798 -> 0x458B98.
     * The two pairs are adjacent and do not overlap. */
    memcpy(c->st.g.bytes + (D4V_TBL_4597A0 - D4V_GLOBALS_BASE),
        c->st.g.bytes + (D4V_TBL_4593A0 - D4V_GLOBALS_BASE), 0x400U);
    memcpy(c->st.g.bytes + (D4V_TBL_458B98 - D4V_GLOBALS_BASE),
        c->st.g.bytes + (D4V_TBL_458798 - D4V_GLOBALS_BASE), 0x400U);
    t5 = 0x201U;
    t6 = D4V_TBL_45AF90_32(&c->st, 0);
    t0 = D4V_TBL_45AF98_32(&c->st, 0);
    D4V_TBL_45AF54_32(&c->st, 0) = t6;
    D4V_TBL_45AF5C_32(&c->st, 0) = t0;
    t0 = D4V_TBL_45AF94_32(&c->st, 0);
    v24 = t5;
    D4V_TBL_45AF58_32(&c->st, 0) = t0;
    }
    t3 = v50;
    t0 = v24;
    t3 <<= 9;
    t0 <<= 9;
    {
        unsigned int n;
        unsigned int off;
        n = t3;
        off = t0;
        /* The movsb/movsd prologue copies n bytes from blk15+off to the
         * start of blk16. Both ranges fit for the orders this path uses. */
        if (off <= 0x61A00u && n <= 0x61A00u - off && n <= 0xC000u) {
            memcpy(c->blk16 + (D4V_BLK_PTR_16_32(&c->st, 0) - c->blk16_base),
                c->blk15 + ((D4V_BLK_PTR_15_32(&c->st, 0) + off) - c->blk15_base),
                n);
        } else {
            t5 = D4V_BLK_PTR_16_32(&c->st, 0);
            t4 = D4V_BLK_PTR_15_32(&c->st, 0);
            t2 = t3;
            t4 += t0;
            t0 = t2;
            t2 -= t5;
            t2 -= t0;
            t2 &= 3U;
            t0 -= t2;
            if ((int)t0 > 0) {
                while (t2) { (*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(t5))) = (*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(t4))); t4++; t5++; t2--; }
                t2 = t0;
                t0 &= 3U;
                t2 >>= 2;
                while (t2) { uha04_core4_store_u32(c, (uint32_t)(t5), (*(unsigned int *)(void *)uha04_core4_resolve_address(c, (uint32_t)(t4)))); t4 += 4; t5 += 4; t2--; }
            }
            t2 += t0;
            while (t2) { (*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(t5))) = (*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(t4))); t4++; t5++; t2--; }
        }
    }
    {
        unsigned int k;
        unsigned int idx;
        unsigned int src;
        unsigned int a17;
        unsigned int a14;
        k = v50;
        while (k != 0U) {
            k--;
            idx = k << 1;
            src = (v24 + k) << 9;
            a17 = uha04_core4_load_block_or_arena_u16(c, c->blk17, c->blk17_base, 0x5FEu,
                (uint32_t)(D4V_BLK_PTR_17_32(&c->st, 0) + idx + (v24 << 1)));
            uha04_core4_store_block_or_arena_u16(c, c->blk19, c->blk19_base, 0xC0u,
                (uint32_t)(D4V_BLK_PTR_19_32(&c->st, 0) + idx), a17 & 0xFFFFU);
            a14 = uha04_core4_load_block_or_arena_u16(c, c->blk14, c->blk14_base, 0x61A00u,
                (uint32_t)(D4V_BLK_PTR_14_32(&c->st, 0) + src));
            uha04_core4_store_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u,
                (uint32_t)(D4V_BLK_PTR_18_32(&c->st, 0) + idx), (a17 + a14) & 0xFFFFU);
        }
    }
    v24 = D4V_SHIFT_R0_32(&c->st, 0);
    v5c = v54 << 1;
    v34 = v44 + v30;
    do {
        unsigned int slot;
        unsigned int off;
        unsigned int freq;
        unsigned int pair18;
        unsigned int at16;
        unsigned int at18;
        unsigned int quot;
        unsigned int price;
        if (v44 >= 0x100U)
            chb = (unsigned char)~c->blk00_dict[((uint32_t)(v34 - 0x100U) - c->blk00_base)];
        else
            chb = c->blk00_dict[(D4V_BLK_PTR_00_DICT_32(&c->st, 0) + v20) - c->blk00_base];
        if (v14 == 0) {
            unsigned int gap;
            gap = D4V_TBL_45AF5C_32(&c->st, 0);
            t1 = 0;
            if (gap <= 1U) {
                alb = (unsigned char)(v24 & 0xFFU);
                if ((unsigned char)(v24 >> 8) == alb)
                    t1 = 1;
            } else {
                unsigned int mask;
                unsigned int span;
                mask = D4V_DICT_MASK_32(&c->st, 0);
                if ((int)(v44 - gap) < 0)
                    alb = c->blk00_dict[(D4V_BLK_PTR_00_DICT_32(&c->st, 0) + ((v20 - gap) & mask)) - c->blk00_base];
                else
                    alb = (unsigned char)~c->blk00_dict[(v30 + (v44 - gap)) - c->blk00_base];
                span = gap + gap;
                if ((int)(v44 - span) < 0)
                    ahb = c->blk00_dict[(D4V_BLK_PTR_00_DICT_32(&c->st, 0) + ((v20 - span) & mask)) - c->blk00_base];
                else
                    ahb = (unsigned char)~c->blk00_dict[(v30 + (v44 - span)) - c->blk00_base];
                if (alb == ahb)
                    t1 = 1;
            }
            clb = (unsigned char)(chb - alb);
        } else {
            unsigned int shifted;
            shifted = v24 >> (v10 & 31U);
            if (v18 == 0)
                clb = (unsigned char)(chb - (unsigned char)shifted);
            else
                clb = (unsigned char)((unsigned char)shifted - chb);
        }
        slot = t1;
        off = ((slot << 8) + clb) << 1;
        at16 = D4V_BLK_PTR_16_32(&c->st, 0) + off;
        freq = uha04_core4_load_block_or_arena_u16(c, c->blk16, c->blk16_base, 0xC000u, (uint32_t)at16);
        at18 = D4V_BLK_PTR_18_32(&c->st, 0) + (slot << 1);
        pair18 = uha04_core4_load_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u, (uint32_t)at18);
        if ((freq & 0xFFFFU) == 0U) {
            unsigned int f15;
            unsigned int tot;
            unsigned int old19;
            unsigned int p19;
            f15 = uha04_core4_load_block_or_arena_u16(c, c->blk15, c->blk15_base, 0x61A00u,
                (uint32_t)(D4V_BLK_PTR_15_32(&c->st, 0) + ((v54 + clb) << 1)));
            tot = uha04_core4_load_block_or_arena_u16(c, c->blk14, c->blk14_base, 0x61A00u,
                (uint32_t)(D4V_BLK_PTR_14_32(&c->st, 0) + v5c));
            quot = ((f15 & 0xFFFFU) << 14) / (tot & 0xFFFFU);
            price = *(unsigned short *)(void *)(uha04_core4_resolve_fixed_offset(c, 96616UL + quot * 2U));
            v28 += price & 0xFFFFU;
            p19 = D4V_BLK_PTR_19_32(&c->st, 0) + (slot << 1);
            old19 = uha04_core4_load_block_or_arena_u16(c, c->blk19, c->blk19_base, 0xC0u, (uint32_t)p19);
            uha04_core4_store_block_or_arena_u16(c, c->blk19, c->blk19_base, 0xC0u, (uint32_t)p19,
                (old19 + 0x20U) & 0xFFFFU);
            uha04_core4_store_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u, (uint32_t)at18,
                (uha04_core4_load_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u, (uint32_t)at18) + 0x20U) & 0xFFFFU);
            freq = old19;
        }
        quot = ((freq & 0xFFFFU) << 14) / (pair18 & 0xFFFFU);
        price = *(unsigned short *)(void *)(uha04_core4_resolve_fixed_offset(c, 96616UL + quot * 2U));
        v28 += price & 0xFFFFU;
        if (v28 > v40)
            break;
        uha04_core4_store_block_or_arena_u16(c, c->blk16, c->blk16_base, 0xC000u, (uint32_t)at16,
            (uha04_core4_load_block_or_arena_u16(c, c->blk16, c->blk16_base, 0xC000u, (uint32_t)at16) + 0x20U) & 0xFFFFU);
        t4 = (uha04_core4_load_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u,
            (uint32_t)(D4V_BLK_PTR_18_32(&c->st, 0) + (slot << 1))) + 0x20U) & 0xFFFFU;
        D4V_TBL_45AF54_32(&c->st, 0) = t6;
        uha04_core4_store_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u,
            (uint32_t)(D4V_BLK_PTR_18_32(&c->st, 0) + (slot << 1)), t4);
        if (t4 >= 0x4000U)
            uha04_core4_rescale_predictor_pair(c, slot);
        t6 = D4V_TBL_45AF54_32(&c->st, 0);
        if (v14 == 0) {
            if (chb != 0 && chb != 0xFFU) {
                unsigned int mask;
                unsigned int dist;
                unsigned int gap;
                mask = D4V_DICT_MASK_32(&c->st, 0);
                dist = (v20 - D4V_TBL_458F98_32(&c->st, (unsigned int)chb * 4U)) & mask;
                if (dist >= 0x100U) {
                    dist = (v20 - D4V_TBL_458F98_32(&c->st,
                        (unsigned int)(unsigned char)(chb - 1) * 4U)) & mask;
                    if (dist >= 0x100U)
                        dist = (v20 - D4V_TBL_458F98_32(&c->st,
                            (unsigned int)(unsigned char)(chb + 1) * 4U)) & mask;
                }
                if (dist != 0U && dist < 0x100U) {
                    D4V_TBL_458B98_32(&c->st, dist * 4U)++;
                    gap = D4V_TBL_45AF5C_32(&c->st, 0);
                    if (dist != gap) {
                        if ((int)(v44 - gap) < 0)
                            dlb = c->blk00_dict[(D4V_BLK_PTR_00_DICT_32(&c->st, 0) + ((v20 - gap) & mask)) - c->blk00_base];
                        else
                            dlb = (unsigned char)~c->blk00_dict[(v30 + (v44 - gap)) - c->blk00_base];
                        if (dlb != chb)
                            t6++;
                        else
                            D4V_TBL_458B98_32(&c->st, gap * 4U)++;
                        if (dist == D4V_TBL_45AF58_32(&c->st, 0)) {
                            if (D4V_TBL_458B98_32(&c->st, D4V_TBL_45AF58_32(&c->st, 0) * 4U)
                                >= D4V_TBL_458B98_32(&c->st, gap * 4U)) {
                                D4V_TBL_45AF58_32(&c->st, 0) = gap;
                                D4V_TBL_45AF5C_32(&c->st, 0) = dist;
                            }
                        } else
                            D4V_TBL_45AF58_32(&c->st, 0) = dist;
                    }
                }
                if (t6 >= 0x40U) {
                    unsigned int i;
                    unsigned int half;
                    D4V_TBL_458B9C_32(&c->st, 0)++;
                    t6 = 0;
                    i = 0;
                    do {
                        half = D4V_TBL_458B98_32(&c->st, i) >> 1;
                        i += 4U;
                        t6 += half;
                        D4V_TBL_458B94_32(&c->st, i) = half;
                    } while (i != 0x400U);
                } else
                    t6++;
                D4V_TBL_458F98_32(&c->st, (unsigned int)chb * 4U) = v20;
            }
        } else {
            if (clb >= 0x80U)
                v18 = (unsigned char)(v18 == 0);
            if (v14 == 1)
                t1 = ((t1 & 0xFU) << 4) + d4v_t434338[clb];
            else if (v14 == 2)
                t1 = (unsigned int)d4v_t434338[clb] + ((v2c & 1U) << 4);
            else if (v14 == 3)
                t1 = (unsigned int)d4v_t434438[clb] + ((v2c % 3U) << 5);
            else
                t1 = (unsigned int)d4v_t434338[clb] + ((v2c & 3U) << 4);
            v2c++;
        }
        v24 = (v24 << 8) + chb;
        v20++;
        v34++;
        v44++;
    } while (v44 < v58);
    D4V_TBL_45AF54_32(&c->st, 0) = t6;
    return v28;
    /* sub_41D540 endp */
}

/* ---- sub_41DBC0 (lst 43104..43513, 409 lines) ----
 * Role hypothesis: block model-order selector feeding sub_41CF60's t6
 * (the sole caller at lst 42350..42353 passes t0=src ptr, t3=t6-0x100
 * and takes back t0). For short inputs (t3 <= 0x800) it returns the
 * entry count untouched. Otherwise it zeroes the 45AF00/45AF14 score
 * tables and the 455F60/457378 histograms (via sub_40D570), builds five
 * lagged byte-difference lanes over 0x400 windows (diff bytes into the
 * 453760 area, counts into 455F60, squared-count scores into 45AF00;
 * then the same shape over the second half into 457378/45AF14), and
 * finally walks positions, maintaining per-lane 455F60/457378 costs and
 * picking per position the cheaper of two predictors (45AF00 minimum
 * with 3x-vs-4x hysteresis, then 45AF14 minimum); positions where both
 * agree advance, otherwise it records byte_45C676 and returns pos-0x200.
 * Entry-live regs (first-use): t0 (saved 0x41DBC8, reloaded 0x41DC69),
 * t3 (saved 0x41DBCC, compared 0x41DBD9). t1/t2/t4/t5/t6 are
 * pushed and written before any read (t1 0x41DBF7, t2 0x41DC19,
 * t4 0x41DC03, t5 0x41DC6F, t6 0x41DC6D). DEVIATION: none from the
 * 2-arg call-site shape. Frame: 5 pushes + sub esp,60h = 0x74
 * (var_74..var_18).
 * NOTE: `mov t4,400h` (0x41DC03) is read much later (0x41DC34) across
 * two d4v_40d570 calls, and `xor t2,t2` (0x41DC19) across one; the
 * draft reads the C locals, matching the original's register survival.
 */
unsigned int uha04_core4_select_model_order(dec4v_ctx *c, unsigned int base, unsigned int count)
{
    unsigned int t0;
    unsigned int t1;
    unsigned int t2;
    unsigned int t3;
    unsigned int t4;
    unsigned int t5;
    unsigned int t6;
    unsigned int k;
    unsigned int v24;
    unsigned int v28;
    unsigned int v30;
    unsigned int v34;
    unsigned int v38;
    unsigned int v3c;
    unsigned int v40;
    unsigned int v44;
    unsigned int v48;
    unsigned int v4c;
    unsigned int v50;
    unsigned int v54;
    unsigned int v58;
    unsigned int v5c;
    unsigned int v60;
    unsigned int v68;
    unsigned int v6c;
    unsigned int v74;
    unsigned char v18;
    unsigned char v20;
    unsigned char v1c;
    unsigned char blb;
    unsigned char bhb;
    unsigned char clb;
    int iofast;

    v40 = base;
    iofast = (base >= 4u && base < D4V_IO_SIZE - 0x800u);
    v6c = count;
    v18 = D4V_CTX_B_45C676_8(&c->st, 0);
    if (v6c <= 0x800U) {
        D4V_CTX_B_45C676_8(&c->st, 0) = v18;
        return v6c;
    }
    uha04_core4_fill_arena_bytes(c, 0x14U, D4V_TBL_45AF00, 0);
    uha04_core4_fill_arena_bytes(c, 0x14U, D4V_TBL_45AF14, 0);
    uha04_core4_fill_arena_bytes(c, 0x1400U, D4V_TBL_455F60, 0);
    uha04_core4_fill_arena_bytes(c, 0x1400U, D4V_TBL_457378, 0);
    v3c = 0;
    v54 = 0x400U;
    v5c = 0;
    for (k = 0; k < 5U; k++) {
        v34 = k << 10;
        t0 = v40;
        t4 = v3c;
        t6 = t4;
        t5 = t0 - k;
        t2 = t4;
        t3 = 0;
        while (t3 < 0x400U) {
            if (k == 0U || t3 < k) {
                if (iofast)
                    blb = c->io_mem[t0];
                else
                    blb = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)t0);
                D4V_TBL_453760_8(&c->st, t4) = blb;
            } else {
                if (iofast) {
                    blb = c->io_mem[t0];
                    bhb = c->io_mem[t5];
                } else {
                    blb = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)t0);
                    bhb = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)t5);
                }
                blb = (unsigned char)(blb - bhb);
                D4V_TBL_453760_8(&c->st, t6) = blb;
            }
            t4++;
            t1 = (uint32_t)D4V_TBL_453760_8(&c->st, t2);
            t6++;
            t0++;
            t1 <<= 2;
            t5++;
            t1 += v34;
            t2++;
            t3++;
            D4V_TBL_455F60_32(&c->st, t1)++;
        }
        t3 = v5c;
        t0 = k << 10;
        t1 = v54;
        while (t0 != t1) {
            t2 = (uint32_t)D4V_TBL_455F60_32(&c->st, t0);
            t2 *= t2;
            t5 = (uint32_t)D4V_TBL_45AF00_32(&c->st, t3);
            t5 += t2;
            t0 += 4;
            D4V_TBL_45AF00_32(&c->st, t3) = t5;
        }
        v3c += 0x800U;
        v54 += 0x400U;
        v5c += 4;
    }
    v44 = 0x800U;
    v50 = 0x400U;
    v48 = 0;
    v60 = 0;
    v68 = v40 + 0x400U;
    for (k = 0; k < 5U; k++) {
        v30 = k << 10;
        t2 = v68;
        t4 = t2 - k;
        t0 = v48 + 0x400U;
        t1 = v44;
        t3 = t0;
        while (t0 != t1) {
            if (k == 0U) {
                if (iofast)
                    blb = c->io_mem[t2];
                else
                    blb = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)t2);
            } else {
                if (iofast) {
                    blb = c->io_mem[t2];
                    bhb = c->io_mem[t4];
                } else {
                    blb = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)t2);
                    bhb = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)t4);
                }
                blb = (unsigned char)(blb - bhb);
            }
            D4V_TBL_453760_8(&c->st, t3) = blb;
            t6 = (uint32_t)D4V_TBL_453760_8(&c->st, t0);
            t6 <<= 2;
            t3++;
            t6 += v30;
            t2++;
            t0++;
            D4V_TBL_457378_32(&c->st, t6)++;
            t4++;
        }
        t3 = v60;
        t0 = k << 10;
        t1 = v50;
        while (t0 != t1) {
            t2 = (uint32_t)D4V_TBL_457378_32(&c->st, t0);
            t2 *= t2;
            t4 = (uint32_t)D4V_TBL_45AF14_32(&c->st, t3);
            t4 += t2;
            t0 += 4;
            D4V_TBL_45AF14_32(&c->st, t3) = t4;
        }
        v44 += 0x800U;
        v48 += 0x800U;
        v50 += 0x400U;
        v60 += 4;
    }
    if (v6c <= 0x800U) {
        D4V_CTX_B_45C676_8(&c->st, 0) = v18;
        return v6c;
    }
    v38 = 0x800U;
    v4c = 0xC00U;
    v58 = v40 + 0x800U;
    while (1) {
        t5 = v38 & 0x7FFU;
        t0 = v4c & 0x7FFU;
        t4 = v40 + v38;
        t1 = 0;
        t3 = 0;
        v20 = 0;
        v1c = 0;
        v74 = t0;
        v24 = t5;
        v28 = v58;
        t0 = 0;
        while (t3 < 5U) {
            t2 = v24;
            clb = (unsigned char)D4V_TBL_453760_8(&c->st, t2);
            t2 = clb;
            t6 = (uint32_t)D4V_TBL_455F60_32(&c->st, t1 + t2 * 4U);
            D4V_TBL_45AF00_32(&c->st, t0) -= t6;
            t6--;
            D4V_TBL_455F60_32(&c->st, t1 + t2 * 4U) = t6;
            t2 = t6;
            t6 = (uint32_t)D4V_TBL_45AF00_32(&c->st, t0);
            t6 -= t2;
            t2 = v74;
            D4V_TBL_45AF00_32(&c->st, t0) = t6;
            clb = (unsigned char)D4V_TBL_453760_8(&c->st, t2);
            t2 = clb;
            t6 = (uint32_t)D4V_TBL_455F60_32(&c->st, t1 + t2 * 4U);
            D4V_TBL_45AF00_32(&c->st, t0) += t6;
            t6++;
            D4V_TBL_455F60_32(&c->st, t1 + t2 * 4U) = t6;
            D4V_TBL_45AF00_32(&c->st, t0) += t6;
            t6 = (uint32_t)D4V_TBL_457378_32(&c->st, t1 + t2 * 4U);
            D4V_TBL_45AF14_32(&c->st, t0) -= t6;
            t6--;
            D4V_TBL_457378_32(&c->st, t1 + t2 * 4U) = t6;
            t2 = t6;
            D4V_TBL_45AF14_32(&c->st, t0) -= t2;
            if (t3 == 0U)
                clb = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)v28);
            else {
                clb = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)v28);
                clb = (unsigned char)(clb - *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)t4));
            }
            D4V_TBL_453760_8(&c->st, t5) = clb;
            t2 = clb;
            t4--;
            t0 += 4;
            t6 = (uint32_t)D4V_TBL_457378_32(&c->st, t1 + t2 * 4U);
            t1 += 0x400U;
            D4V_TBL_45AF10_32(&c->st, t0) += t6;
            t6++;
            t5 += 0x800U;
            D4V_TBL_456F78_32(&c->st, t1 + t2 * 4U) = t6;
            t2 = t6;
            t6 = (uint32_t)D4V_TBL_45AF10_32(&c->st, t0);
            t3++;
            t6 += t2;
            t2 = v74;
            D4V_TBL_45AF10_32(&c->st, t0) = t6;
            t2 += 0x800U;
            v24 += 0x800U;
            v74 = t2;
        }
        t3 = 1;
        t0 = 4;
        while (t3 < 5U) {
            if ((uint32_t)D4V_TBL_45AF00_32(&c->st, t0)
                > (uint32_t)D4V_TBL_45AF00_32(&c->st, (unsigned int)v20 * 4U))
                v20 = (unsigned char)t3;
            if ((uint32_t)D4V_TBL_45AF14_32(&c->st, t0)
                > (uint32_t)D4V_TBL_45AF14_32(&c->st, (unsigned int)v1c * 4U))
                v1c = (unsigned char)t3;
            t3++;
            t0 += 4;
        }
        if (v20 != v18) {
            t3 = (uint32_t)D4V_TBL_45AF00_32(&c->st, (unsigned int)v20 * 4U);
            t0 = (uint32_t)D4V_TBL_45AF00_32(&c->st, (unsigned int)v18 * 4U);
            t3 = t3 * 2U + t3;
            t0 <<= 2;
            if (t3 < t0)
                v20 = v18;
        }
        if (v1c != v18) {
            t0 = (uint32_t)D4V_TBL_45AF14_32(&c->st, (unsigned int)v1c * 4U);
            t3 = (uint32_t)D4V_TBL_45AF14_32(&c->st, (unsigned int)v18 * 4U);
            t0 = t0 * 2U + t0;
            t3 <<= 2;
            if (t0 < t3)
                v1c = v18;
        }
        if (v20 != v1c) {
            D4V_CTX_B_45C676_8(&c->st, 0) = v20;
            return v38 - 0x200U;
        }
        v18 = v20;
        v58++;
        v38++;
        v4c++;
        if (v38 >= v6c)
            break;
    }
    D4V_CTX_B_45C676_8(&c->st, 0) = v18;
    return v6c;
}

/* ---- sub_41E0A0 (lst 43519..44047, 528 lines) ----
 * Role hypothesis: adaptive order-N scorer with online model update, the
 * second candidate scorer called from sub_41CF60's loc_41D11F (lst 42137..
 * 42143: t0=src ptr, t3=t6=len, t1=slot score, t2=old value with the
 * order byte live in cl; the second entry (lst 42404..42411) passes the
 * same shape: t3=len, t1=slot score indexed by the order byte,
 * cl=selected class). It first estimates an order class v14 in
 * {5..9} by counting history bytes <0x40 (weight 1) versus escape-like
 * bytes >=0xC0 (weight = running index, -1 sentinel logic), over the
 * 0x100 history window plus the inverted recent buffer; on an order-class
 * change it resets the model (stores 45AF3C/45C67B/45C679/45AF48/45C67D,
 * calls sub_41E5F0). The main loop (while v24 < entry len) prices one
 * symbol per iteration into t6 (starting 0), bailing to the restore path
 * once t6 exceeds the entry score; accepted symbols update the model via
 * sub_41E9F0(al=bh-sym, dl=bl), a div-based renormalization and sub_41E640.
 * Returns the order-class byte in al, or 0 when the price loses.
 * Entry-live regs (first-use): t0 (saved 0x41E0A6, reloaded 0x41E155),
 * t3 (saved 0x41E0AA, reloaded 0x41E116), t1 (saved 0x41E0AE, reloaded
 * 0x41E4EE), cl only of t2 (compared 0x41E100; full t2 first written
 * 0x41E108/0x41E29C). t4/t5/t6 written before read (t4 0x41E116,
 * t5 0x41E2A5/0x41E1CA, t6 0x41E0EE xor). DEVIATION: none from the 4-arg
 * call-site shape; only CL of the 4th arg is live. Frame: 3 pushes +
 * sub esp,5Ch = 0x68 (var_68..var_10).
 * UNCERTAIN(0x41E58A): uha04_core4_update_predictor/uha04_core4_select_predictor take the callees' own entry
 * footage on trust (al=bh, dl=bl here matches draft_s4b.c's 0x41E58A
 * caller note; E640 takes no regs per its first-use prologue there).
 */
unsigned int uha04_core4_score_adaptive_order(dec4v_ctx *c, unsigned int a, unsigned int d,
    unsigned int b, unsigned int e)
{
    unsigned int t0 = 0, t1 = 0, t2 = 0, t3 = 0, t4 = 0, t5 = 0, t6 = 0;
    unsigned int v24 = 0, v28 = 0, v2c = 0, v30 = 0, v34 = 0, v38 = 0, v3c = 0, v40 = 0, v44 = 0, v48 = 0;
    unsigned int v4c = 0, v54 = 0, v58 = 0, v5c = 0, v60 = 0, v64 = 0, v68 = 0;
    unsigned char v10 = 0, v14 = 0, v18 = 0, v1c = 0;
    unsigned char alb = 0, ahb = 0, clb = 0, blb = 0, bhb = 0, dlb = 0;
    /* prologue: 0x41E0A0 push t4; 0x41E0A1 push t5; 0x41E0A2 push t6;
     * 0x41E0A3 sub esp,5Ch */
    v64 = a;
    v34 = d;
    v3c = b;
    t0 = D4V_DICT_CURSOR_32(&c->st, 0);
    v2c = t0;
    t0 = D4V_TBL_45AF38_32(&c->st, 0);
    v44 = t0;
    t0 = D4V_TBL_45AF48_32(&c->st, 0);
    v68 = t0;
    t0 = D4V_TBL_45AF3C_32(&c->st, 0);
    v4c = t0;
    alb = D4V_CTX_B_45C67B_8(&c->st, 0);
    v10 = alb;
    alb = D4V_CTX_B_45C67D_8(&c->st, 0);
    t3 = 0;
    v1c = alb;
    alb = D4V_CTX_B_45C679_8(&c->st, 0);
    t6 = 0;
    v18 = alb;
    ahb = 1;
    clb = (unsigned char)(e & 0xFFU); /* entry cl */
    v24 = t3;
    D4V_CTX_B_45C67E_8(&c->st, 0) = ahb;
    if (clb == ahb) {
        unsigned int n;
        unsigned int p;
        unsigned int acc;
        unsigned char b;
        n = (v34 < 0x100U) ? v34 : 0x100U;
        p = D4V_BLK_PTR_00_DICT_32(&c->st, 0) + v2c;
        acc = 0;
        do {
            b = c->blk00_dict[(p - c->blk00_base)];
            acc += (b < 0x40U || b >= 0xC0U) ? 1U : 0xFFFFFFFFUL;
            p++;
            n--;
        } while (n != 0U);
        if (v34 > 0x100U) {
            n = v34 - 0x100U;
            p = v64;
            do {
                b = (unsigned char)~c->blk00_dict[(p - c->blk00_base)];
                acc += (b < 0x40U || b >= 0xC0U) ? 1U : 0xFFFFFFFFUL;
                p++;
                n--;
            } while (n != 0U);
        }
        alb = (unsigned char)(((int)acc > 0) ? 6 : 5);
    } else if (clb == 2) {
        unsigned int n;
        unsigned int p;
        unsigned int acc4;
        unsigned int acc2;
        unsigned char b;
        unsigned int w;
        n = (v34 < 0x100U) ? v34 : 0x100U;
        p = D4V_BLK_PTR_00_DICT_32(&c->st, 0) + v2c;
        acc4 = 0;
        acc2 = 0;
        do {
            b = c->blk00_dict[(p - c->blk00_base)];
            w = (b < 0x40U || b >= 0xC0U) ? 1U : 0xFFFFFFFFUL;
            p++;
            acc4 += w;
            n--;
            if (n == 0U)
                break;
            b = c->blk00_dict[(p - c->blk00_base)];
            w = (b < 0x40U || b >= 0xC0U) ? 1U : 0xFFFFFFFFUL;
            p++;
            acc2 += w;
            n--;
        } while (n != 0U);
        if (v34 > 0x100U) {
            n = v34 - 0x100U;
            p = v64;
            do {
                b = (unsigned char)~c->blk00_dict[(p - c->blk00_base)];
                w = (b < 0x40U || b >= 0xC0U) ? 1U : 0xFFFFFFFFUL;
                p++;
                acc4 += w;
                n--;
                if (n == 0U)
                    break;
                b = (unsigned char)~c->blk00_dict[(p - c->blk00_base)];
                w = (b < 0x40U || b >= 0xC0U) ? 1U : 0xFFFFFFFFUL;
                p++;
                acc2 += w;
                n--;
            } while (n != 0U);
        }
        alb = (unsigned char)(((int)acc4 > 0 || (int)acc2 > 0) ? 8 : 7);
    } else
        alb = 9;
    v14 = alb;
    t3 = v14;
    t2 = d4v_t43429C[(unsigned int)(t3) & 0xFFU];
    t0 = d4v_t4342EC[(unsigned int)(t3) & 0xFFU];
    v54 = t2;
    v30 = t0;
    alb = v14;
    t2 = d4v_t4342C4[(unsigned int)(t3) & 0xFFU];
    t3 <<= 8;
    v5c = t2;
    t3 += 0x30200U;
    clb = D4V_CTX_B_45C67D_8(&c->st, 0);
    v38 = t3;
    if (alb != clb) {
        D4V_TBL_45AF3C_32(&c->st, 0) = v5c;
        D4V_CTX_B_45C67B_8(&c->st, 0) = 0;
        D4V_CTX_B_45C679_8(&c->st, 0) = 0;
        D4V_TBL_45AF48_32(&c->st, 0) = 0;
        alb = v14;
        D4V_CTX_B_45C67D_8(&c->st, 0) = alb;
        uha04_core4_reset_predictor_tables(c);
    }
    t3 = v30;
    t1 = v5c;
    t5 = D4V_BLK_PTR_16_32(&c->st, 0);
    t4 = D4V_BLK_PTR_15_32(&c->st, 0);
    t3 <<= 9;
    t1 <<= 9;
    t4 += t1;
    {
        unsigned int n;
        unsigned int off;
        n = t3;
        off = t1;
        /* Same plane copy as uha04_core4_score_predictor_candidate: blk15+off to blk16. */
        if (off <= 0x61A00u && n <= 0x61A00u - off && n <= 0xC000u)
            memcpy(c->blk16, c->blk15 + off, n);
        else {
            unsigned int left;
            left = n;
            while (left) {
                *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)t5) =
                    *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)t4);
                t4++;
                t5++;
                left--;
            }
        }
    }
    {
        unsigned int k;
        unsigned int idx;
        unsigned int src;
        unsigned int a17;
        unsigned int a14;
        k = v30;
        while (k != 0U) {
            k--;
            idx = k << 1;
            src = (v5c + k) << 9;
            a17 = uha04_core4_load_block_or_arena_u16(c, c->blk17, c->blk17_base, 0x5FEu,
                (uint32_t)(D4V_BLK_PTR_17_32(&c->st, 0) + idx + (v5c << 1)));
            uha04_core4_store_block_or_arena_u16(c, c->blk19, c->blk19_base, 0xC0u,
                (uint32_t)(D4V_BLK_PTR_19_32(&c->st, 0) + idx), a17 & 0xFFFFU);
            a14 = uha04_core4_load_block_or_arena_u16(c, c->blk14, c->blk14_base, 0x61A00u,
                (uint32_t)(D4V_BLK_PTR_14_32(&c->st, 0) + src));
            uha04_core4_store_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u,
                (uint32_t)(D4V_BLK_PTR_18_32(&c->st, 0) + idx), (a17 + a14) & 0xFFFFU);
        }
    }
    v60 = v38 << 1;
    v40 = v64 + v24;
    do {
        unsigned int slot;
        unsigned int off;
        unsigned int freq;
        unsigned int pair18;
        unsigned int bump;
        unsigned int price;
        unsigned int quot;
        if (v24 >= 0x100U)
            bhb = (unsigned char)~c->blk00_dict[((uint32_t)(v40 - 0x100U) - c->blk00_base)];
        else {
            t0 = D4V_BLK_PTR_00_DICT_32(&c->st, 0) + v2c;
            bhb = c->blk00_dict[((uint32_t)t0 - c->blk00_base)];
        }
        ahb = D4V_CTX_B_45C679_8(&c->st, 0);
        blb = bhb;
        dlb = D4V_CTX_B_45C67B_8(&c->st, 0);
        blb = (unsigned char)(blb - ahb);
        if (dlb != 0)
            blb = (unsigned char)(0U - blb);
        if (blb >= 0x80U) {
            alb = (D4V_CTX_B_45C67B_8(&c->st, 0) == 0) ? 1 : 0;
            D4V_CTX_B_45C67B_8(&c->st, 0) = alb;
        }
        slot = D4V_TBL_45AF3C_32(&c->st, 0) - v5c;
        off = ((slot << 8) + blb) << 1;
        v48 = D4V_BLK_PTR_16_32(&c->st, 0) + off;
        freq = uha04_core4_load_block_or_arena_u16(c, c->blk16, c->blk16_base, 0xC000u, (uint32_t)v48);
        v58 = slot << 1;
        v28 = D4V_BLK_PTR_18_32(&c->st, 0) + v58;
        pair18 = uha04_core4_load_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u, (uint32_t)v28);
        bump = *(unsigned short *)(void *)(uha04_core4_resolve_fixed_offset(c, 244318UL + D4V_TBL_45AF3C_32(&c->st, 0) * 2U));
        if ((freq & 0xFFFFU) == 0U) {
            unsigned int f15;
            unsigned int tot;
            unsigned int old19;
            unsigned int p19;
            f15 = uha04_core4_load_block_or_arena_u16(c, c->blk15, c->blk15_base, 0x61A00u,
                (uint32_t)(D4V_BLK_PTR_15_32(&c->st, 0) + ((blb + v38) << 1)));
            tot = uha04_core4_load_block_or_arena_u16(c, c->blk14, c->blk14_base, 0x61A00u,
                (uint32_t)(D4V_BLK_PTR_14_32(&c->st, 0) + v60));
            quot = ((f15 & 0xFFFFU) << 14) / (tot & 0xFFFFU);
            price = *(unsigned short *)(void *)(uha04_core4_resolve_fixed_offset(c, 96616UL + quot * 2U));
            t6 += price & 0xFFFFU;
            p19 = D4V_BLK_PTR_19_32(&c->st, 0) + v58;
            old19 = uha04_core4_load_block_or_arena_u16(c, c->blk19, c->blk19_base, 0xC0u, (uint32_t)p19);
            uha04_core4_store_block_or_arena_u16(c, c->blk19, c->blk19_base, 0xC0u, (uint32_t)p19,
                (old19 + (bump & 0xFFFFU)) & 0xFFFFU);
            uha04_core4_store_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u, (uint32_t)v28,
                (uha04_core4_load_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u, (uint32_t)v28) + (bump & 0xFFFFU)) & 0xFFFFU);
            freq = old19;
        }
        quot = ((freq & 0xFFFFU) << 14) / (pair18 & 0xFFFFU);
        price = *(unsigned short *)(void *)(uha04_core4_resolve_fixed_offset(c, 96616UL + quot * 2U));
        t6 += price & 0xFFFFU;
        if (t6 > v3c)
            break;
        uha04_core4_store_block_or_arena_u16(c, c->blk16, c->blk16_base, 0xC000u, (uint32_t)v48,
            (uha04_core4_load_block_or_arena_u16(c, c->blk16, c->blk16_base, 0xC000u, (uint32_t)v48) + (bump & 0xFFFFU)) & 0xFFFFU);
        t5 = uha04_core4_load_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u,
            (uint32_t)(D4V_BLK_PTR_18_32(&c->st, 0) + (slot << 1)));
        t5 = (t5 + bump) & 0xFFFFU;
        uha04_core4_store_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u,
            (uint32_t)(D4V_BLK_PTR_18_32(&c->st, 0) + (slot << 1)), t5);
        if (t5 >= 0x4000U)
            uha04_core4_rescale_predictor_pair(c, slot);
        uha04_core4_update_predictor(c, bhb, blb);
        t2 = D4V_TBL_45AF38_32(&c->st, 0) + 1U;
        v2c++;
        v40++;
        D4V_TBL_45AF38_32(&c->st, 0) = t2;
        D4V_TBL_45AF48_32(&c->st, 0) = t2 % v54;
        uha04_core4_select_predictor(c);
        v24++;
    } while (v24 < v34);
    D4V_TBL_45AF38_32(&c->st, 0) = v44;
    D4V_TBL_45AF48_32(&c->st, 0) = v68;
    D4V_TBL_45AF3C_32(&c->st, 0) = v4c;
    D4V_CTX_B_45C67B_8(&c->st, 0) = v10;
    D4V_CTX_B_45C67D_8(&c->st, 0) = v1c;
    D4V_CTX_B_45C67E_8(&c->st, 0) = 0;
    D4V_CTX_B_45C679_8(&c->st, 0) = v18;
    if (t6 >= v3c)
        return 0;
    return v14;
    /* sub_41E0A0 endp */
}
