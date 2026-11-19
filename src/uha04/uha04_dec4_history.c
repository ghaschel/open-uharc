/* Core-4 PPM length bins, context lists and window/group decoding. */
#include "simd_kernels.h"
#define UHA04_CORE4_AUDIT_FAMILY ppm
#include "uha04_dec4_int.h"

/* sub_416C80 (UHARC04.lst:33289-33346).
 * Role: PPM per-length touch/rescale on the 8-byte entry at
 * unk_459BA8 + (len&0xFF)*8 (words at +2/+4/+6), then rotate
 * byte_45C691 through byte_433E77[2*old + dl].
 * Entry-live regs (first use): t0 (ANDed to 0xFF at 0x416C83),
 * t3 (dl compared at 0x416C90). t1/t4 are scratch (xor-clear
 * before use at 0x416CD1-0x416CD3); t2 is scratch.
 * Frame: no locals; pushes t1/t2/t4 only.
 * Deviation: none (void return; original leaves garbage in t0).
 */
/* Bump one cumulative count in the 8-byte length record of `len`.
 * flag 1 also bumps the middle bin. Past 0x4000 the two upper bins
 * are halved back onto the low bin, then the context byte is stepped
 * through the 433E77 map. */
void uha04_core4_update_ppm_length(dec4v_ctx *c, unsigned int len, unsigned int flag)
{
    unsigned int flag8;
    unsigned int total;
    unsigned int upper;
    unsigned int lower;
    unsigned int ctx;
    unsigned char *e;
    unsigned short s;

    flag8 = flag & 0xFFU;
    e = c->st.g.bytes + ((D4V_TBL_459BA8 + (len & 0xFFU) * 8U) - D4V_GLOBALS_BASE);
    if (flag8 == 1) {
        s = 0;
        memcpy(&s, e + 2 + flag8 * 2, 2);
        s = (unsigned short)(s + 0x20U);
        memcpy(e + 2 + flag8 * 2, &s, 2);
    }
    s = 0;
    memcpy(&s, e + 6, 2);
    total = ((unsigned int)s + 0x20U) & U32MASK;
    s = (unsigned short)total;
    memcpy(e + 6, &s, 2);
    if ((total & 0xFFFFU) >= 0x4000U) {
        s = 0; memcpy(&s, e + 4, 2); upper = s;
        s = 0; memcpy(&s, e + 2, 2); lower = s;
        lower = uha04_core4_arithmetic_shift_right(((upper - lower) + 1U) & U32MASK, 1);
        s = 0; memcpy(&s, e + 6, 2); total = s;
        upper = uha04_core4_arithmetic_shift_right(((total - upper) + 1U) & U32MASK, 1);
        s = 0; memcpy(&s, e + 2, 2);
        lower = (lower + s) & U32MASK;
        upper = (upper + lower) & U32MASK;
        s = (unsigned short)lower; memcpy(e + 4, &s, 2);
        s = (unsigned short)upper; memcpy(e + 6, &s, 2);
    }
    ctx = (unsigned int)D4V_CTX_B_45C691_8(&c->st, 0);
    ctx = (unsigned int)d4v_t433E77[(ctx + ctx + flag8) & U32MASK];
    D4V_CTX_B_45C691_8(&c->st, 0) = (unsigned char)ctx;
}


/* sub_418590 (UHARC04.lst:35592-35759).
 * Role: PPM seen/escape-table range-decode for one length class:
 * stage 1 range-decodes an item of class (al) over the 8-byte entry at
 * unk_459BA8 + (al&0xFF)*8 (returns the surviving stage index 1..3 in
 * al after touching the model via sub_416C80); stage 2 (index 0)
 * range-decodes a 10-way symbol, updates byte_45C67D + the
 * dword_4342C4/43429C/byte_434314 tables, and loops until stage 1
 * yields nonzero (calling sub_41E5F0 when the new class exceeds 4).
 * Entry-live regs (first use): t0 (only al saved at 0x418598).
 * Frame: 8 bytes locals (var_18 byte=len, var_1C byte=stage) over
 * pushes t1/t2/t3/t4/t6 (esp+1Ch addressing).
 * Deviations: div-by-zero: direct `/` with comment (4 sites: the two
 * stage-1 divs and the two stage-2 divs); x86 div would also #DE on
 * quotient overflow, which the model keeps in range.
 */
