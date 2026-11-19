/* Core-4 callback buffering and legacy input/output counters. */
#include "uha04_dec4_int.h"

/* indirect stream reader ([4370D8]): read up to n bytes to dst, return
 * bytes read (0 at EOF). 45CD24 is NOT bumped here: consumption is
 * counted per byte by sub_4220B0. */
unsigned int uha04_core4_read_stream(dec4v_ctx *c, unsigned int dst,
                               unsigned int n, unsigned int aux)
{
    int r;
    (void)aux;
    if (c->err) return 0;
    if (n > 65536U) n = 65536U;
    if (n == 0) return 0;
    r = c->rcb(c->rctx, c->io_mem + (dst & 0xFFFFU), n);
    if (r <= 0) return 0;
    return (unsigned int)r;
}

/* sub_421F50: refill input buffer through the [4370D8] reader. */
static void uha04_core4_refill_input(dec4v_ctx *c)
{
    unsigned int got;
    if (c->err) { D4V_IO_IN_VALID_32(&c->st, 0) = 0; D4V_IO_IN_POS_32(&c->st, 0) = 0; return; }
    D4V_IO_SNAP_IN_32(&c->st, 0) = D4V_IO_IN_TOTAL_32(&c->st, 0);
    D4V_IO_IN_POS_32(&c->st, 0) = 0;
    D4V_IO_SNAP_OUT_32(&c->st, 0) = D4V_IO_OUT_TOTAL_32(&c->st, 0);
    got = uha04_core4_read_stream(c, D4V_IO_IN_PTR_32(&c->st, 0), D4V_IO_IN_CAP_32(&c->st, 0), 0);
    D4V_IO_IN_VALID_32(&c->st, 0) = got;
    if (!got) {
        D4V_IO_ERR_32(&c->st, 0) = 3;
        c->err = 3;
    }
}

/* sub_4220B0: input byte. Increments 45CD24. */
unsigned int uha04_core4_read_byte(dec4v_ctx *c)
{
    unsigned int pos;
    if (D4V_IO_IN_POS_32(&c->st, 0) >= D4V_IO_IN_VALID_32(&c->st, 0))
        uha04_core4_refill_input(c);
    if (c->err) return 0;
    pos = D4V_IO_IN_POS_32(&c->st, 0);
    D4V_IO_IN_TOTAL_32(&c->st, 0) = D4V_IO_IN_TOTAL_32(&c->st, 0) + 1;
    D4V_IO_IN_POS_32(&c->st, 0) = pos + 1;
    return (unsigned int)c->io_mem[(D4V_IO_IN_PTR_32(&c->st, 0) + pos) & 0x3FFFFU];
}

/* sub_4221F0: output byte (al). Appends at 436ED4+45CD1C, bumps 45CD1C
 * and 45CD28, flushes via 422110 when 45CD1C reaches 45CD10. */
void uha04_core4_emit_byte(dec4v_ctx *c, unsigned int b)
{
    unsigned int at;
    if (c->err) return;
    at = D4V_IO_OUT_POS_32(&c->st, 0);
    c->io_mem[(D4V_IO_OUT_PTR_32(&c->st, 0) + at) & 0x3FFFFU] = (unsigned char)b;
    D4V_IO_OUT_POS_32(&c->st, 0) = at + 1;
    D4V_IO_OUT_TOTAL_32(&c->st, 0) = D4V_IO_OUT_TOTAL_32(&c->st, 0) + 1;
    if (at + 1 >= D4V_IO_OUT_CAP_32(&c->st, 0))
        uha04_core4_flush_output(c);
}

/* sub_422110: flush output buffer through the write callback. */
void uha04_core4_flush_output(dec4v_ctx *c)
{
    unsigned int n = D4V_IO_OUT_POS_32(&c->st, 0);
    if (c->err) return;
    if (n) {
        if (c->wcb(c->wctx, c->io_mem + D4V_IO_OUT_PTR_32(&c->st, 0), n) != 0)
            c->err = 4;
        D4V_IO_OUT_POS_32(&c->st, 0) = 0;
    }
}

/* Slide the unread input to the front of the buffer and pull more
 * bytes until at least n are available. A short read sets error 3. */
void uha04_core4_ensure_input(dec4v_ctx *c, unsigned int n)
{
    unsigned int valid;
    unsigned int pos;
    unsigned int unread;
    unsigned int base;
    unsigned int have;
    unsigned int got;
    unsigned int room;

    valid = D4V_IO_IN_VALID_32(&c->st, 0);
    pos = D4V_IO_IN_POS_32(&c->st, 0);
    unread = valid - pos;
    if (unread >= n) {
        D4V_IO_IN_VALID_32(&c->st, 0) = valid;
        return;
    }
    base = D4V_IO_IN_PTR_32(&c->st, 0);
    uha04_core4_move_arena_bytes(c, base, base + pos, unread);
    D4V_IO_SNAP_IN_32(&c->st, 0) = D4V_IO_IN_TOTAL_32(&c->st, 0);
    D4V_IO_IN_POS_32(&c->st, 0) = 0;
    D4V_IO_SNAP_OUT_32(&c->st, 0) = D4V_IO_OUT_TOTAL_32(&c->st, 0);
    have = unread;
    for (;;) {
        base = D4V_IO_IN_PTR_32(&c->st, 0);
        room = D4V_IO_IN_CAP_32(&c->st, 0) - have;
        D4V_IO_IN_VALID_32(&c->st, 0) = have;
        got = uha04_core4_read_stream(c, base + have, room, have);
        if (got == 0) {
            D4V_IO_ERR_32(&c->st, 0) = 3;
            return;
        }
        have += got;
        if (have >= n)
            break;
    }
    D4V_IO_IN_VALID_32(&c->st, 0) = have;
}
