/* Core-4 PPM group setup and dictionary match search. */
#include "simd_kernels.h"
#define UHA04_CORE4_AUDIT_FAMILY ppm
#include "uha04_dec4_int.h"

#ifdef D4V_AUDIT
/* One audit store for this original source family, shared by its modules. */
unsigned char d4v_aud_pristine[73728];
unsigned char d4v_aud_wrote[192712];
uint32_t d4v_aud_model_max;
#endif


int uha04_core4_reset_ppm_and_select_group(dec4v_ctx *c)
{
    uint32_t t0 = 0, t1 = 0, t2 = 0, t3 = 0, t4 = 0, t5 = 0;
    unsigned char s[11] = {0};
    unsigned int i = 0;

    /* prologue 0x00416220 push t1; 0x00416221 push t2;
     * 0x00416222 push t3; 0x00416223 push t4; 0x00416224 push t5;
     * 0x00416225 push t6; 0x00416226 sub esp,1Ch.
     * Callee-saved regs become C locals; the esp frame is s/w28..w1c. */

    t1 = 8;
    t3 = 1;
    t0 = D4V_CTX_B_45A278;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x20UL;
    t3 = 1;
    t0 = D4V_TBL_45A258;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x400UL;
    t3 = 1;
    t0 = D4V_TBL_45AA80;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x800UL;
    t3 = 1;
    t0 = D4V_TBL_45A280;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x80UL;
    t3 = 1;
    t0 = D4V_TBL_45AE80;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x40000UL;
    t0 = (uint32_t)D4V_BLK_PTR_06_32(&c->st, 0);
    t3 = 0;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x80000UL;
    t0 = (uint32_t)D4V_BLK_PTR_07_32(&c->st, 0);
    t3 = 0;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x80000UL;
    t0 = (uint32_t)D4V_BLK_PTR_08_32(&c->st, 0);
    t3 = 0;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x40000UL;
    t0 = (uint32_t)D4V_BLK_PTR_09_32(&c->st, 0);
    t3 = 0;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x40000UL;
    t0 = (uint32_t)D4V_BLK_PTR_10_32(&c->st, 0);
    t3 = 0;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x40000UL;
    t0 = (uint32_t)D4V_BLK_PTR_11_32(&c->st, 0);
    t3 = 0;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x1C0000UL;
    t0 = (uint32_t)D4V_BLK_PTR_12_32(&c->st, 0);
    t3 = 0;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x40000UL;
    t0 = (uint32_t)D4V_BLK_PTR_13_32(&c->st, 0);
    t3 = 0;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x40600UL;
    t0 = (uint32_t)D4V_BLK_PTR_14_32(&c->st, 0);
    t3 = 0;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    t1 = 0x40600UL;
    t0 = (uint32_t)D4V_BLK_PTR_15_32(&c->st, 0);
    t3 = 0;
    uha04_core4_fill_arena_bytes(c, (unsigned int)t1, (unsigned int)t0,
        (unsigned int)(t3 & 0xFFUL));
    {
        unsigned int base;
        unsigned int row;
        unsigned int k;
        unsigned int j;
        unsigned int addr;
        for (base = 0; base < 0x800U; base += 0x100U) {
            for (i = 0; i < 11; i++)
                s[i] = d4v_t4150d0[i];
            row = base;
            for (k = 0; k < 11U; k++) {
                for (j = 0; j < 8U; j++) {
                    if (j < k) {
                        addr = (D4V_TBL_45A280 + row + j * 2U) & U32MASK;
                        c->st.g.bytes[addr - D4V_GLOBALS_BASE] =
                            (unsigned char)((c->st.g.bytes[addr - D4V_GLOBALS_BASE]
                                + s[k - j]) & 0xFFU);
                    } else if (j > k) {
                        unsigned int curv;
                        unsigned int half;
                        half = (unsigned int)s[j - k];
                        half = uha04_core4_arithmetic_shift_right((half - uha04_core4_arithmetic_shift_right(half, 31)) & U32MASK, 1);
                        curv = (unsigned int)(*(unsigned char *)(void *)(uha04_core4_resolve_fixed_offset(c, 238209UL + row + j * 2U)));
                        (*(unsigned char *)(void *)(uha04_core4_resolve_fixed_offset(c, 238209UL + row + j * 2U))) =
                            (unsigned char)((curv + half + 1U) & 0xFFU);
                    }
                }
                row += 0x10U;
            }
        }
    }
    t0 = 0;
    t3 = 8;
    while (t0 != 0x200UL) {
        t1 = (uint32_t)D4V_TBL_45AA82_8(&c->st, t0);
        t0 = (t0 + 8) & U32MASK;
        ADD8_LO(t1, 2UL);
        t2 = (uint32_t)D4V_TBL_45AA7E_8(&c->st, t0);
        D4V_TBL_45AA7A_8(&c->st, t0) = (unsigned char)(t1 & 0xFFUL);
        ADD8_LO(t2, t3 & 0xFFUL);
        t1 = (uint32_t)D4V_TBL_45AA7C_8(&c->st, t0) << 8;
        D4V_TBL_45AA7E_8(&c->st, t0) = (unsigned char)(t2 & 0xFFUL);
        ADD8_HI(t1, 5UL);
        t2 = (uint32_t)D4V_TBL_45AC78_8(&c->st, t0) << 8;
        D4V_TBL_45AA7C_8(&c->st, t0) = (unsigned char)((t1 >> 8) & 0xFFUL);
        ADD8_HI(t2, 0xDUL);
        t1 = (uint32_t)D4V_TBL_45AC7A_8(&c->st, t0);
        D4V_TBL_45AC78_8(&c->st, t0) = (unsigned char)((t2 >> 8) & 0xFFUL);
        ADD8_LO(t1, 0x17UL);
        t2 = (uint32_t)D4V_TBL_45AC7E_8(&c->st, t0);
        D4V_TBL_45AC7A_8(&c->st, t0) = (unsigned char)(t1 & 0xFFUL);
        ADD8_LO(t2, 0x3FUL);
        t1 = (uint32_t)D4V_TBL_45AC7C_8(&c->st, t0) << 8;
        D4V_TBL_45AC7E_8(&c->st, t0) = (unsigned char)(t2 & 0xFFUL);
        ADD8_HI(t1, 0x27UL);
        D4V_TBL_45AC7C_8(&c->st, t0) = (unsigned char)((t1 >> 8) & 0xFFUL);
    }
    t2 = (uint32_t)D4V_CTX_B_45A25D_8(&c->st, 0) << 8;
    t0 = (uint32_t)D4V_CTX_B_45A25F_8(&c->st, 0);
    t3 = (uint32_t)D4V_CTX_B_45A268_8(&c->st, 0);
    t1 = (uint32_t)D4V_CTX_B_45A272_8(&c->st, 0);
    ADD8_HI(t2, 2UL);
    ADD8_LO(t0, 4UL);
    ADD8_LO(t3, 2UL);
    ADD8_LO(t1, 2UL);
    D4V_CTX_B_45A25D_8(&c->st, 0) = (unsigned char)((t2 >> 8) & 0xFFUL);
    D4V_CTX_B_45A25F_8(&c->st, 0) = (unsigned char)(t0 & 0xFFUL);
    D4V_CTX_B_45A268_8(&c->st, 0) = (unsigned char)(t3 & 0xFFUL);
    D4V_CTX_B_45A272_8(&c->st, 0) = (unsigned char)(t1 & 0xFFUL);
    t0 = (uint32_t)D4V_CTX_B_45A267_8(&c->st, 0) << 8;
    t3 = (uint32_t)D4V_CTX_B_45A270_8(&c->st, 0) << 8;
    t1 = (uint32_t)D4V_CTX_B_45A27A_8(&c->st, 0) << 8;
    t2 = (uint32_t)D4V_CTX_B_45A27C_8(&c->st, 0);
    ADD8_HI(t0, 2UL);
    ADD8_HI(t3, 4UL);
    ADD8_HI(t1, 2UL);
    ADD8_LO(t2, 5UL);
    D4V_CTX_B_45A267_8(&c->st, 0) = (unsigned char)((t0 >> 8) & 0xFFUL);
    D4V_CTX_B_45A270_8(&c->st, 0) = (unsigned char)((t3 >> 8) & 0xFFUL);
    D4V_CTX_B_45A27C_8(&c->st, 0) = (unsigned char)(t2 & 0xFFUL);
    t2 = (uint32_t)D4V_CTX_B_45A27E_8(&c->st, 0) << 8;
    D4V_CTX_B_45A27A_8(&c->st, 0) = (unsigned char)((t1 >> 8) & 0xFFUL);
    ADD8_HI(t2, 8UL);
    D4V_CTX_B_45A27E_8(&c->st, 0) = (unsigned char)((t2 >> 8) & 0xFFUL);
    {
        unsigned int dest;
        dest = 0x5FE00UL;
        while (dest != 0x61A00UL) {
            unsigned int at;
            at = (D4V_BLK_PTR_14_32(&c->st, 0) + dest) & U32MASK;
            dest = (dest + 0x200UL) & U32MASK;
            memcpy(c->blk14 + (at - c->blk14_base), d4v_t436ED8, 0x200);
        }
    }
    t0 = 0;
    t1 = 0x200UL;
    while (t0 != 0x1C00UL) {
        t1 = (t1 & 0xFFFF0000UL) | uha04_core4_load_block_or_arena_u16(c, c->blk14, c->blk14_base, 0x61A00u,
            (uint32_t)((D4V_BLK_PTR_14_32(&c->st, 0) + t0 + 0x5FE00UL) & U32MASK));
        t0 = (t0 + 2) & U32MASK;
        t1 = (t1 << 3) & U32MASK;
        uha04_core4_store_block_or_arena_u16(c, c->blk14, c->blk14_base, 0x61A00u,
            (uint32_t)((D4V_BLK_PTR_14_32(&c->st, 0) + t0 + 0x5FDFEUL) & U32MASK),
            (unsigned short)(t1 & 0xFFFFUL));
    }
    uha04_core4_fill_u16(c, 0xE00UL,
        (D4V_BLK_PTR_15_32(&c->st, 0) + 0x5FE00UL) & U32MASK, 8U);
    uha04_core4_fill_u16(c, 0x203UL, D4V_BLK_PTR_17_32(&c->st, 0), 1U);
    memcpy(c->st.g.bytes + (D4V_TBL_459BA8 - D4V_GLOBALS_BASE), d4v_t433BE8, 0x290);
    for (t3 = 0x203UL; t3 < 0x2FFUL; t3++)
        uha04_core4_rescale_ppm_plane(c, t3);
    uha04_core4_rescale_ppm_short_entries(c);
    D4V_TBL_45AFCC_32(&c->st, 0) = 0;
    D4V_TBL_45AFC0_32(&c->st, 0) = 0;
    D4V_TBL_45AFA0_32(&c->st, 0) = D4V_TBL_45B5F4;
    D4V_TBL_45AFD4_32(&c->st, 0) = 0x1FFUL;
    uha04_core4_fill_arena_bytes(c, 0x424UL, D4V_TBL_45B5F4, 0);
    D4V_TBL_45AF78_32(&c->st, 0) = D4V_TBL_45AFD8;
    uha04_core4_fill_arena_bytes(c, 0x61CUL, D4V_TBL_45AFD8, 0);
    uha04_core4_fill_arena_bytes(c, 0x400UL, D4V_TBL_4593A0, 0);
    uha04_core4_fill_arena_bytes(c, 0x400UL, D4V_TBL_458798, 0);
    D4V_TBL_45AF90_32(&c->st, 0) = 0;
    D4V_TBL_45AF98_32(&c->st, 0) = 1;
    D4V_TBL_45AF7C_32(&c->st, 0) = 1;
    D4V_TBL_45AF94_32(&c->st, 0) = 0;
    for (t0 = 4; t0 <= 0x400UL; t0 += 4)
        D4V_TBL_458F94_32(&c->st, t0) = 0x9240UL;
    D4V_TBL_45AF80_32(&c->st, 0) = 0xFFUL;
    D4V_TBL_45AF64_32(&c->st, 0) = 0x91ADC0UL;
    D4V_TBL_459398_32(&c->st, 0) = 0;
    D4V_TBL_45939C_32(&c->st, 0) = 0;
    D4V_TBL_459BA0_32(&c->st, 0) = 0;
    D4V_TBL_459BA4_32(&c->st, 0) = 0;
    D4V_TBL_45AF60_32(&c->st, 0) = 0;
    D4V_TBL_45AF84_32(&c->st, 0) = 0;
    if (D4V_FILETAB_PTR_32(&c->st, 0) == 0) {
        D4V_TBL_45AFB4_32(&c->st, 0) = D4V_IO_OUT_LEN_32(&c->st, 0);
    } else {
        unsigned int extra;
        unsigned int sum;
        unsigned int limit;
        unsigned int trigger;
        unsigned char *ft;
        extra = uha04_core4_arithmetic_shift_right(0x40000UL,
            ((unsigned int)D4V_CTX_B_45C67F_8(&c->st, 0) * 2U) & 0xFFU);
        sum = (D4V_TBL_45AFB4_32(&c->st, 0) + extra) & U32MASK;
        limit = D4V_IO_OUT_LEN_32(&c->st, 0);
        if (sum > limit)
            sum = limit;
        D4V_TBL_45AFB4_32(&c->st, 0) = sum;
        trigger = D4V_LZP_TRIGGER_32(&c->st, 0);
        limit = D4V_TBL_45BA44_32(&c->st, 0);
        t0 = (D4V_TBL_45BA2C_32(&c->st, 0) << 2) & U32MASK;
        while (1) {
            unsigned int word;
            ft = uha04_core4_resolve_model_address(c, D4V_FILETAB_PTR_32(&c->st, 0));
            word = ft ? uha04_core4_load_pointer_u32(ft + t0)
                : uha04_core4_load_u32(c, (D4V_FILETAB_PTR_32(&c->st, 0) + t0) & U32MASK);
            if (sum <= word)
                break;
            t0 = (t0 + 4) & U32MASK;
            D4V_TBL_45BA2C_32(&c->st, 0) =
                (D4V_TBL_45BA2C_32(&c->st, 0) + 1) & U32MASK;
            word = ft ? uha04_core4_load_pointer_u32(ft + t0)
                : uha04_core4_load_u32(c, (D4V_FILETAB_PTR_32(&c->st, 0) + t0) & U32MASK);
            if (!(word < trigger && word < limit))
                break;
        }
        t3 = D4V_TBL_45BA2C_32(&c->st, 0);
        ft = uha04_core4_resolve_model_address(c, D4V_FILETAB_PTR_32(&c->st, 0));
        D4V_TBL_45AFB4_32(&c->st, 0) = ft ? uha04_core4_load_pointer_u32(ft + t3 * 4)
            : uha04_core4_load_u32(c, (D4V_FILETAB_PTR_32(&c->st, 0) + t3 * 4) & U32MASK);
    }
    if (D4V_TBL_45BA2C_32(&c->st, 0) != 0) {
        unsigned int slot;
        unsigned char *ft;
        int fill_both;
        slot = D4V_TBL_45BA2C_32(&c->st, 0);
        ft = uha04_core4_resolve_model_address(c, D4V_FILETAB_PTR_32(&c->st, 0));
        t2 = ft ? uha04_core4_load_pointer_u32(ft + ((slot << 2) - 4))
            : uha04_core4_load_u32(c, (D4V_FILETAB_PTR_32(&c->st, 0) + (slot << 2) - 4) & U32MASK);
        t4 = (D4V_TBL_45AFB4_32(&c->st, 0) - t2) & U32MASK;
        if (slot > 1U) {
            unsigned int prev;
            prev = ft ? uha04_core4_load_pointer_u32(ft + ((slot << 2) - 8))
                : uha04_core4_load_u32(c, (D4V_FILETAB_PTR_32(&c->st, 0) + (slot << 2) - 8) & U32MASK);
            t2 = (t2 - prev) & U32MASK;
        }
        if (D4V_CTX_B_45C675_8(&c->st, 0) != 1)
            t5 = D4V_IO_OUT_TOTAL_32(&c->st, 0);
        else
            t5 = D4V_TBL_45BA28_32(&c->st, 0);
        if ((t2 == 0x75A45UL && t4 == 0x68302UL)
            || (t2 == 0x8F4D0UL && t4 == 0x2D9A22UL))
            uha04_core4_fill_arena_bytes(c, 0x100000UL, D4V_BLK_PTR_01_32(&c->st, 0), 0);
        if ((t2 == 0x17E5F8UL && t4 == 0x2CC640UL)
            || (t2 == 0x2CC640UL && t4 == 0x6AF80UL)) {
            uha04_core4_rescale_ppm_long_entries(c);
            uha04_core4_rescale_ppm_short_entries(c);
        }
        fill_both = 0;
        if ((t2 == 0x388DC2UL && t4 == 0x16DD2EUL)
            || (t2 == 0x7D4C0UL && t4 == 0x3C41EUL))
            fill_both = 1;
        else if (t2 != 0xFB670UL && t4 == 0xFB670UL
            && t5 >= D4V_TBL_45BA44_32(&c->st, 0))
            fill_both = 1;
        if (fill_both) {
            uha04_core4_fill_arena_bytes(c, 0x100000UL, D4V_BLK_PTR_01_32(&c->st, 0), 0);
            uha04_core4_fill_arena_bytes(c, 0x140000UL, D4V_BLK_PTR_02_32(&c->st, 0), 0);
            if (t5 >= D4V_TBL_45BA44_32(&c->st, 0))
                D4V_CTX_B_45C681_8(&c->st, 0) = 0x0A;
        }
    }
    if (D4V_CTX_B_45C675_8(&c->st, 0) == 1)
        return (int)uha04_core4_decode_ppm_window(c, 0xFFU);
    D4V_RSLOT_LO_32(&c->st, 0) = 0x0AU;
    t2 = 0x0AU;
    t0 = D4V_RC_RANGE_32(&c->st, 0) / t2;
    D4V_RC_RANGE_32(&c->st, 0) = t0;
    t1 = D4V_RC_CODE_32(&c->st, 0) / t0;
    D4V_RSLOT_MID_32(&c->st, 0) = t1 & 0xFFU;
    D4V_RSLOT_HI_32(&c->st, 0) = ((t1 & 0xFFU) + 1U) & U32MASK;
    t3 = uha04_core4_load_range_slot(c, 8u);
    t0 = uha04_core4_load_range_slot(c, 4u);
    t2 = D4V_RC_RANGE_32(&c->st, 0);
    t3 = (t3 - t0) & U32MASK;
    t0 = (t0 * t2) & U32MASK;
    t3 = (t3 * t2) & U32MASK;
    t2 = (D4V_RC_CODE_32(&c->st, 0) - t0) & U32MASK;
    uha04_core4_range_renormalize_with_byte(c, &t2, &t3, &t0);
    D4V_RC_CODE_32(&c->st, 0) = t2;
    D4V_RC_RANGE_32(&c->st, 0) = t3;
    if ((t1 & 0xFFU) != (unsigned int)D4V_CTX_B_45C67D_8(&c->st, 0)) {
        unsigned int cls;
        cls = t1 & 0xFFU;
        D4V_CTX_B_45C67D_8(&c->st, 0) = (unsigned char)cls;
        D4V_TBL_45AF3C_32(&c->st, 0) = d4v_t4342C4[cls];
        D4V_TBL_45AF40_32(&c->st, 0) = d4v_t43429C[cls];
        D4V_CTX_B_45C67A_8(&c->st, 0) = d4v_t434314[cls];
        t0 = (cls == 5U || cls == 6U) ? 1U : 0U;
        D4V_CTX_B_45C688_8(&c->st, 0) = (unsigned char)t0;
        D4V_CTX_B_45C67B_8(&c->st, 0) = 0;
        D4V_CTX_B_45C679_8(&c->st, 0) = 0;
        D4V_TBL_45AF48_32(&c->st, 0) = 0;
        if (cls > 4U) {
            uha04_core4_reset_predictor_tables(c);
            return (int)t0;
        }
    }
    return (int)(t0 & U32MASK);
}

