#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/bracket/bracket_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: CsharpAdapter
 * ============================================================================
 * Hot-swappable C# language adapter for most-vexing-parse backed by
 * lexer/bracket/. Supports namespaces, classes, abstract classes, interfaces,
 * structs, virtual/override/params/using, and /// XML doc comments.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: CsharpAdapter (adapters/csharp/csharp_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_csharp  returns the C# ParseAdapter vtable
 * private  csharpAdapterParse   runs BracketLexer with the C# dialect spec
 * ============================================================================
 */

static bool csharpAdapterParse(ParseProjectIndex *index, ParseFileResult *outResult,
                               u32 fileId, u32 dirId, string source, bytes length)
{
    BracketLangSpec spec;
    memset(&spec, 0, sizeof(BracketLangSpec));
    spec.lang = PARSE_LANG_CSHARP;
    spec.hasJavaVarargs = true;
    spec.hasTripleSlashDoc = true;
    spec.preferTypeSideArray = true;
    spec.forbidArraySizeInDecl = true;
    spec.hasIncrementOp = true;
    spec.pascalCaseTypes = true;

    string kws[] = {
        "if", "else", "for", "foreach", "while", "do", "switch", "case",
        "default", "break", "continue", "return", "namespace", "using",
        "class", "struct", "interface", "enum", "record", "public", "private",
        "protected", "internal", "static", "abstract", "virtual", "override",
        "sealed", "readonly", "const", "params", "new", "null", "true", "false",
        "async", "await", "var"
    };
    spec.keywordCount = (u32) (sizeof(kws) / sizeof(kws[0]));
    for (u32 i = 0u; i < spec.keywordCount; i++)
        spec.keywords[i] = kws[i];

    string types[] = {
        "int", "long", "short", "byte", "float", "double", "decimal", "bool",
        "string", "object", "void", "char"
    };
    spec.typeKeywordCount = (u32) (sizeof(types) / sizeof(types[0]));
    for (u32 i = 0u; i < spec.typeKeywordCount; i++)
        spec.typeKeywords[i] = types[i];

    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

/**
 * Returns the C# ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_csharp()
{
    ParseAdapter a;
    a.languageId = "csharp";
    a.lang = PARSE_LANG_CSHARP;
    a.parse = csharpAdapterParse;
    return a;
}
