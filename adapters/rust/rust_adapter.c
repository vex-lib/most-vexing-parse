#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/bracket/bracket_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: RustAdapter
 * ============================================================================
 * Hot-swappable Rust language adapter for most-vexing-parse backed by
 * lexer/bracket/. Supports mod/use, struct/enum/trait/impl, fn, let/let mut,
 * macro! expansions, /// doc comments, and extern "C" cross-language interop.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: RustAdapter (adapters/rust/rust_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_rust  returns the Rust ParseAdapter vtable
 * private  rustAdapterParse   runs BracketLexer with the Rust dialect spec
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

    string kws[] = {
        "if", "else", "for", "while", "loop", "match", "break", "continue",
        "return", "mod", "use", "pub", "crate", "super", "self", "Self",
        "struct", "enum", "trait", "impl", "fn", "let", "mut", "const",
        "static", "extern", "unsafe", "async", "await", "where", "type",
        "true", "false"
    };
    spec.keywordCount = (u32) (sizeof(kws) / sizeof(kws[0]));
    for (u32 i = 0u; i < spec.keywordCount; i++)
        spec.keywords[i] = kws[i];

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
