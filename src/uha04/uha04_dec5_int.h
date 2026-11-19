#ifndef UHA04_DEC5_INT_H
#define UHA04_DEC5_INT_H

/* Private core-5 context; shared by driver, I/O, model and predictor modules.
 * Every mutable decoder field remains owned by the original per-stream context. */
#include "simd_kernels.h"
#include "uharc_dec.h"
#include <stdlib.h>
#include <string.h>
#ifndef U4_DEBUG
#define U4_DEBUG 0
#endif
#if U4_DEBUG
#include <stdio.h>
#endif
#define D5V_M32 0xFFFFFFFFUL
#define D5V_NCTX 1041
#define D5V_PRICE_N 16384

typedef struct d5v_s {
    /* buffered i/o */
    uharc_dec_read_cb rcb;
    void *rctx;
    uharc_dec_write_cb wcb;
    void *wctx;
    unsigned char *inb;
    unsigned in_pos, in_avail, in_cap;
    unsigned char *outb;
    unsigned out_fill, out_cap;
    unsigned long out_tot;       /* 45CD28 */
    unsigned long out_len;       /* 45CD14 */
    unsigned long in_tot;        /* 45CD24 */
    int err;

    /* range coder */
    unsigned long code;          /* 45D0B8 */
    unsigned long range;         /* 45D0BC */
    unsigned long ct;            /* 44C89C interval total */
    unsigned long clo;           /* 44C8A0 */
    unsigned long chi;           /* 44C8A4 */

    /* window */
    unsigned char *dict;         /* 4312AC */
    unsigned long dictsz;        /* 44C8DC */
    unsigned long dictmask;      /* 44C8E0 */
    unsigned long wpos;          /* 44C8CC */
    unsigned long pos;           /* 44C8BC */
    unsigned long hist4;         /* 44C8C8 */

    /* models */
    unsigned short *fen;         /* 4312B8 */
    unsigned short *cnt;         /* 4312BC */
    unsigned short ext[1027];    /* 4312C4 */
    unsigned char lastctx[65536];/* 4312D0 */
    unsigned char *win2;         /* 4312D8 */
    unsigned char *wcnt;         /* 4312DC */
    unsigned short litm[396 * 6];/* 44C0F8 */
    unsigned long mru[12];       /* 433734 */
    unsigned long mdist;         /* 44C844: current match distance */
    unsigned long dprob;         /* 44C848: distance-tree probability */

    /* state flags */
    unsigned char fam;           /* 44D902: method family -m1/-m2/-m3 */
    unsigned char group;         /* 44D907: escape selector / group 0..10 */
    unsigned char mode;          /* 44D904: last 5-way decision/token class */
    unsigned char c901;          /* 44D901: MRU update selector */
    unsigned char c905;          /* 44D905: match length */
    unsigned char c906;          /* 44D906: side predictor predicted byte */
    unsigned char s90e;          /* 44D90E: side predictor sign/direction */
    unsigned char s90f;          /* 44D90F: history shift for channel */
    unsigned char s910;          /* 44D910: selector-changed flag */
    unsigned char st911;         /* 44D911: decision-history state */
    unsigned char s913;          /* 44D913: single-byte exclusion flag */
    unsigned char s914;          /* 44D914: excluded byte */
    unsigned long rep;           /* 44C8D8: repeat count (dword) */
    unsigned char s909;          /* 44D909: predictor crossover flag */
    unsigned char s90a;          /* 44D90A: predictor slot index */
    unsigned char s90d;          /* 44D90D: saved predictor sign */
    unsigned char c8e8[6];       /* 44C8E8 */
    unsigned long ctx878;        /* 44C878 */
    unsigned long rate884;       /* 44C884 */
    unsigned long c87c;          /* 44C87C */
    unsigned char *lastptr;      /* 4312D4 */
    unsigned long c84c;          /* 44C84C[0] */
    unsigned long e8e0[6];       /* 4498E0 */

    /* byte predictor for groups 5..9 (sub_414470 / sub_414820) */
    long pred43[124];            /* 446EEC: 4 rate blocks x 31 ints */
    long predbc[6];              /* 4456BC..4456D0 */
    long pred4bc[128];           /* 4454BC */
    long pred2bc[124];           /* 4452BC: per-order costs, orders 2..123 */
    long pred2a0;                /* 4452A0: order 0..5 (recomputed each call) */
    long pred2a4;                /* 4452A4 */
    long pred2a8;                /* 4452A8 */
    long pred2ac;                /* 4452AC */
    long pred2b0;                /* 4452B0 */
    long pred2b4;                /* 4452B4 */
    long pred2b8;                /* 4452B8 */
    long p6cost[6 * 257];        /* 4456D4: per-order cost history+sum */
    unsigned char pred70dc[4];   /* byte_4470DC */

    /* price accounting used by the literal decoder */
    unsigned long p880;          /* 44C880 */
    unsigned long p88c;          /* 44C88C */
    unsigned long p890;          /* 44C890 */
    unsigned long p894;          /* 44C894 */
    unsigned long seq898;        /* 44C898 */
    unsigned long hist410[256];  /* 44C410 */

    unsigned long escctx;        /* 44C8D4: escape/secondary PPM context */
    unsigned long blockend;      /* 44C8A8 */
    const unsigned long *cum;    /* 44C8D0: container file-end table */
    unsigned long ncum;          /* table length */
    unsigned long cum_idx;       /* 44C8C0: current index into cum[] */
    unsigned char hasprev;       /* 44C8C4 != 0 */
    unsigned char prevb;         /* byte at 44C8C4 */

    unsigned char *pred;         /* scratch: dword_4312D8 + ctx */
    unsigned char *predc;        /* scratch: dword_4312DC + ctx */

    int method;
} d5v;

