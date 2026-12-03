#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { CAPACITY = 4 };

typedef struct {
    unsigned id;
    unsigned level;
} Record;

typedef struct {
    Record items[CAPACITY];
    size_t count;
} Store;

static size_t index_of(const Store *store, unsigned id)
{
    for (size_t i = 0; i < store->count; ++i) {
        if (store->items[i].id == id) {
            return i;
        }
    }
    return store->count;
}

static bool add(Store *store, unsigned id, unsigned level)
{
    if (id == 0 || id > 255 || level > 100 ||
        store->count == CAPACITY || index_of(store, id) != store->count) {
        return false;
    }
    store->items[store->count++] = (Record){id, level};
    return true;
}

static bool update(Store *store, unsigned id, unsigned level)
{
    size_t i = index_of(store, id);
    if (i == store->count || level > 100) {
        return false;
    }
    store->items[i].level = level;
    return true;
}

static bool erase(Store *store, unsigned id)
{
    size_t i = index_of(store, id);
    if (i == store->count) {
        return false;
    }
    size_t tail = store->count - i - 1;
    if (tail > 0) {
        memmove(&store->items[i], &store->items[i + 1],
                tail * sizeof store->items[0]);
    }
    --store->count;
    return true;
}

typedef bool (*Predicate)(const Record *, unsigned);

static bool at_least(const Record *item, unsigned threshold)
{
    return item->level >= threshold;
}

static void print_matches(const Store *store, Predicate matches, unsigned criterion)
{
    for (size_t i = 0; i < store->count; ++i) {
        const Record *item = &store->items[i];
        if (matches(item, criterion)) {
            printf("match id=%u level=%u\n", item->id, item->level);
        }
    }
}

static bool save(FILE *stream, const Store *store)
{
    for (size_t i = 0; i < store->count; ++i) {
        if (fputc((int)store->items[i].id, stream) == EOF ||
            fputc((int)store->items[i].level, stream) == EOF) {
            return false;
        }
    }
    return fflush(stream) == 0;
}

static bool load(FILE *stream, Store *out)
{
    Store parsed = {0};
    int id;
    while ((id = fgetc(stream)) != EOF) {
        int level = fgetc(stream);
        if (level == EOF || !add(&parsed, (unsigned)id, (unsigned)level)) {
            return false;
        }
    }
    if (ferror(stream)) {
        return false;
    }
    *out = parsed;
    return true;
}

int main(void)
{
    Store current = {0};
    if (!add(&current, 7, 40) || !add(&current, 9, 80) ||
        !update(&current, 7, 65)) {
        return 1;
    }
    size_t i = index_of(&current, 7);
    if (i == current.count) {
        return 1;
    }
    printf("updated id=7 level=%u\n", current.items[i].level);
    print_matches(&current, at_least, 70);

    FILE *stream = tmpfile();
    if (stream == NULL) {
        perror("tmpfile");
        return 1;
    }
    Store restored = {0};
    bool ok = save(stream, &current) && fseek(stream, 0, SEEK_SET) == 0 &&
              load(stream, &restored) && erase(&restored, 7);
    if (fclose(stream) != 0 || !ok) {
        fputs("file or record operation failed\n", stderr);
        return 1;
    }
    if (restored.count != 1 || restored.items[0].id != 9) {
        return 1;
    }
    printf("remaining=%zu first=%u\n", restored.count, restored.items[0].id);
    return 0;
}
