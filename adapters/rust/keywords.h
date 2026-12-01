#ifndef PARSE_ADAPTERS_RUST_KEYWORDS_H
#define PARSE_ADAPTERS_RUST_KEYWORDS_H

#include "vex.h"
#include "metadata/metadata.h"

;;CLASSNAME("RustKeywordEntry")

/**
 * Version-tagged Rust keyword entry mapping a keyword spelling to the Rust
 * edition that introduced it (2015, 2018, 2021, or 2024).
 *
 * string word             - keyword spelling
 * ParseLangVersion minVer - earliest Rust edition introducing this keyword
 */
typedef struct RustKeywordEntry {
    string word;
    ParseLangVersion minVer;
} RustKeywordEntry;

static const RustKeywordEntry PARSE_RUST_KEYWORDS[] = {
    { "if",       PARSE_VER_RUST2015 },
    { "else",     PARSE_VER_RUST2015 },
    { "for",      PARSE_VER_RUST2015 },
    { "while",    PARSE_VER_RUST2015 },
    { "loop",     PARSE_VER_RUST2015 },
    { "match",    PARSE_VER_RUST2015 },
    { "break",    PARSE_VER_RUST2015 },
    { "continue", PARSE_VER_RUST2015 },
    { "return",   PARSE_VER_RUST2015 },
    { "mod",      PARSE_VER_RUST2015 },
    { "use",      PARSE_VER_RUST2015 },
    { "pub",      PARSE_VER_RUST2015 },
    { "crate",    PARSE_VER_RUST2015 },
    { "super",    PARSE_VER_RUST2015 },
    { "self",     PARSE_VER_RUST2015 },
    { "Self",     PARSE_VER_RUST2015 },
    { "struct",   PARSE_VER_RUST2015 },
    { "enum",     PARSE_VER_RUST2015 },
    { "trait",    PARSE_VER_RUST2015 },
    { "impl",     PARSE_VER_RUST2015 },
    { "fn",       PARSE_VER_RUST2015 },
    { "let",      PARSE_VER_RUST2015 },
    { "mut",      PARSE_VER_RUST2015 },
    { "const",    PARSE_VER_RUST2015 },
    { "static",   PARSE_VER_RUST2015 },
    { "extern",   PARSE_VER_RUST2015 },
    { "unsafe",   PARSE_VER_RUST2015 },
    { "where",    PARSE_VER_RUST2015 },
    { "type",     PARSE_VER_RUST2015 },
    { "true",     PARSE_VER_RUST2015 },
    { "false",    PARSE_VER_RUST2015 },
    { "async",    PARSE_VER_RUST2018 },
    { "await",    PARSE_VER_RUST2018 },
    { "dyn",      PARSE_VER_RUST2018 },
    { "gen",      PARSE_VER_RUST2024 }
};

#define PARSE_RUST_KEYWORD_COUNT ((u32) (sizeof(PARSE_RUST_KEYWORDS) / sizeof(PARSE_RUST_KEYWORDS[0])))

#endif
