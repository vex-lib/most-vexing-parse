#ifndef PARSE_LEXER_DOCUMENT_H
#define PARSE_LEXER_DOCUMENT_H

#include "vex.h"
#include "adapters/parse_adapter.h"

;;CLASSNAME("DocumentLexer")

bool DocumentLexer_parseMarkdown(ParseProjectIndex *index, ParseFileResult *outResult,
                                 u32 fileId, u32 dirId, string source, bytes length);

bool DocumentLexer_parseDiff(ParseProjectIndex *index, ParseFileResult *outResult,
                             u32 fileId, u32 dirId, string source, bytes length);

bool DocumentLexer_parsePlaintext(ParseProjectIndex *index, ParseFileResult *outResult,
                                  u32 fileId, u32 dirId, string source, bytes length);

#endif