/* Scale the range by the bin currently stored at 45AF68+4/+8 and
 * renorm. The third renorm argument is only a scratch byte. */
static void uha04_core4_range_take_length_bin(dec4v_ctx *c)
{
    unsigned int mid;
    unsigned int hi;
    unsigned int range;
    unsigned int code;
    unsigned int scratch;

    hi = uha04_core4_load_range_slot(c, 8u);
    mid = uha04_core4_load_range_slot(c, 4u);
    range = D4V_RC_RANGE_32(&c->st, 0);
    hi = (hi - mid) & U32MASK;
    mid = (mid * range) & U32MASK;
    hi = (hi * range) & U32MASK;
    code = D4V_RC_CODE_32(&c->st, 0);
    code = (code - mid) & U32MASK;
    scratch = 0;
    uha04_core4_range_renormalize_with_byte(c, &code, &hi, &scratch);
    D4V_RC_CODE_32(&c->st, 0) = code;
    D4V_RC_RANGE_32(&c->st, 0) = hi;
}

unsigned int uha04_core4_decode_ppm_length(dec4v_ctx *c, unsigned int len)
{
    unsigned int len_class;
    unsigned int stage;
    unsigned int cursor;
    unsigned int total;
    unsigned int range;
    unsigned int code;
    unsigned int sym;
    unsigned char *e;
    unsigned short s;

    len_class = len & 0xFFU;
    for (;;) {
        e = c->st.g.bytes + ((D4V_TBL_459BA8 + len_class * 8U) - D4V_GLOBALS_BASE);
        s = 0;
        memcpy(&s, e + 6, 2);
        total = s;
        D4V_RSLOT_LO_32(&c->st, 0) = total;
        range = D4V_RC_RANGE_32(&c->st, 0) / total;
        D4V_RC_RANGE_32(&c->st, 0) = range;
        code = D4V_RC_CODE_32(&c->st, 0) / range;
        stage = 3;
        cursor = 6;
        do {
            stage = (stage - 1U) & 0xFFU;
            s = 0;
            memcpy(&s, e + cursor - 2, 2);
            cursor -= 2;
            if ((code & 0xFFFFU) >= s)
                break;
        } while (stage != 0);
        s = 0; memcpy(&s, e + cursor, 2);
        D4V_RSLOT_MID_32(&c->st, 0) = s;
        s = 0; memcpy(&s, e + cursor + 2, 2);
        D4V_RSLOT_HI_32(&c->st, 0) = s;
        uha04_core4_range_take_length_bin(c);
        if (stage != 0) {
            uha04_core4_update_ppm_length(c, len_class, stage);
            return stage;
        }
        D4V_RSLOT_LO_32(&c->st, 0) = 10;
        range = D4V_RC_RANGE_32(&c->st, 0) / 10U;
        D4V_RC_RANGE_32(&c->st, 0) = range;
        sym = D4V_RC_CODE_32(&c->st, 0) / range;
        sym &= 0xFFU;
        D4V_RSLOT_MID_32(&c->st, 0) = sym;
        D4V_RSLOT_HI_32(&c->st, 0) = (sym + 1U) & U32MASK;
        uha04_core4_range_take_length_bin(c);
        if (sym == (unsigned int)D4V_CTX_B_45C67D_8(&c->st, 0))
            continue;
        D4V_CTX_B_45C67D_8(&c->st, 0) = (unsigned char)sym;
        D4V_TBL_45AF3C_32(&c->st, 0) = d4v_t4342C4[sym];
        D4V_TBL_45AF40_32(&c->st, 0) = d4v_t43429C[sym];
        D4V_CTX_B_45C67A_8(&c->st, 0) = d4v_t434314[sym];
        D4V_CTX_B_45C688_8(&c->st, 0) = (unsigned char)(sym == 5U || sym == 6U);
        D4V_TBL_45AF48_32(&c->st, 0) = 0;
        D4V_CTX_B_45C67B_8(&c->st, 0) = 0;
        D4V_CTX_B_45C679_8(&c->st, 0) = 0;
        if (sym > 4U)
            uha04_core4_reset_predictor_tables(c);
    }
}

