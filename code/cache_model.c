#include "cache_model.h"
#include "cache_fit.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The simulator emits four windows of 16 measurements per drive. Allow
 * longer measurement series when fitting a CSV offline. */
struct series {
    double *size, *hit;
    size_t count, capacity;
};

static int append(struct series *s, double size, double hit)
{
    if (s->count == s->capacity) {
        if (s->capacity > SIZE_MAX / sizeof(double) / 2)
            return -1;
        size_t next = s->capacity ? 2 * s->capacity : 64;
        double *p = realloc(s->size, next * sizeof(double));
        if (!p)
            return -1;
        s->size = p;
        p = realloc(s->hit, next * sizeof(double));
        if (!p)
            return -1;
        s->hit = p;
        s->capacity = next;
    }
    s->size[s->count] = size;
    s->hit[s->count++] = hit;
    return 0;
}

static int finish_json(FILE *file)
{
    fputs("\n}\n", file);
    int failed = ferror(file);
    if (fclose(file) || failed)
        return -1;
    return 0;
}

int cache_fit_csv(const char *input, const char *output, CacheCurve curves[CACHE_DRIVES])
{
    struct series data[CACHE_DRIVES] = {0};
    CacheCurve fit[CACHE_DRIVES] = {0};
    int valid[CACHE_DRIVES] = {0};
    char line[512], extra;
    int id, count = 0, status = -1;
    double size, hit;
    FILE *file = fopen(input, "r");
    if (!file)
        return -1;
    while (fgets(line, sizeof line, file)) {
        if (strspn(line, " \t\r\n") == strlen(line))
            continue;
        if (sscanf(line, "%d , %lf , %lf %c", &id, &size, &hit, &extra) != 3 ||
            id < 1 || id > CACHE_DRIVES || append(&data[id - 1], size, hit))
            goto done;
    }
    if (ferror(file))
        goto done;

    for (int i = 0; i < CACHE_DRIVES; ++i) {
        struct series *s = &data[i];
        if (cache_fit(s->size, s->hit, s->count, &fit[i].k, &fit[i].c, &fit[i].mae)) {
            /* Standalone fits may contain a subset of the four drives. */
            if (curves || s->count)
                fprintf(stderr, "%s: insufficient or invalid samples for SSD%d\n", input, i + 1);
            if (curves)
                goto done;
            continue;
        }
        valid[i] = 1;
        count++;
    }
    if (!count)
        goto done;
    FILE *json = fopen(output, "w");
    if (!json)
        goto done;
    fputs("{\n", json);
    for (int i = 0; i < CACHE_DRIVES; ++i) {
        if (valid[i])
            fprintf(json, "  \"%d\": {\"k\": %.17g, \"c\": %.17g, \"e\": %.17g}%s",
                    i + 1, fit[i].k, fit[i].c, fit[i].mae, --count ? ",\n" : "");
    }
    status = finish_json(json);
    if (!status && curves)
        memcpy(curves, fit, sizeof fit);
done:
    fclose(file);
    for (int i = 0; i < CACHE_DRIVES; ++i) {
        free(data[i].size);
        free(data[i].hit);
    }
    return status;
}

int cache_adjust_csv(const char *input, const char *output, CacheChange changes[CACHE_DRIVES])
{
    CacheSample samples[CACHE_DRIVES];
    char line[512], extra;
    int count = 0;
    FILE *file = fopen(input, "r");
    if (!file)
        return -1;
    while (fgets(line, sizeof line, file)) {
        if (strspn(line, " \t\r\n") == strlen(line))
            continue;
        if (count == CACHE_DRIVES) {
            fclose(file);
            return -1;
        }
        CacheSample *s = &samples[count++];
        if (sscanf(line, "%lf , %lf , %lf , %lf , %lf %c", &s->length,
                   &s->k, &s->c, &s->arrival_rate, &s->size, &extra) != 5) {
            fclose(file);
            return -1;
        }
    }
    int failed = ferror(file);
    fclose(file);
    if (failed || count != CACHE_DRIVES || cache_optimize(samples, changes))
        return -1;

    FILE *json = fopen(output, "w");
    if (!json)
        return -1;
    fputs("{\n", json);
    for (int i = 0; i < CACHE_DRIVES; ++i)
        fprintf(json, "  \"SSD%d\": {\"cache_size\": %.17g, \"queue_length\": %.17g}%s",
                i + 1, changes[i].delta, changes[i].length, i + 1 < CACHE_DRIVES ? ",\n" : "");
    return finish_json(json);
}
