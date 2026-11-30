#ifndef PARSE_LEXER_DATA_H
#define PARSE_LEXER_DATA_H

#include "vex.h"
#include "adapters/parse_adapter.h"

;;CLASSNAME("DataLexer")

bool DataLexer_parseJson(ParseProjectIndex *index, ParseFileResult *outResult,
                         u32 fileId, u32 dirId, string source, bytes length);

bool DataLexer_parseCss(ParseProjectIndex *index, ParseFileResult *outResult,
                        u32 fileId, u32 dirId, string source, bytes length);

bool DataLexer_parseSql(ParseProjectIndex *index, ParseFileResult *outResult,
                        u32 fileId, u32 dirId, string source, bytes length);

bool DataLexer_parseEnv(ParseProjectIndex *index, ParseFileResult *outResult,
                        u32 fileId, u32 dirId, string source, bytes length);

bool DataLexer_parseCsv(ParseProjectIndex *index, ParseFileResult *outResult,
                        u32 fileId, u32 dirId, string source, bytes length);

bool DataLexer_parseAssembly(ParseProjectIndex *index, ParseFileResult *outResult,
                             u32 fileId, u32 dirId, string source, bytes length);

#endif
