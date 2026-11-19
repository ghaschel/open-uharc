/* Core-4 PPM frequency planes, order scoring and history adaptation. */
#include "simd_kernels.h"
#define UHA04_CORE4_AUDIT_FAMILY ppm
#include "uha04_dec4_int.h"

/* ---- workers: PPM helpers batch S2 (from draft_s2.c) ---- */
/* Quarter the eight count bytes of every live 0x14-byte entry in blk02.
 * A zero sum clears the head byte; otherwise the head is (head>>2)+1
 * and the folded total lands in the byte at +0x12. */
void uha04_core4_rescale_ppm_short_entries(dec4v_ctx *c)
{
    unsigned int base;
    unsigned int i;
    unsigned int k;
    unsigned int sum;
    unsigned int head;
    unsigned char *e2;

    base = (unsigned int)D4V_BLK_PTR_02_32(&c->st, 0);
    e2 = c->blk02 + (base - c->blk02_base);
    for (i = 0; i != 0x140000UL; i = (i + 0x14UL) & U32MASK) {
        if (e2[i] == 0)
            continue;
        sum = 0;
        k = 8;
        do {
            k--;
            e2[i + k + 1] = (unsigned char)(e2[i + k + 1] >> 2);
            sum = (sum + e2[i + k + 1]) & 0xFFU;
        } while (k != 0);
        if (sum == 0)
            head = 0;
        else
            head = (uha04_core4_arithmetic_shift_right((unsigned int)e2[i], 2) + 1U) & 0xFFU;
        e2[i] = (unsigned char)head;
        e2[i + 0x11UL] = (unsigned char)(e2[i + 0x11UL] >> 1);
        e2[i + 0x12UL] = (unsigned char)((sum + head) & 0xFFU);
    }
    D4V_BLK_PTR_02_32(&c->st, 0) = base;
}

/* ------------------------------------------------------------------ */
/* Role: rescale/decay the table at [0x433B44] (0x20-byte entries over */
/* banks at +0x8000 index / +0x100000 address steps; quarters 13 */
/* count bytes; on zero sum shifts one bank down onto the entry, else */
/* clears it; folds [t5+1Bh]/[t5] the same way as sub_415AE0). */
/* Entry-live regs: none (t3 zeroed and var_1C initialised before any */
/* read; no stack args). Returns void. */
/* Frame: 4 bytes (var_1C @ sp+0) + 6 pushed regs. */
/* Globals touched: 433B44. */
/* ------------------------------------------------------------------ */
/* Decay every live 32-byte node of blk01. Thirteen count bytes are
 * shifted down by two. A zero sum pulls the next bank (steps of
 * 0x100000) onto this node and clears the donor; otherwise the head
 * byte becomes (head>>2)+1 and the byte at +0x1B is halved. The index
 * then steps by 0x8000 through the eight banks before the next slot. */
