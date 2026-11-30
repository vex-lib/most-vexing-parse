#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/bracket/bracket_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: CppAdapter
 * ============================================================================
 * Hot-swappable C++ language adapter for most-vexing-parse backed by
 * lexer/bracket/. Supports classes, namespaces, virtual/override/const
 * qualifiers, /// doc comments, preprocessor macros, and manual memory flow.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: CppAdapter (adapters/cpp/cpp_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_cpp   returns the C++ ParseAdapter vtable
 * private  cppAdapterParse    runs BracketLexer with the C++ dialect spec
 * ============================================================================
 */

static bool cppAdapterParse(ParseProjectIndex *index, ParseFileResult *outResult,
                            u32 fileId, u32 dirId, string source, bytes length)
{
    BracketLangSpec spec;
    memset(&spec, 0, sizeof(BracketLangSpec));
    spec.lang = PARSE_LANG_CPP;
    spec.hasPreprocessor = true;
    spec.hasManualMemory = true;
    spec.hasTripleSlashDoc = true;
    spec.hasIncrementOp = true;
    spec.pascalCaseTypes = true;

    string kws[] = {
        "if", "else", "for", "while", "do", "switch", "case", "default",
        "break", "continue", "return", "class", "struct", "union", "enum",
        "namespace", "using", "public", "private", "protected", "virtual",
        "override", "final", "const", "constexpr", "static", "extern",
        "inline", "template", "typename", "new", "delete", "nullptr",
        "true", "false", "auto", "typedef"
    };
    spec.keywordCount = (u32) (sizeof(kws) / sizeof(kws[0]));
    for (u32 i = 0u; i < spec.keywordCount; i++)
        spec.keywords[i] = kws[i];

    string types[] = {
        "int", "long", "short", "char", "float", "double", "void", "bool",
        "size_t", "uint32_t", "int32_t", "uint64_t", "int64_t", "string"
    };
    spec.typeKeywordCount = (u32) (sizeof(types) / sizeof(types[0]));
    for (u32 i = 0u; i < spec.typeKeywordCount; i++)
        spec.typeKeywords[i] = types[i];

    string allocs[] = { "malloc", "calloc", "new" };
    spec.allocFuncCount = (u32) (sizeof(allocs) / sizeof(allocs[0]));
    for (u32 i = 0u; i < spec.allocFuncCount; i++)
        spec.allocFuncs[i] = allocs[i];

    string frees[] = { "free", "delete" };
    spec.freeFuncCount = (u32) (sizeof(frees) / sizeof(frees[0]));
    for (u32 i = 0u; i < spec.freeFuncCount; i++)
        spec.freeFuncs[i] = frees[i];

    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

/**
 * Returns the C++ ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_cpp()
{
    ParseAdapter a;
    a.languageId = "cpp";
    a.lang = PARSE_LANG_CPP;
    a.parse = cppAdapterParse;
    return a;
}
