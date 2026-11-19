/* Core-4 input range coder and initial LZP trigger decoding. */
#include "uha04_dec4_int.h"

/* ---- range coder reset (sub_426F70) ----
 * NOTE: the 417DA0 decode driver calls sub_426F30, not this; 426F70
 * belongs to the 41CE30 block-driver path. Kept for reference. */
void uha04_core4_range_reset_output(dec4v_ctx *c) /* range reset (orig d4v_426f70) */
{
    D4V_RC_CODE_LO_32(&c->st, 0) = 0;
    D4V_RC_CODE_HI_32(&c->st, 0) = 0;
    D4V_RC_CARRY_CNT_32(&c->st, 0) = 0;
    D4V_RC_PENDING_B_32(&c->st, 0) = 0;
    D4V_RC_RANGE_32(&c->st, 0) = 0xFFFFFFFFUL;
}

/* ---- range prime (sub_426F30): 45D0B8 = 0, 45D0BC = 0xFFFFFFFF, then
 * fold 5 input bytes big-endian into 45D0B8 (the decode code register).
 * Entry regs: none. */
void uha04_core4_range_init(dec4v_ctx *c) /* range prime: 5 bytes BE (orig d4v_426f30) */
{
    unsigned int i;
    unsigned int byte;
    unsigned int code;
    D4V_RC_CODE_32(&c->st, 0) = 0;
    D4V_RC_RANGE_32(&c->st, 0) = 0xFFFFFFFFUL;
    code = 0;
    for (i = 0; i < 5; i++) { /* loc_426F45 */
        byte = 0;
        byte = uha04_core4_read_byte(c) & 0xFFU;
        code = D4V_RC_CODE_32(&c->st, 0);
        code = ((code << 8) | byte) & 0xFFFFFFFFUL;
        D4V_RC_CODE_32(&c->st, 0) = code;
    }
}

/* Range renormalize: while *prange < 0x1000000, shift in one byte.
 * Callers keep code/range in locals and store back to
 * D4V_RC_CODE/D4V_RC_RANGE after. (3 sites in uha04_core4_decode_lzp_trigger.) */
static void uha04_core4_range_renormalize(dec4v_ctx *c, unsigned int *pcode, unsigned int *prange)
{
    while (*prange < 0x1000000UL) {
        unsigned int b = uha04_core4_read_byte(c);
        *pcode = ((*pcode << 8) | (b & 0xFFU)) & 0xFFFFFFFFUL;
        *prange = (*prange << 8) & 0xFFFFFFFFUL;
    }
}

/* Range renormalize preserving caller byte register (goto-style sites).
 * pcode and prange are locals (e_ecx/e_edx or t2/t3); pbyte is the
 * caller register (e_eax/t0) clobbered with the last byte read. */
void uha04_core4_range_renormalize_with_byte(dec4v_ctx *c, unsigned int *pcode, unsigned int *prange, unsigned int *pbyte)
{
    while (*prange < 0x1000000UL) {
        *pbyte = uha04_core4_read_byte(c) & 0xFFU;
        *pcode = ((*pcode << 8) | *pbyte) & 0xFFFFFFFFUL;
        *prange = (*prange << 8) & 0xFFFFFFFFUL;
    }
}

/* ---- range reader init (sub_41F2A0) ----
 * Entry t4 = 0x45AF68 area base (constant; the second half sets it
 * explicitly and the first half uses the same [t0+4]/[t0+8] shape). */