void uha04_core4_rescale_ppm_long_entries(dec4v_ctx *c)
{
    unsigned int idx;
    unsigned int base;
    unsigned int off;
    unsigned int k;
    unsigned int sum;
    unsigned char *b1;
    unsigned int b1b;

    b1 = c->blk01;
    b1b = c->blk01_base;
    base = (unsigned int)D4V_BLK_PTR_01_32(&c->st, 0);
    idx = 0;
    for (;;) {
        off = ((base + ((idx << 5) & U32MASK)) & U32MASK) - b1b;
        if (b1[off] == 0) {
            idx = ((idx & 0x7FFFUL) + 1U) & U32MASK;
            if (idx < 0x8000UL)
                continue;
            return;
        }
        sum = 0;
        k = 0x0DU;
        do {
            k = (k - 1U) & 0xFFU;
            b1[off + k + 1U] = (unsigned char)(b1[off + k + 1U] >> 2);
            sum = (sum + b1[off + k + 1U]) & 0xFFU;
        } while (k != 0);
        if (sum == 0) {
            unsigned int bank;
            unsigned int src;
            unsigned int dst;
            bank = idx;
            src = (idx << 5) & U32MASK;
            dst = off;
            for (;;) {
                unsigned int src_off;
                bank = (bank + 0x8000UL) & U32MASK;
                src = (src + 0x100000UL) & U32MASK;
                src_off = ((base + src) & U32MASK) - b1b;
                if (bank >= 0x40000UL || b1[src_off] == 0) {
                    b1[dst] = 0;
                    idx = (idx + 0xFFFF8000UL) & U32MASK;
                    break;
                }
                memcpy(b1 + dst, b1 + src_off, 0x20);
                dst = src_off;
            }
        } else {
            unsigned int head;
            b1[off + 0x1BU] = (unsigned char)(b1[off + 0x1BU] >> 1);
            head = (uha04_core4_arithmetic_shift_right((unsigned int)b1[off], 2) + 1U) & U32MASK;
            b1[off] = (unsigned char)head;
        }
        idx = (idx + 0x8000UL) & U32MASK;
        if (idx >= 0x40000UL) {
            idx = ((idx & 0x7FFFUL) + 1U) & U32MASK;
            if (idx >= 0x8000UL)
                return;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Role: small PPM-context helper. Halves (round-half-up per u16) the */
/* 0x200-byte plane at [0x433B7C]+idx*0x200 into itself while summing */
/* all halved dwords into t6; copies 0x1FE bytes [0x433B7C]+idx*0x200 */
/* to [0x433B78]+idx*0x200+2; folds the sum (lo16+hi16) as a u16 at */
/* [0x433B78]+idx*0x200; rebuilds a doubling prefix structure over the */
/* [0x433B78] bytes; for idx < 0x2FF touches the u16 at */
/* [0x433B84]+idx*2 (((old >> 2) + 1)). */
/* Entry-live regs: t0 = idx (saved to var_1C, then t3=t0, t1=t0 */
/* no stack args). Returns void (callers at 4165AD/416C65/416C71 ignore */
/* t0; both exits leave callee residue in t0). */
/* Frame: 4 bytes (var_1C @ sp+0) + 6 pushed regs. */
/* Globals touched: 433B78, 433B7C, 433B84. */
/* ------------------------------------------------------------------ */
void uha04_core4_rescale_ppm_plane(dec4v_ctx *c, unsigned int idx)
{
    unsigned int cursor;
    unsigned int end;
    unsigned int sum;
    unsigned int plane;
    unsigned int step;
    unsigned int at;
    unsigned int a;
    unsigned int b;
    unsigned int pair;
    unsigned int folded;
    unsigned char *b14;
    unsigned char *b15;
    unsigned char *b17;
    unsigned char *q;
    uint32_t b14b;
    uint32_t b15b;
    uint32_t b17b;
    unsigned short s16;
    unsigned int base14;
    unsigned int base15;

    b14 = c->blk14;
    b14b = c->blk14_base;
    b15 = c->blk15;
    b15b = c->blk15_base;
    b17 = c->blk17;
    b17b = c->blk17_base;
    base15 = (unsigned int)D4V_BLK_PTR_15_32(&c->st, 0);
    base14 = (unsigned int)D4V_BLK_PTR_14_32(&c->st, 0);
    cursor = (base15 + ((idx << 9) & U32MASK)) & U32MASK;
    end = (cursor + 0x200UL) & U32MASK;
    plane = (idx << 8) & U32MASK;
    sum = 0;
    while (cursor != end) {
        q = b15 + (cursor - b15b);
        memcpy(&b, q, 4);
        memcpy(&a, q + 4, 4);
        b = (b + 0x10001UL) & U32MASK;
        a = (a + 0x10001UL) & U32MASK;
        b &= 0xFFFEFFFEUL;
        a &= 0xFFFEFFFEUL;
        b >>= 1;
        a >>= 1;
        cursor = (cursor + 0x10UL) & U32MASK;
        q = b15 + (cursor - b15b);
        pair = (b + a) & U32MASK;
        memcpy(q - 0x0C, &a, 4);
        memcpy(q - 0x10, &b, 4);
        memcpy(&a, q - 4, 4);
        memcpy(&b, q - 8, 4);
        a = (a + 0x10001UL) & U32MASK;
        b = (b + 0x10001UL) & U32MASK;
        a &= 0xFFFEFFFEUL;
        b &= 0xFFFEFFFEUL;
        a >>= 1;
        b >>= 1;
        sum = (sum + pair) & U32MASK;
        pair = (b + a) & U32MASK;
        memcpy(q - 4, &a, 4);
        sum = (sum + pair) & U32MASK;
        memcpy(q - 8, &b, 4);
    }
    /* idx<<9 is the plane offset. Copy the halved plane into blk14
     * starting two bytes in, and park the folded sum in front of it. */
    cursor = (plane + plane) & U32MASK;
    memcpy(b14 + (((cursor + 2U + base14) & U32MASK) - b14b),
        b15 + (((base15 + cursor) & U32MASK) - b15b), 0x1FE);
    folded = ((sum & 0xFFFFUL) + (sum >> 16)) & U32MASK;
    s16 = (unsigned short)(folded & 0xFFFFUL);
    memcpy(b14 + (((cursor + base14) & U32MASK) - b14b), &s16, 2);
    /* Doubling prefix over the blk14 plane. step lives in bits 8..15
     * and starts at 1; plane's low byte counts the inner walk. */
    step = (cursor & 0xFFFF00FFUL) | (1UL << 8);
    for (;;) {
        step = (step & 0xFFFFFF00UL) | ((step >> 8) & 0xFFUL);
        plane &= 0xFFFFFF00UL;
        step = (step & 0xFFFFFF00UL)
            | (((step & 0xFFUL) + ((step >> 8) & 0xFFUL)) & 0xFFUL);
        plane = (plane & 0xFFFFFF00UL) | ((0UL - (step & 0xFFUL)) & 0xFFUL);
        at = (plane + plane) & U32MASK;
        at = (at + base14) & U32MASK;
        for (;;) {
            unsigned int stride;
            unsigned int left;
            unsigned int acc;
            unsigned int back;
            stride = (((step >> 8) & 0xFFUL) * 2U) & U32MASK;
            left = (at - stride) & U32MASK;
            s16 = 0;
            memcpy(&s16, b14 + (left - b14b), 2);
            stride = s16;
            s16 = 0;
            memcpy(&s16, b14 + (at - b14b), 2);
            acc = (stride + s16) & U32MASK;
            back = ((step & 0xFFUL) * 2U) & U32MASK;
            s16 = (unsigned short)(acc & 0xFFFFUL);
            memcpy(b14 + (at - b14b), &s16, 2);
            at = (at - back) & U32MASK;
            plane = (plane & 0xFFFFFF00UL)
                | (((plane & 0xFFUL) - (step & 0xFFUL)) & 0xFFUL);
            if ((plane & 0xFFUL) == 0)
                break;
        }
        step = (step & 0xFFFF00FFUL)
            | (((((step >> 8) & 0xFFUL) * 2U) & 0xFFUL) << 8);
        if (((step >> 8) & 0xFFUL) >= 0x80UL)
            break;
    }
    if (idx < 0x2FFUL) {
        unsigned int word;
        q = b17 + (((D4V_BLK_PTR_17_32(&c->st, 0) + idx * 2U) & U32MASK) - b17b);
        s16 = 0;
        memcpy(&s16, q, 2);
        word = ((unsigned int)s16 >> 2) & 0xFFFFUL;
        word = (word + 1U) & U32MASK;
        s16 = (unsigned short)(word & 0xFFFFUL);
        memcpy(q, &s16, 2);
    }
}

/* ------------------------------------------------------------------ */
/* Role: PPM order-N update helper. Indexes the u16 plane at [0x433B7C] */
/* by (arg*0x100+sym), prices against word_45BA5E/word_45C05C side */
/* tables, accumulates into the [0x433B78] prefix plane (lowest-set-bit */
/* stepping) and the [0x433B84] totals; rescales via uha04_core4_rescale_ppm_plane when a */
/* total reaches 0x4000. */
/* Entry-live regs: al = sym (mov bl,al), t3 = arg (mov t6,t3 and */
/* (4182FB/419815/41C183/41CC66: al=sym byte, t3=dword arg). Returns */
/* void (callers ignore t0; exits leave callee residue). */
/* Frame: 8 bytes (var_1C @ sp+0, var_18 @ sp+4) + 5 pushed regs. */
/* Globals touched: 433B78, 433B7C, 433B84, 45AFA4, 45BA5E, 45C05C. */
/* Calls sub_416A00 as uha04_core4_rescale_ppm_plane (t0 = rescale index). */
/* ------------------------------------------------------------------ */
/* Walk a byte index through its lowest set bit, adding price to
 * each u16 of the blk14 plane. A starting index of 0 does nothing. */
static void uha04_core4_add_ppm_fenwick_count(unsigned char *base, unsigned int index, unsigned int price)
{
    unsigned short s;
    unsigned int lsb;
    while (index != 0) {
        s = 0;
        memcpy(&s, base + index * 2U, 2);
        s = (unsigned short)((s + (price & 0xFFFFU)) & 0xFFFFU);
        memcpy(base + index * 2U, &s, 2);
        lsb = ((0U - index) & index) & 0xFFU;
        index = (index + lsb) & 0xFFU;
    }
}

void uha04_core4_update_ppm_order(dec4v_ctx *c, unsigned int sym, unsigned int arg)
{
    unsigned int symbol;
    unsigned int price;
    unsigned int total;
    unsigned int head;
    unsigned int prev;
    unsigned char *b14;
    unsigned char *b15;
    unsigned char *b17;
    unsigned char *cell;
    unsigned char *plane;
    uint32_t b14b;
    uint32_t b15b;
    uint32_t b17b;
    unsigned int base14;
    unsigned int base15;
    unsigned int base17;
    unsigned int cell_at;
    unsigned short s;

    symbol = sym & 0xFFU;
    b14 = c->blk14;
    b14b = c->blk14_base;
    b15 = c->blk15;
    b15b = c->blk15_base;
    b17 = c->blk17;
    b17b = c->blk17_base;
    base14 = (unsigned int)D4V_BLK_PTR_14_32(&c->st, 0);
    base15 = (unsigned int)D4V_BLK_PTR_15_32(&c->st, 0);
    base17 = (unsigned int)D4V_BLK_PTR_17_32(&c->st, 0);
    cell_at = (base15 + ((((arg << 8) + symbol) * 2U) & U32MASK)) & U32MASK;
    price = *(unsigned short *)(void *)uha04_core4_resolve_fixed_offset(c, 244318UL + arg * 2U);
    cell = b15 + (cell_at - b15b);
    s = 0;
    memcpy(&s, cell, 2);
    if (s == 0) {
        unsigned int price2;
        unsigned int slot;
        unsigned int sum;
        price2 = *(unsigned short *)(void *)uha04_core4_resolve_fixed_offset(c, 245852UL + arg * 2U);
        cell = b17 + (((base17 + arg * 2U) & U32MASK) - b17b);
        s = 0;
        memcpy(&s, cell, 2);
        s = (unsigned short)((s + (price & 0xFFFFU)) & 0xFFFFU);
        memcpy(cell, &s, 2);
        slot = (unsigned int)D4V_TBL_45AFA4_32(&c->st, 0);
        cell = b15 + (((base15 + ((((slot << 8) + symbol) * 2U) & U32MASK)) & U32MASK) - b15b);
        s = 0;
        memcpy(&s, cell, 2);
        s = (unsigned short)((s + (price2 & 0xFFFFU)) & 0xFFFFU);
        memcpy(cell, &s, 2);
        plane = b14 + (((base14 + ((slot << 9) & U32MASK)) & U32MASK) - b14b);
        uha04_core4_add_ppm_fenwick_count(plane, (symbol + 1U) & 0xFFU, price2);
        s = 0;
        memcpy(&s, plane, 2);
        sum = ((unsigned int)s + (price2 & 0xFFFFU)) & U32MASK;
        s = (unsigned short)sum;
        memcpy(plane, &s, 2);
        if ((sum & 0xFFFFU) >= 0x4000U)
            uha04_core4_rescale_ppm_plane(c, slot);
        cell = b15 + (cell_at - b15b);
    }
    if (arg == 0x200UL)
        return;
    s = 0;
    memcpy(&s, cell, 2);
    s = (unsigned short)((s + (price & 0xFFFFU)) & 0xFFFFU);
    memcpy(cell, &s, 2);
    plane = b14 + (((base14 + ((arg << 9) & U32MASK)) & U32MASK) - b14b);
    uha04_core4_add_ppm_fenwick_count(plane, (symbol + 1U) & 0xFFU, price);
    s = 0;
    memcpy(&s, plane, 2);
    head = ((unsigned int)s + (price & 0xFFFFU)) & U32MASK;
    s = (unsigned short)head;
    memcpy(plane, &s, 2);
    cell = b17 + (((base17 + arg * 2U) & U32MASK) - b17b);
    s = 0;
    memcpy(&s, cell, 2);
    prev = s;
    total = ((head & 0xFFFFU) + prev) & U32MASK;
    if ((long)total >= 0x4000L)
        uha04_core4_rescale_ppm_plane(c, arg);
}

/* ------------------------------------------------------------------ */
/* Role: tiny PPM param setter. Treats entry t0 as a 2-byte object */
/* (counts at [obj]/[obj+1]); prices sum=[0]+[1] against 45D0BC/45D0B8 */
/* quotients, records the al outcome into 45AF6C/45AF68/45AF70, bumps */
/* one lane, and halves both bytes when either reaches 0xFE. */
/* Entry-live regs: t0 = obj, an arena offset (deref [t0]/[t0+1] */
/* verified at both call sites: 418C3A builds an arena pointer, 418F78 */
/* builds one from unk_45AA80). Returns al in t0 (0/1 compare result */
/* consumed via test al,al at 418C3F/418F7D). */
/* Frame: no locals; 3 pushed regs (t1/t2/t3). */
/* Globals touched: 45AF68, 45AF6C, 45AF70, 45D0B8, 45D0BC. */
/* ------------------------------------------------------------------ */
/* Price the two-byte counter at obj. Returns 1 when the range-coder
 * code falls below the first count. That arm bumps count 0 and sets
 * the bin to [0, count0); the other arm bumps count 1 and sets the
 * bin to [count0, sum). Either count reaching 0xFE halves both. */
unsigned int uha04_core4_price_ppm_pair(dec4v_ctx *c, unsigned int obj)
{
    unsigned char *p;
    unsigned char tmp[2];
    int local;
    unsigned int sum;
    unsigned int range;
    unsigned int code;
    unsigned int below;

    p = uha04_core4_resolve_contiguous_span(c, (uint32_t)obj, 2);
    local = 0;
    if (!p) {
        tmp[0] = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)obj);
        tmp[1] = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)((obj + 1) & U32MASK));
        p = tmp;
        local = 1;
    }
    sum = ((unsigned int)p[0] + (unsigned int)p[1]) & U32MASK;
    D4V_RSLOT_LO_32(&c->st, 0) = sum;
    range = D4V_RC_RANGE_32(&c->st, 0) / sum;
    D4V_RC_RANGE_32(&c->st, 0) = range;
    code = (D4V_RC_CODE_32(&c->st, 0) / range) & 0xFFFFUL;
    below = ((long)code < (long)p[0]) ? 1U : 0U;
    if (below) {
        D4V_RSLOT_MID_32(&c->st, 0) = 0;
        D4V_RSLOT_HI_32(&c->st, 0) = p[0];
        p[0] = (unsigned char)(p[0] + 1U);
    } else {
        D4V_RSLOT_MID_32(&c->st, 0) = p[0];
        D4V_RSLOT_HI_32(&c->st, 0) = D4V_RSLOT_LO_32(&c->st, 0);
        p[1] = (unsigned char)(p[1] + 1U);
    }
    if (p[0] >= 0xFEU || p[1] >= 0xFEU) {
        p[0] = (unsigned char)(((unsigned int)p[0] + 1U) >> 1);
        p[1] = (unsigned char)(((unsigned int)p[1] + 1U) >> 1);
    }
    if (local) {
        *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)obj) = tmp[0];
        *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)((obj + 1) & U32MASK)) = tmp[1];
    }
    return below;
}

