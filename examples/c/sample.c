#include <stddef.h>
#include <stdio.h>

static void show_sample(const unsigned char *frame, size_t length)
{
    if (length != 4) {
        puts("length error");
        return;
    }
    if (frame[0] != 1) {
        puts("type error");
        return;
    }
    unsigned int sum = ((unsigned int)frame[0] + frame[1] + frame[2]) & 0xffu;
    if (sum != frame[3]) {
        puts("checksum error");
        return;
    }
    unsigned int tenths = frame[1] + 256u * frame[2];
    printf("%u.%u C\n", tenths / 10u, tenths % 10u);
}

int main(void)
{
    const unsigned char sample[] = {0x01, 0xfd, 0x00, 0xfe};
    show_sample(sample, sizeof sample);
    show_sample(sample, 3);
    return 0;
}
