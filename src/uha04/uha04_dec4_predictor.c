/* Core-4 predictor selection, training and order scoring. */
#include "simd_kernels.h"
#define UHA04_CORE4_AUDIT_FAMILY ppm
#include "uha04_dec4_int.h"

/* APPEND */

/* ---- workers: S4b leaves (from draft_s4b.c) ---- */
void uha04_core4_select_predictor(dec4v_ctx *c)
{
    unsigned int t4 = 0;
    unsigned int t5 = 0;
    unsigned int t0 = 0;
    unsigned int t1 = 0;
    unsigned int t2 = 0;
    unsigned int t3 = 0;
    unsigned int t6 = 0;
    unsigned char *m;
    unsigned char cls;
    t4 = D4V_TBL_45AF28_32(&c->st, 0);
    t5 = D4V_TBL_45AF48_32(&c->st, 0);
    m = 0;
    if (D4V_CTX_B_45C67E_8(&c->st, 0) == 0
        && t4 < D4V_TBL_45AF30_32(&c->st, 0)) {
        unsigned int base;
        unsigned char *rec;
        t3 = t4 * 8U;
        t0 = D4V_TBL_45AF34_32(&c->st, 0);
        t4++;
        base = t0 + t3;
        rec = uha04_core4_resolve_model_address(c, (uint32_t)base);
        if (rec) {
            t1 = uha04_core4_load_pointer_u32(rec);
            t2 = rec[4];
            t3 = rec[5];
        } else {
            t1 = uha04_core4_load_u32(c, (uint32_t)base);
            t2 = (unsigned int)(*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(base + 4)));
            t3 = (unsigned int)(*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(base + 5)));
        }
        D4V_CTX_B_45C67B_8(&c->st, 0) = (unsigned char)t2;
        D4V_CTX_B_45C679_8(&c->st, 0) = (unsigned char)t3;
    } else {
        if (D4V_CTX_B_45C67D_8(&c->st, 0) < 7) {
            t3 = D4V_TBL_45192C_32(&c->st, 0);
            t1 = 0;
            t6 = D4V_TBL_451924_32(&c->st, 0);
            D4V_TBL_451D3C_32(&c->st, 0) = t1;
            D4V_TBL_451D40_32(&c->st, 0) = t3;
            t0 = t3 + t3;
            t1 = D4V_TBL_45AF38_32(&c->st, 0);
            t3 = D4V_TBL_451930_32(&c->st, 0);
            t1 -= t6;
            t0 -= t3;
            t1 &= 0x7FU;
            D4V_TBL_451D44_32(&c->st, 0) = t0;
            t3 = (uint32_t)D4V_TBL_451B3C_32(&c->st, t1 * 4);
            t0 = D4V_TBL_453574_32(&c->st, 0);
            D4V_TBL_45357C_32(&c->st, 0) = t3;
            D4V_TBL_453578_32(&c->st, 0) = t0;
            t0 = D4V_TBL_453570_32(&c->st, 0);
            t3 = D4V_TBL_453598_32(&c->st, 0);
            D4V_TBL_453574_32(&c->st, 0) = t0;
            t3 -= D4V_TBL_45356C_32(&c->st, 0);
            t0 = D4V_TBL_453580_32(&c->st, 0);
            D4V_TBL_453570_32(&c->st, 0) = t3;
            t3 = D4V_TBL_453598_32(&c->st, 0);
            t0 *= t3;
            D4V_TBL_45356C_32(&c->st, 0) = t3;
            t3 = D4V_TBL_453594_32(&c->st, 0);
            t3 <<= 4;
            t6 = D4V_TBL_453570_32(&c->st, 0);
            t0 += t3;
            t3 = D4V_TBL_453584_32(&c->st, 0);
            t3 *= t6;
            t6 = D4V_TBL_453574_32(&c->st, 0);
            t0 += t3;
            t3 = D4V_TBL_453588_32(&c->st, 0);
            t3 *= t6;
            t6 = D4V_TBL_453578_32(&c->st, 0);
            t0 += t3;
            t3 = D4V_TBL_45358C_32(&c->st, 0);
            t3 *= t6;
            t6 = D4V_TBL_45357C_32(&c->st, 0);
            t0 += t3;
            t3 = D4V_TBL_453590_32(&c->st, 0);
            t3 *= t6;
            t3 += t0;
            {
                unsigned int cf = 0;
                t0 = t3; /* 0x41E739a mov t0,t3 */
                t3 = (unsigned int)((int)t3 >> 31); /* 0x41E739b sar t3,1Fh */
                cf = t3 & 1U; /* CF out of shl t3,4 (0 or 1) */
                t3 <<= 4;
                t0 = t0 - t3 - cf;
                t0 = (unsigned int)((int)t0 >> 4);
            }
            D4V_TBL_451D48_32(&c->st, 0) = t0;
            t0 = (uint32_t)D4V_TBL_451B3C_32(&c->st, t1 * 4);
            t3 = D4V_TBL_451928_32(&c->st, 0);
            D4V_TBL_451D4C_32(&c->st, 0) = t0;
            t0 = D4V_TBL_45AF38_32(&c->st, 0);
            t0 -= t3;
            t0 &= 0x7FU;
            t0 = (uint32_t)D4V_TBL_451B3C_32(&c->st, t0 * 4);
            D4V_TBL_451D50_32(&c->st, 0) = t0;
            t0 = D4V_TBL_451920_32(&c->st, 0);
            t2 = D4V_TBL_45356C;
            m = c->st.g.bytes + (t2 - D4V_GLOBALS_BASE);
            t0 = (unsigned int)(uint32_t)D4V_TBL_451D3C_8(&c->st, t0 * 4UL);
            t1 = D4V_TBL_451920_32(&c->st, 0);
            D4V_CTX_B_45C679_8(&c->st, 0) = (unsigned char)t0;
            if (t1 >= 4) {
                t3 = (unsigned int)D4V_TBL_45192C_8(&c->st, 0);
                t0 = (t0 + t3) & 0xFFU;
                D4V_CTX_B_45C679_8(&c->st, 0) = (unsigned char)t0;
            }
            /* loc_41E79F */
            if (D4V_CTX_B_45C67D_8(&c->st, 0) != 5) {
                t1 = 0x2E7U; /* loc_41E81A */
            } else {
                t3 = (unsigned int)D4V_CTX_B_45C679_8(&c->st, 0);
                t3 = (t3 + 0x80U) & 0xFFU;
                t1 = 0x2E3U;
                D4V_CTX_B_45C679_8(&c->st, 0) = (unsigned char)t3;
            }
            if (uha04_core4_load_pointer_u32(m + 0x70) == 0)
                t1++;
            else if (uha04_core4_load_pointer_u32(m + 0x74) == 0)
                t1 += 2U;
            else if (uha04_core4_load_pointer_u32(m + 0x78) == 0)
                t1 += 3U;
        } else {
            t2 = t5 * 4U;
            t3 = t2;
            t2 <<= 5;
            t2 -= t3;
            t2 += D4V_TBL_45356C;
            m = 0;
            if (t2 >= D4V_GLOBALS_BASE && t2 <= D4V_GLOBALS_END - 0x7Cu)
                m = c->st.g.bytes + (t2 - D4V_GLOBALS_BASE);
            t3 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 4));
            t0 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 8));
            uha04_core4_store_record_u32(c, m, t2, (uint32_t)(t2 + 8), t3);
            t1 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)t2);
            t3 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x2C));
            uha04_core4_store_record_u32(c, m, t2, (uint32_t)(t2 + 0x0C), t0);
            t3 -= t1;
            uha04_core4_store_record_u32(c, m, t2, (uint32_t)(t2 + 4), t3);
            t0 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x2C));
            t3 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x14));
            t3 *= t0;
            uha04_core4_store_record_u32(c, m, t2, (uint32_t)t2, t0);
            t0 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x28));
            t0 <<= 4;
            t1 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 4));
            t0 += t3;
            t3 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x18));
            t3 *= t1;
            t6 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 8));
            t0 += t3;
            t3 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x1C));
            t3 *= t6;
            t1 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x0C));
            t0 += t3;
            t3 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x20));
            t3 *= t1;
            t6 = D4V_TBL_451934_32(&c->st, 0);
            t0 += t3;
            t3 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x24));
            t3 *= t6;
            t3 += t0;
            {
                unsigned int cf = 0;
                t0 = t3;
                t3 = (unsigned int)((int)t3 >> 31);
                cf = t3 & 1U; /* CF out of shl t3,4 */
                t3 <<= 4;
                t0 = t0 - t3 - cf;
                t0 = (unsigned int)((int)t0 >> 4);
            }
            D4V_TBL_451D3C_32(&c->st, 0) = t0;
            t3 = uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x5C));
            if (t3 <= uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x60))) {
                t3 = (unsigned int)D4V_TBL_451D3C_8(&c->st, 0); /* loc_41E901: low byte of dword just stored */
            } else {
                t3 = (unsigned int)(m ? m[0x28] : (*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(t2 + 0x28))));
            }
            /* loc_41E8C0 */
            D4V_CTX_B_45C679_8(&c->st, 0) = (unsigned char)t3;
            cls = D4V_CTX_B_45C67D_8(&c->st, 0);
            if (cls == 7) {
                t1 = (unsigned int)D4V_CTX_B_45C679_8(&c->st, 0);
                D4V_CTX_B_45C679_8(&c->st, 0) = (unsigned char)((t1 + 0x80U) & 0xFFU);
                t1 = (t5 + 0x2EBU) & U32MASK;
                if (uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x70U)) == 0)
                    t1 += 2U;
                else if (uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x74U)) == 0)
                    t1 += 4U;
                else if (uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x78U)) == 0)
                    t1 += 6U;
            } else if (cls == 8) {
                if (uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x70U)) != 0)
                    t1 = t5;
                else
                    t1 = 2U;
                t1 = (t1 + 0x2F3U) & U32MASK;
            } else {
                if (uha04_core4_load_record_u32(c, m, t2, (uint32_t)(t2 + 0x70U)) == 0)
                    t1 = 4U;
                else
                    t1 = t5;
                t1 = (t1 + 0x2F6U) & U32MASK;
            }
            D4V_CTX_B_45C67B_8(&c->st, 0) =
                (unsigned char)(*(unsigned char *)(void *)(uha04_core4_resolve_fixed_offset(c, 210780UL + t5)));
        }
        if (t4 < D4V_TBL_45AF30_32(&c->st, 0)) {
            unsigned char *rec;
            t3 = D4V_TBL_45AF34_32(&c->st, 0);
            t0 = t4 * 8U;
            t3 += t0;
            t2 = (unsigned int)D4V_CTX_B_45C67B_8(&c->st, 0);
            rec = uha04_core4_resolve_model_address(c, (uint32_t)t3);
            if (rec) {
                uha04_core4_store_pointer_u32(rec, t1);
                rec[4] = (unsigned char)t2;
                t2 = (unsigned int)D4V_CTX_B_45C679_8(&c->st, 0);
                t4++;
                rec[5] = (unsigned char)t2;
            } else {
                uha04_core4_store_u32(c, (uint32_t)t3, t1);
                (*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(t3 + 4))) = (unsigned char)t2;
                t2 = (unsigned int)D4V_CTX_B_45C679_8(&c->st, 0);
                t4++;
                (*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(t3 + 5))) = (unsigned char)t2;
            }
        }
    }
    D4V_TBL_45AF48_32(&c->st, 0) = t5;
    D4V_TBL_45AF28_32(&c->st, 0) = t4;
    D4V_TBL_45AF3C_32(&c->st, 0) = t1;
}

