/* UHARC 0.6b's LZW-style LZ78 codec (hidden -mw, orders 2..7).
 * Decoder/rebuild adapted from James Carruthers' uharc-rs (MIT); see
 * THIRD-PARTY-NOTICES.md. Original routines: 0x427740..0x428620.
 * One dictionary spans the entire solid stream, including file boundaries.
 */
#include "lz78.h"
#include "progress.h"
#include <stdlib.h>
#include <string.h>

#define NONE 0x100u
#define RUN  0x101u
#define FIRST 0x102u

typedef struct {
    uint16_t link, parent;
    uint8_t ch;
} entry;

typedef struct {
    entry *dict;
    uint32_t cap, next, width, lit, prev;
} dictionary;

typedef struct {
    const uint8_t *data;
    size_t size, pos;
    uint32_t acc, bits;
    int error;
} reader;

typedef struct {
    uint8_t *data;
    size_t size, cap;
    uint32_t acc, bits;
    uint32_t coded_bits, input_bytes, ratio;
    int error;
} writer;

uint8_t uha_lz78_select_order(uint32_t md_kb_cap, size_t usize)
{
    uint32_t kb = 1, cap = md_kb_cap ? md_kb_cap : 32;
    uint8_t order = UHA_ORDER_LZ78_MIN;
    if (cap > 32) cap = 32;
    while ((size_t)kb * 1024 <= usize && kb < cap && order < UHA_ORDER_LZ78_MAX) {
        kb *= 2;
        order++;
    }
    return order;
}

static void lz78_dictionary_reset(dictionary *d, int encoding)
{
    uint32_t i;
    for (i = 0; i < FIRST; i++) {
        d->dict[i].link = NONE;
        d->dict[i].parent = NONE;
        d->dict[i].ch = (uint8_t)i;
    }
    d->next = encoding ? FIRST : RUN;
    d->width = 9;
    d->lit = 0;
    d->prev = NONE;
}

static uint32_t lz78_read_bits(reader *r, uint32_t n)
{
    while (r->bits < n) {
        if (r->pos == r->size) {
            r->error = 1;
            return 0;
        }
        r->acc = (r->acc << 8) | r->data[r->pos++];
        r->bits += 8;
    }
    r->bits -= n;
    return (r->acc >> r->bits) & ((1u << n) - 1u);
}

static uint32_t lz78_read_code(dictionary *d, reader *r)
{
    uint32_t top = 1u << d->width;
    uint32_t limit = top - (d->next + 1);
    uint32_t value;
    int literal_mode = d->lit != 0 && d->width != 9;
    if (literal_mode && lz78_read_bits(r, 1) == 0) {
        d->lit += 15;
        return lz78_read_bits(r, 8);
    }
    value = lz78_read_bits(r, d->width - 1);
    if (value + 1 >= limit && lz78_read_bits(r, 1) != 0)
        value = top - 1 - value;
    if (literal_mode) {
        d->lit >>= 1;
        value += NONE;
    } else if (value < NONE && d->width != 9) {
        d->lit = 1;
    }
    return value;
}

static int lz78_advance_free_slot(dictionary *d)
{
    do {
        if (++d->next >= d->cap) return -1;
    } while (d->dict[d->next].link != 0);
    return 0;
}

/* Relocate child/sibling lists breadth-first, exactly as 0x427ba0/0x428450.
 * The numeric code assignments are part of the wire format.
 */
static int lz78_compact_dictionary(dictionary *d)
{
    uint32_t i;
    for (i = 0; i < d->next; i++) {
        uint32_t from = d->dict[i].link;
        if (from != NONE && from > d->next) {
            if (from >= d->cap) return -1;
            d->dict[d->next] = d->dict[from];
            d->dict[i].link = (uint16_t)d->next;
            d->dict[from].link = 0;
            if (lz78_advance_free_slot(d)) return -1;
        }
        from = d->dict[i].parent;
        if (from != NONE && from > d->next) {
            if (from >= d->cap) return -1;
            d->dict[d->next] = d->dict[from];
            d->dict[i].parent = (uint16_t)d->next;
            d->dict[from].link = 0;
            if (lz78_advance_free_slot(d)) return -1;
        }
    }
    return 0;
}

