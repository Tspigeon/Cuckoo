#ifndef CUCKOO_CACHE_FIT_H
#define CUCKOO_CACHE_FIT_H

#include <stddef.h>

/* Fit 1 - exp(k * x^c) by least squares, with k <= 0 and c >= 0.
 * Each SSD needs at least two positive sizes and hit rates in [0, 1].
 * Return zero on success and report the mean absolute residual in mae. */
int cache_fit(const double *x, const double *y, size_t n,
              double *k, double *c, double *mae);

#endif
