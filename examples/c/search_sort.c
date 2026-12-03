#include <stddef.h>
#include <stdio.h>

/* Insert each element into its already sorted prefix; keep equal keys in order. */
static size_t insertion_sort(int *values, size_t count)
{
    size_t moves = 0;
    for (size_t i = 1; i < count; ++i) {
        size_t j = i;
        int key = values[i];
        while (j > 0 && values[j - 1] > key) {
            values[j] = values[j - 1];
            --j;
            ++moves;
        }
        values[j] = key;
    }
    return moves;
}

static size_t first_at_least(const int *values, size_t size, int target)
{
    size_t low = 0, high = size;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        if (values[mid] < target)
            low = mid + 1;
        else
            high = mid;
    }
    return low;
}

int main(void)
{
    int values[] = {7, 2, 5, 2, 9};
    size_t size = sizeof values / sizeof values[0];
    size_t moves = insertion_sort(values, size);
    for (size_t i = 0; i < size; ++i) printf("%d ", values[i]);
    printf("\nmoves=%zu first(2)=%zu first(8)=%zu first(10)=%zu\n", moves,
           first_at_least(values, size, 2), first_at_least(values, size, 8),
           first_at_least(values, size, 10));
    return !(moves == 4 && first_at_least(values, size, 2) == 0 &&
             first_at_least(values, size, 8) == 4 && first_at_least(values, size, 10) == size);
}
