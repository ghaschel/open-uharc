/* The original seeds all four last-symbol predictor banks before advancing
 * the rolling context. A return to a zero context must remember that seed. */
#include "ppm_priv.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
/* Exercise the estimator's private wrap state without exporting test APIs. */
#include "../src/ppm_legacy_cost.c"

static void test_zero_distance_stops_neighbor_search(void)
{
    for (unsigned bits = 16; bits <= 17; ++bits) {
        uint32_t pos = 1u << bits;
        uint8_t *data = calloc(pos + 1u, 1);
        assert(data);
        data[pos] = (uint8_t)~42u;
        distance_model_valid = 1;
        distance_model_mask = pos - 1u;
        distance_model_start = pos;
        for (int primary = 0; primary < 3; ++primary) {
            c08_state s;
            distance_mru_seed(&s);
            s.lastpos[42] = primary == 0 ? 0 : pos - 256u;
            s.lastpos[41] = primary == 1 ? 0 : pos - 1u;
            s.lastpos[43] = pos - 1u;
            distance_mru_replay_phase(data, pos + 1u, pos, pos + 1u,
                                      NULL, 0, pos, NB_LAW_EST, &s);
            assert(s.cnt[1] == (primary == 2 ? 1u : 0u));
        }
        free(data);
    }
    distance_model_valid = 0;
}

int main(void)
{
    test_zero_distance_stops_neighbor_search();
    ppm_model *m = calloc(1, sizeof(*m));
    assert(m && ppm_model_alloc(m, 0x18));
    ppm_ring_store(m, 109);
    m->last_ctx = 17;
    ppm_ring_recompute(m);
    ppm_lastsym_predict(m);
    assert(m->last_sym[109] == 17);
    assert(m->last_sym[0] != 17);
    ppm_model_free(m);
    free(m);
    puts("PPM initial predictor-bank regression passed");
    return 0;
}
