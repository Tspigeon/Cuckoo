#include "cache_fit.h"
#include "cache_model.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static void test_fit(void)
{
    double x[16], y[16], k, c, mae;
    for (int i = 0; i < 16; ++i) {
        x[i] = (i + 1) / 16.0;
        y[i] = 1.0 - exp(-0.8 * pow(x[i], 0.35));
    }
    assert(cache_fit(x, y, 16, &k, &c, &mae) == 0);
    assert(fabs(k + 0.8) < 1e-7 && fabs(c - 0.35) < 1e-7 && mae < 1e-8);

    for (int i = 0; i < 16; ++i)
        y[i] = 0;
    assert(cache_fit(x, y, 16, &k, &c, &mae) == 0);
    assert(k == 0 && c == 0 && mae == 0);
    assert(cache_fit(x, y, 1, &k, &c, &mae) != 0);
    y[0] = NAN;
    assert(cache_fit(x, y, 16, &k, &c, &mae) != 0);
}

static void test_bound(void)
{
    const CacheSample in[CACHE_DRIVES] = {
        {0.000603, -0.939459, 0.105516, 0.002197, 1},
        {0.000701, -0.645018, 0.169073, 0.001905, 1},
        {0.000805, -0.614152, 0.213721, 0.002122, 1},
        {0.000748, -0.577420, 0.194717, 0.001900, 1}
    };
    CacheChange out[CACHE_DRIVES];
    assert(cache_optimize(in, out) == 0);
    assert(fabs(out[2].delta - 0.2) < 1e-12);
    assert(out[0].delta == -out[2].delta && out[1].delta == -out[2].delta);
    assert(out[3].delta == 0);
    for (int i = 0; i < CACHE_DRIVES; ++i)
        assert(out[i].length <= in[2].length - 1e-6);
}

static void test_crossing_and_infeasible(void)
{
    /* With identical curves and rates, the two queues cross at size 0.9. */
    CacheSample in[CACHE_DRIVES] = {
        {0.030, -1, 1, 0.1, 1.2},
        {0.035, -1, 1, 0.1, 0.8},
        {0.025, -1, 1, 0.1, 1.0},
        {0.020, -1, 1, 0.1, 1.3}
    };
    CacheChange out[CACHE_DRIVES];
    assert(cache_optimize(in, out) == 0);
    assert(fabs(out[1].delta - 0.1) < 1e-12);
    assert(fabs(out[1].length - out[2].length) < 1e-12);
    assert(out[0].delta == 0 && out[3].delta == -out[1].delta);

    /* The unchanged SSD now violates the cap for every possible delta. */
    in[0].arrival_rate = 1;
    assert(cache_optimize(in, out) == 0);
    for (int i = 0; i < CACHE_DRIVES; ++i)
        assert(out[i].delta == 0 && out[i].length == in[i].length);
}

int main(void)
{
    test_fit();
    test_bound();
    test_crossing_and_infeasible();
    puts("Cache model tests passed.");
    return 0;
}
