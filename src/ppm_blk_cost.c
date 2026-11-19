/* Estimate a multimedia family's cost using a private predictor copy.
 * Original: 0x422d00, with updates/predictions at 0x423650/0x4232a0.
 * A different family starts fresh; the current family continues its live state.
 */
#include <string.h>
#include "ppm_blk_cost.h"

int ppm_blk_cost_scan(ppm_cost_arena *a, const ppm_blk_scan_in *in,
                      uint32_t budget, ppm_blk_scan_out *out)
{
    ppm_blk_state st = in->st;
    ppm_mm6 mm6;
    ppm_mm7 mm7;
    uint64_t cost = 0;
    uint32_t position = in->symbol_pos, phase = in->phase;
    uint32_t it, count = 0, cold = 0;
    int family = -1, overflow = 0, i;
    for (i = 0; i < 10; i++)
        if (CLS_CTXBASE[i] == in->base) { family = i; break; }
    if (family >= 7) {
        if (in->mm7_seed) mm7 = *in->mm7_seed;
        else { ppm_mm7_reset(&mm7, (uint8_t)family); st.ctx_abs = in->base; phase = 0; }
    } else if (family >= 5) {
        if (in->mm6_seed) mm6 = *in->mm6_seed;
        else { ppm_mm6_reset(&mm6); st.ctx_abs = in->base; }
    }
    for (it = 0; it < in->len; it++) {
        uint8_t raw = (uint8_t)~(it < 256 ? in->hist[st.win_idx] : in->win[it-256]);
        uint8_t delta = (uint8_t)(raw - st.last);
        uint32_t relative, step;
        if (st.flag) delta = (uint8_t)-delta;
        if (delta >= 128) st.flag = !st.flag;
        relative = st.ctx_abs - in->base;
        step = in->step2[st.ctx_abs];
        if (!a->freq[(size_t)relative * 256 + delta]) cold++;
        cost += ppm_cost_node_step(a, relative, delta, 0, step);
        count = it + 1;
        if (cost > budget) { overflow = 1; break; }
        if (family >= 7) {
            ppm_mm7_update(&mm7, phase, raw, delta, st.flag);
            phase = ++position % CLS_STRIDE[family];
            ppm_mm7_predict(&mm7, phase, &st.last, &st.flag, &st.ctx_abs);
        } else if (family >= 5) {
            ppm_mm6_update(&mm6, family == 5 ? (uint8_t)(raw ^ 128) : raw, delta, position);
            ppm_mm6_predict(&mm6, ++position, &st.last, &st.ctx_abs);
            if (family == 5) { st.last = (uint8_t)(st.last + 128); st.ctx_abs -= 4; }
        } else if (in->step) {
            in->step(in->ud, &st, raw, delta);
        }
        st.win_idx++;
    }
    out->ebp = cost; out->niter = count; out->ncold = cold; out->overflow = overflow;
    return 1;
}