/* ---- sub_41E9F0 (lst 44378..45083, 706 lines) ----
 * Role hypothesis: predictor/model updater called per decoded symbol.
 * Two variants share one shape: order<=6 path (fixed 0x45356C model
 * base, ACCT-style [t1+30h..58h] accumulators via 44D920 weights,
 * min-rebalance of slots +34h..58h with 10-case switch on
 * [t1+14h..24h]) and order>=7 path (per-entry t3=45356C+AF48*124,
 * extra 435D50 [5Ch/60h] accumulators, zero-generation reset,
 * 451934/38 swap at order 9, order-7 [74h/78h] lane store).
 * Entry-live regs (first-use): al=sym (mov cl,al), dl=arg (stored to
 * var_18). Callers confirm: 0x417C52 (al=cl-sym, dl=old-al) and
 * 0x41E58A (al=bh-sym, dl=bl). High bytes of t2 on entry are garbage
 * (only cl is read before full-width overwrite); t3 callers zero it.
 * Frame: 5 pushes + sub esp,30h (var_44..var_18 locals).
 */
void uha04_core4_update_predictor(dec4v_ctx *c, unsigned int sym, unsigned int arg)
{
    unsigned int t0 = 0;
    unsigned int t1 = 0;
    unsigned int t2 = 0;
    unsigned int t3 = 0;
    unsigned int t4 = 0;
    unsigned int t5 = 0;
    unsigned int t6 = 0;
    unsigned int v20 = 0; /* var_20: signed symbol */
    unsigned int v24 = 0; /* var_24: sym - 45192C */
    unsigned int varg = 0; /* var_18: saved dl byte */
    unsigned int v1c = 0; /* var_1C temp */
    unsigned int v28 = 0; /* var_28 temp */
    unsigned int v2c = 0; /* var_2C temp */
    unsigned int va[6] = {0}; /* var_44,var_40,var_3C,var_38,var_34,var_30 */
    unsigned char *mlo; /* order<7 record at 0x45356C */
    unsigned char *mhi; /* order>=7 record, 124-byte stride */
    unsigned char *row; /* six rows at 0x451D54, stride 0x404 */
    t2 = sym & 0xFFU;
    varg = arg & 0xFFU;
    if (D4V_CTX_B_45C67E_8(&c->st, 0) == 0) {
        t0 = D4V_TBL_45AF28_32(&c->st, 0); /* loc_41EE46 */
        if (t0 < D4V_TBL_45AF30_32(&c->st, 0)) return;
    }
    /* loc_41EA0B */
    t3 = (unsigned int)D4V_CTX_B_45C67D_8(&c->st, 0);
    if (t3 < 7) {
    t1 = D4V_TBL_45356C;
    mlo = c->st.g.bytes + (t1 - D4V_GLOBALS_BASE);
    if (t3 != 6)
        t0 = (t2 & 0xFFU) - 0x80U;
    else
        t0 = (unsigned int)(int)(signed char)(t2 & 0xFFU);
    v20 = t0;
    t0 = v20;
    t6 = D4V_TBL_45192C_32(&c->st, 0);
    t0 -= t6;
    v24 = t0;
    t0 = (unsigned int)D4V_TBL_451D48_8(&c->st, 0);
    t0 = (t0 - (v20 & 0xFFU)) & 0xFFU;
    t0 = (unsigned int)(int)(signed char)(t0 & 0xFFU);
    t0 <<= 4;
    t3 = t0 & 0xFFFU;
    t2 = uha04_core4_load_pointer_u32(mlo + 0x30);
    t3 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t3 * 4);
    t4 = uha04_core4_load_pointer_u32(mlo);
    t2 += t3;
    t3 = (t0 - t4) & 0xFFFU;
    uha04_core4_store_pointer_u32(mlo + 0x30, t2);
    t5 = uha04_core4_load_pointer_u32(mlo + 0x34);
    t5 += (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t3 * 4);
    t3 = uha04_core4_load_pointer_u32(mlo);
    t3 += t0;
    uha04_core4_store_pointer_u32(mlo + 0x34, t5);
    t3 &= 0xFFFU;
    t6 = uha04_core4_load_pointer_u32(mlo + 0x38);
    t3 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t3 * 4);
    t2 = uha04_core4_load_pointer_u32(mlo + 4);
    t6 += t3;
    t3 = (t0 - t2) & 0xFFFU;
    uha04_core4_store_pointer_u32(mlo + 0x38, t6);
    t4 = uha04_core4_load_pointer_u32(mlo + 0x3C);
    t4 += (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t3 * 4);
    t3 = uha04_core4_load_pointer_u32(mlo + 4);
    t3 += t0;
    uha04_core4_store_pointer_u32(mlo + 0x3C, t4);
    t3 &= 0xFFFU;
    t5 = uha04_core4_load_pointer_u32(mlo + 0x40);
    t3 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t3 * 4);
    t6 = uha04_core4_load_pointer_u32(mlo + 8);
    t5 += t3;
    t3 = (t0 - t6) & 0xFFFU;
    uha04_core4_store_pointer_u32(mlo + 0x40, t5);
    t2 = uha04_core4_load_pointer_u32(mlo + 0x44);
    t2 += (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t3 * 4);
    t3 = uha04_core4_load_pointer_u32(mlo + 8);
    t3 += t0;
    uha04_core4_store_pointer_u32(mlo + 0x44, t2);
    t3 &= 0xFFFU;
    t4 = uha04_core4_load_pointer_u32(mlo + 0x48);
    t3 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t3 * 4);
    t5 = uha04_core4_load_pointer_u32(mlo + 0x0C);
    t4 += t3;
    t3 = (t0 - t5) & 0xFFFU;
    uha04_core4_store_pointer_u32(mlo + 0x48, t4);
    t6 = uha04_core4_load_pointer_u32(mlo + 0x4C);
    t6 += (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t3 * 4);
    t3 = uha04_core4_load_pointer_u32(mlo + 0x0C);
    t3 += t0;
    uha04_core4_store_pointer_u32(mlo + 0x4C, t6);
    t3 &= 0xFFFU;
    t2 = uha04_core4_load_pointer_u32(mlo + 0x50);
    t3 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t3 * 4);
    t4 = uha04_core4_load_pointer_u32(mlo + 0x10);
    t2 += t3;
    t3 = (t0 - t4) & 0xFFFU;
    uha04_core4_store_pointer_u32(mlo + 0x50, t2);
    t5 = uha04_core4_load_pointer_u32(mlo + 0x54);
    t3 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t3 * 4);
    t6 = uha04_core4_load_pointer_u32(mlo + 0x10);
    t5 += t3;
    t0 += t6;
    uha04_core4_store_pointer_u32(mlo + 0x54, t5);
    t0 &= 0xFFFU;
    t3 = uha04_core4_load_pointer_u32(mlo + 0x58);
    t3 += (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t0 * 4);
    t2 = uha04_core4_load_pointer_u32(mlo + 0x6C);
    uha04_core4_store_pointer_u32(mlo + 0x58, t3);
    t0 = v20 & 0xFFU;
    t3 = (unsigned int)mlo[0x28];
    t2++;
    t0 = (t0 - (t3 & 0xFFU)) & 0xFFU;
    uha04_core4_store_pointer_u32(mlo + 0x6C, t2);
    t0 = (unsigned int)(int)(signed char)(t0 & 0xFFU);
    uha04_core4_store_pointer_u32(mlo + 0x2C, t0);
    t0 = v20;
    t3 = (t3 & ~0xFF00U) | ((unsigned int)mlo[0x6C] << 8);
    uha04_core4_store_pointer_u32(mlo + 0x28, t0);
    if (((t3 >> 8) & 0xFU) == 0) {
    t2 = 1;
    t0 = t1 + 4;
    t4 = 0;
    t3 = uha04_core4_load_pointer_u32(mlo + 0x30);
    uha04_core4_store_pointer_u32(mlo + 0x30, t4);
    for (;;) { /* loc_41EB9B */
        t5 = uha04_core4_load_pointer_u32(mlo + (t0 - t1) + 0x30);
        if (t3 > t5) {
            t3 = t5;
            t4 = t2;
        }
        /* loc_41EBA6 */
        t0 += 4;
        t2++;
        uha04_core4_store_pointer_u32(mlo + (t0 - t1) + 0x2C, 0);
        if ((int)t2 < 0x0B) continue;
        break;
    }
    t4--;
    if (t4 <= 9) {
        switch (t4) {
        case 0: /* loc_41EBC3 */
            t6 = uha04_core4_load_pointer_u32(mlo + 0x14);
            if ((int)t6 <= (int)0xFFFFFFE0U) break;
            t0 = t6 - 1;
            uha04_core4_store_pointer_u32(mlo + 0x14, t0);
            break;
        case 1: /* loc_41EE6E */
            t4 = uha04_core4_load_pointer_u32(mlo + 0x14);
            if ((int)t4 >= 0x20) break;
            t5 = t4 + 1;
            uha04_core4_store_pointer_u32(mlo + 0x14, t5);
            break;
        case 2: /* loc_41EE85 */
            t3 = uha04_core4_load_pointer_u32(mlo + 0x18);
            if ((int)t3 <= (int)0xFFFFFFE0U) break;
            t2 = t3 - 1;
            uha04_core4_store_pointer_u32(mlo + 0x18, t2);
            break;
        case 3: /* loc_41EE9C */
            t6 = uha04_core4_load_pointer_u32(mlo + 0x18);
            if ((int)t6 >= 0x20) break;
            t0 = t6 + 1;
            uha04_core4_store_pointer_u32(mlo + 0x18, t0);
            break;
        case 4: /* loc_41EEB3 */
            t4 = uha04_core4_load_pointer_u32(mlo + 0x1C);
            if ((int)t4 <= (int)0xFFFFFFE0U) break;
            t5 = t4 - 1;
            uha04_core4_store_pointer_u32(mlo + 0x1C, t5);
            break;
        case 5: /* loc_41EECA */
            t3 = uha04_core4_load_pointer_u32(mlo + 0x1C);
            if ((int)t3 >= 0x20) break;
            t2 = t3 + 1;
            uha04_core4_store_pointer_u32(mlo + 0x1C, t2);
            break;
        case 6: /* loc_41EEE1 */
            t6 = uha04_core4_load_pointer_u32(mlo + 0x20);
            if ((int)t6 <= (int)0xFFFFFFE0U) break;
            t0 = t6 - 1;
            uha04_core4_store_pointer_u32(mlo + 0x20, t0);
            break;
        case 7: /* loc_41EEF8 */
            t4 = uha04_core4_load_pointer_u32(mlo + 0x20);
            if ((int)t4 >= 0x20) break;
            t5 = t4 + 1;
            uha04_core4_store_pointer_u32(mlo + 0x20, t5);
            break;
        case 8: /* loc_41EF0F */
            if ((int)uha04_core4_load_pointer_u32(mlo + 0x20) <= (int)0xFFFFFFE0U) break;
            uha04_core4_store_pointer_u32(mlo + 0x24, uha04_core4_load_pointer_u32(mlo + 0x24) - 1);
            break;
        case 9: /* loc_41EF21 */
            if ((int)uha04_core4_load_pointer_u32(mlo + 0x20) >= 0x20) break;
            uha04_core4_store_pointer_u32(mlo + 0x24, uha04_core4_load_pointer_u32(mlo + 0x24) + 1);
            break;
        }
    }
    }
    t0 = D4V_TBL_45AF38_32(&c->st, 0) & 0x7FU;
    t3 = v24;
    D4V_TBL_451B3C_32(&c->st, t0 * 4) = t3;
    t0 = D4V_TBL_451920_32(&c->st, 0);
    t3 = D4V_TBL_45AF38_32(&c->st, 0);
    if (((d4v_t434538[(unsigned int)(t0) & 0xFFU]) & t3) == 0) {
    t5 = 0xFFFFU;
    t4 = 2;
    t3 = 8;
    D4V_TBL_451924_32(&c->st, 0) = t4;
    D4V_TBL_451928_32(&c->st, 0) = t4;
    t0 = t4;
    for (;;) { /* loc_41EC19 */
        t2 = D4V_TBL_45AF38_32(&c->st, 0);
        t4 = t2 - 1;
        t6 = t4 - t0;
        t4 &= 0x7FU;
        t6 &= 0x7FU;
        t4 = (uint32_t)D4V_TBL_451B3C_32(&c->st, t4 * 4);
        t6 <<= 2;
        v1c = t4;
        t4 = (uint32_t)D4V_TBL_451B3C_32(&c->st, t6);
        t6 = v1c;
        t6 -= t4;
        t4 = t6 & 0xFFFU;
        t4 <<= 2;
        v2c = t4;
        t4 = t2 - t0;
        t4 &= 0x7FU;
        t4 <<= 2;
        v28 = t4;
        t4 = t2 & 0x7FU;
        t4 = (uint32_t)D4V_TBL_451B3C_32(&c->st, t4 * 4);
        v1c = t4;
        t4 = v28;
        t6 = v1c;
        t4 = (uint32_t)D4V_TBL_451B3C_32(&c->st, t4);
        t6 -= t4;
        t4 = t6 & 0xFFFU;
        t4 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t4 * 4);
        v1c = t4;
        t4 = v2c;
        t6 = v1c;
        t4 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t4);
        t2 -= 2;
        t6 += t4;
        t4 = t2 - t0;
        t2 &= 0x7FU;
        t4 &= 0x7FU;
        v1c = t6;
        t2 = (uint32_t)D4V_TBL_451B3C_32(&c->st, t2 * 4);
        t2 -= (uint32_t)D4V_TBL_451B3C_32(&c->st, t4 * 4);
        t2 &= 0xFFFU;
        t4 = v1c;
        t6 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t2 * 4);
        t2 = t4 + t6;
        t4 = (unsigned int)((uint32_t)(uint32_t)D4V_TBL_45193C_32(&c->st, t3) * 13UL & 0xFFFFFFFFUL);
        t4 >>= 4;
        t4 += t2;
        D4V_TBL_45193C_32(&c->st, t3) = t4;
        t6 = (uint32_t)D4V_TBL_45193C_32(&c->st, t3);
        t4 = D4V_TBL_451924_32(&c->st, 0);
        if (t6 < (unsigned int)(uint32_t)D4V_TBL_45193C_32(&c->st, t4 * 4))
            D4V_TBL_451924_32(&c->st, 0) = t0;
        /* loc_41ED05 */
        if (t2 < t5) {
            t5 = t2;
            D4V_TBL_451928_32(&c->st, 0) = t0;
        }
        /* loc_41ED10 */
        t0++;
        t3 += 4;
        if (t0 < 0x7CU) continue;
        break;
    }
    }
    t0 = v20;
    t0 -= D4V_TBL_451D3C_32(&c->st, 0);
    t2 = D4V_TBL_451D40_32(&c->st, 0);
    va[0] = t0;
    t0 = v20;
    t0 -= t2;
    t4 = D4V_TBL_451D44_32(&c->st, 0);
    va[1] = t0;
    t0 = v20;
    t0 -= t4;
    t5 = D4V_TBL_451D48_32(&c->st, 0);
    va[2] = t0;
    t0 = v20;
    t0 -= t5;
    t6 = D4V_TBL_451D4C_32(&c->st, 0);
    va[3] = t0;
    t0 = v24;
    t3 = D4V_TBL_451D50_32(&c->st, 0);
    t0 -= t6;
    t2 = 0;
    va[4] = t0;
    t0 = v24;
    D4V_TBL_451920_32(&c->st, 0) = t2;
    t0 -= t3;
    t4 = 0;
    va[5] = t0;
    t3 = 0;
    t0 = D4V_TBL_451D54;
    row = c->st.g.bytes + (t0 - D4V_GLOBALS_BASE);
    for (;;) { /* loc_41ED8B: 6 rows, stride 0x404 */
        t2 = D4V_TBL_45AF38_32(&c->st, 0) & 0xFFU;
        t6 = uha04_core4_load_pointer_u32(row + 0x400);
        t5 = uha04_core4_load_pointer_u32(row + t2 * 4);
        t6 -= t5;
        uha04_core4_store_pointer_u32(row + 0x400, t6);
        t5 = va[t4 >> 2];
        t5 &= 0x1FFU;
        t5 = d4v_t434550[(unsigned int)(t5) & 0x1FFU];
        uha04_core4_store_pointer_u32(row + t2 * 4, t5);
        t2 = t5;
        uha04_core4_store_pointer_u32(row + 0x400, uha04_core4_load_pointer_u32(row + 0x400) + t2);
        t5 = (unsigned int)((uint32_t)D4V_TBL_451920_32(&c->st, 0) * 0x404UL & 0xFFFFFFFFUL);
        t2 = uha04_core4_load_pointer_u32(row + 0x400);
        if ((int)t2 < (int)(uint32_t)D4V_TBL_452154_32(&c->st, t5))
            D4V_TBL_451920_32(&c->st, 0) = t3;
        t4 += 4;
        t3++;
        t0 += 0x404U;
        row += 0x404U;
        if ((int)t3 < 6) continue;
        break;
    }
    t0 = D4V_TBL_45192C_32(&c->st, 0);
    D4V_TBL_451930_32(&c->st, 0) = t0;
    t0 = v20;
    t3 = uha04_core4_load_pointer_u32(mlo + 0x70);
    D4V_TBL_45192C_32(&c->st, 0) = t0;
    t0 = 0;
    t3 <<= 8;
    t0 = varg;
    t2 = uha04_core4_load_pointer_u32(mlo + 0x74);
    t3 += t0;
    t0 = 0;
    uha04_core4_store_pointer_u32(mlo + 0x70, t3);
    t0 = varg;
    t2 <<= 8;
    t3 = d4v_t434D50[(unsigned int)(t0) & 0xFFU];
    t2 += t3;
    t3 = uha04_core4_load_pointer_u32(mlo + 0x78);
    uha04_core4_store_pointer_u32(mlo + 0x74, t2);
    t3 <<= 8;
    t0 = d4v_t435550[(unsigned int)(t0) & 0xFFU];
    t3 += t0;
    uha04_core4_store_pointer_u32(mlo + 0x78, t3);
    } else {
    t0 = D4V_TBL_45AF48_32(&c->st, 0);
    t0 <<= 2;
    t3 = t0;
    t0 <<= 5;
    t0 -= t3;
    t3 = D4V_TBL_45356C;
    t1 = D4V_TBL_45AF48_32(&c->st, 0);
    t3 += t0;
    t0 = (unsigned int)D4V_CTX_B_45C67B_8(&c->st, 0);
    (*(unsigned char *)(void *)(uha04_core4_resolve_fixed_offset(c, 210780UL + t1))) = (unsigned char)t0;
    if (D4V_CTX_B_45C67D_8(&c->st, 0) < 8)
        t0 = (t2 & 0xFFU) - 0x80U;
    else
        t0 = (unsigned int)(int)(signed char)(t2 & 0xFFU);
    mhi = 0;
    if (t3 >= D4V_GLOBALS_BASE && t3 <= D4V_GLOBALS_END - 0x7Cu)
        mhi = c->st.g.bytes + (t3 - D4V_GLOBALS_BASE);
    v20 = t0;
    t1 = v20 & 0xFFU;
    t0 = (unsigned int)D4V_TBL_451D3C_8(&c->st, 0);
    t0 = (t0 - (t1 & 0xFFU)) & 0xFFU;
    t0 = (unsigned int)(int)(signed char)(t0 & 0xFFU);
    t0 <<= 4;
    t2 = t0 & 0xFFFU;
    t1 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x30));
    t2 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t2 * 4);
    t4 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)t3);
    t1 += t2;
    t2 = (t0 - t4) & 0xFFFU;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x30), t1);
    t5 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x34));
    t5 += (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t2 * 4);
    t2 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)t3);
    t2 += t0;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x34), t5);
    t2 &= 0xFFFU;
    t6 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x38));
    t2 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t2 * 4);
    t1 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 4));
    t6 += t2;
    t2 = (t0 - t1) & 0xFFFU;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x38), t6);
    t4 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x3C));
    t4 += (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t2 * 4);
    t2 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 4));
    t2 += t0;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x3C), t4);
    t2 &= 0xFFFU;
    t5 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x40));
    t2 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t2 * 4);
    t6 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 8));
    t5 += t2;
    t2 = (t0 - t6) & 0xFFFU;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x40), t5);
    t1 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x44));
    t1 += (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t2 * 4);
    t2 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 8));
    t2 += t0;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x44), t1);
    t2 &= 0xFFFU;
    t4 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x48));
    t2 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t2 * 4);
    t5 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x0C));
    t4 += t2;
    t2 = (t0 - t5) & 0xFFFU;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x48), t4);
    t6 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x4C));
    t6 += (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t2 * 4);
    t2 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x0C));
    t2 += t0;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x4C), t6);
    t2 &= 0xFFFU;
    t1 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x50));
    t2 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t2 * 4);
    t1 += t2;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x50), t1);
    t2 = t0;
    t4 = D4V_TBL_451934_32(&c->st, 0);
    t2 = (t2 - t4) & 0xFFFU;
    t5 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x54));
    t5 += (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t2 * 4);
    t0 += t4;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x54), t5);
    t0 &= 0xFFFU;
    t2 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x58));
    t0 = (uint32_t)D4V_TBL_NEG_44D920_32(&c->st, t0 * 4);
    t2 += t0;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x58), t2);
    t2 = v20 & 0xFFU;
    t0 = (unsigned int)D4V_TBL_451D3C_8(&c->st, 0);
    t0 = (t0 - (t2 & 0xFFU)) & 0xFFU;
    t0 &= 0xFFU;
    t1 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x5C));
    t1 += d4v_t435D50[(unsigned int)(t0) & 0xFFU];
    t0 = (unsigned int)(mhi ? mhi[0x28] : (*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(t3 + 0x28))));
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x5C), t1);
    t0 = (t0 - (t2 & 0xFFU)) & 0xFFU;
    t0 &= 0xFFU;
    t4 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x60));
    t4 += d4v_t435D50[(unsigned int)(t0) & 0xFFU];
    t0 = t2 & 0xFFU;
    t0 = (t0 - ((unsigned int)(mhi ? mhi[0x28] : (*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(t3 + 0x28)))) & 0xFFU)) & 0xFFU;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x60), t4);
    t0 = (unsigned int)(int)(signed char)(t0 & 0xFFU);
    t5 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x6C));
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x2C), t0);
    t5++;
    D4V_TBL_451934_32(&c->st, 0) = t0;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x6C), t5);
    t0 = v20;
    t1 = (unsigned int)(mhi ? mhi[0x6C] : (*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(t3 + 0x6C))));
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x28), t0);
    if ((t1 & 0xFU) == 0) {
    t2 = 1;
    t0 = t3 + 4;
    t4 = 0;
    t1 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x30));
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x30), t4);
    for (;;) { /* loc_41F101 */
        t5 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t0 + 0x30));
        if (t1 > t5) {
            t1 = t5;
            t4 = t2;
        }
        /* loc_41F10C */
        t0 += 4;
        t2++;
        uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t0 + 0x2C), 0);
        if ((int)t2 < 0x0B) continue;
        break;
    }
    t4--;
    if (t4 <= 9) {
        switch (t4) {
        case 0: /* loc_41F129 */
            t6 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x14));
            if ((int)t6 <= (int)0xFFFFFFE0U) break;
            t0 = t6 - 1;
            uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x14), t0);
            break;
        case 1: /* loc_41F1D9 */
            t4 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x14));
            if ((int)t4 >= 0x20) break;
            t5 = t4 + 1;
            uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x14), t5);
            break;
        case 2: /* loc_41F1F0 */
            t2 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x18));
            if ((int)t2 <= (int)0xFFFFFFE0U) break;
            t1 = t2 - 1;
            uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x18), t1);
            break;
        case 3: /* loc_41F207 */
            t6 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x18));
            if ((int)t6 >= 0x20) break;
            t0 = t6 + 1;
            uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x18), t0);
            break;
        case 4: /* loc_41F21E */
            t4 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x1C));
            if ((int)t4 <= (int)0xFFFFFFE0U) break;
            t5 = t4 - 1;
            uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x1C), t5);
            break;
        case 5: /* loc_41F235 */
            t2 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x1C));
            if ((int)t2 >= 0x20) break;
            t1 = t2 + 1;
            uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x1C), t1);
            break;
        case 6: /* loc_41F24C */
            t6 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x20));
            if ((int)t6 <= (int)0xFFFFFFE0U) break;
            t0 = t6 - 1;
            uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x20), t0);
            break;
        case 7: /* loc_41F263 */
            t4 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x20));
            if ((int)t4 >= 0x20) break;
            t5 = t4 + 1;
            uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x20), t5);
            break;
        case 8: /* loc_41F27A */
            if ((int)uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x20)) <= (int)0xFFFFFFE0U) break;
            uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x24), uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x24)) - 1);
            break;
        case 9: /* loc_41F28C */
            if ((int)uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x20)) >= 0x20) break;
            uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x24), uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x24)) + 1);
            break;
        }
    }
    /* loc_41F137 (switch default: zero-generation reset) */
    if (((unsigned int)(mhi ? mhi[0x6C] : (*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(t3 + 0x6C)))) & 0xFFU) == 0) {
    t0 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x64));
    t2 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x5C));
    t2 -= t0;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x5C), t2);
    t1 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x60));
    t0 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x68));
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x64), t2);
    t1 -= t0;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x60), t1);
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x68), t1);
        }
    }
    if (D4V_CTX_B_45C67D_8(&c->st, 0) == 9) {
        t0 = D4V_TBL_451938_32(&c->st, 0);
        t2 = D4V_TBL_451934_32(&c->st, 0);
        D4V_TBL_451934_32(&c->st, 0) = t0;
        D4V_TBL_451938_32(&c->st, 0) = t2;
    }
    t2 = 0;
    t0 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x70));
    t2 = varg;
    t0 <<= 8;
    t0 += t2;
    t2 = (unsigned int)D4V_CTX_B_45C67D_8(&c->st, 0);
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x70), t0);
    if ((t2 & 0xFFU) != 7) return;
    t0 = 0;
    t1 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x74));
    t0 = varg;
    t1 <<= 8;
    t2 = d4v_t435150[(unsigned int)(t0) & 0xFFU];
    t1 += t2;
    t2 = uha04_core4_load_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x78));
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x74), t1);
    t2 <<= 8;
    t0 = d4v_t435950[(unsigned int)(t0) & 0xFFU];
    t2 += t0;
    uha04_core4_store_record_u32(c, mhi, t3, (uint32_t)(t3 + 0x78), t2);
    return; /* : add esp,30h; pops; retn */
    }
}

