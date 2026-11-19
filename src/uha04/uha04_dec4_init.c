/* Core-4 mutable price sums and per-file model initialization. */
#include "uha04_dec4_int.h"

void uha04_core4_initialize_price_sums(dec4v_ctx *c)
{
    if (D4V_PRICE_DONE_8(&c->st, 0)) {
        unsigned int a;
        for (a = 1; a < 0x4000; a++)
            D4V_TBL_PRICE_SUM_16(&c->st, 2 * a) += D4V_TBL_PRICE_SRC_16(&c->st, 2 * a);
        D4V_PRICE_DONE_8(&c->st, 0) = 0;
    }
}

/* ---- init (from draft_init.c; replaces hand version) ---- */
int uha04_core4_initialize_models(dec4v_ctx *c, int method, unsigned int al_in)
{
    unsigned int t0 = 0, t1 = 0, t2 = 0, t3 = 0, t4 = 0, t5 = 0, t6 = 0;
    unsigned int quot = 0, rem = 0, dict = 0;
    uint32_t size = 0;
    uint32_t bound = 0;

    /* Retained address references from the original port. The decode path
     * uses uha04_core4_range_init rather than the output-side reset. */
    (void)uha04_core4_load_u8;
    (void)uha04_core4_store_u8;
    (void)uha04_core4_range_reset_output;

    /* prologue pushes (-) emit no code; frame noted above */
    t4 = D4V_TBL_45BA44_32(&c->st, 0);
    t3 = (unsigned int)method; /* entry t3 */
    if ((int)t3 < 0x18 || (int)t3 > 0x27) {
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 1;
    }
    t0 = (al_in & 0xFFu); /* entry al; bits 31..8 of entry t0 are unused: only ah/al are stored below before t0 is fully reloaded at */
    t0 |= 0x100u;
    t3 -= 0x18u;
    D4V_TBL_436150_8(&c->st, 0) = (unsigned char)((t0 >> 8) & 0xFFu);
    D4V_CTX_B_45C675_8(&c->st, 0) = (unsigned char)(t0 & 0xFFu);
    uha04_core4_initialize_price_sums(c);
    t2 = D4V_ALLOC_CURSOR_32(&c->st, 0);
    t0 = t3;
    t2 += 0x18C4Eu;
    t3 = (unsigned int)(((int)t3) >> 31);
    D4V_ALLOC_CURSOR_32(&c->st, 0) = t2;
    t2 = 0x10u;
    quot = (unsigned int)((int)t0 / (int)t2);
    rem = (unsigned int)((int)t0 % (int)t2);
    (void)quot; /* quotient discarded: overwritten by mov t0,1 at */
    t3 = rem;
    t3 += 0x0Au;
    t0 = 1u;
    t2 = (t2 & 0xFFFFFF00UL) | (t3 & 0xFFUL);
    t0 <<= (t2 & 0xFFu);
    dict = t0; /* dict = 1<<(10+(m%16)) */
    D4V_DICT_SIZE_32(&c->st, 0) = dict;
    t0--;
    t1 = 0u;
    D4V_DICT_MASK_32(&c->st, 0) = t0;
    t0 = D4V_DICT_SIZE_32(&c->st, 0);
    t6 = D4V_ALLOC_CURSOR_32(&c->st, 0);
    t0 += 0x100u;
    D4V_DICT_CURSOR_32(&c->st, 0) = t1;
    t6 += t0;
    D4V_TBL_45BA54_32(&c->st, 0) = t1;
    D4V_ALLOC_CURSOR_32(&c->st, 0) = t6;
    size = (uint32_t)t0;
    t0 = (unsigned int)uha04_core4_allocate_span(c, size);
    D4V_BLK_PTR_00_DICT_32(&c->st, 0) = t0;
    c->blk00_dict = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk00_base = (uint32_t)t0; c->blk00_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t3 = (t3 & 0xFFFF0000UL) | (unsigned int)D4V_ALLOC_HI16_16(&c->st, 0);
    t3 += 0x80u;
    t0 = 0x800000u;
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(t3 & 0xFFFFu);
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_01_32(&c->st, 0) = t0;
    c->blk01 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk01_base = (uint32_t)t0; c->blk01_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t1 = (t1 & 0xFFFF0000UL) | (unsigned int)D4V_ALLOC_HI16_16(&c->st, 0);
    t1 += 0x14u;
    t0 = 0x140000u;
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(t1 & 0xFFFFu);
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_02_32(&c->st, 0) = t0;
    c->blk02 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk02_base = (uint32_t)t0; c->blk02_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t2 = (t2 & 0xFFFF0000UL) | (unsigned int)D4V_ALLOC_HI16_16(&c->st, 0);
    t2 += 0x20u;
    t0 = 0x200000u;
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(t2 & 0xFFFFu);
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_03_32(&c->st, 0) = t0;
    c->blk03 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk03_base = (uint32_t)t0; c->blk03_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t5 = (t5 & 0xFFFF0000UL) | (unsigned int)D4V_ALLOC_HI16_16(&c->st, 0);
    t5 += 0x20u;
    t0 = 0x200000u;
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(t5 & 0xFFFFu);
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_04_32(&c->st, 0) = t0;
    c->blk04 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk04_base = (uint32_t)t0; c->blk04_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(((unsigned int)D4V_ALLOC_HI16_16(&c->st, 0) + 4u) & 0xFFFFu);
    t0 = 0x40000u;
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_05_32(&c->st, 0) = t0;
    c->blk05 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk05_base = (uint32_t)t0; c->blk05_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t3 = (t3 & 0xFFFF0000UL) | (unsigned int)D4V_ALLOC_HI16_16(&c->st, 0);
    t3 += 4u;
    t0 = 0x40000u;
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(t3 & 0xFFFFu);
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_06_32(&c->st, 0) = t0;
    c->blk06 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk06_base = (uint32_t)t0; c->blk06_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t1 = (t1 & 0xFFFF0000UL) | (unsigned int)D4V_ALLOC_HI16_16(&c->st, 0);
    t1 += 8u;
    t0 = 0x80000u;
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(t1 & 0xFFFFu);
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_07_32(&c->st, 0) = t0;
    c->blk07 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk07_base = (uint32_t)t0; c->blk07_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t2 = (t2 & 0xFFFF0000UL) | (unsigned int)D4V_ALLOC_HI16_16(&c->st, 0);
    t2 += 8u;
    t0 = 0x80000u;
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(t2 & 0xFFFFu);
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_08_32(&c->st, 0) = t0;
    c->blk08 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk08_base = (uint32_t)t0; c->blk08_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t5 = (t5 & 0xFFFF0000UL) | (unsigned int)D4V_ALLOC_HI16_16(&c->st, 0);
    t5 += 4u;
    t0 = 0x40000u;
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(t5 & 0xFFFFu);
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_09_32(&c->st, 0) = t0;
    c->blk09 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk09_base = (uint32_t)t0; c->blk09_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(((unsigned int)D4V_ALLOC_HI16_16(&c->st, 0) + 4u) & 0xFFFFu);
    t0 = 0x40000u;
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_10_32(&c->st, 0) = t0;
    c->blk10 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk10_base = (uint32_t)t0; c->blk10_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t3 = (t3 & 0xFFFF0000UL) | (unsigned int)D4V_ALLOC_HI16_16(&c->st, 0);
    t3 += 4u;
    t0 = 0x40000u;
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(t3 & 0xFFFFu);
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_11_32(&c->st, 0) = t0;
    c->blk11 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk11_base = (uint32_t)t0; c->blk11_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t1 = (t1 & 0xFFFF0000UL) | (unsigned int)D4V_ALLOC_HI16_16(&c->st, 0);
    t1 += 0x1Cu;
    t0 = 0x1C0000u;
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(t1 & 0xFFFFu);
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_12_32(&c->st, 0) = t0;
    c->blk12 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk12_base = (uint32_t)t0; c->blk12_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t2 = (t2 & 0xFFFF0000UL) | (unsigned int)D4V_ALLOC_HI16_16(&c->st, 0);
    t2 += 4u;
    t0 = 0x40000u;
    D4V_ALLOC_HI16_16(&c->st, 0) = (unsigned short)(t2 & 0xFFFFu);
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_13_32(&c->st, 0) = t0;
    c->blk13 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk13_base = (uint32_t)t0; c->blk13_size = 0; /* size set separately */
    /* PPM order table: order o -> model block 06+o (the original's
     * dword_433B58[o*4] cell run). */
    c->blkord[0] = c->blk06; c->blkord[1] = c->blk07; c->blkord[2] = c->blk08;
    c->blkord[3] = c->blk09; c->blkord[4] = c->blk10; c->blkord[5] = c->blk11;
    c->blkord[6] = c->blk12; c->blkord[7] = c->blk13;
    c->blkord_base[0] = c->blk06_base; c->blkord_base[1] = c->blk07_base;
    c->blkord_base[2] = c->blk08_base; c->blkord_base[3] = c->blk09_base;
    c->blkord_base[4] = c->blk10_base; c->blkord_base[5] = c->blk11_base;
    c->blkord_base[6] = c->blk12_base; c->blkord_base[7] = c->blk13_base;
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    D4V_ALLOC_CURSOR_32(&c->st, 0) = D4V_ALLOC_CURSOR_32(&c->st, 0) + 0x61A00u;
    t0 = 0x61A00u;
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_14_32(&c->st, 0) = t0;
    c->blk14 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk14_base = (uint32_t)t0; c->blk14_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t3 = D4V_ALLOC_CURSOR_32(&c->st, 0);
    t3 += 0x61A00u;
    t0 = 0x61A00u;
    D4V_ALLOC_CURSOR_32(&c->st, 0) = t3;
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_15_32(&c->st, 0) = t0;
    c->blk15 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk15_base = (uint32_t)t0; c->blk15_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t2 = D4V_ALLOC_CURSOR_32(&c->st, 0);
    t2 += 0x0C000u;
    t0 = 0x0C000u;
    D4V_ALLOC_CURSOR_32(&c->st, 0) = t2;
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_16_32(&c->st, 0) = t0;
    c->blk16 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk16_base = (uint32_t)t0; c->blk16_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t1 = D4V_ALLOC_CURSOR_32(&c->st, 0);
    t1 += 0x5FEu;
    t0 = 0x5FEu;
    D4V_ALLOC_CURSOR_32(&c->st, 0) = t1;
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_17_32(&c->st, 0) = t0;
    c->blk17 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk17_base = (uint32_t)t0; c->blk17_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t5 = D4V_ALLOC_CURSOR_32(&c->st, 0);
    t5 += 0x0C0u;
    t0 = 0x0C0u;
    D4V_ALLOC_CURSOR_32(&c->st, 0) = t5;
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_18_32(&c->st, 0) = t0;
    c->blk18 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk18_base = (uint32_t)t0; c->blk18_size = 0; /* size set separately */
    if (t0 == 0u) {
        t0 = 2u;
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2; /* - pops + retn */
    }
    t6 = D4V_ALLOC_CURSOR_32(&c->st, 0);
    t6 += 0x0C0u;
    t0 = 0x0C0u;
    D4V_ALLOC_CURSOR_32(&c->st, 0) = t6;
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_BLK_PTR_19_32(&c->st, 0) = t0;
    c->blk19 = uha04_core4_resolve_model_address(c, (uint32_t)t0); c->blk19_base = (uint32_t)t0; c->blk19_size = 0; /* size set separately */
    if (t0 == 0u) {
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2;
    }
    D4V_ALLOC_CURSOR_32(&c->st, 0) = D4V_ALLOC_CURSOR_32(&c->st, 0) + 0x25800u;
    t0 = 0x25800u;
    t0 = (unsigned int)uha04_core4_allocate_span(c, (uint32_t)t0);
    D4V_TBL_45AF34_32(&c->st, 0) = t0;
    if (t0 == 0u) {
        t4 = D4V_TBL_45BA44_32(&c->st, 0);
        D4V_TBL_45BA44_32(&c->st, 0) = t4;
        return 2;
    }
    /* sub_40D570 fills: t1=len, t0=dst, t3=val -> memset */
    t1 = D4V_DICT_SIZE_32(&c->st, 0);
    t0 = D4V_BLK_PTR_00_DICT_32(&c->st, 0);
    t3 = 0u;
    t1 += 0x100u;
    memset(uha04_core4_resolve_model_address(c, (uint32_t)t0), (int)(t3 & 0xFFu), (size_t)t1);
    t1 = 0x100000u;
    t0 = D4V_BLK_PTR_01_32(&c->st, 0);
    t3 = 0u;
    memset(uha04_core4_resolve_model_address(c, (uint32_t)t0), (int)(t3 & 0xFFu), (size_t)t1);
    t1 = 0x140000u;
    t0 = D4V_BLK_PTR_02_32(&c->st, 0);
    t3 = 0u;
    memset(uha04_core4_resolve_model_address(c, (uint32_t)t0), (int)(t3 & 0xFFu), (size_t)t1);
    t1 = 0x200000u;
    t3 = 0xFFu;
    t0 = D4V_BLK_PTR_03_32(&c->st, 0);
    memset(uha04_core4_resolve_model_address(c, (uint32_t)t0), (int)(t3 & 0xFFu), (size_t)t1);
    t1 = 0x200000u;
    t3 = 0xFFu;
    t0 = D4V_BLK_PTR_04_32(&c->st, 0);
    memset(uha04_core4_resolve_model_address(c, (uint32_t)t0), (int)(t3 & 0xFFu), (size_t)t1);
    t1 = 0x40000u;
    t0 = D4V_BLK_PTR_05_32(&c->st, 0);
    t3 = 0u;
    memset(uha04_core4_resolve_model_address(c, (uint32_t)t0), (int)(t3 & 0xFFu), (size_t)t1);
    t1 = 0x1F800u;
    t0 = D4V_BLK_PTR_14_32(&c->st, 0);
    t3 = 0u;
    t0 += 0x40600u;
    memset(uha04_core4_resolve_model_address(c, (uint32_t)t0), (int)(t3 & 0xFFu), (size_t)t1);
    t1 = 0x1F800u;
    t0 = D4V_BLK_PTR_15_32(&c->st, 0);
    t3 = 0u;
    t0 += 0x40600u;
    memset(uha04_core4_resolve_model_address(c, (uint32_t)t0), (int)(t3 & 0xFFu), (size_t)t1);
    /* sub_425810 u16 fills: t1=count, t3=dst, t0=val -> uha04_core4_fill_u16 */
    t1 = 0xFCu;
    t3 = D4V_BLK_PTR_17_32(&c->st, 0);
    t0 = 1u;
    t3 += 0x406u;
    uha04_core4_fill_u16(c, t1, t3, t0);
    t1 = 0x2FFu;
    t3 = D4V_TBL_45BA5E;
    t0 = 0x20u;
    uha04_core4_fill_u16(c, t1, t3, t0);
    t1 = 0x2FFu;
    t3 = D4V_TBL_45C05C;
    t0 = 0x10u;
    uha04_core4_fill_u16(c, t1, t3, t0);
    t1 = 8u;
    t3 = D4V_TBL_45C044;
    t0 = 0x0Au;
    t4 = 6u;
    uha04_core4_fill_u16(c, t1, t3, t0);
    t1 = 0x18u;
    t3 = D4V_TBL_45C622;
    t0 = 8u;
    t5 = 0u;
    uha04_core4_fill_u16(c, t1, t3, t0);
    t3 = 0xFFFFFFFFu;
    D4V_TBL_45C45C_16(&c->st, 0) = (unsigned short)(t4 & 0xFFFFu);
    t1 = 0u;
    D4V_LZP_TRIGGER_32(&c->st, 0) = t3;
    D4V_TBL_45BA48_32(&c->st, 0) = t3;
    D4V_TBL_45BA38_32(&c->st, 0) = t1;
    D4V_TBL_45BA40_32(&c->st, 0) = t1;
    D4V_TBL_45BA44_32(&c->st, 0) = t3;
    t0 = 0u; /* PORT SUBSTITUTION for : heap base has no arena meaning; 45AFB0=0 so the tail gate always takes loc_415949 below */
    t3 = 1u;
    t4 = D4V_TBL_45BA44_32(&c->st, 0);
    D4V_FILETAB_PTR_32(&c->st, 0) = t0;
    D4V_TBL_45AFB4_32(&c->st, 0) = t1;
    D4V_TBL_45BA2C_32(&c->st, 0) = t1;
    D4V_SHIFT_R0_32(&c->st, 0) = t5;
    D4V_SHIFT_R1_32(&c->st, 0) = t5;
    D4V_SHIFT_R2_32(&c->st, 0) = t5;
    D4V_TBL_45BA28_32(&c->st, 0) = t5;
    D4V_TBL_45AF38_32(&c->st, 0) = t5;
    D4V_TBL_45AF48_32(&c->st, 0) = t5;
    D4V_TBL_457360_32(&c->st, 0) = t5;
    D4V_TBL_457374_32(&c->st, 0) = t5;
    D4V_TBL_45AF2C_32(&c->st, 0) = t5;
    t0 = D4V_IO_OUT_LEN_32(&c->st, 0);
    D4V_TBL_45AFD0_32(&c->st, 0) = t3;
    t2 = t3;
    D4V_TBL_45AFA8_32(&c->st, 0) = t3;
    t1 = t3;
    D4V_TBL_45BA24_32(&c->st, 0) = t3;
    D4V_TBL_45AF44_32(&c->st, 0) = t0;
    t3 &= 0xFFFFFF00UL;
    t1 = (t1 & 0xFFFFFF00UL) | ((t1 ^ t2) & 0xFFUL);
    D4V_CTX_B_45C691_8(&c->st, 0) = (unsigned char)(t3 & 0xFFu);
    t0 = 0u;
    D4V_CTX_B_45C67F_8(&c->st, 0) = (unsigned char)(t1 & 0xFFu);
    D4V_TBL_457364_32(&c->st, 0) = t0;
    D4V_TBL_457368_32(&c->st, 0) = t0;
    D4V_TBL_45736C_32(&c->st, 0) = t0;
    D4V_TBL_457370_32(&c->st, 0) = t0;
    D4V_TBL_45AF28_32(&c->st, 0) = t0;
    D4V_TBL_45AF30_32(&c->st, 0) = t0;
    t3 &= 0xFFFF00FFUL;
    t1 = (t1 & 0xFFFF00FFUL) | ((((t1 >> 8) ^ (t2 >> 8)) & 0xFFUL) << 8);
    D4V_CTX_B_45C686_8(&c->st, 0) = (unsigned char)((t3 >> 8) & 0xFFu);
    D4V_CTX_B_45C689_8(&c->st, 0) = (unsigned char)((t1 >> 8) & 0xFFu);
    D4V_CTX_B_45C679_8(&c->st, 0) = (unsigned char)(t3 & 0xFFu);
    D4V_CTX_B_45C67A_8(&c->st, 0) = (unsigned char)((t3 >> 8) & 0xFFu);
    D4V_TBL_45BA5B_8(&c->st, 0) = (unsigned char)(t3 & 0xFFu);
    t2 = 0u;
    D4V_TBL_45BA5C_8(&c->st, 0) = (unsigned char)((t3 >> 8) & 0xFFu);
    D4V_TBL_45AF4C_32(&c->st, 0) = t2;
    t2 &= 0xFFFFFF00UL;
    t1 = 0u;
    D4V_CTX_B_45C688_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    D4V_CTX_B_45C67E_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    D4V_CTX_B_45C67B_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    D4V_CTX_B_45C67D_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    D4V_CTX_B_45C67C_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    D4V_CTX_B_45C677_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    D4V_CTX_B_45C678_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    D4V_TBL_45BA58_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    D4V_TBL_45BA59_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    D4V_TBL_45BA5A_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    D4V_TBL_45BA5D_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    t2 = 0u;
    t1 = (t1 & 0xFFFF00FFUL) | ((((t1 >> 8) ^ (t0 >> 8)) & 0xFFUL) << 8);
    t2 = (t2 & 0xFFFFFF00UL) | ((t2 ^ t0) & 0xFFUL);
    D4V_CTX_B_45C676_8(&c->st, 0) = (unsigned char)((t1 >> 8) & 0xFFu);
    D4V_CTX_B_45C65A_8(&c->st, 0) = (unsigned char)(t2 & 0xFFu);
    t2 = (t2 & 0xFFFF00FFUL) | ((((t2 >> 8) ^ (t0 >> 8)) & 0xFFUL) << 8);
    t0 &= 0xFFFFFF00UL;
    D4V_CTX_B_45C65B_8(&c->st, 0) = (unsigned char)((t2 >> 8) & 0xFFu);
    D4V_CTX_B_45C65C_8(&c->st, 0) = (unsigned char)(t0 & 0xFFu);
    D4V_CTX_B_45C65D_8(&c->st, 0) = (unsigned char)(t0 & 0xFFu);
    D4V_CTX_B_45C68E_8(&c->st, 0) = (unsigned char)(t0 & 0xFFu);
    /* 44D920: indices 0x800..0xFFF hold the negated offsets, then 0..0x7FF the identity. */
    t0 = 0xFFFFF800u;
    while ((int)t0 < 0) {
        t3 = t0 & 0xFFFu;
        t2 = 0u - t0;
        t0++;
        D4V_TBL_NEG_44D920_32(&c->st, t3 * 4u) = t2;
    }
    t0 = 0u;
    while ((int)t0 < 0x800) {
        t3 = t0 & 0xFFFu;
        D4V_TBL_NEG_44D920_32(&c->st, t3 * 4u) = t0;
        t0++;
    }
    /* Tail scan. Skipped entirely when there is no file table; t4 then stays the saved 45BA44. */
    if (D4V_FILETAB_PTR_32(&c->st, 0) != 0u
        && D4V_TAIL_GATE_FLAG_8(&c->st, 0) != 0u) {
        unsigned int word;
        t4 = 0u;
        t3 = 0u;
        bound = 0u;
        while (bound < 0x800000u) {
            bound++;
            t2 = D4V_FILETAB_PTR_32(&c->st, 0) + t3;
            memcpy(&word, c->blk00_dict + ((uint32_t)t2 - c->blk00_base), 4);
            t0 = word - t4;
            if (t0 == 0xFB670u)
                break;
            t3 += 4u;
            t4 = word;
        }
    }
    if (t4 != 0u)
        D4V_CTX_B_45C681_8(&c->st, 0) = 0;
    else
        D4V_CTX_B_45C681_8(&c->st, 0) = 0x0Au;
    D4V_TBL_45BA44_32(&c->st, 0) = t4;
    return 0;
}
