/* Internal literal probability model shared by the LZP encoder and decoder. */
#ifndef UHA_LZP_MODEL_H
#define UHA_LZP_MODEL_H

#include "rangecoder.h"

#define UHA_SYMBOL_COUNT  319
#define UHA_BYTE_COUNT    256
#define UHA_ESCAPE_CTX    318
#define UHA_MODEL_LIMIT   16384

typedef struct {
    uint16_t freq[UHA_SYMBOL_COUNT][UHA_BYTE_COUNT];
    uint16_t tree[UHA_SYMBOL_COUNT][UHA_BYTE_COUNT];
    uint16_t escape_weight[UHA_SYMBOL_COUNT];
} uha_ctxmodel;

void lzp_model_init(uha_ctxmodel *m);
void lzp_model_update_symbol(uha_ctxmodel *m, int ctx, int sym);
int lzp_model_decode_symbol(uha_ctxmodel *m, uha_rc *rc, int ctx, int prev);
int lzp_model_encode_symbol(uha_ctxmodel *m, uha_rcw *w, int ctx, int prev, int sym);

#endif /* UHA_LZP_MODEL_H */