extern unsigned short d5v_price[16384];
extern const unsigned char d5v_lenbase[256];
extern const unsigned char d5v_lenbits[256];
extern const unsigned char d5v_stt[128];
extern const unsigned char d5v_ptab[128];
extern const unsigned short d5v_lseed0[6];
extern const unsigned short d5v_lseed1[6];
extern const unsigned char d5v_g1tab[16];
extern const unsigned char d5v_gtab[256];
extern const unsigned char d5v_g3tab[256];
extern const unsigned long d5v_dbase[44];
extern const unsigned long d5v_drange[44];
extern const unsigned long d5v_mbase[12];
extern const unsigned long d5v_mrate[12];
extern const unsigned char d5v_mshift[12];
extern const unsigned short d5v_t431940[512];
extern const unsigned short d5v_t433140[256];
extern const unsigned short d5v_t432140[256];
extern const unsigned short d5v_t432540[256];
extern const unsigned short d5v_t432940[256];
extern const unsigned short d5v_t432D40[256];

void uha04_core5_initialize_prices(void);

void uha04_core5_emit_bytes(d5v *d, const unsigned char *p, unsigned long n);

void uha04_core5_emit_byte(d5v *d, unsigned b);

void uha04_core5_range_init(d5v *d);

void uha04_core5_range_apply_interval(d5v *d);

void uha04_core5_rescale_context(d5v *d, unsigned ctx);

void uha04_core5_update_context(d5v *d, unsigned sym, unsigned ctx);

unsigned uha04_core5_decode_symbol(d5v *d, unsigned ctx);

void uha04_core5_accumulate_symbol_price(d5v *d, unsigned ctx, unsigned sym);

void uha04_core5_rescale_decision(unsigned short *e);

void uha04_core5_reset_predictor(d5v *d);

void uha04_core5_train_predictor(d5v *d, unsigned sym, unsigned dlt);

void uha04_core5_predict_byte(d5v *d);

void uha04_core5_switch_group(d5v *d, unsigned ng);

unsigned uha04_core5_decode_decision(d5v *d, unsigned ctx);

int uharc_dec5v_init(void **pctx, int method);

void uharc_dec5v_free(void *ctx);

int uharc_dec5v_decode_b(void *ctx, const unsigned long *cum,
                         unsigned long ncum,
                         uharc_dec_read_cb rcb, void *rctx,
                         uharc_dec_write_cb wcb, void *wctx,
                         unsigned long out_len);

int uharc_dec5v_decode(void *ctx, uharc_dec_read_cb rcb, void *rctx,
                       uharc_dec_write_cb wcb, void *wctx,
                       unsigned long out_len);

#endif /* UHA04_DEC5_INT_H */
