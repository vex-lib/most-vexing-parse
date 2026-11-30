#ifndef PARSE_LEXER_MARKUP_LEXER_H
#define PARSE_LEXER_MARKUP_LEXER_H

#include "vex.h"
#include "adapters/parse_adapter.h"

;;CLASSNAME("MarkupLangSpec")

/**
 * Language dialect specification consumed by the angle-bracket markup lexer
 * (HTML, XML, SVG).
 *
 * ParseLangId lang     - owning language id (HTML or XML)
 * bool allowProcessing - true for XML <? ... ?> processing instructions
 */
typedef struct MarkupLangSpec {
    ParseLangId lang;
    bool allowProcessing;
} MarkupLangSpec;

bool MarkupLexer_parse(const MarkupLangSpec *spec, ParseProjectIndex *index,
                       ParseFileResult *outResult, u32 fileId, u32 dirId,
                       string source, bytes length);

#endif
