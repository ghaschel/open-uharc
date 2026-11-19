/* Core-5 callback buffering and range interval decoding. */
#include "uha04_dec5_int.h"

/* ------------------------------------------------------------------ */
/* buffered input / output                                             */
/* ------------------------------------------------------------------ */

static int uha04_core5_read_byte(d5v *d)
{
    int n;
    if (d->in_pos >= d->in_avail) {
        n = d->rcb(d->rctx, d->inb, d->in_cap);
        if (n <= 0) {
            d->err = 3;
            return 0;
        }
        d->in_avail = (unsigned)n;
        d->in_pos = 0;
    }
    d->in_tot++;
    return d->inb[d->in_pos++];
}

void uha04_core5_emit_bytes(d5v *d, const unsigned char *p, unsigned long n)
{
#if U4_DEBUG
    fprintf(stderr, "    putraw n=%lu err=%d fill=%u cap=%u\n", n, d->err,
            d->out_fill, d->out_cap);
#endif
    if (d->out_tot >= d->out_len) return;
    if (n > d->out_len - d->out_tot) n = d->out_len - d->out_tot;
    while (n) {
        unsigned room = d->out_cap - d->out_fill;
        unsigned chunk = (n < (unsigned long)room) ? (unsigned)n : room;
        memcpy(d->outb + d->out_fill, p, chunk);
        d->out_fill += chunk;
        p += chunk;
        n -= chunk;
        if (d->out_fill == d->out_cap) {
            if (d->wcb(d->wctx, d->outb, d->out_fill) != 0) d->err = 4;
            d->out_fill = 0;
        }
    }
}

void uha04_core5_emit_byte(d5v *d, unsigned b)
{
    unsigned char c = (unsigned char)(b & 0xFFu);
    uha04_core5_emit_bytes(d, &c, 1);
    d->out_tot++;
}

/* ------------------------------------------------------------------ */
/* range decoder (0.4 family: 5 byte init, renorm < 0x1000000)        */
/* ------------------------------------------------------------------ */

void uha04_core5_range_init(d5v *d)
{
    int i;
    unsigned long v = 0;
    for (i = 0; i < 5; i++) v = ((v << 8) | (unsigned long)uha04_core5_read_byte(d)) & D5V_M32;
    d->code = v;
    d->range = D5V_M32;
}

/* narrow the coder to [clo,chi) of total ct, then renormalise */
void uha04_core5_range_apply_interval(d5v *d)
{
    unsigned long u = d->range;
    unsigned long lo = d->clo;
#if U4_DEBUG
    fprintf(stderr, "  narrow ct=%lu lo=%lu hi=%lu code=%08lX range=%08lX\n",
            d->ct, d->clo, d->chi, d->code, d->range);
#endif
    d->code = (d->code - ((u * lo) & D5V_M32)) & D5V_M32;
    d->range = (u * (d->chi - lo)) & D5V_M32;
    while (d->range < 0x1000000UL) {
        d->code = ((d->code << 8) | (unsigned long)uha04_core5_read_byte(d)) & D5V_M32;
        d->range = (d->range << 8) & D5V_M32;
        if (d->err) break;
    }
#if U4_DEBUG
    fprintf(stderr, "  -> code=%08lX range=%08lX inpos=%lu\n", d->code, d->range, d->in_tot);
#endif
}
