#include "cache_model.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 4 || (strcmp(argv[1], "fit") && strcmp(argv[1], "adjust"))) {
        fprintf(stderr, "Usage: %s fit|adjust input.csv output.json\n", argv[0]);
        return 2;
    }
    CacheChange changes[CACHE_DRIVES];
    int status = !strcmp(argv[1], "fit")
                   ? cache_fit_csv(argv[2], argv[3], NULL)
                   : cache_adjust_csv(argv[2], argv[3], changes);
    if (status)
        fprintf(stderr, "Could not %s %s or write %s\n", argv[1], argv[2], argv[3]);
    return status ? 1 : 0;
}
