#ifndef MUMSH_UTIL_H
#define MUMSH_UTIL_H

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

#endif // MUMSH_UTIL_H
