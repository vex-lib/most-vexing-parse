#ifndef PARSE_ADAPTERS_C_KEYWORDS_H
#define PARSE_ADAPTERS_C_KEYWORDS_H

#include "vex.h"
#include "metadata/metadata.h"

;;CLASSNAME("CKeywordEntry")

/**
 * Version-tagged C keyword entry mapping a keyword spelling to the C standard
 * that introduced it (C89, C99, C11, C17, or C23).
 *
 * string word             - keyword spelling
 * ParseLangVersion minVer - earliest C standard introducing this keyword
 */
typedef struct CKeywordEntry {
    string word;
    ParseLangVersion minVer;
} CKeywordEntry;

static const CKeywordEntry PARSE_C_KEYWORDS[] = {
    { "if",            PARSE_VER_C89 },
    { "else",          PARSE_VER_C89 },
    { "for",           PARSE_VER_C89 },
    { "while",         PARSE_VER_C89 },
    { "do",            PARSE_VER_C89 },
    { "switch",        PARSE_VER_C89 },
    { "case",          PARSE_VER_C89 },
    { "default",       PARSE_VER_C89 },
    { "break",         PARSE_VER_C89 },
    { "continue",      PARSE_VER_C89 },
    { "return",        PARSE_VER_C89 },
    { "goto",          PARSE_VER_C89 },
    { "sizeof",        PARSE_VER_C89 },
    { "typedef",       PARSE_VER_C89 },
    { "struct",        PARSE_VER_C89 },
    { "union",         PARSE_VER_C89 },
    { "enum",          PARSE_VER_C89 },
    { "static",        PARSE_VER_C89 },
    { "extern",        PARSE_VER_C89 },
    { "const",         PARSE_VER_C89 },
    { "volatile",      PARSE_VER_C89 },
    { "register",      PARSE_VER_C89 },
    { "auto",          PARSE_VER_C89 },
    { "inline",        PARSE_VER_C99 },
    { "restrict",      PARSE_VER_C99 },
    { "_Bool",         PARSE_VER_C99 },
    { "_Complex",      PARSE_VER_C99 },
    { "_Alignas",      PARSE_VER_C11 },
    { "_Alignof",      PARSE_VER_C11 },
    { "_Atomic",       PARSE_VER_C11 },
    { "_Generic",      PARSE_VER_C11 },
    { "_Noreturn",     PARSE_VER_C11 },
    { "_Static_assert", PARSE_VER_C11 },
    { "_Thread_local", PARSE_VER_C11 },
    { "nullptr",       PARSE_VER_C23 },
    { "constexpr",     PARSE_VER_C23 },
    { "typeof",        PARSE_VER_C23 },
    { "typeof_unqual", PARSE_VER_C23 },
    { "true",          PARSE_VER_C23 },
    { "false",         PARSE_VER_C23 },
    { "alignas",       PARSE_VER_C23 },
    { "alignof",       PARSE_VER_C23 },
    { "static_assert", PARSE_VER_C23 },
    { "thread_local",  PARSE_VER_C23 }
};

#define PARSE_C_KEYWORD_COUNT ((u32) (sizeof(PARSE_C_KEYWORDS) / sizeof(PARSE_C_KEYWORDS[0])))

#endif
