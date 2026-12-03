#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int *data;
    size_t count, capacity;
} Vector;

static bool append(Vector *v, int value)
{
    if (v->count == v->capacity) {
        size_t max_items = SIZE_MAX / sizeof *v->data;
        if (v->capacity > max_items / 2) return false;
        size_t next = v->capacity ? v->capacity * 2 : 2;
        int *data = realloc(v->data, next * sizeof *v->data);
        if (!data) return false;
        v->data = data;
        v->capacity = next;
    }
    v->data[v->count++] = value;
    return true;
}

static bool erase(Vector *v, size_t index)
{
    if (index >= v->count) return false;
    size_t after = v->count - index - 1;
    if (after) memmove(&v->data[index], &v->data[index + 1], after * sizeof *v->data);
    --v->count;
    return true;
}

int main(void)
{
    Vector v = {0};
    for (int i = 1; i <= 5; ++i) {
        if (!append(&v, i * 10)) { free(v.data); return 1; }
        printf("append: size=%zu capacity=%zu\n", v.count, v.capacity);
    }
    bool ok = erase(&v, 1) && !erase(&v, 8);
    printf("after erase:");
    for (size_t i = 0; i < v.count; ++i) printf(" %d", v.data[i]);
    putchar('\n');
    free(v.data);
    return ok ? 0 : 1;
}
