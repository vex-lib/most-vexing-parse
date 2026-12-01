#ifndef PARSE_ADAPTERS_JAVA_KEYWORDS_H
#define PARSE_ADAPTERS_JAVA_KEYWORDS_H

#include "vex.h"
#include "metadata/metadata.h"

;;CLASSNAME("JavaKeywordEntry")

/**
 * Version-tagged Java keyword entry mapping a keyword spelling to the Java
 * release that introduced it (Java 8, 14, 16, 17, 21, or 25).
 *
 * string word             - keyword spelling
 * ParseLangVersion minVer - earliest Java release introducing this keyword
 */
typedef struct JavaKeywordEntry {
    string word;
    ParseLangVersion minVer;
} JavaKeywordEntry;

static const JavaKeywordEntry PARSE_JAVA_KEYWORDS[] = {
    { "if",           PARSE_VER_JAVA8 },
    { "else",         PARSE_VER_JAVA8 },
    { "for",          PARSE_VER_JAVA8 },
    { "while",        PARSE_VER_JAVA8 },
    { "do",           PARSE_VER_JAVA8 },
    { "switch",       PARSE_VER_JAVA8 },
    { "case",         PARSE_VER_JAVA8 },
    { "default",      PARSE_VER_JAVA8 },
    { "break",        PARSE_VER_JAVA8 },
    { "continue",     PARSE_VER_JAVA8 },
    { "return",       PARSE_VER_JAVA8 },
    { "package",      PARSE_VER_JAVA8 },
    { "import",       PARSE_VER_JAVA8 },
    { "class",        PARSE_VER_JAVA8 },
    { "interface",    PARSE_VER_JAVA8 },
    { "enum",         PARSE_VER_JAVA8 },
    { "extends",      PARSE_VER_JAVA8 },
    { "implements",   PARSE_VER_JAVA8 },
    { "public",       PARSE_VER_JAVA8 },
    { "private",      PARSE_VER_JAVA8 },
    { "protected",    PARSE_VER_JAVA8 },
    { "static",       PARSE_VER_JAVA8 },
    { "abstract",     PARSE_VER_JAVA8 },
    { "final",        PARSE_VER_JAVA8 },
    { "native",       PARSE_VER_JAVA8 },
    { "synchronized", PARSE_VER_JAVA8 },
    { "throws",       PARSE_VER_JAVA8 },
    { "throw",        PARSE_VER_JAVA8 },
    { "try",          PARSE_VER_JAVA8 },
    { "catch",        PARSE_VER_JAVA8 },
    { "finally",      PARSE_VER_JAVA8 },
    { "new",          PARSE_VER_JAVA8 },
    { "null",         PARSE_VER_JAVA8 },
    { "true",         PARSE_VER_JAVA8 },
    { "false",        PARSE_VER_JAVA8 },
    { "var",          PARSE_VER_JAVA14 },
    { "yield",        PARSE_VER_JAVA14 },
    { "record",       PARSE_VER_JAVA16 },
    { "sealed",       PARSE_VER_JAVA17 },
    { "permits",      PARSE_VER_JAVA17 },
    { "when",         PARSE_VER_JAVA21 },
    { "module",       PARSE_VER_JAVA25 }
};

#define PARSE_JAVA_KEYWORD_COUNT ((u32) (sizeof(PARSE_JAVA_KEYWORDS) / sizeof(PARSE_JAVA_KEYWORDS[0])))

#endif