/* Decoder: discard leaves, turn prefix pointers into child/sibling lists,
 * compact, then restore prefix pointers. The original keeps parent strings.
 */
static int lz78_rebuild_decoder_dictionary(dictionary *d)
{
    uint32_t i, j;
    for (i = d->next - 1; i >= FIRST; i--) {
        uint32_t p = d->dict[i].parent;
        if (p >= d->cap) return -1;
        if (d->dict[p].link == NONE) d->dict[p].link = 0;
        if (d->dict[i].link == NONE) {
            d->dict[i].link = 0;
            if (i < d->next) d->next = i;
        } else {
            if (d->dict[i].link == 0) d->dict[i].link = NONE;
            if (d->dict[p].link == 0) d->dict[p].link = NONE;
            d->dict[i].parent = d->dict[p].link;
            d->dict[p].link = (uint16_t)i;
        }
    }
    for (i = 0; i < FIRST; i++)
        if (d->dict[i].link == 0) d->dict[i].link = NONE;
    if (lz78_compact_dictionary(d)) return -1;
    for (i = 0; i < d->next; i++) {
        uint32_t c = d->dict[i].link;
        d->dict[i].link = NONE;
        for (j = 0; c != NONE; j++) {
            uint32_t sibling;
            if (c >= d->next || j >= d->cap) return -1;
            sibling = d->dict[c].parent;
            d->dict[c].parent = (uint16_t)i;
            c = sibling;
        }
    }
    while (d->width > 9 && (1u << (d->width - 1)) >= d->next)
        d->width--;
    d->next--;
    d->prev = NONE;
    return 0;
}

int uha_lz78_decode(const uint8_t *in, size_t in_len, uint8_t order,
                    uint32_t usize, const uint32_t *ends, int nfiles,
                    uint8_t *out, size_t out_cap)
{
    dictionary d = {0};
    reader r = {0};
    uint8_t *stack;
    size_t written = 0;
    int rc = -1;
    (void)ends;
    (void)nfiles;
    if (order < 2 || order > 7 || out_cap < usize ||
        (usize && !out) || (in_len && !in)) return -2;
    if (!usize) return 0;
    d.cap = 1u << (order + 8);
    d.dict = calloc(d.cap, sizeof(*d.dict));
    stack = malloc(d.cap);
    if (!d.dict || !stack) {
        free(d.dict);
        free(stack);
        return -4;
    }
    r.data = in;
    r.size = in_len;
    lz78_dictionary_reset(&d, 0);
    while (written < usize) {
        uint32_t code = lz78_read_code(&d, &r), sym, len = 0;
        uint8_t first;
        int special;
        if (r.error || code > d.next) goto done;
        if (code == NONE) {
            lz78_dictionary_reset(&d, 0);
            continue;
        }
        if (code == RUN) {
            uint64_t n;
            if (lz78_read_bits(&r, 1)) n = lz78_read_bits(&r, 8);
            else if (lz78_read_bits(&r, 1)) n = lz78_read_bits(&r, 12) + 0x100u;
            else if (lz78_read_bits(&r, 1)) n = lz78_read_bits(&r, 16) + 0x1100u;
            else {
                uint32_t lo = lz78_read_bits(&r, 16);
                n = lo + ((uint64_t)lz78_read_bits(&r, 16) << 16) + 0x1100u;
            }
            first = (uint8_t)lz78_read_bits(&r, 8);
            n += 0x100u;
            if (r.error || n > usize - written) goto done;
            memset(out + written, first, (size_t)n);
            written += (size_t)n;
            continue;
        }
        special = code == d.next && d.prev != NONE;
        sym = special ? d.prev : code;
        for (;;) {
            if (sym >= d.cap || len >= d.cap) goto done;
            stack[len++] = d.dict[sym].ch;
            if (d.dict[sym].parent == NONE) break;
            sym = d.dict[sym].parent;
        }
        if ((size_t)len + special > usize - written) goto done;
        first = stack[len - 1];
        while (len) out[written++] = stack[--len];
        if (special) out[written++] = first;
        if (d.prev != NONE) {
            d.dict[d.next].link = NONE;
            d.dict[d.next].parent = (uint16_t)d.prev;
            d.dict[d.next].ch = first;
        }
        d.next++;
        if (d.next == (1u << d.width)) d.width++;
        d.prev = code;
        if (d.next == d.cap && lz78_rebuild_decoder_dictionary(&d)) goto done;
    }
    rc = 0;
done:
    free(stack);
    free(d.dict);
    return rc;
}