/* sub_417220 (UHARC04.lst:33828-34157).
 * Role: PPM per-literal escape/list walker over the 0x20-byte entry at
 * dword_433B44 + idx*32 (idx = dword_45AFAC, or idx&0x7FFF banks when
 * idx >= 0x40000): linear-search the symbol slot (byte_45C692 cursor,
 * 0xFF = unknown), price one context via word_437968, halve the
 * 14 count bytes on escape, insert/sort the new symbol, and account
 * dword_45AFD0/dword_45AFA8/dword_45BA24 (halved past 0x800).
 * Entry-live regs (first use): t0 (only al saved at 0x41722F).
 * Frame: 8 bytes locals (var_1C byte=symbol, var_20 byte=bank score)
 * over pushes t1/t2/t3/t4/t5/t6 (esp+20h addressing).
 * Deviations: div-by-zero: direct `/` with comment (0x4172D5 site);
 * x86 div would also #DE on quotient overflow, model-kept in range.
 */
void uha04_core4_update_ppm_long_list(dec4v_ctx *c, unsigned int sym)
{
    unsigned int cursor;
    unsigned int symbol;
    unsigned int idx;
    unsigned int num;
    unsigned int quot;
    unsigned int flag;
    unsigned int base;
    unsigned int node_at;
    unsigned char *node;
    unsigned char *b1;
    unsigned int b1b;

    cursor = (unsigned int)D4V_CTX_B_45C692_8(&c->st, 0);
    symbol = sym & 0xFFU;
    idx = (unsigned int)D4V_TBL_45AFAC_32(&c->st, 0);
    b1 = c->blk01;
    b1b = c->blk01_base;
    base = (unsigned int)D4V_BLK_PTR_01_32(&c->st, 0);
    if (idx >= 0x40000UL) {
        unsigned int slot;
        unsigned int first;
        unsigned int best;
        unsigned int step;
        unsigned int walk;
        unsigned int chosen;
        slot = idx & 0x7FFFUL;
        first = (base + ((slot << 5) & U32MASK)) & U32MASK;
        D4V_TBL_45AFAC_32(&c->st, 0) = slot;
        best = 0;
        step = 0;
        walk = first;
        if (b1[first - b1b] != 0) {
            for (;;) {
                unsigned int here;
                unsigned int kept;
                here = b1[(walk + 0x1BU) - b1b] & 0x3FU;
                kept = b1[((((best << 5) + first) & U32MASK) + 0x1BU) - b1b] & 0x3FU;
                if (kept > here)
                    best = step;
                walk = (walk + 0x100000UL) & U32MASK;
                step = (step + 0x8000UL) & U32MASK;
                D4V_CTX_B_45C692_8(&c->st, 0) = (unsigned char)cursor;
                if (step >= 0x40000UL)
                    break;
                if (b1[walk - b1b] == 0) {
                    best = step;
                    break;
                }
            }
        }
        chosen = (first + ((best << 5) & U32MASK)) & U32MASK;
        uha04_core4_fill_arena_bytes(c, 0x20U, chosen, 0);
        b1[chosen - b1b] = 1;
        b1[(chosen + 1U) - b1b] =
            (unsigned char)((D4V_CTX_B_45C693_8(&c->st, 0) + 1U) & 0xFFU);
        b1[(chosen + 0x0EU) - b1b] = (unsigned char)symbol;
        uha04_core4_store_pointer_u32(b1 + ((chosen + 0x1CU) - b1b),
            (unsigned int)D4V_TBL_45AFC4_32(&c->st, 0));
        if (step < 0x38000UL)
            b1[((chosen + 0x100000UL) & U32MASK) - b1b] = 0;
        return;
    }
    node_at = (base + ((idx << 5) & U32MASK)) & U32MASK;
    node = b1 + (node_at - b1b);
    if (cursor == 0xFFU) {
        cursor = 0;
        while (cursor < 0x0DU && node[cursor + 0x0EU] != symbol)
            cursor++;
    }
    if (D4V_CTX_B_45C68F_8(&c->st, 0) != 0 && cursor < 0x0DU) {
        if ((unsigned int)uha04_core4_arithmetic_shift_right(node[cursor + 1U], 6) > node[0])
            D4V_TBL_45BA24_32(&c->st, 0) =
                (D4V_TBL_45BA24_32(&c->st, 0) + 4U) & U32MASK;
    }
    if (D4V_CTX_B_45C683_8(&c->st, 0) != 0) {
        if (cursor >= 0x0DU)
            num = node[0];
        else {
            D4V_CTX_B_45C687_8(&c->st, 0) = 0;
            D4V_CTX_B_45C685_8(&c->st, 0) = 0;
            D4V_CTX_B_45C68D_8(&c->st, 0) = 0;
            num = node[cursor + 1U];
        }
        quot = (num << 14) / (unsigned int)D4V_TBL_45AFB8_32(&c->st, 0);
        quot = *(unsigned short *)(void *)uha04_core4_resolve_fixed_offset(c, 96616UL + (quot & U32MASK) * 2U);
        D4V_TBL_45AF88_32(&c->st, 0) =
            (D4V_TBL_45AF88_32(&c->st, 0) + (quot & 0xFFFFU)) & U32MASK;
    }
    flag = ((unsigned int)d4v_t43409C[node[0]]
        < (unsigned int)D4V_TBL_45AF9C_32(&c->st, 0)) ? 1U : 0U;
    if (cursor < 0x0DU) {
        unsigned int top;
        unsigned int grown;
        top = node[0x1BU] & 0xC0U;
        grown = ((unsigned int)node[cursor + 1U] + 1U) & U32MASK;
        if (grown >= (unsigned int)uha04_core4_arithmetic_shift_right(node[1], 1))
            top = uha04_core4_arithmetic_shift_right(top, 1) & 0xC0U;
        else {
            top = (top + 0x40U) & 0xFFU;
            if (top == 0U)
                flag = 1U;
        }
        node[0x1BU] = (unsigned char)((node[0x1BU] & 0x3FU) | top);
    }
    if (flag != 0U) {
        int k;
        for (k = 0x0D; k >= 0; k--)
            node[k] = (unsigned char)(((unsigned int)node[k] + 1U) >> 1);
    }
    if (cursor < 0x0DU) {
        unsigned int low;
        node[cursor + 1U] = (unsigned char)(node[cursor + 1U] + 2U);
        low = node[0x1BU] & 0x3FU;
        if (low < 0x3FU)
            node[0x1BU] = (unsigned char)(node[0x1BU] + 1U);
        D4V_TBL_45AFA8_32(&c->st, 0) =
            (D4V_TBL_45AFA8_32(&c->st, 0) + 5U) & U32MASK;
    } else {
        unsigned int bump;
        unsigned int low;
        unsigned int high;
        bump = 2U - ((D4V_CTX_B_45C693_8(&c->st, 0) != 0) ? 1U : 0U);
        node[0] = (unsigned char)(node[0] + bump);
        cursor = 1U;
        while (node[cursor + 1U] != 0) {
            cursor = (cursor + 1U) & 0xFFU;
            if (cursor == 0x0CU)
                break;
        }
        if (node[cursor + 1U] < 6U) {
            node[cursor + 1U] =
                (unsigned char)(2U + ((D4V_CTX_B_45C693_8(&c->st, 0) == 2) ? 1U : 0U));
            node[cursor + 0x0EU] = (unsigned char)symbol;
        }
        low = node[0x1BU] & 0x3FU;
        high = node[0x1BU] & 0xC0U;
        node[0x1BU] = (unsigned char)(high + (unsigned int)uha04_core4_arithmetic_shift_right(low, 1));
    }
    while (cursor != 0U) {
        unsigned int cur;
        unsigned int prev;
        unsigned int sym_cur;
        unsigned int sym_prev;
        if (node[cursor + 1U] < node[cursor])
            break;
        cur = node[cursor + 1U];
        prev = node[cursor];
        sym_cur = node[cursor + 0x0EU];
        sym_prev = node[cursor + 0x0DU];
        node[cursor] = (unsigned char)cur;
        node[cursor + 0x0DU] = (unsigned char)sym_cur;
        node[cursor + 1U] = (unsigned char)prev;
        node[cursor + 0x0EU] = (unsigned char)sym_prev;
        cursor = (cursor - 1U) & 0xFFU;
    }
    idx = (D4V_TBL_45AFD0_32(&c->st, 0) + 2U) & U32MASK;
    D4V_CTX_B_45C692_8(&c->st, 0) = (unsigned char)cursor;
    if (idx > 0x800U) {
        D4V_TBL_45AFD0_32(&c->st, 0) = idx >> 1;
        D4V_TBL_45AFA8_32(&c->st, 0) = D4V_TBL_45AFA8_32(&c->st, 0) >> 1;
        D4V_TBL_45BA24_32(&c->st, 0) = D4V_TBL_45BA24_32(&c->st, 0) >> 1;
    } else
        D4V_TBL_45AFD0_32(&c->st, 0) = idx;
}

