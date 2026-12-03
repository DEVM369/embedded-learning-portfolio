#include "reader.h"
#include <stdio.h>

static void show_sample(const char *name, int value, void *context)
{
    unsigned *count = context;
    ++*count;
    printf("%s=%d\n", name, value);
}

int main(int argc, char **argv)
{
    if (argc != 2) { fputs("usage: log_reader FILE\n", stderr); return 2; }
    FILE *stream = fopen(argv[1], "rb");
    if (!stream) { perror(argv[1]); return 1; }
    unsigned count = 0, rejected = 0;
    int status = read_samples(stream, show_sample, &count, &rejected);
    fclose(stream);
    if (status != 0) { fputs("input error\n", stderr); return 1; }
    printf("accepted=%u rejected=%u\n", count, rejected);
    return 0;
}
