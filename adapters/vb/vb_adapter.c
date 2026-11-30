#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/tab/tab_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: VbAdapter
 * ============================================================================
 * Hot-swappable Visual Basic language adapter for most-vexing-parse backed by
 * lexer/tab/. Supports case-insensitive keywords, ' comments, ''' XML doc
 * comments, Module/Class/Interface/Sub/Function/MustOverride/Overrides/Dim/
 * ParamArray declarations, and variable re-reference tracking.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: VbAdapter (adapters/vb/vb_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_vb  returns the Visual Basic ParseAdapter vtable
 * private  vbAdapterParse   runs TabLexer with the Visual Basic dialect spec
 * ============================================================================
 */

static bool vbAdapterParse(ParseProjectIndex *index, ParseFileResult *outResult,
                           u32 fileId, u32 dirId, string source, bytes length)
{
    TabLangSpec spec;
    memset(&spec, 0, sizeof(TabLangSpec));
    spec.lang = PARSE_LANG_VB;
    spec.caseInsensitive = true;
    spec.usesHashComments = false;
    spec.usesTripleTickDoc = true;

    string kws[] = {
        "If", "Then", "Else", "ElseIf", "End", "For", "Next", "While", "Do",
        "Loop", "Return", "Module", "Class", "Interface", "Structure", "Enum",
        "Sub", "Function", "Property", "Public", "Private", "Protected",
        "Friend", "Shared", "Static", "MustInherit", "MustOverride",
        "Overridable", "Overrides", "Dim", "As", "ByVal", "ByRef", "ParamArray",
        "Imports", "Namespace", "New", "Nothing", "True", "False"
    };
    spec.keywordCount = (u32) (sizeof(kws) / sizeof(kws[0]));
    for (u32 i = 0u; i < spec.keywordCount; i++)
        spec.keywords[i] = kws[i];

    string types[] = {
        "Integer", "Long", "Short", "Byte", "Single", "Double", "Decimal",
        "Boolean", "String", "Object", "Char"
    };
    spec.typeKeywordCount = (u32) (sizeof(types) / sizeof(types[0]));
    for (u32 i = 0u; i < spec.typeKeywordCount; i++)
        spec.typeKeywords[i] = types[i];

    return TabLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

/**
 * Returns the Visual Basic ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_vb()
{
    ParseAdapter a;
    a.languageId = "vb";
    a.lang = PARSE_LANG_VB;
    a.parse = vbAdapterParse;
    return a;
}