/* sub_417570 (UHARC04.lst:34163-34377).
 * Role: PPM suffix/context builder over the 0x14-byte entry at
 * dword_433B48 + dword_45AFBC*20 (5 dwords + count/symbol lanes):
 * linear-search the symbol slot (byte_45C694 cursor, 0xFF = unknown),
 * price one context via word_437968, halve the 9 count bytes on
 * escape, insert/sort the new symbol, and account
 * dword_45AFD0/dword_45AFA8/dword_45BA24 (halved past 0x800).
 * Entry-live regs (first use): t0 (only al saved to ch at 0x41757C).
 * Frame: no locals; pushes t1/t2/t3/t4/t5/t6 only.
 * Deviations: div-by-zero: direct `/` with comment (0x4175EE site);
 * x86 div would also #DE on quotient overflow, model-kept in range.
 */
void uha04_core4_update_ppm_short_list(dec4v_ctx *c, unsigned int sym)
{
    unsigned int cursor;
    unsigned int symbol;
    unsigned int idx;
    unsigned int addr;
    unsigned int quot;
    unsigned int num;
    unsigned char *ent;

    cursor = (unsigned int)D4V_CTX_B_45C694_8(&c->st, 0);
    symbol = sym & 0xFFU;
    idx = (unsigned int)D4V_TBL_45AFBC_32(&c->st, 0);
    addr = (D4V_BLK_PTR_02_32(&c->st, 0) + ((((idx << 2) + idx) << 2) & U32MASK)) & U32MASK;
    ent = c->blk02 + (addr - c->blk02_base);
    if (ent[0] == 0) {
        uha04_core4_fill_arena_bytes(c, 0x14U, addr, 0);
        uha04_core4_store_u16(c, addr, 0x0303U);
        ent[0x12] = 6;
        ent[9] = (unsigned char)symbol;
        return;
    }
    if (cursor == 0xFFU) {
        cursor = 0;
        while (cursor < 8U && symbol != ent[cursor + 9])
            cursor++;
    }
    if (D4V_CTX_B_45C687_8(&c->st, 0) != 0) {
        if (cursor >= 8U)
            num = ent[0];
        else {
            D4V_CTX_B_45C685_8(&c->st, 0) = 0;
            D4V_CTX_B_45C68D_8(&c->st, 0) = 0;
            num = ent[cursor + 1];
        }
        quot = (num << 14) / (unsigned int)D4V_TBL_45AFC8_32(&c->st, 0);
        quot = *(unsigned short *)(void *)uha04_core4_resolve_fixed_offset(c, 96616UL + (quot & U32MASK) * 2U);
        D4V_TBL_45AF88_32(&c->st, 0) =
            (D4V_TBL_45AF88_32(&c->st, 0) + (quot & 0xFFFFU)) & U32MASK;
    }
    if (ent[0x12] > d4v_t43419C[ent[0]]) {
        unsigned int acc;
        int k;
        acc = 0;
        ent[0x12] = 0;
        for (k = 8; k >= 0; k--) {
            unsigned int halved;
            halved = ((unsigned int)ent[k] + 1U) >> 1;
            ent[k] = (unsigned char)halved;
            acc = (acc + halved) & 0xFFU;
            ent[0x12] = (unsigned char)acc;
        }
    }
    ent[0x12] = (unsigned char)(ent[0x12] + 4U);
    if (cursor < 8U) {
        unsigned int cc;
        cc = (unsigned int)D4V_TBL_45AFCC_32(&c->st, 0);
        D4V_TBL_45AFCC_32(&c->st, 0) = ((cc << 2) - cc) >> 2;
        ent[0x11] = (unsigned char)uha04_core4_arithmetic_shift_right((unsigned int)ent[0x11], 1);
        ent[cursor + 1] = (unsigned char)(ent[cursor + 1] + 4U);
        D4V_TBL_45AFA8_32(&c->st, 0) =
            (D4V_TBL_45AFA8_32(&c->st, 0) + 5U) & U32MASK;
    } else {
        cursor = 1;
        D4V_TBL_45AFCC_32(&c->st, 0) =
            (D4V_TBL_45AFCC_32(&c->st, 0) + 1U) & U32MASK;
        ent[0x11] = (unsigned char)(ent[0x11] + 1U);
        ent[0] = (unsigned char)(ent[0] + 4U);
        while (ent[cursor + 1] != 0) {
            cursor = (cursor + 1U) & 0xFFU;
            if (cursor == 7U)
                break;
        }
        if (ent[cursor + 1] < 0x0CU) {
            ent[0x12] = (unsigned char)(ent[0x12] + (4U - ent[cursor + 1]));
            ent[cursor + 1] = 4;
            ent[cursor + 9] = (unsigned char)symbol;
        }
    }
    while (cursor != 0) {
        unsigned int cur;
        unsigned int prev;
        unsigned int sym_cur;
        unsigned int sym_prev;
        if (ent[cursor + 1] < ent[cursor])
            break;
        cur = ent[cursor + 1];
        prev = ent[cursor];
        sym_cur = ent[cursor + 9];
        sym_prev = ent[cursor + 8];
        ent[cursor] = (unsigned char)cur;
        ent[cursor + 8] = (unsigned char)sym_cur;
        ent[cursor + 1] = (unsigned char)prev;
        ent[cursor + 9] = (unsigned char)sym_prev;
        cursor = (cursor - 1U) & 0xFFU;
    }
    idx = (D4V_TBL_45AFD0_32(&c->st, 0) + 2U) & U32MASK;
    D4V_CTX_B_45C694_8(&c->st, 0) = (unsigned char)cursor;
    if (idx > 0x800U) {
        D4V_TBL_45AFD0_32(&c->st, 0) = idx >> 1;
        D4V_TBL_45AFA8_32(&c->st, 0) = D4V_TBL_45AFA8_32(&c->st, 0) >> 1;
        D4V_TBL_45BA24_32(&c->st, 0) = D4V_TBL_45BA24_32(&c->st, 0) >> 1;
    } else
        D4V_TBL_45AFD0_32(&c->st, 0) = idx;
}

