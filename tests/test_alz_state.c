/* Histogram fallback observed in original UHARC at Samba offset 6,975,007. */
#include <assert.h>
#include <stdio.h>
#include "../src/alz_live.c"

int main(void)
{
    const uint32_t cost[5] = {59521278, 59530404, 58482885, 58506710, 58498456};
    const uint32_t observed[5] = {8848, 7360, 6326, 6384, 20230};
    const uint32_t primary[5] = {4000, 7000, 20000, 6000, 19000};
    const uint32_t class3[5] = {4000, 7000, 10000, 21000, 19000};
    const uint32_t flat[5] = {9000, 5000, 5000, 5000, 5000};
    uint32_t budget = 0;
    /* Class 2 wins literal costs but fails the first histogram gate. The
     * original still tests class 4's multimedia family (selector 9). */
    assert(alz_live_multimedia_source(2, 1536, cost, observed, &budget) == 4);
    assert(budget == cost[2]);
    assert(alz_live_multimedia_source(2, 1536, cost, primary, &budget) == 2);
    assert(budget == cost[2]);
    assert(alz_live_multimedia_source(4, 1536, cost, primary, &budget) == 4);
    assert(budget == cost[4] - (cost[4] >> 6));
    assert(alz_live_multimedia_source(3, 1536, cost, class3, &budget) == 0);
    assert(alz_live_multimedia_source(2, 1536, cost, flat, &budget) == 0);
    puts("ALZ multimedia fallback regression passed");
    return 0;
}
