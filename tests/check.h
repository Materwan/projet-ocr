#ifndef CHECK_H
#define CHECK_H
#include <stdio.h>

static int check_failures = 0;

#define CHECK(cond) do {                                                  \
    if (!(cond)) {                                                        \
        fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        check_failures++;                                                 \
    }                                                                     \
} while (0)

#define CHECK_EQ(actual, expected) do {                                   \
    long long a_ = (long long)(actual), e_ = (long long)(expected);       \
    if (a_ != e_) {                                                       \
        fprintf(stderr, "  FAIL %s:%d: %s == %s (expected %lld, got %lld)\n", \
                __FILE__, __LINE__, #actual, #expected, e_, a_);          \
        check_failures++;                                                 \
    }                                                                     \
} while (0)

#define CHECK_SUMMARY() (check_failures ? 1 : 0)
#endif