/* sub_41CF60 (UHARC04.lst:41992-42443).
 * Role: PPM rescale/escape worker: clamp the window (t6 =
 * dword_45AFB4 - dword_45BA28, capped at 0x3200), snapshot 20 bytes of
 * the model, score candidates 0..4 via sub_41D540 (or sub_41DBC0 for
 * windows over 0x100), pick the class in var_24, then range-decode
 * the stage-1 item and the 10-way stage-2 symbol like sub_418590
 * (via sub_4221F0 output bytes), refresh byte_45C67D + the
 * dword_4342C4/43429C/byte_434314 tables, and return
 * dword_45BA28 + t6 in t0.
 * Entry-live regs (first use): t0 (only al saved at 0x41CF69).
 * Frame: 0x2C bytes locals (var_1C/var_24/var_28/var_20 bytes,
 * var_2C/var_30 dwords, var_44 = 5-dword score array) over pushes
 * t1/t2/t3/t4/t5/t6 (esp+44h addressing).
 * Deviations: div-by-zero: direct `/` with comment (0x41D091,
 * 0x41D09A, 0x41D19F, 0x41D268 sites); x86 div would also #DE on
 * quotient overflow, model-kept in range. The 0x41CFDB rep-movsb/
 * movsd sequence is folded to a 20-byte loop (see UNCERTAIN).
 */
