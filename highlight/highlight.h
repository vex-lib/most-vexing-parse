#ifndef PARSE_HIGHLIGHT_HIGHLIGHT_H
#define PARSE_HIGHLIGHT_HIGHLIGHT_H

#include "vex.h"

;;CLASSNAME("ParseHighlightKind")

/**
 * Pillar 4: semantic syntax-highlighting token classes emitted by every adapter.
 */
typedef enum ParseHighlightKind {
    HL_KIND_NONE           = 0,
    HL_KIND_KEYWORD        = 1,
    HL_KIND_TYPE           = 2,
    HL_KIND_FUNCTION       = 3,
    HL_KIND_METHOD         = 4,
    HL_KIND_MACRO          = 5,
    HL_KIND_VARIABLE       = 6,
    HL_KIND_VARIABLE_REREF = 7,
    HL_KIND_STATIC_VAR     = 8,
    HL_KIND_GLOBAL_VAR     = 9,
    HL_KIND_FIELD          = 10,
    HL_KIND_PARAMETER      = 11,
    HL_KIND_STRING         = 12,
    HL_KIND_NUMBER         = 13,
    HL_KIND_OPERATOR       = 14,
    HL_KIND_PUNCTUATION    = 15,
    HL_KIND_COMMENT        = 16,
    HL_KIND_DOC_COMMENT    = 17,
    HL_KIND_DIRECTIVE      = 18,
    HL_KIND_ANNOTATION     = 19,
    HL_KIND_HEADING        = 20,
    HL_KIND_LINK           = 21,
    HL_KIND_CODE_BLOCK     = 22,
    HL_KIND_TAG            = 23,
    HL_KIND_ATTRIBUTE      = 24,
    HL_KIND_KEY            = 25,
    HL_KIND_BOLD           = 26,
    HL_KIND_ITALIC         = 27,
    HL_KIND_REGISTER       = 28
} ParseHighlightKind;

;;CLASSNAME("ParseHighlightSpan")

/**
 * One syntax-highlighted byte range inside a parsed file.
 *
 * u32 byteStart           - 0-based inclusive start byte offset
 * u32 byteEnd             - 0-based exclusive end byte offset
 * u32 line                - 1-based line number
 * u32 column              - 1-based column number
 * ParseHighlightKind kind - semantic highlight role
 */
typedef struct ParseHighlightSpan {
    u32 byteStart;
    u32 byteEnd;
    u32 line;
    u32 column;
    ParseHighlightKind kind;
} ParseHighlightSpan;

;;CLASSNAME("HighlightStream")

/**
 * Growable arena-backed list of syntax highlight spans for one file.
 *
 * ParseHighlightSpan *spans - owns highlight span array, 1:N
 * u32 count                 - active highlight span count
 * u32 cap                   - allocated highlight span capacity
 */
typedef struct HighlightStream {
    ParseHighlightSpan *spans;
    u32 count;
    u32 cap;
} HighlightStream;

HighlightStream *HighlightStream_0();
#define HighlightStream(...) CONSTRUCTOR_DISPATCH(HighlightStream, __VA_ARGS__)
fn HighlightStream_destroy(HighlightStream *stream);
fn HighlightStream_clear(HighlightStream *stream);

bool HighlightStream_add(HighlightStream *stream, u32 byteStart, u32 byteEnd,
                         u32 line, u32 column, ParseHighlightKind kind);
u32 HighlightStream_count(const HighlightStream *stream);
const ParseHighlightSpan *HighlightStream_at(const HighlightStream *stream, u32 index);
u32 HighlightStream_countOfKind(const HighlightStream *stream, ParseHighlightKind kind);
string ParseHighlightKind_name(ParseHighlightKind kind);

#endif
