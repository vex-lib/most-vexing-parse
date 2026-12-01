#include "vex.h"
#include "adapters/parse_adapter.h"
#include "adapters/rust/keywords.h"
#include "adapters/rust/source.h"
#include "lexer/bracket/bracket_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: RustAdapter
 * ============================================================================
 * Hot-swappable Rust (2015/2018/2021/2024) language adapter backed by
 * lexer/bracket/ and version-tagged adapters/rust/keywords.h + source.h.
 * Supports mod/use, struct/enum/trait/impl, fn, let/let mut, macro! expansions,
 * /// doc comments, and extern "C" cross-language interop.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: RustAdapter (adapters/rust/rust_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_rust  returns the Rust ParseAdapter vtable
 * private  rustAdapterParse   runs BracketLexer with version-filtered Rust spec
 * ============================================================================
 */

static bool rustAdapterParse(ParseProjectIndex *index, ParseFileResult *outResult,
                             u32 fileId, u32 dirId, string source, bytes length)
{
    BracketLangSpec spec;
    memset(&spec, 0, sizeof(BracketLangSpec));
    spec.lang = PARSE_LANG_RUST;
    spec.hasRustMacros = true;
    spec.hasTripleSlashDoc = true;
    spec.pascalCaseTypes = true;
    spec.singleQuoteLifetimes = true;

    ParseLangVersion ver = ParseFileResult_version(outResult);
    u32 kwCount = 0u;
    for (u32 i = 0u; i < PARSE_RUST_KEYWORD_COUNT && kwCount < BRACKET_SPEC_MAX_WORDS; i++) {
        if (ver == PARSE_VER_AUTO || PARSE_RUST_KEYWORDS[i].minVer <= ver) {
            spec.keywords[kwCount] = PARSE_RUST_KEYWORDS[i].word;
            kwCount = kwCount + 1u;
        }
    }
    spec.keywordCount = kwCount;

    string types[] = {
        "u8", "u16", "u32", "u64", "usize", "i8", "i16", "i32", "i64", "isize",
        "f32", "f64", "bool", "str", "String", "Vec", "Option", "Result"
    };
    spec.typeKeywordCount = (u32) (sizeof(types) / sizeof(types[0]));
    for (u32 i = 0u; i < spec.typeKeywordCount; i++)
        spec.typeKeywords[i] = types[i];

    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

/**
 * Returns the Rust ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_rust()
{
    ParseAdapter a;
    a.languageId = "rust";
    a.lang = PARSE_LANG_RUST;
    a.parse = rustAdapterParse;
    return a;
}