static void lz78_write_byte(writer *w, uint8_t value)
{
    if (w->error) return;
    if (w->size == w->cap) {
        size_t cap = w->cap ? w->cap * 2 : 256;
        uint8_t *p;
        if (cap < w->cap) { w->error = 1; return; }
        p = realloc(w->data, cap);
        if (!p) { w->error = 1; return; }
        w->data = p;
        w->cap = cap;
    }
    w->data[w->size++] = value;
}

static void lz78_write_bits(writer *w, uint32_t value, uint32_t n)
{
    w->acc = (w->acc << n) | (value & ((1u << n) - 1u));
    w->bits += n;
    w->coded_bits += n;
    while (w->bits >= 8) {
        w->bits -= 8;
        lz78_write_byte(w, (uint8_t)(w->acc >> w->bits));
    }
}

/* Inverse of read_code: truncated binary codes, with an adaptive flag for
 * literals after the dictionary grows past the initial nine-bit alphabet.
 */
static void lz78_write_code(dictionary *d, writer *w, uint32_t code)
{
    uint32_t top = 1u << d->width, half = top >> 1;
    uint32_t limit = top - d->next;
    if (d->lit != 0 && d->width != 9) {
        if (code < NONE) {
            d->lit += 15;
            lz78_write_bits(w, code, 9); /* zero flag followed by the literal */
            return;
        }
        lz78_write_bits(w, 1, 1);
        code -= NONE;
        d->lit >>= 1;
    } else if (code < NONE && d->width != 9) {
        d->lit = 1;
    }
    if (code + 1 < limit) {
        lz78_write_bits(w, code, d->width - 1);
    } else {
        if (code >= half) code = top - 1 - code + half;
        lz78_write_bits(w, ((code & (half - 1)) << 1) | (code >> (d->width - 1)), d->width);
    }
}

static void lz78_write_run(dictionary *d, writer *w, uint32_t length, uint8_t ch)
{
    lz78_write_code(d, w, RUN);
    w->input_bytes += 256;
    if (length < 512) {
        lz78_write_bits(w, 1, 1);
        lz78_write_bits(w, length - 256, 8);
    } else if (length < 4608) {
        lz78_write_bits(w, 1, 2);
        lz78_write_bits(w, length - 512, 12);
    } else if (length < 70144) {
        lz78_write_bits(w, 1, 3);
        lz78_write_bits(w, length - 4608, 16);
    } else {
        lz78_write_bits(w, 0, 3);
        lz78_write_bits(w, (length - 4608) & 0xffffu, 16);
        lz78_write_bits(w, (length - 4608) >> 16, 16);
    }
    lz78_write_bits(w, ch, 8);
}

/* Encoder entries already hold first-child / next-sibling links. Remove
 * leaves before compacting, preserving the original code numbering.
 */
static int lz78_rebuild_encoder_dictionary(dictionary *d)
{
    uint32_t i;
    for (i = 0; i < d->next; i++) {
        uint32_t c, sibling;
        if (d->dict[i].link == 0) continue;
        c = d->dict[i].link;
        while (c != NONE && d->dict[c].link == NONE) {
            d->dict[c].link = 0;
            c = d->dict[c].parent;
        }
        d->dict[i].link = (uint16_t)c;
        sibling = d->dict[i].parent;
        while (sibling != NONE && d->dict[sibling].link == NONE) {
            d->dict[sibling].link = 0;
            sibling = d->dict[sibling].parent;
        }
        d->dict[i].parent = (uint16_t)sibling;
    }
    d->next = FIRST - 1;
    if (lz78_advance_free_slot(d) || lz78_compact_dictionary(d)) return -1;
    while (d->width > 9 && (1u << (d->width - 1)) >= d->next)
        d->width--;
    return 0;
}

