/* Raw codec boundary checks. The small vectors are payloads produced by
 * original UHARC 0.6b, not by the encoder being tested. */
#include "lz78.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "LZ78 check failed at line %d: %s\n", __LINE__, #x); \
    return 1; } } while (0)

static uint32_t rng(uint32_t *state)
{
    *state = *state * 1664525u + 1013904223u;
    return *state;
}

int main(void)
{
    static const uint8_t aaa[] = {0x41, 0xfd, 0x80};
    static const uint8_t long_run[] = {0xfe, 0x80, 0, 0, 0, 0x19, 0x19, 0x10};
    static const size_t sizes[] = {0, 1, 2, 3, 255, 256, 257, 511, 512, 513,
                                   1023, 1024, 2047, 8191, 32768, 65536};
    uint8_t out[70147], input[65536];
    uint32_t state = 0x12345678u;
    uint8_t order;
    size_t i, size, len;
    uint8_t *packed;

    /* Packed size == unpacked size does NOT mean raw data. */
    CHECK(uha_lz78_decode(aaa, sizeof(aaa), 2, 3, NULL, 0, out, sizeof(out)) == 0);
    CHECK(memcmp(out, "AAA", 3) == 0);
    for (i = 0; i < sizeof(aaa); i++)
        CHECK(uha_lz78_decode(aaa, i, 2, 3, NULL, 0, out, sizeof(out)) < 0);
    CHECK(uha_lz78_decode(aaa, sizeof(aaa), 2, 3, NULL, 0, out, 2) < 0);
    CHECK(uha_lz78_decode(NULL, 1, 2, 3, NULL, 0, out, sizeof(out)) < 0);
    CHECK(uha_lz78_decode(aaa, sizeof(aaa), 8, 3, NULL, 0, out, sizeof(out)) < 0);

    memset(out, 0x5a, sizeof(out));
    CHECK(uha_lz78_decode(long_run, sizeof(long_run), 2, 70145, NULL, 0, out + 1, 70145) == 0);
    for (i = 1; i <= 70145; i++) CHECK(out[i] == 0x91);
    CHECK(out[0] == 0x5a && out[70146] == 0x5a);
    CHECK(uha_lz78_decode(long_run, sizeof(long_run), 2, 10, NULL, 0, out, 10) < 0);
    for (i = 0; i < sizeof(long_run); i++)
        CHECK(uha_lz78_decode(long_run, i, 2, 70145, NULL, 0, out, sizeof(out)) < 0);

    /* Many stream endings around code-width boundaries. Cross-implementation
     * tests live in test_lz78.py; these cover API bounds and termination. */
    for (order = 2; order <= 7; order++) {
        unsigned pattern;
        for (pattern = 0; pattern < 3; pattern++) {
            for (i = 0; i < sizeof(input); i++) {
                uint8_t b = (uint8_t)(rng(&state) >> 24);
                input[i] = pattern == 0 ? b : pattern == 1 ? b % 8 : (uint8_t)(i % 3);
            }
            for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
                size = sizes[i];
                CHECK(uha_lz78_encode(input, size, order, NULL, 0, &packed, &len) == 0);
                memset(out, 0x5a, sizeof(out));
                CHECK(uha_lz78_decode(packed, len, order, (uint32_t)size, NULL, 0, out + 1, size) == 0);
                CHECK(memcmp(out + 1, input, size) == 0);
                CHECK(out[0] == 0x5a && out[size + 1] == 0x5a);
                free(packed);
            }
        }
    }
    /* Bounded malformed-input smoke fuzzing, especially useful under ASan/UBSan.
     * Invalid streams may fail after writing a prefix, but must respect bounds. */
    for (i = 0; i < 2000; i++) {
        size_t j;
        size = rng(&state) % 64;
        for (j = 0; j < size; j++) input[j] = (uint8_t)(rng(&state) >> 24);
        memset(out, 0x5a, 258);
        (void)uha_lz78_decode(input, size, (uint8_t)(2 + i % 6), 256, NULL, 0, out + 1, 256);
        CHECK(out[0] == 0x5a && out[257] == 0x5a);
    }
    puts("LZ78 API: oracle vectors, truncation/bounds, 288 roundtrips, 2000 malformed inputs passed");
    return 0;
}
