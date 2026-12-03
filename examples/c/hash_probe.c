#include <stdbool.h>
#include <stdio.h>

enum { CAPACITY = 5 };
typedef struct {
    bool used;
    unsigned id, count;
} Slot;

/* Search and insertion follow the same wrap-around probe order. */
static Slot *locate(Slot table[CAPACITY], unsigned id, unsigned *examined)
{
    unsigned home = id % CAPACITY;
    for (unsigned step = 0; step < CAPACITY; ++step) {
        Slot *slot = &table[(home + step) % CAPACITY];
        *examined = step + 1;
        if (!slot->used || slot->id == id) return slot;
    }
    return NULL;
}

static bool record(Slot table[CAPACITY], unsigned id)
{
    unsigned examined = 0;
    Slot *slot = locate(table, id, &examined);
    if (!slot) { printf("id=%u full\n", id); return false; }
    slot->used = true;
    slot->id = id;
    ++slot->count;
    printf("id=%u slot=%td probes=%u count=%u\n", id, slot - table, examined, slot->count);
    return true;
}

int main(void)
{
    Slot table[CAPACITY] = {0};
    unsigned ids[] = {4, 9, 14, 9, 2, 3};
    for (size_t i = 0; i < sizeof ids / sizeof ids[0]; ++i)
        if (!record(table, ids[i])) return 1;
    return record(table, 99) ? 1 : 0;
}