/* ------------------------------------------------------------------ */
/* Scores PPM orders 0..7 from the shift registers and returns the
 * winning slot address, or 0 when no order is accepted. */
unsigned int uha04_core4_score_ppm_orders(dec4v_ctx *c, unsigned int ebx_in)
{
    unsigned int r0;
    unsigned int r1;
    unsigned int tag;
    unsigned int cursor;
    unsigned int dist;
    unsigned int mask;
    unsigned int ptr;
    unsigned int addr;
    unsigned int byte_a;
    unsigned int byte_b;
    unsigned int seed;
    unsigned int al;
    unsigned int hi;
    unsigned int lo;
    unsigned int best;
    unsigned int win;
    unsigned int ord;
    unsigned int off;
    unsigned int b0;
    unsigned int b1;
    unsigned int slot;
    unsigned char *cell;

    (void)ebx_in;
    D4V_TBL_45BA4C_32(&c->st, 0) = 0;
    r0 = D4V_SHIFT_R0_32(&c->st, 0);
    r1 = D4V_SHIFT_R1_32(&c->st, 0);
    if ((r0 & 0xFFFF0000UL) == 0xFFFF0000UL)
        tag = 0x10000UL;
    else if ((r0 & 0xFFFFUL) == 0xFFFFUL)
        tag = 0x20000UL;
    else if ((r0 & 0xFF000000UL) == 0xFF000000UL)
        tag = 0x30000UL;
    else if ((r0 & 0xFF0000UL) == 0xFF0000UL)
        tag = 0x40000UL;
    else if ((r0 & 0xFF00UL) == 0xFF00UL)
        tag = 0x50000UL;
    else if ((r0 & 0xFFUL) == 0xFFUL)
        tag = 0x60000UL;
    else
        tag = 0;
    D4V_TBL_459E40_32(&c->st, 0) = (r0 >> 16) & 0xFFFFU;
    D4V_TBL_459E38_32(&c->st, 0) =
        ((r1 >> 24) + ((r0 >> 16) & 0xFF00U)) & U32MASK;
    D4V_TBL_459E3C_32(&c->st, 0) = (r0 >> 8) & 0xFFFFU;
    D4V_TBL_459E44_32(&c->st, 0) =
        (((r0 >> 8) & 0xFF00U) + (r0 & 0xFFU)) & U32MASK;
    D4V_TBL_459E48_32(&c->st, 0) =
        (((r0 >> 16) & 0xFF00U) + ((r0 >> 8) & 0xFFU)) & U32MASK;
    D4V_TBL_459E4C_32(&c->st, 0) =
        (((r0 >> 16) & 0xFF00U) + (r0 & 0xFFU)) & U32MASK;
    D4V_TBL_459E50_32(&c->st, 0) = ((r1 & 0xFFFFU) + tag) & U32MASK;
    if ((r0 & 0xFFU) == 0xFFU) {
        D4V_TBL_459E3E_16(&c->st, 0) =
            (unsigned short)(D4V_TBL_459E3E_16(&c->st, 0) + 1U);
        D4V_TBL_459E42_16(&c->st, 0) =
            (unsigned short)(D4V_TBL_459E42_16(&c->st, 0) + 1U);
    }
    cursor = D4V_DICT_CURSOR_32(&c->st, 0);
    dist = D4V_TBL_45AF7C_32(&c->st, 0);
    mask = D4V_DICT_MASK_32(&c->st, 0);
    ptr = D4V_BLK_PTR_00_DICT_32(&c->st, 0);
    addr = (mask & ((cursor - dist) & U32MASK)) & U32MASK;
    byte_a = c->blk00_dict[((addr + ptr) & U32MASK) - c->blk00_base];
    addr = (mask & ((cursor - ((dist + dist) & U32MASK)) & U32MASK)) & U32MASK;
    byte_b = c->blk00_dict[((addr + ptr) & U32MASK) - c->blk00_base];
    al = 0;
    if ((unsigned int)D4V_CTX_B_45C681_8(&c->st, 0) == dist) {
        if ((r0 & 0xFFU) == 1U)
            al = 8;
        seed = ((r0 >> 16) == 0xF6FFU) ? 1U : 0U;
    } else {
        /* unsigned; a zero distance faults like x86 DIV */
        seed = D4V_TBL_45AF38_32(&c->st, 0) % dist;
    }
    D4V_TBL_459E54_32(&c->st, 0) = (seed << 8) & U32MASK;
    hi = (byte_a - byte_b) & 0xFFU;
    lo = ((byte_a + byte_a) - byte_b) & 0xFFU;
    D4V_TBL_459E54_32(&c->st, 0) =
        (D4V_TBL_459E54_32(&c->st, 0) + hi) & U32MASK;
    c->blk13[D4V_TBL_459E54_32(&c->st, 0) * 4U + 2U] = (unsigned char)lo;
    best = 0;
    win = 8;
    if (al < 8U) {
        for (ord = 0; ord < 8U; ord++) {
            unsigned int prod;
            unsigned int den;
            unsigned int quot;
            off = (D4V_TBL_459E38_32(&c->st, ord * 4U) << 2) & U32MASK;
            cell = c->blkord[ord];
            if (cell[off + 1] == 0)
                continue;
            if (cell[off + 3] >= 0x80U)
                continue;
            prod = (unsigned int)cell[off + 3] * ((unsigned int)cell[off] << 8);
            den = (unsigned int)cell[off + 1];
            /* signed; a zero denominator faults like x86 IDIV */
            quot = (unsigned int)((int)prod / (int)den);
            if (quot > best) {
                best = quot;
                win = ord;
            }
        }
    }
    if (win < 8U) {
        off = (D4V_TBL_459E38_32(&c->st, win * 4U) << 2) & U32MASK;
        cell = c->blkord[win];
        slot = (c->blkord_base[win] + off) & U32MASK;
        b0 = cell[off];
        b1 = cell[off + 1];
        if (b0 > b1 || (cell[off + 3] & 0x7FU) > 1U) {
            unsigned int rel;
            if (D4V_TBL_45AF7C_32(&c->st, 0) > 1U)
                D4V_CTX_B_45C684_8(&c->st, 0) = (unsigned char)(win == 7U);
            if (b1 == 2U && ((b0 - 3U) & 0xFFU) < 4U) {
                rel = ((b0 << 3) - 0x18U + win) & U32MASK;
                rel = (rel + rel) & U32MASK;
                D4V_TBL_45BA4C_32(&c->st, 0) = (D4V_TBL_45AE80 + rel) & U32MASK;
            }
            if (b1 == 3U && ((b0 - 4U) & 0xFFU) < 4U) {
                rel = ((b0 << 3) - 0x20U + win) & U32MASK;
                rel = (rel + rel) & U32MASK;
                rel = (rel + 0x40U) & U32MASK;
                D4V_TBL_45BA4C_32(&c->st, 0) = (D4V_TBL_45AE80 + rel) & U32MASK;
            }
            D4V_CTX_B_45C682_8(&c->st, 0) = (unsigned char)win;
            return slot;
        }
    }
    if (D4V_TBL_45AF98_32(&c->st, 0) > 1U) {
        unsigned int at;
        unsigned char *p;
        at = D4V_TBL_45AFA0_32(&c->st, 0);
        p = c->st.g.bytes + (at - D4V_GLOBALS_BASE);
        uha04_core4_store_pointer_u32(p, uha04_core4_load_pointer_u32(p) >> 1);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Role: PPM mask/order selector. Prices the symbol (entry al) against */
/* the 4593A0 last-pos table and the 458798 frequency table (with */
/* periodic halving into 458794), maintains the 45AF94/45AF98/45AF7C */
/* best-order state, bumps 45AF38/45AF90, then drives one of several */
/* order/mask update paths keyed on 45C67D/45C67F/symbol range (shift */
/* registers 45BA18/45BA1C/45BA20, tables 434328/434338/434438 */
/* 457360/45BA58, or the 41E9F0/41E640 helpers). With nonzero entry */
/* dl it first runs the 45C65A/45C65C nibble-tickler path. */
/* Entry-live regs: al = sym (mov cl,al), dl = flag (test dl,dl). */
/* Only the low bytes are live; high bytes are dead on every path */
/* (no full-width read precedes an overwrite; verified by inspection). */
/* Callers pass high-zeroed t0 (418366/41991B mov t0,t2 after */
/* (callers ignore t0). */
/* Frame: 4 bytes (var_18 byte @ sp+0) + 5 pushed regs (t1/t2/si/ */
/* di/bp; t3 is the flag input and is NOT preserved). */
/* Globals touched: 433B40, 434328, 434338, 434438, 457360, 458794 */
/* 458798, 45879C, 4593A0, 45AF2C, 45AF38, 45AF3C, 45AF40, 45AF48 */
/* 45AF90, 45AF94, 45AF98, 45AF7C, 45BA18, 45BA1C, 45BA20, 45BA58 */
/* 45BA34, 45BA3C, 45C65A, 45C65C, 45C677, 45C678, 45C679, 45C67A */
/* 45C67B, 45C67C, 45C67D, 45C67F, 45C68E. */
/* Calls uha04_core4_update_predictor (t0=sym, t3=derived byte) and uha04_core4_select_predictor. */
/* Deviations: div @417A38 (t3 pre-zeroed) and @417CB3 (divisor is */
/* const 6) are direct C / with comments (zero divisor faults like */
/* x86); shr t0,cl @417A51 masks the count to 5 bits per x86. */
/* ------------------------------------------------------------------ */
void uha04_core4_update_ppm_history(dec4v_ctx *c, unsigned int sym, unsigned int flag)
{
    uint32_t t0 = 0, t1 = 0, t2 = 0, t3 = 0, t5 = 0, t6 = 0;
    /* prologue 0x004177A0 push t1; 0x004177A1 push t2;
     * 0x004177A2 push t4; 0x004177A3 push t5; 0x004177A4 push t6;
     * 0x004177A5 sub esp,4.
     * Callee-saved regs become C locals; the esp frame is t_18b. */

    t1 = (uint32_t)D4V_TBL_45AF90_32(&c->st, 0);
    t2 = (uint32_t)sym & 0xFFUL;
    t3 = (uint32_t)flag; /* entry dl (t3 high dead: xored before any full read) */
    ;
    if ((t3 & 0xFFUL) != 0) {
        unsigned int parity;
        unsigned int flip;
        unsigned char n0;
        unsigned char n1;
        unsigned char low;
        unsigned char probe;
        low = (unsigned char)t2;
        parity = (unsigned int)D4V_TBL_45AF38_8(&c->st, 0) & 1U;
        n0 = D4V_CTX_B_45C65A_8(&c->st, parity);
        n0 = (unsigned char)((n0 + n0) & 0x0FU);
        D4V_CTX_B_45C65A_8(&c->st, parity) = n0;
        n1 = D4V_CTX_B_45C65C_8(&c->st, parity);
        n1 = (unsigned char)((n1 + n1) & 0x0FU);
        D4V_CTX_B_45C65C_8(&c->st, parity) = n1;
        D4V_CTX_B_45C68E_8(&c->st, 0) = 0;
        if (low >= 0x80U) {
            if (low == 0xFFU) {
                n1 = (unsigned char)(n1 + 1U);
                D4V_CTX_B_45C65C_8(&c->st, parity) = n1;
                flip = parity == 0U ? 1U : 0U;
                probe = D4V_CTX_B_45C65A_8(&c->st, flip);
                if (probe == 0x0FU && probe == n1)
                    D4V_CTX_B_45C68E_8(&c->st, 0) = 2;
            } else if (low <= 0xDFU || (low >= 0xF2U && low <= 0xF6U)) {
                n0 = (unsigned char)(n0 + 1U);
                D4V_CTX_B_45C65A_8(&c->st, parity) = n0;
                flip = parity == 0U ? 1U : 0U;
                probe = D4V_CTX_B_45C65C_8(&c->st, flip);
                if (probe == 0x0FU && probe == n0)
                    D4V_CTX_B_45C68E_8(&c->st, 0) = 1;
            }
        }
    }
    if ((t2 & 0xFFUL) != 0 && (t2 & 0xFFUL) != 0xFFUL) {
    {
        uint32_t cursor;
        uint32_t mask;
        uint32_t dist;
        uint32_t slot;
        cursor = (uint32_t)D4V_DICT_CURSOR_32(&c->st, 0);
        mask = (uint32_t)D4V_DICT_MASK_32(&c->st, 0);
        dist = (cursor - (uint32_t)D4V_TBL_4593A0_32(&c->st, (t2 & 0xFFUL) * 4U)) & mask;
        if (dist >= 0x100UL) {
            dist = (cursor - (uint32_t)D4V_TBL_4593A0_32(&c->st, ((t2 - 1UL) & 0xFFUL) * 4U)) & mask;
            if (dist >= 0x100UL)
                dist = (cursor - (uint32_t)D4V_TBL_4593A0_32(&c->st, ((t2 + 1UL) & 0xFFUL) * 4U)) & mask;
        }
        if (dist != 0 && dist < 0x100UL) {
            uint32_t best;
            D4V_TBL_458798_32(&c->st, dist * 4U) =
                (uint32_t)D4V_TBL_458798_32(&c->st, dist * 4U) + 1U;
            best = (uint32_t)D4V_TBL_45AF98_32(&c->st, 0);
            if (dist != best) {
                uint32_t at;
                uint32_t ptr;
                at = (cursor - best) & mask;
                ptr = (uint32_t)D4V_BLK_PTR_00_DICT_32(&c->st, 0);
                if ((t2 & 0xFFUL) != (uint32_t)c->blk00_dict[((at + ptr) & U32MASK) - c->blk00_base])
                    t1 = (t1 + 1U) & U32MASK;
                else
                    D4V_TBL_458798_32(&c->st, best * 4U) =
                        (uint32_t)D4V_TBL_458798_32(&c->st, best * 4U) + 1U;
                slot = (uint32_t)D4V_TBL_45AF94_32(&c->st, 0);
                if (dist != slot)
                    D4V_TBL_45AF94_32(&c->st, 0) = (unsigned int)dist;
                else if ((uint32_t)D4V_TBL_458798_32(&c->st, slot * 4U)
                    >= (uint32_t)D4V_TBL_458798_32(&c->st, best * 4U)) {
                    D4V_TBL_45AF94_32(&c->st, 0) = (unsigned int)best;
                    D4V_TBL_45AF98_32(&c->st, 0) = (unsigned int)dist;
                    if (dist > 1UL)
                        D4V_TBL_45AF7C_32(&c->st, 0) = (unsigned int)dist;
                }
            }
        }
    }
        if (t1 < 0x40UL)
            t1 = (t1 + 1) & U32MASK;
        else {
            t6 = (uint32_t)D4V_TBL_45879C_32(&c->st, 0);
            t1 = 0;
            t6 = (t6 + 1) & U32MASK;
            D4V_TBL_45879C_32(&c->st, 0) = (unsigned int)t6;
            for (t0 = 0; t0 != 0x400UL; ) {
                t3 = (uint32_t)D4V_TBL_458798_32(&c->st, t0);
                t3 >>= 1;
                t0 = (t0 + 4) & U32MASK;
                t1 = (t1 + t3) & U32MASK;
                D4V_TBL_458794_32(&c->st, t0) = (unsigned int)t3;
            }
        }
        t0 = 0;
        t0 |= (t2 & 0xFFUL);
        t3 = (uint32_t)D4V_DICT_CURSOR_32(&c->st, 0);
        D4V_TBL_4593A0_32(&c->st, (t0 & 0xFFUL) * 4) = (unsigned int)t3;
    }
    {
        uint32_t cls;
        unsigned char adj;
        unsigned char nb;
        cls = (uint32_t)D4V_CTX_B_45C67D_8(&c->st, 0);
        t0 = (t0 & 0xFFFFFF00UL) | cls;
        D4V_TBL_45AF90_32(&c->st, 0) = (unsigned int)t1;
        if (cls != 0) {
        adj = (unsigned char)((t2 & 0xFFUL) - (uint32_t)D4V_CTX_B_45C679_8(&c->st, 0));
        nb = D4V_CTX_B_45C67B_8(&c->st, 0);
        if (nb != 0)
            adj = (unsigned char)(0U - adj);
        if (adj >= 0x80U) {
            nb = (unsigned char)(nb == 0);
            D4V_CTX_B_45C67B_8(&c->st, 0) = nb;
        }
        t0 = (t0 & 0xFFFFFF00UL) | adj;
        t2 = (t2 & 0xFFFF00FFUL) | (cls << 8);
        if (cls == 1) {
            t3 = ((uint32_t)D4V_TBL_45AF3C_32(&c->st, 0) - 0x203UL) & 0xFUL;
            t3 = (uint32_t)d4v_t434328[t3] << 4;
            t0 = (uint32_t)d4v_t434338[t0 & 0xFFUL];
            t3 = (t3 + t0 + 0x203UL) & U32MASK;
            D4V_TBL_45AF90_32(&c->st, 0) = (unsigned int)t1;
            D4V_TBL_45AF3C_32(&c->st, 0) = (unsigned int)t3;
        } else {
            uint32_t base;
            unsigned char idx_b;
            idx_b = (unsigned char)t0;
            base = ((uint32_t)D4V_TBL_45AF48_32(&c->st, 0) << 4) & U32MASK;
            t3 = base;
            D4V_TBL_45AF90_32(&c->st, 0) = (unsigned int)t1;
            if (cls == 2) {
                t0 = ((uint32_t)d4v_t434338[idx_b] + base + 0x223UL) & U32MASK;
                D4V_TBL_45AF3C_32(&c->st, 0) = (unsigned int)t0;
            } else if (cls == 3) {
                unsigned char idx;
                uint32_t slot;
                idx = idx_b;
                if (D4V_CTX_B_45C677_8(&c->st, 0) != 0) {
                    unsigned char nb;
                    idx = (unsigned char)((t2 & 0xFFUL) - ((uint32_t)D4V_SHIFT_R0_32(&c->st, 0) >> 16));
                    nb = D4V_CTX_B_45C67C_8(&c->st, 0);
                    D4V_CTX_B_45C67B_8(&c->st, 0) = nb;
                    if (nb != 0)
                        idx = (unsigned char)(0U - idx);
                    if (idx >= 0x80U)
                        D4V_CTX_B_45C67B_8(&c->st, 0) = (unsigned char)(nb == 0);
                }
                slot = (uint32_t)D4V_CTX_B_45C678_8(&c->st, 0);
                if ((t2 & 0xFFUL) == (uint32_t)D4V_TBL_45BA58_8(&c->st, slot & 0xFFUL))
                    D4V_TBL_457360_32(&c->st, slot * 4U) =
                        (uint32_t)D4V_TBL_457360_32(&c->st, slot * 4U) + 1U;
                else
                    D4V_TBL_457360_32(&c->st, slot * 4U) =
                        (uint32_t)D4V_TBL_457360_32(&c->st, slot * 4U) >> 1;
                t3 = (uint32_t)d4v_t434438[idx];
                t0 = (((uint32_t)D4V_TBL_45AF48_32(&c->st, 0) << 5) + t3 + 0x243UL) & U32MASK;
                D4V_TBL_45AF3C_32(&c->st, 0) = (unsigned int)t0;
            } else if (cls == 4) {
                t0 = (uint32_t)d4v_t434338[idx_b];
                t3 = (base + t0 + 0x2A3UL) & U32MASK;
                D4V_TBL_45AF3C_32(&c->st, 0) = (unsigned int)t3;
            } else {
                t3 = idx_b;
                uha04_core4_update_predictor(c, t2 & 0xFFUL, t3);
            }
        }
        }
    }
    {
        uint32_t flag67;
        uint32_t sym;
        flag67 = (uint32_t)D4V_CTX_B_45C67F_8(&c->st, 0);
        sym = t2 & 0xFFUL;
        t1 = (uint32_t)D4V_TBL_45AF90_32(&c->st, 0);
        D4V_TBL_45AF38_32(&c->st, 0) =
            (uint32_t)D4V_TBL_45AF38_32(&c->st, 0) + 1U;
        if (flag67 != 0 || sym < 4UL || sym > 6UL
            || (uint32_t)D4V_SHIFT_R0_8(&c->st, 0) != 0xDFU) {
            uint32_t r0;
            uint32_t r1;
            uint32_t r2;
            uint32_t byte;
            r0 = (uint32_t)D4V_SHIFT_R0_32(&c->st, 0);
            r1 = (uint32_t)D4V_SHIFT_R1_32(&c->st, 0);
            r2 = (uint32_t)D4V_SHIFT_R2_32(&c->st, 0);
            if (flag67 == 0 && sym >= 4UL && sym <= 6UL)
                byte = 0xDFUL;
            else
                byte = sym;
            D4V_SHIFT_R2_32(&c->st, 0) = (unsigned int)((r2 << 8) + (r1 >> 24));
            D4V_SHIFT_R1_32(&c->st, 0) = (unsigned int)((r1 << 8) + (r0 >> 24));
            D4V_SHIFT_R0_32(&c->st, 0) = (unsigned int)((r0 << 8) + byte);
        }
        {
            uint32_t cls;
            uint32_t width;
            cls = (uint32_t)D4V_CTX_B_45C67D_8(&c->st, 0);
            t2 = (t2 & 0xFFFFFF00UL) | cls;
            D4V_TBL_45AF90_32(&c->st, 0) = (unsigned int)t1;
            if (cls == 0)
                return;
            t5 = (uint32_t)D4V_TBL_45AF48_32(&c->st, 0);
            width = (uint32_t)D4V_TBL_45AF40_32(&c->st, 0);
            t3 = (uint32_t)D4V_TBL_45AF38_32(&c->st, 0) % width;
            D4V_TBL_45AF48_32(&c->st, 0) = (unsigned int)t3;
            D4V_CTX_B_45C679_8(&c->st, 0) = (unsigned char)(
                (uint32_t)D4V_SHIFT_R0_32(&c->st, 0)
                >> ((uint32_t)D4V_CTX_B_45C67A_8(&c->st, 0) & 31UL));
            t2 = (t2 & 0xFFFF00FFUL) | (cls << 8);
            if (cls == 3) {
                uint32_t slot;
                uint32_t r0;
                uint32_t mix;
                uint32_t streak;
                unsigned int hot;
                r0 = (uint32_t)D4V_SHIFT_R0_32(&c->st, 0);
                slot = (uint32_t)D4V_TBL_45AF38_32(&c->st, 0) % 6U;
                D4V_CTX_B_45C678_8(&c->st, 0) = (unsigned char)slot;
                hot = (uint32_t)D4V_TBL_457360_32(&c->st, slot * 4U) > 8UL;
                mix = (uint32_t)D4V_CTX_B_45C679_8(&c->st, 0)
                    + ((r0 & 0xFFUL) - (r0 >> 24));
                D4V_TBL_45BA58_8(&c->st, slot) = (unsigned char)mix;
                streak = (uint32_t)D4V_TBL_45AF2C_32(&c->st, 0);
                if (hot && streak < 5UL) {
                    D4V_CTX_B_45C677_8(&c->st, 0) = 1;
                    D4V_CTX_B_45C67C_8(&c->st, 0) = D4V_CTX_B_45C67B_8(&c->st, 0);
                    D4V_CTX_B_45C67B_8(&c->st, 0) = 0;
                    D4V_TBL_45AF3C_32(&c->st, 0) =
                        (unsigned int)(((t5 << 5) + 0x253UL) & U32MASK);
                    D4V_CTX_B_45C679_8(&c->st, 0) =
                        D4V_TBL_45BA58_8(&c->st, slot);
                } else
                    D4V_CTX_B_45C677_8(&c->st, 0) = 0;
                if (hot)
                    D4V_TBL_45AF2C_32(&c->st, 0) = (unsigned int)(streak + 1U);
                else
                    D4V_TBL_45AF2C_32(&c->st, 0) = 0;
                D4V_TBL_45AF90_32(&c->st, 0) = (unsigned int)t1;
                return;
            }
            if (cls >= 5)
                uha04_core4_select_predictor(c);
            return;
        }
    }

}

/* ------------------------------------------------------------------ */
/* Role: PPM child-table allocator/init. Folds the symbol (entry al */
/* complemented into dl) with the 45C689 escape-state machine and the */
/* 45CD28/45BA44/43120C position bounds: either plants an escape flag */
/* (45C689=1/0x20), emits the raw byte via sub_4221F0, runs the */
/* 43691C-classified multi-byte emit loop (tables off_4362C0/436450 */
/* 436976/45C68C-derived index), or the differenced single emit. */
/* Entry-live regs: al = sym ONLY (first use mov dl,al). Deviation: */
/* entry t3 is destroyed by that same mov (callers set it anyway: 0 */
/* at 418357 via xor t3,t3, 1 at 419911 via mov t3,1), so the flag */
/* parameter is currently dead; entry t2 is likewise never read */
/* before overwrite (first read test cl,cl follows mov cl,[45C689]). */
/* Kept as (c, sym, flag) per caller discipline, with flag documented */
/* dead in this build. */
/* UNCERTAIN(004183D4): whether the t3 slot is a vestigial flag or */
/* padding is unknowable from two call sites; the translation keeps */
/* it verbatim (dl overwritten on entry). Returns void (both callers */
/* ignore t0; all exits leave call residue). Frame: no locals */
/* 4 pushed regs (t1/t2/t3/t4). */
/* Globals touched: 43120C, 436976, 43691C, 4362C0, 436450, 45BA44 */
/* 45CD28, 45C689, 45C68C. */
/* Calls d4v_4221f0 (t0 = emit item). */
/* ------------------------------------------------------------------ */
/* Emit one escaped literal. sym is stored complemented. The context
 * byte 45C689 selects a run of literal bytes, a class change, or a
 * single translated byte from the 436254 table. */
void uha04_core4_emit_ppm_translated_symbol(dec4v_ctx *c, unsigned int sym, unsigned int flag)
{
    unsigned int symbol;
    unsigned int mode;
    unsigned int produced;
    unsigned int cls;
    unsigned int len;
    unsigned int ptr;
    unsigned int byte;
    (void)flag;

    symbol = (~(sym & 0xFFU)) & 0xFFU;
    mode = (unsigned int)D4V_CTX_B_45C689_8(&c->st, 0);
    produced = (unsigned int)D4V_IO_OUT_TOTAL_32(&c->st, 0);
    if (mode == 1U) {
        unsigned int mark;
        D4V_CTX_B_45C689_8(&c->st, 0) = 0;
        if (produced < (unsigned int)D4V_TBL_45BA44_32(&c->st, 0)) {
            mark = ((unsigned int)D4V_CTX_B_45C68C_8(&c->st, 0) - 0xA6UL) & U32MASK;
            mark = (mark * 11U) & U32MASK;
            byte = d4v_t436254[(1826UL + mark + symbol) & U32MASK];
            uha04_core4_emit_byte(c, byte & 0xFFU);
            return;
        }
        if (symbol == 0xFEU) {
            uha04_core4_emit_byte(c, 0xFEU);
            return;
        }
        uha04_core4_emit_byte(c, 0);
        uha04_core4_emit_byte(c, 0);
        uha04_core4_emit_byte(c, 3);
        uha04_core4_emit_byte(c, 3);
        uha04_core4_emit_byte(c, symbol);
        return;
    }
    if (produced >= (unsigned int)D4V_TBL_45BA44_32(&c->st, 0) && symbol == 0xFEU) {
        D4V_CTX_B_45C689_8(&c->st, 0) = 1;
        return;
    }
    if (produced >= (unsigned int)D4V_PREFIX_SUM_TMP_32(&c->st, 0)
        || (symbol < 0x80U && mode == 0U)) {
        uha04_core4_emit_byte(c, symbol);
        return;
    }
    cls = d4v_t43691C[symbol];
    if (cls >= 0xC8U) {
        uha04_core4_emit_byte(c, (symbol - mode) & 0xFFU);
        D4V_CTX_B_45C689_8(&c->st, 0) = 0;
        return;
    }
    if (cls == 0x64U) {
        D4V_CTX_B_45C68C_8(&c->st, 0) = (unsigned char)symbol;
        D4V_CTX_B_45C689_8(&c->st, 0) = 1;
        return;
    }
    if (cls == 0x63U) {
        D4V_CTX_B_45C689_8(&c->st, 0) = 0x20;
        return;
    }
    ptr = d4v_t4362C0[cls];
    len = d4v_t436450[cls];
    if (mode != 0U) {
        byte = (~uha04_core4_load_global_u8(c, ptr) - 0x20U) & 0xFFU;
        uha04_core4_emit_byte(c, byte);
        ptr = (ptr + 1U) & U32MASK;
        len = (len - 1U) & 0xFFU;
        D4V_CTX_B_45C689_8(&c->st, 0) = 0;
    }
    while (len != 0U) {
        byte = (~uha04_core4_load_global_u8(c, ptr)) & 0xFFU;
        uha04_core4_emit_byte(c, byte);
        ptr = (ptr + 1U) & U32MASK;
        len = (len - 1U) & 0xFFU;
    }
}

void uha04_core4_rescale_ppm_orders(dec4v_ctx *c, unsigned int sym)
{
    unsigned int symbol;
    unsigned int ord;
    unsigned int acc;
    unsigned int addr;
    unsigned char *c4;
    unsigned char c4tmp[2];
    int c4copy;

    symbol = sym & 0xFFU;
    addr = (unsigned int)D4V_TBL_45BA4C_32(&c->st, 0);
    c4 = uha04_core4_resolve_contiguous_span(c, (uint32_t)addr, 2);
    c4copy = 0;
    if (!c4) {
        c4tmp[0] = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)addr);
        c4tmp[1] = *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(addr + 1U));
        c4 = c4tmp;
        c4copy = 1;
    }
    acc = (unsigned int)D4V_TBL_45AF88_32(&c->st, 0);
    for (ord = 0; ord < 8U; ord++) {
        unsigned int cnt1;
        unsigned int num;
        unsigned int den;
        unsigned int quot;
        unsigned char *slot;
        unsigned int off;
        unsigned int ctx;

        slot = c->blkord[ord];
        off = ((unsigned int)D4V_TBL_459E38_32(&c->st, ord * 4U) << 2) & U32MASK;
        cnt1 = slot[off + 1U];
        if (cnt1 == 0U) {
            slot[off] = 2;
            slot[off + 1U] = 2;
            slot[off + 2U] = (unsigned char)symbol;
            slot[off + 3U] = 0;
            continue;
        }
        ctx = (unsigned int)D4V_CTX_B_45C682_8(&c->st, 0);
        if (ord == ctx) {
            if (D4V_CTX_B_45C685_8(&c->st, 0) != 0) {
                if (symbol == slot[off + 2U]) {
                    D4V_CTX_B_45C68D_8(&c->st, 0) = 0;
                    num = slot[off];
                } else
                    num = slot[off + 1U];
                den = ((unsigned int)slot[off] + (unsigned int)slot[off + 1U]) & U32MASK;
                quot = (num << 14) / den;
                quot = *(unsigned short *)(void *)uha04_core4_resolve_fixed_offset(c, 96616UL + (quot & U32MASK) * 2U);
                acc = (acc + (quot & 0xFFFFU)) & U32MASK;
            }
            if (addr != 0U) {
                if (symbol == slot[off + 2U])
                    c4[0] = (unsigned char)(c4[0] + 1U);
                else
                    c4[1] = (unsigned char)(c4[1] + 1U);
                if (c4[0] >= 0xFEU || c4[1] >= 0xFEU) {
                    c4[0] = (unsigned char)(((unsigned int)c4[0] + 1U) >> 1);
                    c4[1] = (unsigned char)(((unsigned int)c4[1] + 1U) >> 1);
                }
            }
        }
        slot[off + 3U] = (unsigned char)(slot[off + 3U] & 0x7FU);
        if (symbol == slot[off + 2U]) {
            if (slot[off] >= 0xFEU) {
                slot[off] = (unsigned char)(((unsigned int)slot[off] + 1U) >> 1);
                slot[off + 1U] = (unsigned char)(((unsigned int)slot[off + 1U] + 1U) >> 1);
            }
            slot[off] = (unsigned char)(slot[off] + 1U);
            if (slot[off + 3U] < 0x7FU)
                slot[off + 3U] = (unsigned char)(slot[off + 3U] + 1U);
        } else {
            if (slot[off + 1U] >= 0xFEU) {
                slot[off] = (unsigned char)(((unsigned int)slot[off] + 1U) >> 1);
                slot[off + 1U] = (unsigned char)(((unsigned int)slot[off + 1U] + 1U) >> 1);
            }
            slot[off + 1U] = (unsigned char)(slot[off + 1U] + 1U);
            if (slot[off + 3U] < 2U) {
                slot[off + 2U] = (unsigned char)symbol;
                slot[off + 3U] = 0x80U;
            } else
                slot[off + 3U] = (unsigned char)((slot[off + 3U] >> 1) + 0x80U);
        }
    }
    if (c4copy) {
        *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)addr) = c4tmp[0];
        *(unsigned char *)uha04_core4_resolve_address(c, (uint32_t)(addr + 1U)) = c4tmp[1];
    }
    D4V_TBL_45AF88_32(&c->st, 0) = acc;
    D4V_TBL_45BA4C_32(&c->st, 0) = addr;
}
