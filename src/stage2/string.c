#include "string.h"
#include <stddef.h>
#include <stdint.h>

void *memcpy(void *restrict dst, const void *restrict src, size_t size)
{
    unsigned char *dest = (unsigned char*)dst;
    const unsigned char *source = (const unsigned char*)src;

    for (size_t i = 0; i < size; i++)
        dest[i] = source[i];

    return dst;
}

size_t strlen(const char *str)
{
    size_t len = 0;

    for(; *str; len++, str++) continue;
    return len;
}

int strcmp(const char *s1, const char *s2)
{
    const unsigned char *p1 = (const unsigned char *)s1;
    const unsigned char *p2 = (const unsigned char *)s2;

    while (*p1 || *p2)
    {
        if (*p1 != *p2)
        {
            return *p1 < *p2
                ? -1
                : 1;
        }

        p1++;
        p2++;
    }

    return 0;
}

int memcmp(const void *lhs, const void *rhs, size_t count)
{
    uint8_t *p1 = (uint8_t*)lhs;
    uint8_t *p2 = (uint8_t*)rhs;

    for (size_t i = 0; i < count; i++)
    {
        if (p1[i] < p2[i])
            return -1;
        else if (p1[i] > p2[i])
            return 1;
    }

    return 0;
}