void uha04_core4_decode_lzp_trigger(dec4v_ctx *c) /* range reader init + primer (orig d4v_41f2a0) */
{
    unsigned int rem;
    unsigned int divisor;
    unsigned int val;
    unsigned int dividend;
    unsigned int prefix_sum;
    unsigned int slot_base = D4V_RSLOT_LO;
    unsigned int saved_two;
    unsigned int counter;
    rem = 2; divisor = 2;
    D4V_RSLOT_LO_32(&c->st, 0) = rem;
    val = D4V_RC_RANGE_32(&c->st, 0);
    rem = 0;
    dividend = val; val = dividend / divisor;
    rem = 0;
    D4V_RC_RANGE_32(&c->st, 0) = val;
    divisor = val;
    val = D4V_RC_CODE_32(&c->st, 0);
    dividend = val; val = divisor ? dividend / divisor : 0; rem = divisor ? dividend % divisor : 0;
    dividend = val;
    D4V_CTX_B_45C67F_8(&c->st, 0) = (unsigned char)dividend;
    val = dividend;
    D4V_RSLOT_MID_32(&c->st, 0) = val;
    val = dividend + 1;
    D4V_RSLOT_HI_32(&c->st, 0) = val;
    val = slot_base;
    rem = uha04_core4_load_range_slot(c, 8u);
    val = uha04_core4_load_range_slot(c, 4u);
    divisor = D4V_RC_RANGE_32(&c->st, 0);
    rem = rem - val;
    val = val * divisor;
    rem = rem * divisor;
    divisor = D4V_RC_CODE_32(&c->st, 0);
    divisor = divisor - val;
    uha04_core4_range_renormalize(c, &divisor, &rem);
    D4V_RC_CODE_32(&c->st, 0) = divisor;
    D4V_RC_RANGE_32(&c->st, 0) = rem;
    if (D4V_CTX_B_45C67F_8(&c->st, 0))
        return;
    divisor = 0;
    counter = 0;
    slot_base = D4V_RSLOT_LO;
    saved_two = 2;
    for (;;) {
        dividend = 0x800;
        D4V_RSLOT_LO_32(&c->st, 0) = dividend;
        divisor = dividend;
        dividend = 0;
        val = D4V_RC_RANGE_32(&c->st, 0);
        rem = 0;
        dividend = val; val = dividend / divisor;
        D4V_RC_RANGE_32(&c->st, 0) = val;
        divisor = val;
        val = D4V_RC_CODE_32(&c->st, 0);
        dividend = val; val = divisor ? dividend / divisor : 0;
        dividend = val & 0xFFFFU;
        D4V_RSLOT_MID_32(&c->st, 0) = dividend;
        val = dividend + 1;
        D4V_RSLOT_HI_32(&c->st, 0) = val;
        val = slot_base;
        rem = uha04_core4_load_range_slot(c, 8u);
        val = uha04_core4_load_range_slot(c, 4u);
        divisor = D4V_RC_RANGE_32(&c->st, 0);
        rem = rem - val;
        val = val * divisor;
        rem = rem * divisor;
        divisor = D4V_RC_CODE_32(&c->st, 0);
        divisor = divisor - val;
        uha04_core4_range_renormalize(c, &divisor, &rem);
        D4V_RC_CODE_32(&c->st, 0) = divisor;
        D4V_RC_RANGE_32(&c->st, 0) = rem;
        {
            unsigned int cnt8 = counter & 0xFFU;
            val = counter;
            prefix_sum = D4V_PREFIX_SUM_TMP_32(&c->st, 0);
            D4V_RSLOT_LO_32(&c->st, 0) = saved_two;
            val = val + 0x0BU;
            dividend = (dividend << cnt8) & 0xFFFFFFFFUL;
            counter = val;
            prefix_sum = prefix_sum + dividend;
            divisor = saved_two;
            D4V_PREFIX_SUM_TMP_32(&c->st, 0) = prefix_sum;
        }
        dividend = 0;
        val = D4V_RC_RANGE_32(&c->st, 0);
        rem = 0;
        dividend = val; val = divisor ? dividend / divisor : 0;
        D4V_RC_RANGE_32(&c->st, 0) = val;
        divisor = val;
        val = D4V_RC_CODE_32(&c->st, 0);
        dividend = val; val = divisor ? dividend / divisor : 0;
        dividend = val & 0xFFFFU;
        D4V_RSLOT_MID_32(&c->st, 0) = dividend;
        val = dividend + 1;
        D4V_RSLOT_HI_32(&c->st, 0) = val;
        val = slot_base;
        rem = uha04_core4_load_range_slot(c, 8u);
        val = uha04_core4_load_range_slot(c, 4u);
        divisor = D4V_RC_RANGE_32(&c->st, 0);
        rem = rem - val;
        val = val * divisor;
        rem = rem * divisor;
        divisor = D4V_RC_CODE_32(&c->st, 0);
        divisor = divisor - val;
        uha04_core4_range_renormalize(c, &divisor, &rem);
        D4V_RC_CODE_32(&c->st, 0) = divisor;
        D4V_RC_RANGE_32(&c->st, 0) = rem;
        if (!dividend) break;
    }
    D4V_LZP_TRIGGER_32(&c->st, 0) = D4V_PREFIX_SUM_TMP_32(&c->st, 0);
}
