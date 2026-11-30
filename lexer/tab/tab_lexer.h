#ifndef PARSE_LEXER_TAB_LEXER_H
#define PARSE_LEXER_TAB_LEXER_H

#include "vex.h"
#include "adapters/parse_adapter.h"

#define TAB_SPEC_MAX_WORDS 64u

;;CLASSNAME("TabLangSpec")

/**
 * Language dialect specification consumed by the shared indentation and
 * keyword-block lexer (Python, Visual Basic).
 *
 * ParseLangId lang          - owning language id
 * bool caseInsensitive      - true for Visual Basic, false for Python
 * bool usesHashComments     - true for Python (#), false for VB (')
 * bool usesTripleQuoteDoc   - true for Python triple-quoted docstrings
 * bool usesTripleTickDoc    - true for VB ''' XML doc comments
 * u32 keywordCount          - number of entries in keywords
 * string keywords[]         - language keyword table
 * u32 typeKeywordCount      - number of entries in typeKeywords
 * string typeKeywords[]     - built-in type keyword table
 */
typedef struct TabLangSpec {
    ParseLangId lang;
    bool caseInsensitive;
    bool usesHashComments;
    bool usesTripleQuoteDoc;
    bool usesTripleTickDoc;
    u32 keywordCount;
    string keywords[TAB_SPEC_MAX_WORDS];
    u32 typeKeywordCount;
    string typeKeywords[TAB_SPEC_MAX_WORDS];
} TabLangSpec;

bool TabLexer_parse(const TabLangSpec *spec, ParseProjectIndex *index,
                    ParseFileResult *outResult, u32 fileId, u32 dirId,
                    string source, bytes length);

#endif
