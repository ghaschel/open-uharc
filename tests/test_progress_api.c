/* Opt-in progress must observe real work without changing encoded bytes.
 * Link with the native codec objects, excluding the CLI's main object. */
#include "progress.h"
#include "encode.h"
#include "rle.h"
#include "lz78.h"
#include "lzp.h"
#include "ppm.h"
#include "alz.h"
#include "alz_multipass_internal.h"
#include "alz_literal_prepass_internal.h"
#include "alz_literal_cost_internal.h"
#include "uha.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *expected;
    uint64_t total, last, packed;
    unsigned calls, intermediate, finished, errors;
    char phase[96];
    uint64_t phase_last, phase_total;
    unsigned phase_intermediate, analysis_passes, analysis_intermediate, prepasses;
} observation;

static void observe(const char *stage, uint64_t done, uint64_t total,
                    uint64_t packed, void *context)
{
    observation *o = context;
    int analysis = strncmp(stage, "Analyzing ALZ", 13) == 0;
    int new_phase = strcmp(stage, o->phase) != 0 ||
                    (done == 0 && o->phase_last == o->phase_total);
    if (done > total)
        o->errors++;
    if (new_phase) {
        if (o->phase[0] && o->phase_last != o->phase_total)
            o->errors++;
        if (done != 0)
            o->errors++;
        snprintf(o->phase, sizeof(o->phase), "%s", stage);
        o->phase_last = 0;
        o->phase_total = total;
        o->phase_intermediate = 0;
        if (strncmp(stage, "Analyzing ALZ pass ", 19) == 0)
            o->analysis_passes++;
        else if (analysis)
            o->prepasses++;
    }
    if (total != o->phase_total || done < o->phase_last)
        o->errors++;
    if (done > 0 && done < total) {
        o->phase_intermediate++;
        if (analysis) o->analysis_intermediate++;
    }
    if (analysis && packed != UHA_PROGRESS_SIZE_UNKNOWN)
        o->errors++;
    o->phase_last = done;
    if (!o->expected || strcmp(stage, o->expected) != 0) {
        if (!analysis && strcmp(stage, "Writing metadata") != 0)
            o->errors++; /* Trial encodes and metadata must not appear as payload work. */
        return;
    }
    o->calls++;
    if (total != o->total || done > total || done < o->last)
        o->errors++;
    if (packed != UHA_PROGRESS_SIZE_UNKNOWN && packed < o->packed)
        o->errors++;
    if (done > 0 && done < total)
        o->intermediate++;
    if (done == total)
        o->finished++;
    o->last = done;
    if (packed != UHA_PROGRESS_SIZE_UNKNOWN)
        o->packed = packed;
}

static int encode_mode(int mode, const uint8_t *data, uint32_t size,
                       uint8_t **out, size_t *length)
{
    switch (mode) {
    case 0: {
        uha_member member = {"progress.bin", data, size, 0, 0, 0};
        return uha_encode_store(&member, 1, out, length);
    }
    case 1: return uha_rle_encode(data, size, out, length);
    case 2: return uha_lz78_encode(data, size, 7, NULL, 0, out, length);
    case 3: return uha_lzp_encode(data, size, 16, NULL, 0, out, length);
    case 4: return uha_ppm_encode(data, size, 32, 0, NULL, 0, out, length);
    default: return uha_alz_encode(data, size, 48 + (mode - 5) * 16,
                                  NULL, 0, 0, 2, 2, 1, out, length);
    }
}

