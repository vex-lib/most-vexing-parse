#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/tab/tab_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: PythonAdapter
 * ============================================================================
 * Hot-swappable Python language adapter for most-vexing-parse backed by
 * lexer/tab/. Supports # comments, triple-quoted docstrings, @decorators
 * (including @abstractmethod), imports, classes, functions/methods, and
 * variable re-reference tracking.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: PythonAdapter (adapters/python/python_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_python  returns the Python ParseAdapter vtable
 * private  pythonAdapterParse   runs TabLexer with the Python dialect spec
 * ============================================================================
 */

static bool pythonAdapterParse(ParseProjectIndex *index, ParseFileResult *outResult,
                               u32 fileId, u32 dirId, string source, bytes length)
{
    TabLangSpec spec;
    memset(&spec, 0, sizeof(TabLangSpec));
    spec.lang = PARSE_LANG_PYTHON;
    spec.caseInsensitive = false;
    spec.usesHashComments = true;
    spec.usesTripleQuoteDoc = true;

    string kws[] = {
        "if", "elif", "else", "for", "while", "break", "continue", "return",
        "def", "class", "import", "from", "as", "pass", "raise", "try",
        "except", "finally", "with", "yield", "lambda", "and", "or", "not",
        "in", "is", "None", "True", "False", "async", "await", "global", "nonlocal"
    };
    spec.keywordCount = (u32) (sizeof(kws) / sizeof(kws[0]));
    for (u32 i = 0u; i < spec.keywordCount; i++)
        spec.keywords[i] = kws[i];

    string types[] = {
        "int", "float", "str", "bool", "bytes", "list", "dict", "set", "tuple"
    };
    spec.typeKeywordCount = (u32) (sizeof(types) / sizeof(types[0]));
    for (u32 i = 0u; i < spec.typeKeywordCount; i++)
        spec.typeKeywords[i] = types[i];

    return TabLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

/**
 * Returns the Python ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_python()
{
    ParseAdapter a;
    a.languageId = "python";
    a.lang = PARSE_LANG_PYTHON;
    a.parse = pythonAdapterParse;
    return a;
}
