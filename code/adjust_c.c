#include "cache_model.h"

#include <math.h>

static double queue_length(const CacheSample *s, double delta)
{
    double size = s->size + delta;
    if (size <= 0.0)
        return INFINITY;

    double miss = s->k == 0.0 ? 1.0 : exp(s->k * pow(size, s->c));
    double rho = s->arrival_rate * ((1.0 - miss) * 0.001 + miss * 0.7);
    if (rho <= 0.0 || rho >= 1.0)
        return 1e9;
    return rho + rho * rho / (2.0 * (1.0 - rho));
}

/* For k <= 0 and c >= 0, giving a drive more cache cannot increase its
 * modeled queue. Find the first feasible delta in [lo, hi]. */
static double first_feasible(const CacheSample *s, double limit, double lo, double hi)
{
    if (queue_length(s, lo) <= limit)
        return lo;
    if (queue_length(s, hi) > limit)
        return INFINITY;
    for (int iter = 0; iter < 64; ++iter) {
        double mid = (lo + hi) * 0.5;
        if (queue_length(s, mid) <= limit)
            hi = mid;
        else
            lo = mid;
    }
    return hi;
}

int cache_optimize(const CacheSample in[CACHE_DRIVES], CacheChange out[CACHE_DRIVES])
{
    if (!in || !out)
        return -1;

    int order[CACHE_DRIVES];
    for (int i = 0; i < CACHE_DRIVES; ++i) {
        const CacheSample *s = &in[i];
        if (!isfinite(s->length) || !isfinite(s->k) || !isfinite(s->c) ||
            !isfinite(s->size) || !isfinite(s->arrival_rate) ||
            s->k > 0 || s->c < 0 || s->size < 0 || s->arrival_rate < 0)
            return -1;
        out[i] = (CacheChange){0.0, s->length};
        /* Keep SSD order for ties, just like a stable sort by queue length. */
        int j = i;
        while (j > 0 && in[order[j - 1]].length > s->length) {
            order[j] = order[j - 1];
            --j;
        }
        order[j] = i;
    }

    const int a = order[0], b = order[1], fixed = order[2], dest = order[3];
    const double limit = in[dest].length - 1e-6;
    double hi = fmin(0.2, fmin(in[a].size, in[b].size));
    if (hi <= 0 || queue_length(&in[fixed], 0) > limit)
        return 0;

    /* Both donors lose x, the longest queue gains x, and the fourth drive
     * stays fixed. All four predicted lengths must satisfy the same cap. */
    hi = -first_feasible(&in[a], limit, -hi, 0);
    if (hi <= 0)
        return 0;
    hi = -first_feasible(&in[b], limit, -hi, 0);
    if (hi <= 0)
        return 0;
    double lo = first_feasible(&in[dest], limit, 0, hi);
    if (lo > hi)
        return 0;

    /* The original objective is 2*|Qdest-Qb|/(Qdest+Qb). Qdest falls as
     * Qb rises, so the minimum lies at their crossing or a feasible endpoint. */
    if (queue_length(&in[dest], lo) > queue_length(&in[b], -lo)) {
        for (int iter = 0; iter < 64; ++iter) {
            double mid = (lo + hi) * 0.5;
            if (queue_length(&in[dest], mid) > queue_length(&in[b], -mid))
                lo = mid;
            else
                hi = mid;
        }
        lo = hi;
    }

    out[a].delta = out[b].delta = -lo;
    out[dest].delta = lo;
    for (int i = 0; i < CACHE_DRIVES; ++i)
        out[i].length = queue_length(&in[i], out[i].delta);
    return 0;
}
