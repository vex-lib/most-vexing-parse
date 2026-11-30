#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/bracket/bracket_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: CAdapter
 * ============================================================================
 * Hot-swappable C and C23 language adapter for most-vexing-parse backed by
 * lexer/bracket/. Extracts headers, sources, macros, structs, typedefs,
 * functions, static/global/local variables, re-references, and manual memory
 * alloc/free flow (malloc/free/MemoryArena_alloc/MemoryArena_free).
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: CAdapter (adapters/c/c_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_c    returns the C/C23 ParseAdapter vtable
 * private  cAdapterParse     runs BracketLexer with the C/C23 dialect spec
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

    string kws[] = {
        "if", "else", "for", "while", "do", "switch", "case", "default",
        "break", "continue", "return", "goto", "sizeof", "typedef", "struct",
        "union", "enum", "static", "extern", "const", "volatile", "inline",
        "restrict", "register", "auto", "nullptr", "true", "false"
    };
    spec.keywordCount = (u32) (sizeof(kws) / sizeof(kws[0]));
    for (u32 i = 0u; i < spec.keywordCount; i++)
        spec.keywords[i] = kws[i];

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
