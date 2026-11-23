#ifndef LANGUAGE_TEST_ADAPTERS_C_CORPUS_H
#define LANGUAGE_TEST_ADAPTERS_C_CORPUS_H

#include "vex.h"

/**
 * Sample two-integer coordinate record used by the C23 syntax display corpus.
 *
 * i32 x - horizontal coordinate
 * i32 y - vertical coordinate
 */
typedef struct Pair {
    i32 x;
    i32 y;
} Pair;

#endif