static void uha04_core4_range_shift_output(dec4v_ctx *c, unsigned int range,
    unsigned int code_lo, unsigned int code_hi, unsigned int carry)
{
    while (range < 0x1000000UL) {
        if (code_hi != 0U || code_lo < 0xFF000000UL) {
            unsigned int fill;
            uha04_core4_emit_byte(c, (D4V_RC_PENDING_B_32(&c->st, 0) + code_hi) & 0xFFU);
            if (carry != 0U) {
                fill = (code_hi + 0xFFU) & 0xFFU;
                do {
                    uha04_core4_emit_byte(c, fill);
                    carry--;
                } while (carry != 0U);
            }
            carry--;
            D4V_RC_PENDING_B_32(&c->st, 0) = code_lo >> 24;
        }
        range = (range << 8) & U32MASK;
        carry = (carry + 1U) & U32MASK;
        code_lo = (code_lo << 8) & U32MASK;
        code_hi = 0;
    }
    D4V_RC_RANGE_32(&c->st, 0) = range;
    D4V_RC_CODE_LO_32(&c->st, 0) = code_lo;
    D4V_RC_CODE_HI_32(&c->st, 0) = code_hi;
    D4V_RC_CARRY_CNT_32(&c->st, 0) = carry;
}

static void uha04_core4_range_apply_output_counts(dec4v_ctx *c)
{
    unsigned int total;
    unsigned int mid;
    unsigned int hi;
    unsigned int range;
    unsigned int width;
    unsigned int scaled;
    unsigned int code_lo;
    unsigned int code_hi;
    unsigned int carry;

    total = uha04_core4_load_range_slot(c, 0u);
    mid = uha04_core4_load_range_slot(c, 4u);
    hi = uha04_core4_load_range_slot(c, 8u);
    range = D4V_RC_RANGE_32(&c->st, 0);
    width = (hi - mid) & U32MASK;
    range = range / total;
    scaled = (mid * range) & U32MASK;
    range = (range * width) & U32MASK;
    code_lo = D4V_RC_CODE_LO_32(&c->st, 0);
    code_hi = D4V_RC_CODE_HI_32(&c->st, 0);
    {
        unsigned int sum;
        sum = (scaled + code_lo) & U32MASK;
        code_hi = (code_hi + ((sum < scaled) ? 1U : 0U)) & U32MASK;
        code_lo = sum;
    }
    carry = D4V_RC_CARRY_CNT_32(&c->st, 0);
    uha04_core4_range_shift_output(c, range, code_lo, code_hi, carry);
}

