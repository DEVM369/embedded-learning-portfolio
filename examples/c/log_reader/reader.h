#ifndef LOG_READER_H
#define LOG_READER_H

#include <stdio.h>

typedef void (*SampleHandler)(const char *name, int value, void *context);

/* handler receives name only for the duration of the call; stream stays open. */
int read_samples(FILE *stream, SampleHandler handler, void *context, unsigned *rejected);

#endif
