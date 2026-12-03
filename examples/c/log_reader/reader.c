#include "reader.h"
#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

static bool parse(char *line, SampleHandler handler, void *context)
{
    char *comma = strchr(line, ',');
    if (!comma || comma == line) return false;
    *comma = '\0';
    if (strcmp(line, "temp") != 0 && strcmp(line, "led") != 0) return false;
    char *start = comma + 1;
    char *digits = start;
    if (*digits == '-' || *digits == '+') ++digits;
    if (*digits < '0' || *digits > '9') return false;
    char *end;
    errno = 0;
    long value = strtol(start, &end, 10);
    if (*end || errno == ERANGE) return false;
    if (strcmp(line, "led") == 0) {
        if (value != 0 && value != 1) return false;
    } else if (value < -50 || value > 125) {
        return false;
    }
    handler(line, (int)value, context);
    return true;
}

int read_samples(FILE *stream, SampleHandler handler, void *context, unsigned *rejected)
{
    char line[32];
    size_t used = 0;
    bool bad = false;
    *rejected = 0;
    for (;;) {
        int c = fgetc(stream);
        if (c == EOF && ferror(stream)) return -1;
        if (c == '\n' || c == EOF) {
            if (c == EOF && !used && !bad) break;
            if (used && line[used - 1] == '\r') --used;
            line[used] = '\0';
            if (bad || !parse(line, handler, context)) ++*rejected;
            if (c == EOF) break;
            used = 0;
            bad = false;
        } else if (!c || used == sizeof line - 1) {
            bad = true; /* skip to the next line ending, keeping later rows aligned */
        } else {
            line[used++] = (char)c;
        }
    }
    return 0;
}
