/* Core-4 arena address compatibility, allocation and byte/word operations. */
#include "uha04_dec4_int.h"

unsigned char *uha04_core4_resolve_fixed_offset(dec4v_ctx *c, uint32_t off)
{
    /* off is relative to D4V_FIXED_BASE.  The arena computes the
     * address in 32 bits (the macro casts the offset to unsigned) and
     * clamps it at V4_ARENA-8, so an index that runs past the globals
     * wraps back into the arena - and into the model blocks, which hold
     * live data.  The port has to wrap the same way to read the same
     * bytes. */
    uint32_t addr = (D4V_FIXED_BASE + off) & 0xFFFFFFFFUL;
    if (addr > (0x04000000UL - 8UL))
        return c->fx_gap; /* the arena's tail is zero */
    if (addr >= D4V_GLOBALS_BASE && addr < D4V_GLOBALS_END)
        return c->st.g.bytes + (addr - D4V_GLOBALS_BASE);
    if (addr >= D4V_MODEL_BASE) {
        unsigned char *p = uha04_core4_resolve_model_address(c, addr);
        if (p)
            return p;
        return c->fx_gap;
    }
    if (addr < D4V_IO_SIZE)
        return c->io_mem + addr;
    return c->fx_gap;
}

/* sub_40D070: bump allocator over the arena (the original manages a real
 * heap with freelists; sizes/aligns below mirror the init sequence). */
uint32_t uha04_core4_allocate_span(dec4v_ctx *c, uint32_t size)
{
    uint32_t p;
    unsigned char *mem;
    if (size == 0) return 0;
    p = (c->hi + 15u) & ~15u;
    c->hi = p + size;
    /* I/O buffers live in the single io_mem slab.  Model blocks are
     * their own allocations; an address between two of them is a
     * 16-byte alignment hole and stays zero. */
    if (p < D4V_MODEL_BASE)
        return p;
    if (c->nspan >= 40)
        return 0;
    mem = (unsigned char *)calloc(1, (size_t)size);
    if (!mem)
        return 0;
    c->span[c->nspan].base = p;
    c->span[c->nspan].size = size;
    c->span[c->nspan].p = mem;
    c->nspan++;
    {
        uint32_t first, last, page_addr;
        unsigned si;
        si = (unsigned)(c->nspan - 1);
        first = p & ~4095u;
        last = (p + size - 1u) & ~4095u;
        for (page_addr = first; page_addr <= last; page_addr += 4096u) {
            uint32_t idx;
            idx = (page_addr - D4V_MODEL_BASE) >> 12;
            if (idx < 4096u)
                c->page_span[idx] = (unsigned short)si;
        }
    }
    return p;
}

/* sub_425810(t1=count, t3=dst, t0=val): fill count u16 with val. */
void uha04_core4_fill_u16(dec4v_ctx *c, unsigned int count, unsigned int dst,
                       unsigned int val)
{
    unsigned int i;
    for (i = 0; i < count; i++)
        uha04_core4_store_u16(c, (uint32_t)(dst + 2 * i), (unsigned short)val);
}

/* ---- byte pump (sub_4220B0 / sub_4221F0 / sub_422110 / sub_421F50) ---- */

/* sub_4285A0: memmove used by the 421FA0 compact path
 * (dst=t0, src=t3, n=t1; arena offsets). */
void uha04_core4_move_arena_bytes(dec4v_ctx *c, unsigned int dst, unsigned int src,
                        unsigned int n)
{
    unsigned char *d;
    unsigned char *s;
    if (n == 0)
        return;
    d = uha04_core4_resolve_contiguous_span(c, (uint32_t)dst, (int)n);
    s = uha04_core4_resolve_contiguous_span(c, (uint32_t)src, (int)n);
    if (d && s) {
        memmove(d, s, (size_t)n);
        return;
    }
    /* The two ranges are not each inside one allocation. */
    while (n) {
        *uha04_core4_resolve_address(c, (uint32_t)dst) = *uha04_core4_resolve_address(c, (uint32_t)src);
        dst++;
        src++;
        n--;
    }
}

/* ---- shared worker helpers (single copy; draft-local copies
 * of these macros/helpers were stripped at integration) ---- */

/* Exact 32-bit arithmetic shift right (x86 SAR semantics, count masked). */
uint32_t uha04_core4_arithmetic_shift_right(uint32_t v, unsigned int n)
{
    uint32_t s;
    n &= 31u;
    if (n == 0)
        return v & U32MASK;
    if (v & 0x80000000UL) {
        s = (0xFFFFFFFFUL << (32u - n)) & U32MASK;
        return (s | (v >> n)) & U32MASK;
    }
    return (v >> n) & U32MASK;
}

/* sub_40D570-style byte fill (t1=len, t3=val, t0=dst in the original). */
void uha04_core4_fill_arena_bytes(dec4v_ctx *c, unsigned int len, unsigned int dst,
                     unsigned int val)
{
    /* Storage-aware: a fill can run past the end of the globals array
     * into the arena's zero gap, which the port stands in for with one
     * byte, so it stops there. */
    uint32_t a = (uint32_t)dst;
    uint32_t n = (uint32_t)len;
    unsigned char v = (unsigned char)(val & 0xFFU);
    while (n > 0) {
        uint32_t chunk;
        uint32_t end;
        unsigned char *p;
        int si;
        p = 0;
        if (a >= D4V_GLOBALS_BASE && a < D4V_GLOBALS_END) {
            end = D4V_GLOBALS_END;
            p = c->st.g.bytes + (a - D4V_GLOBALS_BASE);
        } else if (a < D4V_IO_SIZE) {
            end = D4V_IO_SIZE;
            p = c->io_mem + a;
        } else if ((si = uha04_core4_find_span(c, a)) >= 0) {
            end = c->span[si].base + c->span[si].size;
            p = c->span[si].p + (a - c->span[si].base);
        } else if (a >= D4V_MODEL_BASE) {
            int i;
            uint32_t next;
            next = 0;
            for (i = 0; i < c->nspan; i++) {
                if (c->span[i].base > a) {
                    next = c->span[i].base;
                    break;
                }
            }
            /* Alignment hole between two blocks: those bytes are zero
             * and count toward the length.  Past the last block the
             * hole is the arena's infinite zero gap, written once. */
            if (next && next - a <= n) {
                n -= next - a;
                a = next;
                continue;
            }
            uha04_core4_audit_write(a, 1);
            memset(c->fx_gap, (int)v, (size_t)1);
            break;
        } else {
            uha04_core4_audit_write(a, 1);
            memset(c->fx_gap, (int)v, (size_t)1);
            break;
        }
        chunk = n;
        if (a + chunk > end)
            chunk = end - a;
        uha04_core4_audit_write(a, (int)chunk);
        memset(p, (int)v, (size_t)chunk);
        a += chunk;
        n -= chunk;
    }
}
