#include "cache_fit.h"

#include <float.h>
#include <math.h>

/* Use u = log(-k) to keep k negative. Fit the original hit rates, even
 * when a measurement is exactly zero or one. */
struct fit_state {
    double squared, absolute;
    double uu, uc, cc; /* J^T J */
    double ru, rc;     /* J^T (observed - fitted) */
};

static struct fit_state evaluate(const double *x, const double *y, size_t n,
                                 double u, double c)
{
    struct fit_state state = {0};
    for (size_t i = 0; i < n; ++i) {
        double lx = log(x[i]);
        double log_z = u + c * lx;
        /* At z >= 40 the prediction rounds to 1 in double precision. */
        double z = log_z >= log(40.0) ? 40.0 : exp(log_z);
        double residual = y[i] + expm1(-z);
        double du = z * exp(-z);
        double dc = du * lx;
        state.squared += residual * residual;
        state.absolute += fabs(residual);
        state.uu += du * du;
        state.uc += du * dc;
        state.cc += dc * dc;
        state.ru += du * residual;
        state.rc += dc * residual;
    }
    return state;
}

int cache_fit(const double *x, const double *y, size_t n,
              double *k, double *c, double *mae)
{
    if (!x || !y || !k || !c || !mae || n < 2)
        return -1;

    double sum = 0;
    for (size_t i = 0; i < n; ++i) {
        if (!isfinite(x[i]) || x[i] <= 0 || !isfinite(y[i]) ||
            y[i] < 0 || y[i] > 1)
            return -1;
        sum += y[i];
    }

    /* Start at the optimal constant model on the c = 0 boundary. */
    double mean = sum / n;
    if (mean == 0 || mean == 1) {
        *k = mean == 0 ? 0 : -40;
        *c = 0;
        *mae = 0;
        return 0;
    }

    double u = log(-log1p(-mean));
    double exponent = 0;
    double damping = 1e-3;
    struct fit_state fit = evaluate(x, y, n, u, exponent);

    /* Damped Gauss-Newton in two variables. Eliminate du first, then
     * recompute it for the feasible dc when a step would cross c = 0. */
    for (int iteration = 0; iteration < 200 && fit.uu > 0; ++iteration) {
        double a = fit.uu * (1 + damping);
        double factor = fit.uc / a;
        double b = fit.cc * (1 + damping) - factor * fit.uc;
        double dc = b > 0 ? (fit.rc - factor * fit.ru) / b : 0;
        if (dc < -exponent)
            dc = -exponent;
        double du = (fit.ru - fit.uc * dc) / a;
        if (fabs(du) + fabs(dc) < 1e-10)
            break;

        if (u + du <= log(DBL_MAX) && isfinite(exponent + dc)) {
            struct fit_state trial = evaluate(x, y, n, u + du, exponent + dc);
            if (trial.squared < fit.squared) {
                u += du;
                exponent += dc;
                fit = trial;
                damping = fmax(1e-12, damping / 3);
                continue;
            }
        }
        damping *= 10;
    }

    *k = -exp(u);
    *c = exponent;
    *mae = fit.absolute / n;
    return 0;
}