/* MORE */

/* ---- sub_41D480 (UHARC04.lst:42448-42514) -> uha04_core4_rescale_predictor_pair ----
 * Rescale the model pair: halve 32 dwords at 433B80[a<<9] (packed
 * 16-bit lanes: +0x10001, mask 0xFFFEFFFE, shr 1, cross-sum into t1),
 * then bump the 433B8C[a] word (shr 2, inc) and publish
 * 433B88[a] = (t1 + (word&0xFFFF)) low word. Entry-live: t0 only. */
/* Halve the 512-byte plane a<<9 in blk16, rounding each 16-bit lane up.
 * blk19[a] becomes (old>>2)+1. blk18[a] receives that value plus the
 * sum of the halved dwords, folded from its two halves. */
void uha04_core4_rescale_predictor_pair(dec4v_ctx *c, unsigned int a)
{
    unsigned int cursor;
    unsigned int end;
    unsigned int sum;
    unsigned int lo;
    unsigned int hi;
    unsigned int pair;
    unsigned int total;
    unsigned int folded;
    unsigned char *m;
    unsigned int plane;
    unsigned int at19;
    unsigned int at18;

    plane = (D4V_BLK_PTR_16_32(&c->st, 0) + ((a << 9) & U32MASK)) & U32MASK;
    m = 0;
    if (a < 96u)
        m = c->blk16 + (plane - c->blk16_base);
    cursor = plane;
    end = (plane + 0x200U) & U32MASK;
    sum = 0;
    while (cursor != end) {
        lo = uha04_core4_load_record_u32(c, m, plane, (uint32_t)cursor);
        hi = uha04_core4_load_record_u32(c, m, plane, (uint32_t)(cursor + 4));
        lo = (lo + 0x10001U) & U32MASK;
        hi = (hi + 0x10001U) & U32MASK;
        lo &= 0xFFFEFFFEUL;
        hi &= 0xFFFEFFFEUL;
        lo >>= 1;
        hi >>= 1;
        cursor = (cursor + 0x10U) & U32MASK;
        pair = (lo + hi) & U32MASK;
        uha04_core4_store_record_u32(c, m, plane, (uint32_t)(cursor - 0x0CU), hi);
        uha04_core4_store_record_u32(c, m, plane, (uint32_t)(cursor - 0x10U), lo);
        hi = uha04_core4_load_record_u32(c, m, plane, (uint32_t)(cursor - 4));
        lo = uha04_core4_load_record_u32(c, m, plane, (uint32_t)(cursor - 8));
        hi = (hi + 0x10001U) & U32MASK;
        lo = (lo + 0x10001U) & U32MASK;
        hi &= 0xFFFEFFFEUL;
        lo &= 0xFFFEFFFEUL;
        hi >>= 1;
        lo >>= 1;
        sum = (sum + pair) & U32MASK;
        pair = (lo + hi) & U32MASK;
        uha04_core4_store_record_u32(c, m, plane, (uint32_t)(cursor - 4), hi);
        sum = (sum + pair) & U32MASK;
        uha04_core4_store_record_u32(c, m, plane, (uint32_t)(cursor - 8), lo);
    }
    at19 = (D4V_BLK_PTR_19_32(&c->st, 0) + a * 2U) & U32MASK;
    total = uha04_core4_load_block_or_arena_u16(c, c->blk19, c->blk19_base, 0xC0u, at19);
    total = ((total >> 2) + 1U) & U32MASK;
    uha04_core4_store_block_or_arena_u16(c, c->blk19, c->blk19_base, 0xC0u, at19, total & 0xFFFFUL);
    folded = ((sum & 0xFFFFUL) + (sum >> 16) + (total & 0xFFFFUL)) & U32MASK;
    at18 = (D4V_BLK_PTR_18_32(&c->st, 0) + a * 2U) & U32MASK;
    uha04_core4_store_block_or_arena_u16(c, c->blk18, c->blk18_base, 0xC0u, at18, folded & 0xFFFFUL);
}


