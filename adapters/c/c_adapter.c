#include "vex.h"
#include "adapters/parse_adapter.h"
#include "adapters/c/keywords.h"
#include "adapters/c/source.h"
#include "lexer/bracket/bracket_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: CAdapter
 * ============================================================================
 * Hot-swappable C (C89/C99/C11/C17/C23) language adapter for most-vexing-parse
 * backed by lexer/bracket/ and version-tagged adapters/c/keywords.h + source.h.
 * Extracts headers, sources, macros, structs, typedefs, functions,
 * static/global/local variables, re-references, and manual memory alloc/free.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: CAdapter (adapters/c/c_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_c    returns the C/C23 ParseAdapter vtable
 * private  cAdapterParse     runs BracketLexer with the version-filtered C spec
 * ============================================================================
 */

static bool cAdapterParse(ParseProjectIndex *index, ParseFileResult *outResult,
                          u32 fileId, u32 dirId, string source, bytes length)
{
    BracketLangSpec spec;
    memset(&spec, 0, sizeof(BracketLangSpec));
    spec.lang = PARSE_LANG_C;
    spec.hasPreprocessor = true;
    spec.hasManualMemory = true;
    spec.hasIncrementOp = true;

    ParseLangVersion ver = ParseFileResult_version(outResult);
    u32 kwCount = 0u;
    for (u32 i = 0u; i < PARSE_C_KEYWORD_COUNT && kwCount < BRACKET_SPEC_MAX_WORDS; i++) {
        if (ver == PARSE_VER_AUTO || PARSE_C_KEYWORDS[i].minVer <= ver) {
            spec.keywords[kwCount] = PARSE_C_KEYWORDS[i].word;
            kwCount = kwCount + 1u;
        }
    }
    spec.keywordCount = kwCount;

    string types[] = {
        "int", "long", "short", "char", "float", "double", "void", "bool",
        "unsigned", "signed", "u8", "u16", "u32", "u64", "i8", "i16", "i32",
        "i64", "f32", "d64", "bytes", "utf8", "string", "any", "const_any", "fn"
    };
    spec.typeKeywordCount = (u32) (sizeof(types) / sizeof(types[0]));
    for (u32 i = 0u; i < spec.typeKeywordCount; i++)
        spec.typeKeywords[i] = types[i];

    string allocs[] = { "malloc", "calloc", "realloc", "MemoryArena_alloc", "Memory_alloc" };
    spec.allocFuncCount = (u32) (sizeof(allocs) / sizeof(allocs[0]));
    for (u32 i = 0u; i < spec.allocFuncCount; i++)
        spec.allocFuncs[i] = allocs[i];

    string frees[] = { "free", "MemoryArena_free", "Memory_free" };
    spec.freeFuncCount = (u32) (sizeof(frees) / sizeof(frees[0]));
    for (u32 i = 0u; i < spec.freeFuncCount; i++)
        spec.freeFuncs[i] = frees[i];

    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

/**
 * Returns the C / C23 ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_c()
{
    ParseAdapter a;
    a.languageId = "c";
    a.lang = PARSE_LANG_C;
    a.parse = cAdapterParse;
    return a;
}
