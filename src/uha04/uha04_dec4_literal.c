/* Core-4 PPM literal decoding and symbol commit. */
#include "simd_kernels.h"
#define UHA04_CORE4_AUDIT_FAMILY ppm
#include "uha04_dec4_int.h"


/* Emit the symbol chosen in stk[0x24] and advance the dictionary. */
static void uha04_core4_commit_ppm_symbol(dec4v_ctx *c, unsigned char *stk)
{
    unsigned int sym;
    sym = stk[0x24];
    uha04_core4_update_ppm_long_list(c, sym);
    if (D4V_CTX_B_45C68B_8(&c->st, 0) != 0)
        uha04_core4_update_ppm_short_list(c, sym);
    if (D4V_CTX_B_45C680_8(&c->st, 0) != 0)
        uha04_core4_rescale_ppm_orders(c, sym);
    if (stk[0x28] != 0) {
        unsigned int adj;
        unsigned int scaled;
        adj = (sym - (unsigned)D4V_CTX_B_45C679_8(&c->st, 0)) & 0xFFu;
        if (D4V_CTX_B_45C67B_8(&c->st, 0) != 0)
            adj = (0u - adj) & 0xFFu;
        D4V_CTX_B_45C68A_8(&c->st, 0) = 0;
        uha04_core4_update_predictor_price(c, D4V_TBL_45AF3C_32(&c->st, 0),
            (unsigned)D4V_CTX_B_45C67D_8(&c->st, 0) + 0x302u, adj);
        if (D4V_CTX_B_45C68D_8(&c->st, 0) != 0)
            D4V_TBL_45AF88_32(&c->st, 0) += D4V_TBL_45AF8C_32(&c->st, 0);
        scaled = D4V_TBL_45AF84_32(&c->st, 0);
        scaled = ((scaled << 5) - scaled) >> 5;
        D4V_TBL_45AF84_32(&c->st, 0) = scaled + D4V_TBL_45AF88_32(&c->st, 0);
    }
    while (1) {
        unsigned int b;
        unsigned int slot;
        b = (D4V_CTX_B_45C690_8(&c->st, 0) - 1u) & 0xFFu;
        D4V_CTX_B_45C690_8(&c->st, 0) = (unsigned char)b;
        if (b == 0xFFu)
            break;
        slot = (uint32_t)D4V_TBL_45AF50_8(&c->st, b) & 0xFFu;
        D4V_TBL_45AFA4_32(&c->st, 0) = (uint32_t)D4V_TBL_458778_32(&c->st, b * 4u);
        uha04_core4_update_ppm_order(c, slot, (uint32_t)D4V_TBL_458788_32(&c->st, b * 4u));
    }
    uha04_core4_emit_ppm_translated_symbol(c, sym, 1u);
    uha04_core4_update_ppm_history(c, sym, 1u);
    {
        unsigned int ptr;
        unsigned int cur;
        ptr = D4V_BLK_PTR_00_DICT_32(&c->st, 0);
        cur = D4V_DICT_CURSOR_32(&c->st, 0);
        c->blk00_dict[(ptr + cur) - c->blk00_base] = (unsigned char)sym;
        if (cur < 0x100u)
            c->blk00_dict[(cur + D4V_DICT_SIZE_32(&c->st, 0) + ptr) - c->blk00_base] =
                (unsigned char)sym;
        cur = D4V_DICT_CURSOR_32(&c->st, 0);
        D4V_DICT_CURSOR_32(&c->st, 0) =
            (cur + 1u) & D4V_DICT_MASK_32(&c->st, 0);
    }
}

