#include <stdio.h>
#include <string.h>

/* Non-bracket characters do not change the stack. Positions are zero-based. */
int main(int argc, char **argv)
{
    if (argc != 2) {
        fputs("usage: bracket_stack EXPRESSION\n", stderr);
        return 2;
    }
    const char *opening = "([{";
    const char *closing = ")]}";
    char expected[8];
    size_t depth = 0;
    for (size_t i = 0; argv[1][i]; ++i) {
        char c = argv[1][i];
        const char *p = strchr(opening, c);
        if (p) {
            if (depth == sizeof expected) {
                printf("full at %zu\n", i);
                return 1;
            }
            expected[depth++] = closing[p - opening];
        } else if (strchr(closing, c)) {
            if (depth == 0 || expected[depth - 1] != c) {
                printf("mismatch at %zu\n", i);
                return 1;
            }
            --depth;
        }
    }
    if (depth) {
        printf("missing %c\n", expected[depth - 1]);
        return 1;
    }
    puts("balanced");
    return 0;
}
