#ifndef INCLUDE_UTIL_H_
#define INCLUDE_UTIL_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline char *xstrdup(const char *s) {
    if (s == NULL) {
        return NULL;
    }
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p == NULL) {
        return NULL;
    }
    memcpy(p, s, n);
    return p;
}

#endif // INCLUDE_UTIL_H_