/* ------------------------------------------------------------------ */
/* Role hypothesis: per-symbol PPM match decoder. Hashes the */
/* 45BA18/45BA1C/45BA20 shift registers into the [0x433B4C]/[0x433B50] */
/* chains, walks the two-entry chain at t3 (top = [var_34]) comparing */
/* the last 0x40 dict bytes (64-byte memcmp, 8-wide then byte tail) to */
/* find the longest match (var_20, entry t5), then length/flag */
/* classification (var_24/var_1C via 45BA38/45BA48/45C691/418590/ */
/* 416C80/419CA0/416B50 helpers) and either returns 0 (no PPM token */
/* caller falls through to sub_418830) or emits bl bytes through */
/* sub_4183D0/sub_4177A0 into the dict and returns 1. Called by */
/* sub_417DA0 per symbol; its al is tested (test al,al). */
/* Entry-live regs: none (t0/t1/t2/t3/t4/t5/t6 all derived */
/* from globals; no stack args). Returns unsigned int = al (0/1). */
/* Frame: 0x24 bytes + 6 pushed regs. Locals: v3c @ sp+0, v38 @ sp+4 */
/* v34 @ sp+8, v30 @ sp+0xC, v2c @ sp+0x10 (dword + byte lanes) */
/* v28 @ sp+0x14, v24 @ sp+0x18, v20 @ sp+0x1C, v1c @ sp+0x20 (bytes). */
/* Globals touched: 45BA18,45BA1C,45BA20,433B4C,433B50,45BA34,45BA3C */
/* 45BA30,433B40,433B54,45BA38,45BA48,45BA40,45C691,45AFB4,45AFA8 */
/* 45AFD0,45BA24,45C67F,45C68A,45C65E,45C68E,T43408C,T43407C,45AFA4 */
/* 45C689 (via helpers), helpers sub_418590/416C80/419CA0/416B50/ */
/* 4183D0/4177A0. */
/* ------------------------------------------------------------------ */
unsigned int uha04_core4_decode_ppm_match(dec4v_ctx *c)
{
    uint32_t t0 = 0, t1 = 0, t2 = 0, t3 = 0, t4 = 0, t5 = 0;
    uint32_t v3c = 0, v38 = 0, v34 = 0, v30 = 0, v2c = 0;
    uint32_t v28 = 0, v24 = 0, v20 = 0, v1c = 0; /* byte lanes, kept 0..255 */
    uint32_t dd_ = 0;

    /* prologue 0x00417E10 push t1; 0x00417E11 push t2;
     * 0x00417E12 push t3; 0x00417E13 push t4; 0x00417E14 push t5;
     * 0x00417E15 push t6; 0x00417E16 sub esp,24h.
     * Callee-saved regs become C locals; the esp frame is v3c..v1c. */

    t0 = (uint32_t)D4V_SHIFT_R0_32(&c->st, 0);
    t3 = (uint32_t)D4V_SHIFT_R0_32(&c->st, 0);
    t0 >>= 0xD;
    t0 ^= t3;
    t2 = (uint32_t)D4V_SHIFT_R0_32(&c->st, 0);
    t0 &= 0x3FFFFUL;
    t3 = (uint32_t)D4V_BLK_PTR_03_32(&c->st, 0);
    v30 = t0;
    t0 = (t0 << 3) & U32MASK;
    t1 = (uint32_t)D4V_SHIFT_R1_32(&c->st, 0);
    t3 = (t3 + t0) & U32MASK;
    t0 = (uint32_t)D4V_SHIFT_R1_32(&c->st, 0);
    v34 = t3;
    t3 = (uint32_t)D4V_SHIFT_R0_32(&c->st, 0);
    t0 >>= 0xF;
    t3 >>= 0xF;
    t0 ^= t1;
    t3 ^= t2;
    t0 = (t0 << 6) & U32MASK;
    t3 = (t3 << 4) & U32MASK;
    t3 ^= t0;
    t0 = (uint32_t)D4V_SHIFT_R2_32(&c->st, 0);
    t4 = (uint32_t)D4V_SHIFT_R2_32(&c->st, 0);
    t0 >>= 0xF;
    t0 ^= t4;
    t0 ^= t3;
    t0 &= 0x3FFFFUL;
    t3 = (t0 * 8) & U32MASK;
    t1 &= 0xFFFF00FFUL;
    t0 = (uint32_t)D4V_BLK_PTR_04_32(&c->st, 0);
    t3 = (t3 + 4) & U32MASK;
    t2 = (t2 & 0xFFFFFF00UL) | 2UL;
    t3 = (t3 + t0) & U32MASK;
    t0 &= 0xFFFF00FFUL;
    v20 = (t1 >> 8) & 0xFFUL; /* =0 */
    v24 = (t0 >> 8) & 0xFFUL; /* =0 */
    v1c = (t0 >> 8) & 0xFFUL; /* =0 */
    t0 = (uint32_t)D4V_DICT_CURSOR_32(&c->st, 0);
    v28 = t2 & 0xFFUL; /* =2 */
    v38 = t0;
    ;
    if (t0 < 0x40UL)
        v38 = (v38 + (uint32_t)D4V_DICT_SIZE_32(&c->st, 0)) & U32MASK;
    v3c = (v38 - 1) & U32MASK;
    while (v28 != 0) {
        unsigned int pos;
        unsigned int dist;
        unsigned int ptr;
        unsigned int rem;
        unsigned int src;
        unsigned int dst;
        unsigned int k;
        int stopped;
        v28 = (v28 - 1U) & 0xFFU;
        pos = *(unsigned int *)(void *)(c->blk04 + ((uint32_t)t3 - c->blk04_base));
        if (pos != 0xFFFFFFFFUL) {
            dist = (pos - (uint32_t)D4V_DICT_CURSOR_32(&c->st, 0)) & U32MASK;
            dist &= (uint32_t)D4V_DICT_MASK_32(&c->st, 0);
            if (dist >= 0x140UL) {
                if (pos < 0x40UL)
                    pos = (pos + (uint32_t)D4V_DICT_SIZE_32(&c->st, 0)) & U32MASK;
                ptr = (uint32_t)D4V_BLK_PTR_00_DICT_32(&c->st, 0);
                if (c->blk00_dict[((ptr + v38 - 0xCUL) & U32MASK) - c->blk00_base]
                    == c->blk00_dict[((ptr + pos - 0xCUL) & U32MASK) - c->blk00_base]) {
                    rem = 0x40U;
                    src = (ptr + v3c) & U32MASK;
                    dst = (ptr + ((pos - 1U) & U32MASK)) & U32MASK;
                    stopped = 0;
                    while (rem >= 8U) {
                        for (k = 0; k < 8U; k++) {
                            if (c->blk00_dict[((src - k) & U32MASK) - c->blk00_base]
                                != c->blk00_dict[((dst - k) & U32MASK) - c->blk00_base]) {
                                rem -= k;
                                stopped = 1;
                                break;
                            }
                        }
                        if (stopped)
                            break;
                        src = (src - 8U) & U32MASK;
                        dst = (dst - 8U) & U32MASK;
                        rem -= 8U;
                    }
                    while (rem != 0U && stopped == 0) {
                        if (c->blk00_dict[src - c->blk00_base]
                            != c->blk00_dict[dst - c->blk00_base])
                            break;
                        src = (src - 1U) & U32MASK;
                        dst = (dst - 1U) & U32MASK;
                        rem--;
                    }
                    k = (0x40U - rem) & 0xFFU;
                    if (k >= (v20 & 0xFFU)) {
                        v20 = k;
                        t5 = *(unsigned int *)(void *)(c->blk04 + ((uint32_t)t3 - c->blk04_base));
                    }
                }
            }
        }
        if (v28 == 0)
            break;
        t3 = (t3 - 4U) & U32MASK;
        pos = *(unsigned int *)(void *)(c->blk04 + ((uint32_t)t3 - c->blk04_base));
        *(unsigned int *)(void *)(c->blk04 + (((t3 + 4U) & U32MASK) - c->blk04_base)) = pos;
    }
    *(unsigned int *)(void *)(c->blk04 + ((uint32_t)t3 - c->blk04_base)) =
        (unsigned int)D4V_DICT_CURSOR_32(&c->st, 0);
    if ((v20 & 0xFFU) >= 0x0CU)
        v24 = 0x15UL;
    if (D4V_TBL_45BA38_32(&c->st, 0) != 0) {
        t0 = (uint32_t)D4V_DICT_CURSOR_32(&c->st, 0);
        t3 = (uint32_t)D4V_TBL_45BA48_32(&c->st, 0);
        t5 = (uint32_t)D4V_DICT_MASK_32(&c->st, 0);
        t0 = (t0 - t3) & U32MASK;
        t2 = (uint32_t)D4V_TBL_45BA38_32(&c->st, 0);
        t5 &= t0;
        t0 = (uint32_t)(t2 > 2UL ? 1 : 0);
        ADD8_LO(t0, 0x50UL);
        v1c = 1;
        v24 = t0 & 0xFFUL;
    }
    if (v24 == 0) {
        unsigned int mask;
        unsigned int rel;
        unsigned int cur;
        mask = (uint32_t)D4V_DICT_MASK_32(&c->st, 0);
        cur = (uint32_t)D4V_DICT_CURSOR_32(&c->st, 0);
        t5 = (cur - (uint32_t)D4V_TBL_45BA48_32(&c->st, 0)) & mask;
        rel = (t5 - cur) & mask;
        if (rel >= 0x104UL) {
            unsigned int at;
            unsigned int b0, b1, b2, b3;
            unsigned int r0;
            at = ((t5 - 4U) & U32MASK) & mask;
            at = (at + (uint32_t)D4V_BLK_PTR_00_DICT_32(&c->st, 0)) & U32MASK;
            b0 = c->blk00_dict[at - c->blk00_base];
            b1 = c->blk00_dict[((at + 1U) & U32MASK) - c->blk00_base];
            b2 = c->blk00_dict[((at + 2U) & U32MASK) - c->blk00_base];
            b3 = c->blk00_dict[((at + 3U) & U32MASK) - c->blk00_base];
            v2c = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
            r0 = (uint32_t)D4V_SHIFT_R0_32(&c->st, 0);
            if ((v2c & 0xFFFFUL) == (r0 & 0xFFFFUL)
                || (v2c & 0xFFFF00FFUL) == (r0 & 0xFFFF00FFUL)
                || (v2c & 0xFFFFFF00UL) == (r0 & 0xFFFFFF00UL)) {
                v24 = 0x0BUL;
                v1c = 1;
            }
        }
        if (v24 == 0) {
            unsigned int head;
            head = *(unsigned int *)(void *)(c->blk03 + (((v34 + 4U) & U32MASK) - c->blk03_base));
            if (head == (uint32_t)D4V_SHIFT_R0_32(&c->st, 0)) {
                t5 = *(unsigned int *)(void *)(c->blk03 + ((uint32_t)v34 - c->blk03_base));
                v24 = (t5 != 0xFFFFFFFFUL) ? 1U : 0U;
            } else if (t5 != 0xFFFFFFFFUL)
                v24 = 0x1FUL;
        }
    }
    *(unsigned int *)(void *)(c->blk03 + ((uint32_t)v34 - c->blk03_base)) =
        (unsigned int)D4V_DICT_CURSOR_32(&c->st, 0);
    *(unsigned int *)(void *)(c->blk03 + (((v34 + 4U) & U32MASK) - c->blk03_base)) =
        (unsigned int)D4V_SHIFT_R0_32(&c->st, 0);
    if (v24 == 0) {
        D4V_TBL_45BA38_32(&c->st, 0) = 0;
        return 0;
    }
    {
        unsigned int dist;
        dist = (t5 - (uint32_t)D4V_DICT_CURSOR_32(&c->st, 0)) & U32MASK;
        dist &= (uint32_t)D4V_DICT_MASK_32(&c->st, 0);
        if (dist < 0x100UL) {
            D4V_TBL_45BA38_32(&c->st, 0) = 0;
            return 0;
        }
    }
    if (D4V_TBL_45BA38_32(&c->st, 0) == 0) {
        unsigned int add;
        t0 = ((uint32_t)D4V_BLK_PTR_05_32(&c->st, 0) + v30) & U32MASK;
        if (c->blk05[t0 - c->blk05_base] == 0)
            add = 0x27UL;
        else
            add = 0xFFFFFFFFUL;
        v24 = (v24 + (uint32_t)D4V_CTX_B_45C691_8(&c->st, 0) + add) & 0xFFUL;
    }
    if (D4V_TBL_45BA40_32(&c->st, 0) != 0) {
        unsigned int ptr;
        unsigned int here;
        unsigned int there;
        ptr = (uint32_t)D4V_BLK_PTR_00_DICT_32(&c->st, 0);
        there = (uint32_t)D4V_TBL_45BA40_32(&c->st, 0);
        here = c->blk00_dict[((t5 + ptr) & U32MASK) - c->blk00_base];
        if (c->blk00_dict[there - c->blk00_base] == here) {
            uha04_core4_update_ppm_length(c, (unsigned int)(v24 & 0xFFUL), 2U);
            t0 = ((uint32_t)D4V_BLK_PTR_05_32(&c->st, 0) + v30) & U32MASK;
            c->blk05[t0 - c->blk05_base] = 0;
            D4V_TBL_45BA38_32(&c->st, 0) = 0;
            return 0;
        }
    }
    t0 = uha04_core4_decode_ppm_length(c, (unsigned int)(v24 & 0xFFUL));
    if ((t0 & 0xFFUL) != 1U) {
        t0 = ((uint32_t)D4V_BLK_PTR_05_32(&c->st, 0) + v30) & U32MASK;
        c->blk05[t0 - c->blk05_base] = 0;
        D4V_TBL_45BA38_32(&c->st, 0) = 0;
        return 0;
    }
    D4V_CTX_B_45C68A_8(&c->st, 0) = (unsigned char)(v1c == 0 ? 1 : 0);
    dd_ = ((uint32_t)D4V_TBL_45AFA8_32(&c->st, 0) << 2) & U32MASK;
    if (D4V_CTX_B_45C68A_8(&c->st, 0) == 0) {
        t0 = (uint32_t)(dd_ / (uint32_t)D4V_TBL_45AFD0_32(&c->st, 0));
        t0 = (uint32_t)d4v_t43404C[0x30UL + t0];
    } else {
        unsigned int period;
        period = (uint32_t)D4V_TBL_45AFD0_32(&c->st, 0);
        t0 = (uint32_t)(dd_ / period);
        t0 = (uint32_t)d4v_t43404C[0x40UL + t0];
        SUB8_LO(t0, (uint32_t)D4V_CTX_B_45C67F_8(&c->st, 0));
        if ((uint32_t)D4V_TBL_45BA24_32(&c->st, 0) > period)
            t0 = (t0 & 0xFFFFFF00UL) | 0x1DUL;
        else if (D4V_CTX_B_45C68E_8(&c->st, 0) != 0)
            ADD8_LO(t0, t0 & 0xFFUL);
        D4V_CTX_B_45C65E_8(&c->st, 0) = 3;
    }
    while ((t0 & 0xFFUL) > 7UL) {
        unsigned int idx;
        unsigned int val;
        idx = D4V_CTX_B_45C68A_8(&c->st, 0);
        val = ((t0 & 0xFFUL) - 1U) & 0xFFU;
        D4V_CTX_B_45C65E_8(&c->st, idx) = (unsigned char)val;
        D4V_CTX_B_45C68A_8(&c->st, 0) = (unsigned char)(idx + 1U);
        t0 = (t0 & 0xFFFFFF00UL) | val;
    }
    t2 = (uint32_t)D4V_DICT_MASK_32(&c->st, 0);
    t0 = ((uint32_t)D4V_DICT_CURSOR_32(&c->st, 0) - t5) & U32MASK;
    t2 &= t0;
    if (v1c != 0)
        t3 = 0;
    else {
        t0 = ((uint32_t)D4V_BLK_PTR_05_32(&c->st, 0) + v30) & U32MASK;
        if (c->blk05[t0 - c->blk05_base] < 0x10)
            t3 = 0;
        else
            t3 = 1;
    }
    D4V_TBL_45AFA4_32(&c->st, 0) = 0x30CUL;
    t0 = (uint32_t)D4V_TBL_45BA38_32(&c->st, 0);
    if (t0 == 0)
        t3 = (t3 + 0x2FBUL) & U32MASK;
    else
        t3 = (((t0 > 2UL) ? 1UL : 0UL) + 0x2FDUL) & U32MASK;
    t0 = uha04_core4_decode_ppm_context_symbol(c, (unsigned int)t3);
    t1 = ((t0 & 0xFFUL) << 8) | (t0 & 0xFFUL);
    uha04_core4_update_ppm_order(c, (unsigned int)(t0 & 0xFFUL), (unsigned int)t3);
    D4V_TBL_45BA48_32(&c->st, 0) = (unsigned int)t2;
    D4V_TBL_45BA40_32(&c->st, 0) = 0;
    t4 = ((uint32_t)D4V_BLK_PTR_05_32(&c->st, 0) + v30) & U32MASK;
    c->blk05[t4 - c->blk05_base] = (unsigned char)((t1 >> 8) & 0xFFUL);
    if (((t1 >> 8) & 0xFFUL) == 0xFFUL) {
        D4V_TBL_45BA38_32(&c->st, 0) =
            (D4V_TBL_45BA38_32(&c->st, 0) + 1U) & U32MASK;
    } else {
        if (((t1 >> 8) & 0xFFUL) >= 7UL) {
            unsigned int msk;
            unsigned int off;
            msk = (uint32_t)D4V_DICT_MASK_32(&c->st, 0);
            off = (((t1 >> 8) & 0xFFUL) + t5) & msk;
            D4V_TBL_45BA40_32(&c->st, 0) =
                ((uint32_t)D4V_BLK_PTR_00_DICT_32(&c->st, 0) + off) & U32MASK;
        }
        D4V_TBL_45BA38_32(&c->st, 0) = 0;
    }
    do {
        unsigned int ptr;
        unsigned int cur;
        unsigned int msk;
        unsigned int byte;
        ptr = (uint32_t)D4V_BLK_PTR_00_DICT_32(&c->st, 0);
        byte = c->blk00_dict[((t5 + ptr) & U32MASK) - c->blk00_base];
        uha04_core4_emit_ppm_translated_symbol(c, byte, 0);
        uha04_core4_update_ppm_history(c, byte, ((t1 & 0xFFUL) <= 8UL) ? 1U : 0U);
        cur = (uint32_t)D4V_DICT_CURSOR_32(&c->st, 0);
        c->blk00_dict[((ptr + cur) & U32MASK) - c->blk00_base] = (unsigned char)byte;
        if (cur < 0x100UL) {
            unsigned int wrap;
            wrap = (cur + (uint32_t)D4V_DICT_SIZE_32(&c->st, 0)) & U32MASK;
            c->blk00_dict[((ptr + wrap) & U32MASK) - c->blk00_base] = (unsigned char)byte;
        }
        msk = (uint32_t)D4V_DICT_MASK_32(&c->st, 0);
        cur = ((uint32_t)D4V_DICT_CURSOR_32(&c->st, 0) + 1U) & msk;
        t5 = (t5 + 1U) & msk;
        D4V_DICT_CURSOR_32(&c->st, 0) = cur;
        DECB_LO(t1);
    } while ((t1 & 0xFFUL) != 0);
    return 1;
}
