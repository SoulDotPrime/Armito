#include <stddef.h>
#include <string.h>

/*
 * Freestanding ISO C string comparison.
 * Used by the universal decoder in the EFI environment.
 */

int strcmp(const char *left, const char *right)
{
    const unsigned char *a =
        (const unsigned char *)left;

    const unsigned char *b =
        (const unsigned char *)right;

    while (*a && *a == *b) {
        ++a;
        ++b;
    }

    return (int)*a - (int)*b;
}

int strncmp(const char *left, const char *right, size_t count)
{
    const unsigned char *a =
        (const unsigned char *)left;

    const unsigned char *b =
        (const unsigned char *)right;

    while (count != 0) {
        if (*a != *b)
            return (int)*a - (int)*b;

        if (*a == 0)
            return 0;

        ++a;
        ++b;
        --count;
    }

    return 0;
}