int uha_lz78_encode(const uint8_t *in, size_t in_len, uint8_t order,
                    const uint32_t *ends, int nfiles,
                    uint8_t **out, size_t *out_len)
{
    dictionary d = {0};
    writer w = {0};
    size_t pos = 0;
    uint64_t progress_next = 65536u;
    uint32_t sym;
    int rc = -1;
    (void)ends;
    (void)nfiles;
    if (!out || !out_len) return -2;
    *out = NULL;
    *out_len = 0;
    if (order < 2 || order > 7 || (in_len && !in) || in_len > UINT32_MAX) return -2;
    if (!in_len) return 0;
    d.cap = 1u << (order + 8);
    d.dict = calloc(d.cap, sizeof(*d.dict));
    if (!d.dict) return -4;
    lz78_dictionary_reset(&d, 1);
    uha_progress_report("Compressing LZ78", 0, in_len, 0);
    sym = in[pos++];
    w.input_bytes = 1;
    for (;;) {
        uint32_t ch, child, sibling = NONE;
        if ((uint64_t)pos >= progress_next && pos < in_len) {
            uha_progress_report("Compressing LZ78", pos, in_len, w.size);
            progress_next = (uint64_t)pos + 65536u;
        }
        /* Keep one literal after a long run. This preserves the pending
         * LZW entry across the run token, whose decoder does not update prev.
         */
        if (sym < NONE) {
            size_t end = pos;
            while (end < in_len && in[end] == sym) {
                end++;
                if ((uint64_t)end >= progress_next && end < in_len) {
                    uha_progress_report("Compressing LZ78", end, in_len, w.size);
                    progress_next = (uint64_t)end + 65536u;
                }
            }
            if (end - pos >= 256) {
                lz78_write_run(&d, &w, (uint32_t)(end - pos), (uint8_t)sym);
                pos = end;
            }
        }
        if (pos == in_len) break;
        ch = in[pos++];
        w.input_bytes++;
        child = d.dict[sym].link;
        while (child != NONE && d.dict[child].ch != ch) {
            sibling = child;
            child = d.dict[child].parent;
        }
        if (child != NONE) { sym = child; continue; }
        lz78_write_code(&d, &w, sym);
        if (d.next < d.cap) {
            d.dict[d.next].link = NONE;
            d.dict[d.next].parent = NONE;
            d.dict[d.next].ch = (uint8_t)ch;
            if (sibling == NONE) d.dict[sym].link = (uint16_t)d.next;
            else d.dict[sibling].parent = (uint16_t)d.next;
            if (d.next == (1u << d.width)) {
                d.width++;
                if (d.width == 10) {
                    w.ratio = (w.coded_bits * 4u) / w.input_bytes;
                    if (w.ratio > 32) w.ratio = 32;
                }
            }
            d.next++;
            if (d.width > 9) {
                if ((d.next & 0x7fu) == 0) {
                    w.coded_bits >>= 1;
                    w.input_bytes >>= 1;
                }
                if (w.ratio < (w.coded_bits * 4u) / w.input_bytes) {
                    lz78_write_code(&d, &w, NONE);
                    lz78_dictionary_reset(&d, 1);
                    w.coded_bits = w.input_bytes = 0;
                }
            }
        } else {
            if (lz78_rebuild_encoder_dictionary(&d)) goto done;
            if (w.input_bytes * 80u < w.coded_bits * w.ratio) w.ratio--;
        }
        sym = ch;
        if (w.error) { rc = -4; goto done; }
    }
    lz78_write_code(&d, &w, sym);
    if (w.bits) lz78_write_byte(&w, (uint8_t)(w.acc << (8 - w.bits)));
    if (w.error) { rc = -4; goto done; }
    *out = w.data;
    *out_len = w.size;
    uha_progress_report("Compressing LZ78", in_len, in_len, w.size);
    w.data = NULL;
    rc = 0;
done:
    free(w.data);
    free(d.dict);
    return rc;
}
