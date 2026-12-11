#include "solver.h"

/* A second pass has no misses exactly when all inserted blocks survived. */
static int all_fit(int count, uint32_t stride)
{
    cache_flush();
    for (int i = 0; i < count; ++i)
        cache_load((uint32_t)i * stride);
    for (int i = 0; i < count; ++i) {
        if (!cache_load((uint32_t)i * stride))
            return 0;
    }
    return 1;
}

static int replacement_policy(int ways, uint32_t stride)
{
    if (ways == 1)
        return POLICY_LRU; /* The policy is immaterial for a one-line set. */

    int fifo_count = 0;
    int lru_count = 0;
    const int trials = 24;
    for (int trial = 0; trial < trials; ++trial) {
        cache_flush();
        for (int i = 0; i < ways; ++i)
            cache_load((uint32_t)i * stride);
        cache_load(0);
        cache_load((uint32_t)ways * stride);

        /* Only read block 1 if reading block 0 did not insert anything. */
        if (!cache_load(0))
            ++fifo_count;
        else if (!cache_load(stride))
            ++lru_count;
    }
    if (fifo_count == trials)
        return POLICY_FIFO;
    if (lru_count == trials)
        return POLICY_LRU;
    return POLICY_RANDOM;
}

void solve(void)
{
    int b;
    for (b = 3; b < 7; ++b) {
        cache_flush();
        cache_load(0);
        if (!cache_load(UINT32_C(1) << b))
            break;
    }

    /* With at most nine index bits, this stride always preserves the set. */
    uint32_t same_set_stride = UINT32_C(1) << (b + 9);
    int ways;
    for (ways = 1; ways < 16; ++ways) {
        if (!all_fit(ways + 1, same_set_stride))
            break;
    }

    /* Below the true index width, these blocks occupy multiple sets. */
    int s;
    for (s = 1; s < 9; ++s) {
        if (!all_fit(ways + 1, UINT32_C(1) << (b + s)))
            break;
    }

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);
    int policy = replacement_policy(ways, UINT32_C(1) << (b + s));
    report(b, s, ways, policy, write_allocate);
}
