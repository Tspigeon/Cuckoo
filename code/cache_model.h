#ifndef CUCKOO_CACHE_MODEL_H
#define CUCKOO_CACHE_MODEL_H

enum { CACHE_DRIVES = 4 };

typedef struct {
    double k, c, mae;
} CacheCurve;

typedef struct {
    double length, k, c, arrival_rate, size;
} CacheSample;

typedef struct {
    double delta, length;
} CacheChange;

/* On an infeasible adjustment, return the original lengths and zero deltas. */
int cache_optimize(const CacheSample in[CACHE_DRIVES], CacheChange out[CACHE_DRIVES]);

/* Use the same CSV precision as the simulator and export the results as JSON.
 * Return zero on success. The caller receives the results directly as well.
 * A NULL curves argument allows offline fits with a subset of the drives. */
int cache_fit_csv(const char *input, const char *output, CacheCurve curves[CACHE_DRIVES]);
int cache_adjust_csv(const char *input, const char *output, CacheChange changes[CACHE_DRIVES]);

#endif