int main(void)
{
    static const char *stages[] = {"Storing", "Compressing RLE", "Compressing LZ78",
                                  "Compressing LZP", "Compressing PPM",
                                  "Compressing ALZ", "Compressing ALZ", "Compressing ALZ"};
    const uint32_t size = 3u * 65536u + 71u;
    uint8_t *data = malloc(size);
    observation o = {0};
    uint32_t i;
    int mode;
    if (!data) return 1;
    o.expected = "probe";
    o.total = 10;
    uha_progress_set_callback(observe, &o);
    uha_progress_pause();
    uha_progress_pause();
    uha_progress_report("probe", 1, 10, 0);
    uha_progress_resume();
    uha_progress_report("probe", 2, 10, 0);
    if (o.calls != 0) return 2;
    uha_progress_resume();
    uha_progress_resume(); /* Unmatched resume must not underflow. */
    uha_progress_report("probe", 0, 10, 0);
    if (o.calls != 1 || o.last != 0 || o.errors) return 3;
    uha_progress_set_callback(NULL, NULL);
    uha_progress_report("probe", 4, 10, 0);
    if (o.calls != 1) return 4;

    /* Mixed literals and repeated runs exercise both byte and match paths. */
    for (i = 0; i < size; i++)
        data[i] = (uint8_t)((i / 113u + i % 97u) & 255u);
    for (mode = 0; mode < 8; mode++) {
        uint8_t *plain = NULL, *observed = NULL;
        size_t plain_len = 0, observed_len = 0;
        int rc;
        if (encode_mode(mode, data, size, &plain, &plain_len) != 0)
            return 10 + mode;
        memset(&o, 0, sizeof(o));
        o.expected = stages[mode];
        o.total = size;
        uha_progress_set_callback(observe, &o);
        rc = encode_mode(mode, data, size, &observed, &observed_len);
        uha_progress_set_callback(NULL, NULL);
        /* Store returns an archive containing a creation timestamp; compare its
         * actual stored body, while raw codec comparisons cover every byte. */
        if (rc || o.errors || o.calls < 3 || !o.intermediate || !o.finished ||
            plain_len != observed_len ||
            (mode != 0 && memcmp(plain, observed, plain_len) != 0)) {
            fprintf(stderr, "%s: rc=%d calls=%u intermediate=%u finished=%u errors=%u\n",
                    stages[mode], rc, o.calls, o.intermediate, o.finished, o.errors);
            return 20 + mode;
        }
        if (mode != 0 && o.packed != observed_len) return 30 + mode;
        if (mode == 0) {
            uha_header a, b;
            if (uha_parse_header(plain, plain_len, &a) ||
                uha_parse_header(observed, observed_len, &b) ||
                a.psize != size || b.psize != size ||
                memcmp(plain + a.data_ofs, data, size) ||
                memcmp(observed + b.data_ofs, data, size)) return 38;
        }
        free(plain);
        free(observed);
    }

    /* A single run must report progress while scanning it, before a token is
     * emitted. Comparing the final bytes also checks that scanning is unchanged. */
    memset(data, 'x', size);
    for (mode = 1; mode <= 2; mode++) {
        uint8_t *plain = NULL, *observed = NULL;
        size_t plain_len = 0, observed_len = 0;
        if (encode_mode(mode, data, size, &plain, &plain_len)) return 40 + mode;
        memset(&o, 0, sizeof(o));
        o.expected = stages[mode];
        o.total = size;
        uha_progress_set_callback(observe, &o);
        if (encode_mode(mode, data, size, &observed, &observed_len)) return 43 + mode;
        uha_progress_set_callback(NULL, NULL);
        if (o.errors || !o.intermediate || !o.finished || plain_len != observed_len ||
            memcmp(plain, observed, plain_len)) return 46 + mode;
        free(plain);
        free(observed);
    }

    /* The promoted live ALZ path needs no whole-file prepass. Exercise the
     * internal fixed-point and density helpers directly so their genuine
     * analysis work is covered without changing the active codec policy. */
    {
        uint8_t *mask = malloc(size);
        uint32_t *density = malloc((size_t)size * sizeof(*density));
        if (!mask || !density) return 50;
        for (i = 0; i < size; i++) data[i] = (uint8_t)((i / 113u + i % 97u) & 255u);
        alz_prepare_converged_literal_mask(data, size, 80, NULL, 0, 0, 2, 2, 1);
        if (!g_a3_litmask || !g_a3_twopass_ready) return 51;
        memcpy(mask, g_a3_litmask, size);
        memset(&o, 0, sizeof(o));
        uha_progress_set_callback(observe, &o);
        alz_prepare_converged_literal_mask(data, size, 80, NULL, 0, 0, 2, 2, 1);
        uha_progress_set_callback(NULL, NULL);
        if (o.errors || o.analysis_passes < 2 || !o.analysis_intermediate ||
            o.phase_last != o.phase_total || memcmp(mask, g_a3_litmask, size)) {
            fprintf(stderr, "ALZ analysis: passes=%u intermediate=%u errors=%u\n",
                    o.analysis_passes, o.analysis_intermediate, o.errors);
            return 52;
        }
        alz_precompute_literal_density(data, size, 0);
        if (!g_lmin_dens_ready || !g_lmin_dens) return 53;
        memcpy(density, g_lmin_dens, (size_t)size * sizeof(*density));
        alz_reset_internal_pass_state();
        memset(&o, 0, sizeof(o));
        uha_progress_set_callback(observe, &o);
        alz_precompute_literal_density(data, size, 0);
        uha_progress_set_callback(NULL, NULL);
        if (o.errors || o.prepasses < 3 || !o.analysis_intermediate ||
            o.phase_last != o.phase_total ||
            memcmp(density, g_lmin_dens, (size_t)size * sizeof(*density))) {
            fprintf(stderr, "ALZ prepasses: phases=%u intermediate=%u errors=%u\n",
                    o.prepasses, o.analysis_intermediate, o.errors);
            return 54;
        }
        free(mask);
        free(density);
    }
    free(data);
    puts("progress API: all eight modes emit real intermediate work; payloads unchanged");
    return 0;
}
