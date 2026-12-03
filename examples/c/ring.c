#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

enum { CAPACITY = 4 };
typedef struct {
    unsigned char data[CAPACITY];
    size_t read_index;
    size_t count;
} Ring;

static bool push(Ring *ring, unsigned char byte)
{
    if (ring->count == CAPACITY) {
        return false;
    }
    size_t write_index = (ring->read_index + ring->count) % CAPACITY;
    ring->data[write_index] = byte;
    ++ring->count;
    return true;
}

static bool pop(Ring *ring, unsigned char *result)
{
    if (ring->count == 0) {
        return false;
    }
    *result = ring->data[ring->read_index];
    ring->read_index = (ring->read_index + 1) % CAPACITY;
    --ring->count;
    return true;
}

int main(void)
{
    Ring ring = {0};
    unsigned char byte = 0;
    for (unsigned char n = 1; n <= 4; ++n) {
        if (!push(&ring, n)) return 1;
    }
    if (push(&ring, 5) || !pop(&ring, &byte) || byte != 1) return 1;
    if (!push(&ring, 5)) return 1;
    for (unsigned expected = 2; expected <= 5; ++expected) {
        if (!pop(&ring, &byte) || byte != expected) return 1;
        printf("read=%u next=%zu count=%zu\n", (unsigned)byte, ring.read_index, ring.count);
    }
    return pop(&ring, &byte) ? 1 : 0;
}