int uha04_core4_decode_ppm_window(dec4v_ctx *c, unsigned int a)
{
    unsigned int symbol;
    unsigned int win;
    unsigned int initial;
    unsigned int cls;
    unsigned int stream;
    unsigned int scores[5];
    unsigned int k;
    unsigned int best;
    unsigned int accepted;
    unsigned int i;
    unsigned char *e;
    unsigned short ws;

    symbol = a & 0xFFU;
    initial = d4v_t43431E[(unsigned int)D4V_CTX_B_45C67D_8(&c->st, 0)];
    cls = initial;
    win = (D4V_TBL_45AFB4_32(&c->st, 0) - D4V_TBL_45BA28_32(&c->st, 0)) & U32MASK;
    if (win >= 0x4B00UL)
        win = 0x3200U;
    if (D4V_TBL_436152_8(&c->st, 0) != 0
        && D4V_CTX_B_45C67F_8(&c->st, 0) != 0
        && D4V_TBL_45BA28_32(&c->st, 0) < D4V_TBL_45BA44_32(&c->st, 0)) {
        unsigned int quota;
        unsigned int gap;
        unsigned int scale;
        unsigned int bias;
        if (win > 0x100U)
            uha04_core4_ensure_input(c, (win - 0x100U) & U32MASK);
        for (i = 0; i < 0x14U; i++)
            D4V_TBL_45AF00_8(&c->st, i) = (uint32_t)D4V_TBL_45AF14_8(&c->st, i);
        stream = (D4V_IO_IN_PTR_32(&c->st, 0) + D4V_IO_IN_POS_32(&c->st, 0)) & U32MASK;
        if (win > 0x100U)
            win = uha04_core4_select_model_order(c, stream, (win - 0x100U) & U32MASK);
        scores[cls] = uha04_core4_score_predictor_candidate(c, stream, win, cls, 0xFFFFFFFFUL);
        for (k = 0; k <= 4U; k++) {
            unsigned int got;
            if (k == initial)
                continue;
            got = uha04_core4_score_predictor_candidate(c, stream, win, k, scores[cls]);
            scores[k] = got;
            if (got < scores[cls])
                cls = k;
        }
        quota = (scores[cls] / win) / 0x249U;
        if (quota >= 0x0AU)
            quota = 0x0AU;
        gap = (0x0AU - quota) & U32MASK;
        scale = (gap * 4U) & U32MASK;
        bias = (cls == 1U) ? 0x50U : 0x4BU;
        D4V_TBL_45AF30_32(&c->st, 0) = win;
        D4V_TBL_45AF28_32(&c->st, 0) = 0;
        scale = (bias - scale) & U32MASK;
        accepted = 0;
        if (cls != 0U && cls != 3U
            && (scale * (unsigned int)D4V_TBL_45AF00_32(&c->st, cls * 4U))
                > ((unsigned int)D4V_TBL_45AF00_32(&c->st, 0) << 6)) {
            accepted = uha04_core4_score_adaptive_order(c, stream, win, scores[cls], cls) & 0xFFU;
        } else {
            unsigned int span;
            unsigned int add;
            unsigned int thresh;
            int run_thresh;
            best = 1U;
            if (D4V_TBL_45AF08_32(&c->st, 0) > D4V_TBL_45AF04_32(&c->st, 0))
                best = 2U;
            if (D4V_TBL_45AF0C_32(&c->st, 0)
                > (unsigned int)D4V_TBL_45AF00_32(&c->st, best * 4U))
                best = 3U;
            run_thresh = 1;
            if (D4V_TBL_45AF10_32(&c->st, 0)
                > (unsigned int)D4V_TBL_45AF00_32(&c->st, best * 4U))
                best = 4U;
            else if (best == 3U)
                run_thresh = 0;
            if (run_thresh) {
                span = ((0x0AU - quota) * 4U) & U32MASK;
                add = (win >= 0x800U) ? 0x50U : 0x41U;
                thresh = ((span + add) * (unsigned int)D4V_TBL_45AF00_32(&c->st, 0)) & U32MASK;
                if (((unsigned int)D4V_TBL_45AF00_32(&c->st, best * 4U) << 6) > thresh)
                    accepted = uha04_core4_score_adaptive_order(c, stream, win,
                        scores[cls], best) & 0xFFU;
            }
        }
        if (accepted == 0U) {
            D4V_TBL_45AF28_32(&c->st, 0) = 0;
            D4V_TBL_45AF30_32(&c->st, 0) = 0;
        } else {
            cls = accepted;
            D4V_TBL_45AF30_32(&c->st, 0) = win;
            D4V_TBL_45AF28_32(&c->st, 0) = 0;
        }
    }
    if (symbol != 0xFFU && cls != (unsigned int)D4V_CTX_B_45C67D_8(&c->st, 0)) {
        e = c->st.g.bytes + ((D4V_TBL_459BA8 + symbol * 8U) - D4V_GLOBALS_BASE);
        ws = 0; memcpy(&ws, e + 6, 2);
        D4V_RSLOT_LO_32(&c->st, 0) = ws;
        ws = 0; memcpy(&ws, e, 2);
        D4V_RSLOT_MID_32(&c->st, 0) = ws;
        ws = 0; memcpy(&ws, e + 2, 2);
        D4V_RSLOT_HI_32(&c->st, 0) = ws;
        uha04_core4_range_apply_output_counts(c);
    }
    if (!(symbol != 0xFFU && cls == (unsigned int)D4V_CTX_B_45C67D_8(&c->st, 0))) {
        unsigned int decoded;
        decoded = cls & 0xFFU;
        D4V_RSLOT_MID_32(&c->st, 0) = decoded;
        D4V_RSLOT_HI_32(&c->st, 0) = (decoded + 1U) & U32MASK;
        D4V_RSLOT_LO_32(&c->st, 0) = 0x0AU;
        uha04_core4_range_apply_output_counts(c);
        if (decoded != (unsigned int)D4V_CTX_B_45C67D_8(&c->st, 0)) {
            D4V_CTX_B_45C67D_8(&c->st, 0) = (unsigned char)decoded;
            D4V_TBL_45AF3C_32(&c->st, 0) = d4v_t4342C4[decoded];
            D4V_TBL_45AF40_32(&c->st, 0) = d4v_t43429C[decoded];
            D4V_CTX_B_45C67A_8(&c->st, 0) = d4v_t434314[decoded];
            D4V_CTX_B_45C688_8(&c->st, 0) =
                (unsigned char)(decoded == 5U || decoded == 6U);
            D4V_TBL_45AF48_32(&c->st, 0) = 0;
            D4V_CTX_B_45C67B_8(&c->st, 0) = 0;
            D4V_CTX_B_45C679_8(&c->st, 0) = 0;
        }
    }
    win = (D4V_TBL_45BA28_32(&c->st, 0) + win) & U32MASK;
    D4V_TBL_45AF4C_32(&c->st, 0) = win;
    return (int)win;
}
