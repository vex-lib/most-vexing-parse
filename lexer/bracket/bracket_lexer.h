#ifndef PARSE_LEXER_BRACKET_LEXER_H
#define PARSE_LEXER_BRACKET_LEXER_H

#include "vex.h"
#include "adapters/parse_adapter.h"

#define BRACKET_SPEC_MAX_WORDS 64u

;;CLASSNAME("BracketLangSpec")

/**
 * Language dialect specification consumed by the shared curly-brace lexer
 * (C, C++, Objective-C, C#, Java, Rust). All dialect grammar policies are
 * declared here rather than hardcoded by language id inside BracketLexer.
 *
 * ParseLangId lang           - owning language id
 * bool hasPreprocessor       - true for C, C++, Objective-C (#define/#include)
 * bool hasObjcAt             - true for Objective-C (@interface/@protocol/@property)
 * bool hasRustMacros         - true for Rust (ident! macro calls, let mut, ///)
 * bool hasJavaVarargs        - true for Java/C# varargs vs array param suggestions
 * bool hasManualMemory       - true for C, C++, Objective-C alloc/free sequencing
 * bool hasTripleSlashDoc     - true for C++, C#, Rust /// doc comments
 * bool preferTypeSideArray   - true for Java/C# (Tier 3 suggestive warning on T name[])
 * bool forbidArraySizeInDecl - true for Java/C# (Tier 1 compile error on T name[N] / T[N] name)
 * bool hasIncrementOp        - true when ++/-- exists (C/C++/ObjC/C#/Java; false for Rust)
 * bool pascalCaseTypes       - true when class/interface/protocol/trait names use PascalCase
 * bool singleQuoteLifetimes  - true for Rust ('a lifetimes are not unterminated char literals)
 * u32 keywordCount           - number of entries in keywords
 * string keywords[]          - language keyword table
 * u32 typeKeywordCount       - number of entries in typeKeywords
 * string typeKeywords[]      - built-in type keyword table
 * u32 allocFuncCount         - number of entries in allocFuncs
 * string allocFuncs[]        - heap allocation callee names
 * u32 freeFuncCount          - number of entries in freeFuncs
 * string freeFuncs[]         - heap release callee names
 */
typedef struct BracketLangSpec {
    ParseLangId lang;
    bool hasPreprocessor;
    bool hasObjcAt;
    bool hasRustMacros;
    bool hasJavaVarargs;
    bool hasManualMemory;
    bool hasTripleSlashDoc;
    bool preferTypeSideArray;
    bool forbidArraySizeInDecl;
    bool hasIncrementOp;
    bool pascalCaseTypes;
    bool singleQuoteLifetimes;
    u32 keywordCount;
    string keywords[BRACKET_SPEC_MAX_WORDS];
    u32 typeKeywordCount;
    string typeKeywords[BRACKET_SPEC_MAX_WORDS];
    u32 allocFuncCount;
    string allocFuncs[16u];
    u32 freeFuncCount;
    string freeFuncs[16u];
} BracketLangSpec;

bool BracketLexer_parse(const BracketLangSpec *spec, ParseProjectIndex *index,
                        ParseFileResult *outResult, u32 fileId, u32 dirId,
                        string source, bytes length);

#endif
