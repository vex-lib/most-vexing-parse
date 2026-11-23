#include "vex.h"
#include "lang/language_lex_result.h"

;;DEFINITION
/** LanguageLexResult is one pull-lexer result. End-of-input always carries a
 * zero span so callers never inspect uninitialized output storage. */

;;OVERVIEW
/** CLASS: LanguageLexResult (lang/language_lex_result.c)
 * STRUCT FIELDS: hasSpan and SyntaxSpan span.
 * FUNCTION REGISTRY: zero and complete value constructors.
 * CONTRACT: absent results are canonicalized to a zero span. */

LanguageLexResult LanguageLexResult_0()
{
    return (LanguageLexResult) {0};
}
LanguageLexResult LanguageLexResult_2(bool hasSpan, SyntaxSpan span) {
    return hasSpan ? (LanguageLexResult) {.hasSpan = true, .span = span}
                   : LanguageLexResult_0();
}
LanguageLexResult LanguageLexResult_4(bool hasSpan, SyntaxSpan span,
                                      u64 documentRevision,
                                      u64 compilationContextId) {
    return (LanguageLexResult) {
        .hasSpan = hasSpan,
        .span = hasSpan ? span : SyntaxSpan_zero(),
        .documentRevision = documentRevision,
        .compilationContextId = compilationContextId
    };
}
LanguageLexResult LanguageLexResult_zero()
{
    return LanguageLexResult_0();
}
LanguageLexResult LanguageLexResult_withContext(LanguageLexResult self,
                                                 u64 documentRevision,
                                                 u64 compilationContextId) {
    self.documentRevision = documentRevision;
    self.compilationContextId = compilationContextId;
    if (!self.hasSpan)
        self.span = SyntaxSpan_zero();
    return self;
}