/* ---- worker: per-symbol PPM (from draft_418830.c) ---- */
void uha04_core4_decode_ppm_literal(dec4v_ctx *c, unsigned int a_eax)
{
    unsigned int e_eax = 0, e_ebx = 0, e_ecx = 0, e_edx = 0, e_esi = 0, e_edi = 0, e_ebp = 0;
    unsigned int f_cf = 0, f_zf = 0, f_sf = 0, f_of = 0;
    unsigned UHI64 d4v_q = 0;
    UHI64 d4v_n = 0;
    unsigned char stk[0x50] = {0};
    unsigned char *p2 = 0; /* 20-byte blk02 entry while e_ebp holds it */
    unsigned char *n1 = 0; /* 32-byte blk01 node while e_ebx holds it */
    unsigned char *sc = 0; /* blkord slot returned by uha04_core4_score_ppm_orders */
    (void)a_eax; /* dead at entry: overwritten at / */
    f_cf = f_zf = f_sf = f_of = 0u;
    /* prologue: push t1,t2,t3,t4,t5,t6; sub esp,0x50 (frame 0x68) */
    stk[0x30] = (unsigned char)D4V_CTX_B_45C67F_8(&c->st, 0);
    stk[0x20] = 1;
    if (D4V_CTX_B_45C68E_8(&c->st, 0) == 2) {
        unsigned int r0;
        unsigned int r1;
        r0 = D4V_SHIFT_R0_32(&c->st, 0);
        r1 = D4V_SHIFT_R1_32(&c->st, 0);
        D4V_TBL_45AFC4_32(&c->st, 0) = ((r0 >> 8) & 0xFFu)
            + ((r0 >> 16) & 0xFF00u)
            + ((r1 << 8) & 0xFF0000u)
            + (r1 & 0xFF000000u);
    } else
        D4V_TBL_45AFC4_32(&c->st, 0) = D4V_SHIFT_R0_32(&c->st, 0);
    {
        unsigned int word;
        unsigned int low;
        unsigned int slot;
        word = D4V_TBL_45AFC4_32(&c->st, 0);
        D4V_TBL_45AFAC_32(&c->st, 0) = ((word >> 13) ^ word) & 0x7FFFu;
        low = word & 0xFFFFu;
        D4V_TBL_45AFBC_32(&c->st, 0) = low;
        D4V_CTX_B_45C68F_8(&c->st, 0) = 0;
        D4V_CTX_B_45C683_8(&c->st, 0) = 0;
        D4V_CTX_B_45C687_8(&c->st, 0) = 0;
        D4V_CTX_B_45C685_8(&c->st, 0) = 0;
        D4V_CTX_B_45C68D_8(&c->st, 0) = 0;
        D4V_CTX_B_45C68B_8(&c->st, 0) = 0;
        D4V_CTX_B_45C680_8(&c->st, 0) = 0;
        D4V_CTX_B_45C684_8(&c->st, 0) = 0;
        D4V_CTX_B_45C68A_8(&c->st, 0) = 0;
        D4V_CTX_B_45C690_8(&c->st, 0) = 0;
        D4V_CTX_B_45C693_8(&c->st, 0) = 0;
        D4V_TBL_45AF88_32(&c->st, 0) = 0;
        D4V_TBL_45AF8C_32(&c->st, 0) = 0;
        slot = low * 20u;
        e_ebp = D4V_BLK_PTR_02_32(&c->st, 0) + slot;
        p2 = c->blk02 + (e_ebp - c->blk02_base);
        e_esi = D4V_TBL_45BA40_32(&c->st, 0);
        if (e_esi != 0) {
            D4V_TBL_45BA40_32(&c->st, 0) = 0;
            D4V_CTX_B_45C65E_8(&c->st, 0) = c->blk00_dict[e_esi - c->blk00_base];
            D4V_CTX_B_45C68A_8(&c->st, 0) = 1;
        }
        if (D4V_TBL_45AF98_32(&c->st, 0) > 1u
            || ((D4V_TBL_45AF7C_8(&c->st, 0) - 2u) & 0xFFu) <= 2u) {
            unsigned int rem;
            e_ecx = D4V_TBL_45AF7C_32(&c->st, 0);
            e_ebx = e_ecx;
            if (e_ecx <= 4u) {
                rem = D4V_TBL_45AF38_32(&c->st, 0) % e_ecx;
                e_ebx = d4v_t433B90[e_ecx] + rem;
            }
            if (e_ecx <= 0x10u) {
                rem = D4V_TBL_45AF38_32(&c->st, 0) % e_ecx;
                e_ecx = d4v_t433BA4[e_ecx] + rem;
            }
            D4V_TBL_45AFA0_32(&c->st, 0) = D4V_TBL_45B5F4 + (e_ebx << 2);
            D4V_TBL_45AF78_32(&c->st, 0) = D4V_TBL_45AFD8 + (e_ecx << 2);
        }
    }
    if (stk[0x30] != 0) {
        unsigned int a;
        unsigned int b;
        a = D4V_TBL_459BA0_32(&c->st, 0);
        b = D4V_TBL_459BA4_32(&c->st, 0);
        if (D4V_CTX_B_45C688_8(&c->st, 0) == 0)
            stk[0x30] = (unsigned char)(a < b);
        else
            stk[0x30] = (unsigned char)((a * 31u) < (b << 5));
    }
    {
        unsigned int bit;
        if (D4V_CTX_B_45C67D_8(&c->st, 0) == 0)
            bit = 0;
        else if (D4V_TBL_45AF98_32(&c->st, 0) <= 4u)
            bit = 1;
        else if (uha04_core4_load_pointer_u32(c->st.g.bytes + (D4V_TBL_45AFA0_32(&c->st, 0) - D4V_GLOBALS_BASE)) <= 0x3FEu)
            bit = 1;
        else
            bit = 0;
        stk[0x4C] = (unsigned char)bit;
        if (stk[0x30] == 0 || bit == 0)
            bit = 0;
        else
            bit = 1;
        stk[0x28] = (unsigned char)bit;
        if (bit != 0 && D4V_TBL_45AF60_32(&c->st, 0) < D4V_TBL_45AF84_32(&c->st, 0))
            stk[0x1C] = 1;
        else
            stk[0x1C] = 0;
    }
    e_eax = D4V_TBL_45AFAC_32(&c->st, 0) << 5;
    e_edi = D4V_TBL_45AFC4_32(&c->st, 0);
    {
        unsigned int found;
        found = 0;
        while (1) {
            unsigned int key;
            e_ebx = D4V_BLK_PTR_01_32(&c->st, 0) + e_eax;
            n1 = c->blk01 + (e_ebx - c->blk01_base);
            if (n1[0] == 0) {
                D4V_TBL_45AFAC_16(&c->st, 0x2u) =
                    (unsigned)((D4V_TBL_45AFAC_16(&c->st, 0x2u) + 4u) & 0xFFFFu);
                break;
            }
            key = n1[0x1C] | ((unsigned)n1[0x1D] << 8)
                | ((unsigned)n1[0x1E] << 16) | ((unsigned)n1[0x1F] << 24);
            if (key != e_edi) {
                e_eax += 0x100000u;
                D4V_TBL_45AFAC_32(&c->st, 0) += 0x8000u;
                if (D4V_TBL_45AFAC_32(&c->st, 0) < 0x40000u)
                    continue;
                break;
            }
            D4V_CTX_B_45C692_8(&c->st, 0) = 0xFFu;
            D4V_TBL_45AF9C_32(&c->st, 0) = (unsigned)n1[0] + (unsigned)n1[1];
            e_eax = 1;
            while (1) {
                unsigned int b;
                e_ecx = e_eax;
                b = n1[e_ecx + 1];
                e_eax += 1u;
                e_edx = b;
                if (b == 0)
                    break;
                D4V_TBL_45AF9C_32(&c->st, 0) += b;
                if (e_eax >= 0xDu)
                    break;
            }
            found = 1;
            break;
        }
        if (found && (D4V_TBL_45AFC0_32(&c->st, 0) != 0u
            || D4V_TBL_45BA24_32(&c->st, 0) > D4V_TBL_45AFD0_32(&c->st, 0)
            || D4V_TBL_45AF98_32(&c->st, 0) <= 1u
            || uha04_core4_load_pointer_u32(c->st.g.bytes + (D4V_TBL_45AFA0_32(&c->st, 0) - D4V_GLOBALS_BASE)) <= 0x3FEu
            || uha04_core4_load_pointer_u32(c->st.g.bytes + (D4V_TBL_45AF78_32(&c->st, 0) - D4V_GLOBALS_BASE)) <= 0u))
            {
        unsigned int go_on;
        go_on = 1;
 e_eax = ((e_eax & ~0xFFu) | (n1[0x1B])); e_eax = ((e_eax & ~0xFFu) | ((((((e_eax & 0xFFu)) & (0x3Fu))) & 0xFFu)));
    ;
    if (((e_eax & 0xFFu) < 0x8u) && (p2[0] != 0u)) {
        e_eax = ((e_eax) & (0xFFu)); e_edx = (0x3E0u); e_eax = ((e_eax) << 5); e_edx = ((e_edx) - (e_eax)); e_eax = (e_edx); e_edx = (0u);
        e_edx = ((e_edx & ~0xFFu) | (p2[1]));
        d4v_q = ((UHI64)(int)(e_edx)) * ((UHI64)(int)(e_eax));
        e_edx = (unsigned)d4v_q  ;
        e_ecx = (0u); e_ecx = ((e_ecx & ~0xFFu) | (p2[0x12])); e_eax = (e_edx); e_edx = ((unsigned)((int)(e_edx) >> 31));
        d4v_n = (((UHI64)(int)e_edx << 32) + (UHI64)e_eax);
        e_eax = (unsigned)(int)(d4v_n / ((UHI64)(int)(e_ecx)));
        e_edx = (unsigned)(int)(d4v_n % ((UHI64)(int)(e_ecx))) ;
        e_ecx = (e_eax); e_eax = (0u); e_esi = (D4V_TBL_45AF9C_32(&c->st, 0)); e_eax = ((e_eax & ~0xFFu) | (n1[1])); e_edx = (0u); e_eax = ((e_eax) << 10);
        d4v_q = (((unsigned UHI64)e_edx << 32) | e_eax) ;
        e_eax = (unsigned)(d4v_q / ((unsigned UHI64)(e_esi)));
        e_edx = (unsigned)(d4v_q % ((unsigned UHI64)(e_esi))) ;
        if ((e_ecx) > (e_eax))
            go_on = 0;
    }
    if (go_on) {
    e_eax = ((e_eax & ~0xFFu) | (0x1u)); e_edi = (D4V_SP); D4V_CTX_B_45C68F_8(&c->st, 0) = ((e_eax & 0xFFu)); e_eax = (D4V_TBL_45AF9C_32(&c->st, 0)); e_esi = (0x4150DBu);
    D4V_TBL_45AFB8_32(&c->st, 0) = (e_eax); e_eax = ((e_eax & ~(0xFFu << 8)) | ((D4V_CTX_B_45C68A_8(&c->st, 0)) << 8));
     stk[0x00] = 1u; stk[0x01] = 1u; stk[0x02] = 1u; stk[0x03] = 1u; stk[0x04] = 1u; stk[0x05] = 1u; stk[0x06] = 1u; stk[0x07] = 1u; stk[0x08] = 1u; stk[0x09] = 1u; stk[0x0A] = 1u; stk[0x0B] = 1u; stk[0x0C] = 1u;
    e_esi += 13u; e_edi += 13u;
    /* above: movsd x3 + movsb: 13 code-const 0x01 bytes (e_esi was ) to stk[0x00..0x0C]; UNCERTAIN(src-bytes): inferred from 01 01 opcode display */
    ;
    if (D4V_CTX_B_45C68A_8(&c->st, 0) != 0) {
        unsigned int i;
        stk[0x34] = D4V_CTX_B_45C65E_8(&c->st, 0);
        i = 0;
        while (i < 0xDu) {
            unsigned int lenb;
            e_ecx = i;
            lenb = n1[i + 1];
            if (lenb == 0u)
                break;
            if (n1[i + 0xEu] == stk[0x34]) {
                stk[i] = 0;
                D4V_TBL_45AFB8_32(&c->st, 0) -= lenb;
                break;
            }
            i++;
        }
    }
    {
        unsigned int to_aa7;
        to_aa7 = 1;
        if ((unsigned)n1[0] < D4V_TBL_45AFB8_32(&c->st, 0)) {
            e_eax = ((e_eax & ~0xFFu) | (stk[0x28])); D4V_CTX_B_45C683_8(&c->st, 0) = ((e_eax & 0xFFu)); e_eax = ((e_eax & ~(0xFFu << 8)) | ((stk[0x1C]) << 8));
            e_eax = ((e_eax & ~0xFFu) | (((((((((((e_eax >> 8) & 0xFFu)) & (((e_eax >> 8) & 0xFFu)))) & 0xFFu) == 0u) )) & 0xFFu))); D4V_CTX_B_45C68F_8(&c->st, 0) = ((e_eax & 0xFFu));
            if ((e_eax & 0xFFu) != 0u) {
            if (n1[0] == 0x1u
        && (n1[1] | ((unsigned)n1[2] << 8) | ((unsigned)n1[3] << 16) | ((unsigned)n1[4] << 24)) < 0x50u) {
        unsigned int idx;
        unsigned int add;
        idx = d4v_t433E8C[n1[1]] + (D4V_TBL_45AFC4_32(&c->st, 0) & 0xF0u);
        if (D4V_CTX_B_45C67F_8(&c->st, 0) == 0) {
            unsigned int hi;
            unsigned int lo;
            hi = (unsigned int)d4v_t436B8A[(D4V_TBL_45AFC4_32(&c->st, 0) >> 8) & 0xFFu];
            lo = (unsigned int)d4v_t436B8A[D4V_TBL_45AFC4_8(&c->st, 0)];
            add = (lo << 3) + (hi << 2);
        } else
            add = (D4V_TBL_45AFC4_32(&c->st, 0) >> 11) & 0xCu;
        e_eax = idx + add;
        e_eax = e_eax + e_eax + D4V_TBL_45AA80;
        e_eax = (unsigned)uha04_core4_price_ppm_pair(c, e_eax);
        if ((e_eax & 0xFFu) == 0u) {
            unsigned int n;
            n = D4V_CTX_B_45C68A_8(&c->st, 0);
            D4V_CTX_B_45C692_8(&c->st, 0) = 0xD;
            D4V_CTX_B_45C65E_8(&c->st, n) = n1[0xE];
            D4V_CTX_B_45C68A_8(&c->st, 0) = (unsigned char)((n + 1u) & 0xFFu);
        } else {
            stk[0x24] = n1[0xE];
            e_ebx = e_ebx & ~0xFFu;
            stk[0x20] = 0;
            D4V_CTX_B_45C692_8(&c->st, 0) = 0;
        }
        to_aa7 = 0;
    } else
{
 e_edi = (0xFFFFFFFFu); e_eax = (D4V_TBL_45AFB8_32(&c->st, 0)); e_ecx = ((e_ecx & ~0xFFu) | (n1[0])); e_esi = (0u); e_edx = ((e_edx & ~(0xFFu << 8)) | ((0u) << 8));
    D4V_RSLOT_LO_32(&c->st, 0) = (e_eax); D4V_RSLOT_MID_32(&c->st, 0) = (e_esi); D4V_CTX_B_45C692_8(&c->st, 0) = (((e_edx >> 8) & 0xFFu));
    ;
    if (((e_ecx & 0xFFu)) < (0x20u)) {
        unsigned int diff;
        diff = e_eax - (e_ecx & 0xFFu);
        e_eax = diff;
        e_edx = diff;
        if (diff < 0x80u) {
            unsigned int adj;
            e_ecx = (unsigned int)d4v_t433FCC[diff & 0xFFu] << 3;
            e_edi = (unsigned int)d4v_t43404C[n1[0]] + e_ecx;
            if (D4V_CTX_B_45C67F_8(&c->st, 0) == 0) {
                unsigned int hi;
                unsigned int lo;
                hi = (unsigned int)d4v_t436B8A[(D4V_TBL_45AFC4_32(&c->st, 0) >> 8) & 0xFFu];
                lo = (unsigned int)d4v_t436B8A[D4V_TBL_45AFC4_8(&c->st, 0)];
                adj = (hi << 8) + (lo << 7);
                adj += ((D4V_TBL_45AFC4_8(&c->st, 0) == 0xDFu) ? 1u : 0u) << 9;
            } else {
                adj = D4V_TBL_45AFC4_32(&c->st, 0) & 0xC0u;
                adj = adj + adj;
            }
            e_edi = e_edi + adj;
            e_eax = (unsigned)uha04_core4_scale_frequency_step(c, e_edi + e_edi + D4V_TBL_45A280, e_edx);
            D4V_RSLOT_LO_32(&c->st, 0) = e_eax;
        }
    }
    e_ecx = (D4V_RSLOT_LO_32(&c->st, 0)); e_eax = (D4V_RC_RANGE_32(&c->st, 0)); e_edx = (0u);
    d4v_q = (((unsigned UHI64)e_edx << 32) | e_eax) ;
    e_eax = (unsigned)(d4v_q / ((unsigned UHI64)(e_ecx)));
    e_edx = (unsigned)(d4v_q % ((unsigned UHI64)(e_ecx))) ;
    e_edx = (0u); D4V_RC_RANGE_32(&c->st, 0) = (e_eax); e_ecx = (e_eax); e_eax = (D4V_RC_CODE_32(&c->st, 0));
    d4v_q = (((unsigned UHI64)e_edx << 32) | e_eax) ;
    e_eax = (unsigned)(d4v_q / ((unsigned UHI64)(e_ecx)));
    e_edx = (unsigned)(d4v_q % ((unsigned UHI64)(e_ecx))) ;
    e_esi = (e_eax);
    {
        unsigned int via0ea;
        via0ea = 1;
        while (1) {
            unsigned int i;
            unsigned int lenb;
            i = D4V_CTX_B_45C692_8(&c->st, 0);
            if (stk[i] != 0) {
                lenb = n1[i + 1];
                if (lenb == 0) {
                    D4V_CTX_B_45C692_8(&c->st, 0) = 0xD;
                    break;
                }
                {
                    unsigned int hi;
                    hi = D4V_RSLOT_MID_32(&c->st, 0) + lenb;
                    D4V_RSLOT_HI_32(&c->st, 0) = hi;
                    if ((e_esi & 0xFFFFu) >= hi) {
                        unsigned int n;
                        n = D4V_CTX_B_45C68A_8(&c->st, 0);
                        D4V_CTX_B_45C65E_8(&c->st, n) = n1[i + 0xE];
                        D4V_CTX_B_45C68A_8(&c->st, 0) = (unsigned char)((n + 1u) & 0xFFu);
                        D4V_RSLOT_MID_32(&c->st, 0) = hi;
                    } else {
                        stk[0x24] = n1[i + 0xE];
                        stk[0x20] = 0;
                        if (D4V_CTX_B_45C692_8(&c->st, 0) != 0xD)
                            via0ea = 0;
                        break;
                    }
                }
            }
            i = (D4V_CTX_B_45C692_8(&c->st, 0) + 1u) & 0xFFu;
            D4V_CTX_B_45C692_8(&c->st, 0) = (unsigned char)i;
            if (i >= 0xDu) {
                if (i != 0xDu)
                    via0ea = 0;
                break;
            }
        }
        if (via0ea)
            D4V_RSLOT_HI_32(&c->st, 0) = D4V_RSLOT_LO_32(&c->st, 0);
    }
    if (e_edi != 0xFFFFFFFFu) {
        e_ebx = ((e_ebx & ~(0xFFu << 8)) | ((stk[0x20]) << 8)); e_edx = (0u);
        e_edx = ((e_edx & ~0xFFu) | (((((((((((e_ebx >> 8) & 0xFFu)) & (((e_ebx >> 8) & 0xFFu)))) & 0xFFu) == 0u) )) & 0xFFu))); e_eax = (e_edi + e_edi);
        e_eax = ((e_eax) + (D4V_TBL_45A280));
        uha04_core4_update_binary_counts(c, e_eax, e_edx);
    }
    e_eax = (D4V_RSLOT_LO); e_edx = (uha04_core4_load_range_slot(c, 8u)); e_eax = (uha04_core4_load_range_slot(c, 4u)); e_ecx = (D4V_RC_RANGE_32(&c->st, 0)); e_edx = ((e_edx) - (e_eax));
    d4v_q = ((UHI64)(int)(e_eax)) * ((UHI64)(int)(e_ecx));
    e_eax = (unsigned)d4v_q  ;
    d4v_q = ((UHI64)(int)(e_edx)) * ((UHI64)(int)(e_ecx));
    e_edx = (unsigned)d4v_q  ;
    e_ecx = (D4V_RC_CODE_32(&c->st, 0)); e_ecx = ((e_ecx) - (e_eax)); ;
    uha04_core4_range_renormalize_with_byte(c, &e_ecx, &e_edx, &e_eax);
D4V_RC_CODE_32(&c->st, 0) = (e_ecx); D4V_RC_RANGE_32(&c->st, 0) = (e_edx);
        }

            }
        }
        if (!to_aa7) {
    e_eax = (D4V_RSLOT_LO); e_edx = (uha04_core4_load_range_slot(c, 8u)); e_eax = (uha04_core4_load_range_slot(c, 4u)); e_ecx = (D4V_RC_RANGE_32(&c->st, 0)); e_edx = ((e_edx) - (e_eax));
    d4v_q = ((UHI64)(int)(e_eax)) * ((UHI64)(int)(e_ecx));
    e_eax = (unsigned)d4v_q  ;
    d4v_q = ((UHI64)(int)(e_edx)) * ((UHI64)(int)(e_ecx));
    e_edx = (unsigned)d4v_q  ;
    e_ecx = (D4V_RC_CODE_32(&c->st, 0)); e_ecx = ((e_ecx) - (e_eax)); ;
    uha04_core4_range_renormalize_with_byte(c, &e_ecx, &e_edx, &e_eax);
D4V_RC_CODE_32(&c->st, 0) = (e_ecx); D4V_RC_RANGE_32(&c->st, 0) = (e_edx);
        }
    }
    }
}

    }
    if (stk[0x20] == 0) {
        uha04_core4_commit_ppm_symbol(c, stk);
        return;
    }
    if (D4V_CTX_B_45C67F_8(&c->st, 0) == 0)
        e_eax = 0;
    else {
        e_eax = (unsigned)uha04_core4_score_ppm_orders(c, e_ebx);
        if (e_eax != 0u) {
            unsigned int sord;
            sord = (unsigned int)D4V_CTX_B_45C682_8(&c->st, 0);
            sc = c->blkord[sord] + (e_eax - c->blkord_base[sord]);
        }
    }
    stk[0x38] = 1u;
    e_edx = e_edx & ~(0xFFu << 8);
    stk[0x18] = (unsigned char)e_eax;
    stk[0x19] = (unsigned char)(e_eax >> 8);
    stk[0x1A] = (unsigned char)(e_eax >> 16);
    stk[0x1B] = (unsigned char)(e_eax >> 24);
    stk[0x3C] = 0;
    if (e_eax != 0u)
        D4V_TBL_45AFC0_32(&c->st, 0) = D4V_TBL_45AFC0_32(&c->st, 0) + 2u;
    e_esi = e_eax;
    if (e_esi != 0u) {
        unsigned int left;
        unsigned int right;
        left = (unsigned)sc[0] * 3u;
        right = (unsigned)sc[1] * 5u;
        if ((int)left < (int)right && (sc[3] & 0x7Fu) <= 2u)
            e_eax = 1u;
        else
            e_eax = 0u;
    } else
        e_eax = 1u;
    D4V_CTX_B_45C68B_8(&c->st, 0) = (unsigned char)e_eax;
    do {
    {
        unsigned int run;
        unsigned int do_renorm;
        run = 1;
        do_renorm = 0;
        if (D4V_CTX_B_45C68B_8(&c->st, 0) == 0 && stk[0x3C] == 0)
            run = 0;
        else {
            unsigned int keep;
            e_ecx = e_ecx & ~0xFFu;
            e_edi = D4V_TBL_45AFCC_32(&c->st, 0);
            stk[0x38] = 0;
            if (e_edi == 0u || p2[0x11] == 0)
                keep = 1;
            else if (D4V_TBL_45AFD4_32(&c->st, 0) < 0xFFFFu
                && uha04_core4_load_pointer_u32(c->st.g.bytes + (D4V_TBL_45AFA0_32(&c->st, 0) - D4V_GLOBALS_BASE)) <= 0x3FEu)
                keep = 1;
            else
                keep = 0;
            e_eax = keep;
            D4V_CTX_B_45C68B_8(&c->st, 0) = (unsigned char)keep;
            if (keep == 0 || p2[0] == 0)
                run = 0;
        }
        if (run) {
    e_edi = (D4V_SP + 0x10u); e_eax = ((e_eax & ~(0xFFu << 8)) | ((0u) << 8)); e_esi = (0x4150E8u); stk[0x48] = (((e_eax >> 8) & 0xFFu));
     stk[0x10] = 1u; stk[0x11] = 1u; stk[0x12] = 1u; stk[0x13] = 1u; stk[0x14] = 1u; stk[0x15] = 1u; stk[0x16] = 1u; stk[0x17] = 1u;
    e_esi += 8u; e_edi += 8u;
    /* above: movsd pair: 8 code-const 0x01 bytes (e_esi was ) to stk[0x10..0x17]; UNCERTAIN(src-bytes): inferred from 01 01 opcode display */
    stk[0x40] = (((e_eax >> 8) & 0xFFu)); e_eax = ((e_eax & ~0xFFu) | ((p2[0x12]))); stk[0x44] = ((e_eax & 0xFFu));
    {
        unsigned int k;
        k = stk[0x48];
        while (1) {
            unsigned int i;
            unsigned int limit;
            if (p2[k + 1] == 0)
                break;
            stk[0x40] = (unsigned char)(stk[0x40] + 1u);
            limit = D4V_CTX_B_45C68A_8(&c->st, 0);
            i = 0;
            while (i < limit) {
                if (D4V_CTX_B_45C65E_8(&c->st, i) == p2[k + 9]) {
                    stk[k + 0x10] = 0;
                    stk[0x44] = (unsigned char)(stk[0x44] - p2[k + 1]);
                    break;
                }
                i++;
            }
            k = (k + 1u) & 0xFFu;
            stk[0x48] = (unsigned char)k;
            if (k >= 8u)
                break;
        }
    }
    e_ebx = (e_ebx & ~0xFFu) | 0xFFu;
    e_eax = stk[0x44];
    e_ecx = p2[0];
    D4V_TBL_45AFC8_32(&c->st, 0) = e_eax;
    e_edx = e_eax;
    e_ecx = e_ecx + e_ecx * 4u;
    e_eax = e_edx * 4u;
    D4V_CTX_B_45C694_8(&c->st, 0) = 0xFFu;
    {
        unsigned int skip_renorm;
        skip_renorm = 1;
        if ((int)e_eax > (int)e_ecx) {
            e_eax = ((unsigned)p2[0x11] << 2) + D4V_TBL_45AFCC_32(&c->st, 0);
            if (e_eax < 0x10u) {
                D4V_CTX_B_45C687_8(&c->st, 0) = stk[0x28];
                e_ebx = (e_ebx & ~(0xFFu << 8)) | ((unsigned)stk[0x1C] << 8);
                if (stk[0x1C] == 0) {
                    if (p2[0] != 3u
                        || (p2[1] | ((unsigned)p2[2] << 8) | ((unsigned)p2[3] << 16) | ((unsigned)p2[4] << 24)) >= 0x10u) {
                        e_ecx = ((e_ecx & ~(0xFFu << 8)) | ((stk[0x40]) << 8)); e_esi = (0xFFFFFFFFu);
    if ((((e_ecx >> 8) & 0xFFu)) <= (0x4u)) {
        unsigned int diff;
        diff = (unsigned int)stk[0x44] - (unsigned int)p2[0];
        if (diff < 0x10u) {
            e_edx = diff;
            e_esi = (((diff & 0xCu) + (unsigned int)stk[0x40]) - 1u);
            e_eax = (unsigned)uha04_core4_scale_frequency_step(c, e_esi + e_esi + D4V_TBL_45A258, e_edx);
            stk[0x44] = (unsigned char)(e_eax & 0xFFu);
        }
    }
    e_eax = (0u); e_eax = ((e_eax & ~0xFFu) | (stk[0x44])); e_edi = (0u); e_ecx = (e_eax); D4V_RSLOT_LO_32(&c->st, 0) = (e_eax); e_eax = (D4V_RC_RANGE_32(&c->st, 0)); e_edx = (0u);
    d4v_q = (((unsigned UHI64)e_edx << 32) | e_eax) ;
    e_eax = (unsigned)(d4v_q / ((unsigned UHI64)(e_ecx)));
    e_edx = (unsigned)(d4v_q % ((unsigned UHI64)(e_ecx))) ;
    e_edx = (0u); D4V_RC_RANGE_32(&c->st, 0) = (e_eax); e_ecx = (e_eax); e_eax = (D4V_RC_CODE_32(&c->st, 0));
    d4v_q = (((unsigned UHI64)e_edx << 32) | e_eax) ;
    e_eax = (unsigned)(d4v_q / ((unsigned UHI64)(e_ecx)));
    e_edx = (unsigned)(d4v_q % ((unsigned UHI64)(e_ecx))) ;
    e_ebx = (e_eax); e_eax = ((e_eax & ~0xFFu) | (0u)); D4V_RSLOT_MID_32(&c->st, 0) = (e_edi); D4V_CTX_B_45C694_8(&c->st, 0) = ((e_eax & 0xFFu));
    {
        unsigned int via373;
        via373 = 1;
        while (1) {
            unsigned int i;
            unsigned int lenb;
            i = D4V_CTX_B_45C694_8(&c->st, 0);
            if (stk[i + 0x10] != 0) {
                lenb = p2[i + 1];
                if (lenb == 0) {
                    D4V_CTX_B_45C694_8(&c->st, 0) = 8;
                    break;
                }
                {
                    unsigned int hi;
                    hi = D4V_RSLOT_MID_32(&c->st, 0) + lenb;
                    D4V_RSLOT_HI_32(&c->st, 0) = hi;
                    if ((e_ebx & 0xFFFFu) >= hi) {
                        unsigned int n;
                        n = D4V_CTX_B_45C68A_8(&c->st, 0);
                        D4V_RSLOT_MID_32(&c->st, 0) = hi;
                        D4V_CTX_B_45C65E_8(&c->st, n) = p2[i + 9];
                        D4V_CTX_B_45C68A_8(&c->st, 0) = (unsigned char)((n + 1u) & 0xFFu);
                    } else {
                        unsigned int scaled;
                        stk[0x24] = p2[i + 9];
                        stk[0x20] = 0;
                        scaled = lenb << 2;
                        if (scaled >= stk[0x44]) {
                            unsigned int flag;
                            flag = stk[0x44] > 0x10u;
                            D4V_CTX_B_45C693_8(&c->st, 0) = (unsigned char)(flag + 1u);
                        }
                        if (D4V_CTX_B_45C694_8(&c->st, 0) != 8)
                            via373 = 0;
                        break;
                    }
                }
            }
            i = (D4V_CTX_B_45C694_8(&c->st, 0) + 1u) & 0xFFu;
            D4V_CTX_B_45C694_8(&c->st, 0) = (unsigned char)i;
            if (i >= 8u) {
                if (i != 8u)
                    via373 = 0;
                break;
            }
        }
        if (via373)
            D4V_RSLOT_HI_32(&c->st, 0) = D4V_RSLOT_LO_32(&c->st, 0);
    }
    if (e_esi != 0xFFFFFFFFu) {
        e_ebx = ((e_ebx & ~0xFFu) | (stk[0x20])); e_edx = (0u);
        e_edx = ((e_edx & ~0xFFu) | ((((((((((e_ebx & 0xFFu)) & ((e_ebx & 0xFFu)))) & 0xFFu) == 0u) )) & 0xFFu))); e_eax = (e_esi + e_esi);
        e_eax = ((e_eax) + (D4V_TBL_45A258));
        uha04_core4_update_binary_counts(c, e_eax, e_edx);
    }
                        do_renorm = 1;
                    } else
                    skip_renorm = 0;
                }
            }
        }
        if (!skip_renorm) {
    e_eax = (unsigned)((int)p2[1] >> 2);
    e_eax = e_eax + e_eax + D4V_CTX_B_45A278;
    e_eax = (unsigned)uha04_core4_price_ppm_pair(c, e_eax);
    if ((e_eax & 0xFFu) == 0) {
        unsigned int n;
        n = D4V_CTX_B_45C68A_8(&c->st, 0);
        D4V_CTX_B_45C694_8(&c->st, 0) = 8;
        D4V_CTX_B_45C65E_8(&c->st, n) = p2[9];
        D4V_CTX_B_45C68A_8(&c->st, 0) = (unsigned char)(n + 1u);
    } else {
        stk[0x24] = p2[9];
        e_eax = e_edx;
        e_edx = (unsigned)((int)e_edx >> 31);
        e_edx = e_edx << 2;
        f_cf = (e_edx >> 30) & 1u;
        f_zf = (e_edx << 2) == 0u;
        f_sf = ((e_edx << 2) >> 31) & 1u;
        d4v_q = (unsigned UHI64)e_edx + f_cf;
        e_eax = e_eax - (unsigned)d4v_q;
        e_eax = (unsigned)((int)e_eax >> 2);
        e_ebx = e_ebx & ~0xFFu;
        e_ecx = p2[1];
        stk[0x20] = 0;
        D4V_CTX_B_45C694_8(&c->st, 0) = 0;
        if ((int)e_ecx > (int)e_eax)
            D4V_CTX_B_45C693_8(&c->st, 0) =
                (unsigned char)((D4V_CTX_B_45C693_8(&c->st, 0) + 1u) & 0xFFu);
    }
            do_renorm = 1;
        }
    }
    if (do_renorm) {
    e_eax = (D4V_RSLOT_LO); e_edx = (uha04_core4_load_range_slot(c, 8u)); e_eax = (uha04_core4_load_range_slot(c, 4u)); e_ecx = (D4V_RC_RANGE_32(&c->st, 0)); e_edx = ((e_edx) - (e_eax));
    d4v_q = ((UHI64)(int)(e_eax)) * ((UHI64)(int)(e_ecx));
    e_eax = (unsigned)d4v_q  ;
    d4v_q = ((UHI64)(int)(e_edx)) * ((UHI64)(int)(e_ecx));
    e_edx = (unsigned)d4v_q  ;
    e_ecx = (D4V_RC_CODE_32(&c->st, 0)); e_ecx = ((e_ecx) - (e_eax)); ;
    uha04_core4_range_renormalize_with_byte(c, &e_ecx, &e_edx, &e_eax);
D4V_RC_CODE_32(&c->st, 0) = (e_ecx); D4V_RC_RANGE_32(&c->st, 0) = (e_edx);
    }
        }
    }
    e_ebx = ((e_ebx & ~(0xFFu << 8)) | ((stk[0x3C]) << 8)); ;
    if ((((((((e_ebx >> 8) & 0xFFu)) & (((e_ebx >> 8) & 0xFFu)))) & 0xFFu) == 0u)) {
 e_eax = ((e_eax & ~0xFFu) | (stk[0x20])); D4V_CTX_B_45C680_8(&c->st, 0) = ((e_eax & 0xFFu));
    ;
    if ((e_eax & 0xFFu) != 0u) {
    e_ecx = ((e_ecx & ~(0xFFu << 8)) | ((0x1u) << 8)); e_eax = ((e_eax & ~0xFFu) | (D4V_CTX_B_45C67F_8(&c->st, 0))); stk[0x3C] = (((e_ecx >> 8) & 0xFFu));
    e_ebx = ((e_ebx & ~0xFFu) | (((e_ecx >> 8) & 0xFFu))); ;
    if ((e_eax & 0xFFu) == 0u)
        D4V_CTX_B_45C680_8(&c->st, 0) = (((e_ebx >> 8) & 0xFFu));
    if ((stk[0x18] | ((unsigned)stk[0x19] << 8) | ((unsigned)stk[0x1A] << 16) | ((unsigned)stk[0x1B] << 24)) != 0u) {
    e_edx = (D4V_TBL_45AFC0_32(&c->st, 0)); e_ecx = (stk[0x18] | ((unsigned)stk[0x19] << 8) | ((unsigned)stk[0x1A] << 16) | ((unsigned)stk[0x1B] << 24)); e_edx = ((e_edx) >> 2);
    e_eax = (0u); D4V_TBL_45AFC0_32(&c->st, 0) = (e_edx);
    while (e_eax < (unsigned)D4V_CTX_B_45C68A_8(&c->st, 0)) {
        unsigned int idx;
        unsigned int b;
        unsigned int mark;
        idx = e_eax;
        b = D4V_CTX_B_45C65E_8(&c->st, idx);
        e_eax += 1u;
        if (b != sc[2])
            continue;
        mark = sc[1];
        e_ebx = (e_ebx & ~0xFFu);
        e_ebx = (e_ebx & ~(0xFFu << 8)) | (mark << 8);
        if (mark <= 3u) {
            unsigned int top;
            top = (unsigned)((int)(*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)e_ecx)) >> 6);
            e_eax = mark;
            if ((int)top > (int)e_eax) {
                e_ecx = e_ecx & ~0xFFu;
                D4V_CTX_B_45C680_8(&c->st, 0) = 0;
            }
        } else {
            e_ecx = e_ecx & ~0xFFu;
            D4V_CTX_B_45C680_8(&c->st, 0) = 0;
        }
        break;
    }

    if ((e_ebx & 0xFFu) != 0u) {
    e_eax = ((e_eax & ~0xFFu) | (stk[0x28])); e_ecx = ((e_ecx & ~(0xFFu << 8)) | ((stk[0x1C]) << 8)); D4V_CTX_B_45C685_8(&c->st, 0) = ((e_eax & 0xFFu));
    if ((((e_ecx >> 8) & 0xFFu)) == 0u) {
    e_ecx = (D4V_TBL_45BA4C_32(&c->st, 0)); ;
    if (e_ecx == 0u) {
        e_ebx = (e_ebx & ~0xFFu) | sc[0];
        e_eax = (e_eax & ~0xFFu) | sc[1];
    } else {
        unsigned char *p4;
        p4 = uha04_core4_resolve_contiguous_span(c, e_ecx, 2);
        if (p4) {
            e_ebx = ((e_ebx & ~0xFFu) | (p4[0]));
            e_eax = ((e_eax & ~0xFFu) | (p4[1]));
        } else {
            e_ebx = ((e_ebx & ~0xFFu) | ((*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(e_ecx)))));
            e_eax = ((e_eax & ~0xFFu) | ((*(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(e_ecx + 0x1u)))));
        }
    }
e_esi = (e_ebx & 0xFFu); e_eax = ((e_eax) & (0xFFu)); e_edx = (e_esi + e_eax); e_ecx = (e_edx); D4V_RSLOT_LO_32(&c->st, 0) = (e_edx); e_eax = (D4V_RC_RANGE_32(&c->st, 0)); e_edx = (0u);
    d4v_q = (((unsigned UHI64)e_edx << 32) | e_eax) ;
    e_eax = (unsigned)(d4v_q / ((unsigned UHI64)(e_ecx)));
    e_edx = (unsigned)(d4v_q % ((unsigned UHI64)(e_ecx))) ;
    e_edx = (0u); D4V_RC_RANGE_32(&c->st, 0) = (e_eax); e_ecx = (e_eax); e_eax = (D4V_RC_CODE_32(&c->st, 0));
    d4v_q = (((unsigned UHI64)e_edx << 32) | e_eax) ;
    e_eax = (unsigned)(d4v_q / ((unsigned UHI64)(e_ecx)));
    e_edx = (unsigned)(d4v_q % ((unsigned UHI64)(e_ecx))) ;
    e_eax = ((e_eax) & (0xFFFFu)); ;
    if ((int)e_eax >= (int)e_esi) {
        if (D4V_CTX_B_45C684_8(&c->st, 0) != 0) {
            e_eax = (D4V_TBL_45AFA0_32(&c->st, 0));
            uha04_core4_store_pointer_u32(c->st.g.bytes + (e_eax - D4V_GLOBALS_BASE), uha04_core4_load_pointer_u32(c->st.g.bytes + (e_eax - D4V_GLOBALS_BASE)) >> 1);
            e_eax = (D4V_TBL_45AF78_32(&c->st, 0));
            uha04_core4_store_pointer_u32(c->st.g.bytes + (e_eax - D4V_GLOBALS_BASE), uha04_core4_load_pointer_u32(c->st.g.bytes + (e_eax - D4V_GLOBALS_BASE)) >> 1);
            e_eax = (D4V_TBL_45AFD4_32(&c->st, 0));
            e_eax = (e_eax >> 1) + 0xFFu;
            D4V_TBL_45AFD4_32(&c->st, 0) = (e_eax);
        }
        {
            unsigned int n;
            n = D4V_CTX_B_45C68A_8(&c->st, 0);
            D4V_RSLOT_MID_32(&c->st, 0) = (e_ebx & 0xFFu);
            D4V_RSLOT_HI_32(&c->st, 0) = D4V_RSLOT_LO_32(&c->st, 0);
            D4V_CTX_B_45C65E_8(&c->st, n) = sc[2];
            D4V_CTX_B_45C68A_8(&c->st, 0) = (unsigned char)((n + 1u) & 0xFFu);
        }
    } else {
        if (D4V_CTX_B_45C684_8(&c->st, 0) != 0) {
            e_eax = (D4V_TBL_45AFA0_32(&c->st, 0));
            e_edx = (D4V_TBL_45AFD4_32(&c->st, 0));
            uha04_core4_store_pointer_u32(c->st.g.bytes + (e_eax - D4V_GLOBALS_BASE), uha04_core4_load_pointer_u32(c->st.g.bytes + (e_eax - D4V_GLOBALS_BASE)) + (e_edx));
            e_eax = (D4V_TBL_45AF78_32(&c->st, 0));
            e_esi = (uha04_core4_load_pointer_u32(c->st.g.bytes + (e_eax - D4V_GLOBALS_BASE)));
            e_esi = e_esi + e_edx;
            e_edi = e_edx + e_edx;
            uha04_core4_store_pointer_u32(c->st.g.bytes + (e_eax - D4V_GLOBALS_BASE), e_esi);
            D4V_TBL_45AFD4_32(&c->st, 0) = e_edi;
            if (e_edi > 0xFFFFu)
                D4V_TBL_45AFD4_32(&c->st, 0) = 0xFFFFu;
        }
        D4V_RSLOT_HI_32(&c->st, 0) = (e_ebx & 0xFFu);
        D4V_RSLOT_MID_32(&c->st, 0) = 0;
        stk[0x20] = 0;
        stk[0x24] = sc[2];
    }
e_eax = (D4V_RSLOT_LO); e_edx = (uha04_core4_load_range_slot(c, 8u)); e_eax = (uha04_core4_load_range_slot(c, 4u)); e_ecx = (D4V_RC_RANGE_32(&c->st, 0)); e_edx = ((e_edx) - (e_eax));
    d4v_q = ((UHI64)(int)(e_eax)) * ((UHI64)(int)(e_ecx));
    e_eax = (unsigned)d4v_q  ;
    d4v_q = ((UHI64)(int)(e_edx)) * ((UHI64)(int)(e_ecx));
    e_edx = (unsigned)d4v_q  ;
    e_ecx = (D4V_RC_CODE_32(&c->st, 0)); e_ecx = ((e_ecx) - (e_eax)); ;
    uha04_core4_range_renormalize_with_byte(c, &e_ecx, &e_edx, &e_eax);
D4V_RC_CODE_32(&c->st, 0) = (e_ecx); D4V_RC_RANGE_32(&c->st, 0) = (e_edx);
    }
    }
    }
    }
    if (stk[0x20] != 0 && stk[0x38] != 0)
        continue;
    }
    break;
    } while (1);

    if ((stk[0x20]) == (0x0u)) { uha04_core4_commit_ppm_symbol(c, stk); return; }
    e_eax = ((e_eax & ~0xFFu) | (stk[0x28])); e_ecx = (0x201u); D4V_CTX_B_45C68D_8(&c->st, 0) = ((e_eax & 0xFFu)); e_eax = ((e_eax & ~0xFFu) | (D4V_CTX_B_45C67F_8(&c->st, 0))); e_edi = (0x302u);
    ;
    if ((e_eax & 0xFFu) == 0u
        || D4V_TBL_45AF98_32(&c->st, 0) <= 1u
        || uha04_core4_load_pointer_u32(c->st.g.bytes + (D4V_TBL_45AFA0_32(&c->st, 0) - D4V_GLOBALS_BASE)) == 0u)
    {
        e_eax = (D4V_TBL_45AFC4_32(&c->st, 0));
        e_ebx = ((e_ebx & ~0xFFu) | (D4V_TBL_45AFC4_8(&c->st, 0)));
        e_eax = ((e_eax) >> 8);
        e_esi = (e_ebx & 0xFFu);
        if (((e_ebx & 0xFFu)) == ((e_eax & 0xFFu)))
            e_ecx = ((e_ecx) + 1u);
        if (D4V_CTX_B_45C67F_8(&c->st, 0) == 0
            && d4v_t436B8A[(D4V_TBL_45AFC4_32(&c->st, 0) >> 8) & 0xFFu] != 0)
            e_esi = ((e_esi) + (0x100u));
    } else {
    e_ebx = (D4V_TBL_45AF98_32(&c->st, 0));
    e_eax = (D4V_DICT_CURSOR_32(&c->st, 0)); e_edx = (D4V_DICT_MASK_32(&c->st, 0)); e_eax = ((e_eax) - (e_ebx)); e_edx = ((e_edx) & (e_eax)); e_eax = (D4V_BLK_PTR_00_DICT_32(&c->st, 0)); e_ebp = (e_ebx);
    e_ebx = ((e_ebx & ~0xFFu) | (c->blk00_dict[(e_edx + e_eax) - c->blk00_base])); e_edx = (e_ebp); e_ebp = (D4V_DICT_CURSOR_32(&c->st, 0)); e_edx = ((e_edx) + (e_edx)); e_ebp = ((e_ebp) - (e_edx));
    e_edx = (e_ebp); e_edx = ((e_edx) & (D4V_DICT_MASK_32(&c->st, 0))); e_esi = (e_ebx & 0xFFu); e_ebx = ((e_ebx & ~(0xFFu << 8)) | ((c->blk00_dict[(e_edx + e_eax) - c->blk00_base]) << 8));
    e_esi = ((e_esi) + (0x100u)); ;
    if (((e_ebx & 0xFFu)) == (((e_ebx >> 8) & 0xFFu)))
        e_ecx = (0x202u);
    }
    if ((stk[0x4C]) != (0x0u)) {
        e_ecx = (D4V_TBL_45AF3C_32(&c->st, 0));
        e_edi = (D4V_CTX_B_45C67D_8(&c->st, 0));
        e_ebx = ((e_ebx & ~0xFFu) | (D4V_CTX_B_45C679_8(&c->st, 0)));
        e_edi = ((e_edi) + (0x302u));
    }
    if ((stk[0x4C]) != (0x0u) && (D4V_CTX_B_45C67B_8(&c->st, 0)) != (0x0u))
        e_ebx = ((e_ebx & ~(0xFFu << 8)) | ((0x1u) << 8));
    else
        e_ebx = ((e_ebx & ~(0xFFu << 8)) | ((0u) << 8));
    e_edx = ((e_edx & ~(0xFFu << 8)) | ((stk[0x30]) << 8)); stk[0x2C] = (((e_ebx >> 8) & 0xFFu));
    ;
    if ((((e_edx >> 8) & 0xFFu)) == 0u) {
        e_edx = (0x2FFu); e_eax = (e_esi);
        e_eax = ((e_eax & ~0xFFu) | ((unsigned)(uha04_core4_decode_ppm_symbol_by_price(c, e_eax, e_edx, e_ebx)) & 0xFFu));
        stk[0x24] = ((e_eax & 0xFFu));
        if ((D4V_CTX_B_45C67F_8(&c->st, 0)) == (0x0u)) { uha04_core4_commit_ppm_symbol(c, stk); return; }
        if (((((e_ebx >> 8) & 0xFFu)) == 0u)) {
            unsigned int gap;
            gap = ((e_eax & 0xFFu) - (e_ebx & 0xFFu)) & 0xFFu;
            e_ebx = (e_ebx & ~(0xFFu << 8)) | (gap << 8);
        } else {
            unsigned int gap;
            gap = ((e_ebx & 0xFFu) - (e_eax & 0xFFu)) & 0xFFu;
            e_ebx = (e_ebx & ~(0xFFu << 8)) | (gap << 8);
        }
        e_eax = 0u;
        if (stk[0x2C] != 0) {
            while (e_eax < (unsigned)D4V_CTX_B_45C68A_8(&c->st, 0)) {
                unsigned int diff;
                diff = ((e_ebx & 0xFFu) - (unsigned)D4V_CTX_B_45C65E_8(&c->st, e_eax)) & 0xFFu;
                e_eax += 1u;
                D4V_CTX_B_45C65D_8(&c->st, e_eax) = (unsigned char)diff;
            }
        } else {
            while (e_eax < (unsigned)D4V_CTX_B_45C68A_8(&c->st, 0)) {
                unsigned int idx;
                idx = e_eax;
                e_eax += 1u;
                D4V_CTX_B_45C65E_8(&c->st, idx) = (unsigned char)(
                    ((unsigned)D4V_CTX_B_45C65E_8(&c->st, idx) - (e_ebx & 0xFFu)) & 0xFFu);
            }
        }
        e_ebx = (e_ebx & ~0xFFu) | ((e_ebx >> 8) & 0xFFu);
        e_ebx = e_ebx & 0xFFu;
        e_edx = e_edi;
        e_eax = e_ecx;
        uha04_core4_record_context_price(c, e_eax, e_edx, e_ebx);
        uha04_core4_commit_ppm_symbol(c, stk);
        return;
    }
    e_eax = 0u;
    if ((((e_ebx >> 8) & 0xFFu)) == 0u) {
        while (e_eax < (unsigned)D4V_CTX_B_45C68A_8(&c->st, 0)) {
            unsigned int idx;
            unsigned int diff;
            idx = e_eax;
            diff = ((unsigned)D4V_CTX_B_45C65E_8(&c->st, idx) - (e_ebx & 0xFFu)) & 0xFFu;
            e_ebx = (e_ebx & ~(0xFFu << 8)) | (diff << 8);
            e_eax += 1u;
            D4V_CTX_B_45C65E_8(&c->st, idx) = (unsigned char)diff;
        }
    } else {
        while (e_eax < (unsigned)D4V_CTX_B_45C68A_8(&c->st, 0)) {
            unsigned int diff;
            diff = ((e_ebx & 0xFFu) - (unsigned)D4V_CTX_B_45C65E_8(&c->st, e_eax)) & 0xFFu;
            e_eax += 1u;
            D4V_CTX_B_45C65D_8(&c->st, e_eax) = (unsigned char)diff;
        }
    }
    e_edx = e_edi;
    e_eax = e_ecx;
    e_ebx = (e_ebx & ~(0xFFu << 8)) | ((unsigned)stk[0x2C] << 8);
    e_eax = (unsigned)uha04_core4_decode_ppm_symbol_by_price(c, e_eax, e_edx, e_ebx) & 0xFFu;
    if (((e_ebx >> 8) & 0xFFu) == 0) {
        e_eax = (e_eax + (e_ebx & 0xFFu)) & 0xFFu;
        stk[0x24] = (unsigned char)e_eax;
    } else {
        unsigned int gap;
        gap = ((e_ebx & 0xFFu) - e_eax) & 0xFFu;
        e_eax = (e_eax & ~(0xFFu << 8)) | (gap << 8);
        stk[0x24] = (unsigned char)gap;
    }
    e_ecx = (e_ecx & ~0xFFu) | (unsigned)stk[0x2C];
    e_eax = 0u;
    if (stk[0x2C] == 0) {
        while (e_eax < (unsigned)D4V_CTX_B_45C68A_8(&c->st, 0)) {
            unsigned int idx;
            unsigned int sum;
            idx = e_eax;
            sum = ((unsigned)D4V_CTX_B_45C65E_8(&c->st, idx) + (e_ebx & 0xFFu)) & 0xFFu;
            e_eax += 1u;
            D4V_CTX_B_45C65E_8(&c->st, idx) = (unsigned char)sum;
        }
    } else {
        while (e_eax < (unsigned)D4V_CTX_B_45C68A_8(&c->st, 0)) {
            unsigned int diff;
            diff = ((e_ebx & 0xFFu) - (unsigned)D4V_CTX_B_45C65E_8(&c->st, e_eax)) & 0xFFu;
            e_eax += 1u;
            D4V_CTX_B_45C65D_8(&c->st, e_eax) = (unsigned char)diff;
        }
    }
    e_edx = (0x2FFu); e_ebx = (0u); e_eax = (e_esi); e_ebx = ((e_ebx & ~0xFFu) | (stk[0x24]));
    uha04_core4_record_context_price(c, e_eax, e_edx, e_ebx);
    uha04_core4_commit_ppm_symbol(c, stk);
    return;

}