/* sub_41E5F0 (UHARC04.lst:44053-44077).
 * Role: reset the small model tables: fill 0x1E40 bytes at 0x451920
 * with 0, set dword_451928 = 2, and store -1 into the three dwords of
 * each of 4 entries stepping 0x7C over 0x453560+{0x7C..0x1F0}.
 * Entry-live regs: none (t1/t0/t3/t2 all set from immediates
 * before first use at 0x41E5F3-0x41E5FF).
 * Frame: no locals; pushes t1/t2/t3 only.
 * Deviation: void return; the original retn leaves garbage t0 = 0x1F0.
 */
void uha04_core4_reset_predictor_tables(dec4v_ctx *c)
{
    unsigned int off;

    uha04_core4_fill_arena_bytes(c, 0x1E40U, D4V_TBL_451920, 0U);
    D4V_TBL_451928_32(&c->st, 0) = 2;
    off = 0;
    do {
        off = (off + 0x7CU) & U32MASK;
        D4V_TBL_453560_32(&c->st, off) = 0xFFFFFFFFUL;
        D4V_TBL_453564_32(&c->st, off) = 0xFFFFFFFFUL;
        D4V_TBL_453568_32(&c->st, off) = 0xFFFFFFFFUL;
    } while (off != 0x1F0U);
}
