#include "vex.h"
#include "highlight/highlight.h"
#include "nio/parse_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: HighlightStream
 * ============================================================================
 * Pillar 4 of most-vexing-parse: dedicated syntax and documentation-comment
 * highlight span stream backed by Parse_arena(). Strictly separated from
 * project metadata (metadata/), variable sequencing (sequence/), and grammar
 * diagnostics (grammar/) so editors can repaint visible viewports directly.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: HighlightStream (highlight/highlight.c)
 * ============================================================================
 * Growable arena-backed span buffer for syntax highlighting.
 *
 * --FIELDS-------------------------------
 * private  ParseHighlightSpan *spans  owns span array, 1:N
 * private  u32 count                  active span count
 * private  u32 cap                    allocated span capacity
 *
 * --CONSTRUCTORS-------------------------
 * public   HighlightStream_0()        allocates empty highlight stream
 *
 * --FUNCTIONS----------------------------
 * public   HighlightStream_destroy    frees span array and stream
 * public   HighlightStream_clear      resets span count to zero
 * public   HighlightStream_add        appends a syntax highlight span
 * public   HighlightStream_countOfKind counts spans matching kind
 * public   ParseHighlightKind_name    enum to display string
 *
 * --GETTERS------------------------------
 * public   HighlightStream_count      returns active span count
 * public   HighlightStream_at         returns span at index
 * ============================================================================
 */

;;GETTER
static ParseHighlightSpan *HighlightStream_spansField(const HighlightStream *s)
{
    if (!s)
        return nullptr;

    return (*s).spans;
}

;;GETTER
u32 HighlightStream_count(const HighlightStream *s)
{
    if (!s)
        return 0u;

    return (*s).count;
}

;;GETTER
static u32 HighlightStream_capField(const HighlightStream *s)
{
    if (!s)
        return 0u;

    return (*s).cap;
}

;;SETTER
static fn HighlightStream_setSpans(HighlightStream *s, ParseHighlightSpan *spans, u32 count, u32 cap)
{
    if (!s)
        return;

    (*s).spans = spans;
    (*s).count = count;
    (*s).cap = cap;
}

;;CONSTRUCTOR
HighlightStream *HighlightStream_0()
{
    HighlightStream *s = (HighlightStream*) MemoryArena_alloc(
        Parse_arena(), 0, sizeof(HighlightStream));
    if (!s)
        return nullptr;

    memset(s, 0, sizeof(HighlightStream));
    return s;
}

;;DECONSTRUCT
fn HighlightStream_destroy(HighlightStream *stream)
{
    if (!stream)
        return;

    ParseHighlightSpan *spans = HighlightStream_spansField(stream);
    if (spans)
        (discard) MemoryArena_free(Parse_arena(), spans);

    (discard) MemoryArena_free(Parse_arena(), stream);
}

/**
 * Resets span count to zero without releasing allocated capacity.
 * @param stream target HighlightStream
 */
fn HighlightStream_clear(HighlightStream *stream)
{
    if (!stream)
        return;

    HighlightStream_setSpans(
        stream, HighlightStream_spansField(stream), 0u, HighlightStream_capField(stream));
}

/**
 * Appends one syntax highlight span to stream.
 * @param stream    target HighlightStream
 * @param byteStart 0-based inclusive start byte offset
 * @param byteEnd   0-based exclusive end byte offset
 * @param line      1-based line number
 * @param column    1-based column number
 * @param kind      semantic highlight role
 * @return true on success, false on invalid span or allocation failure
 */
bool HighlightStream_add(HighlightStream *stream, u32 byteStart, u32 byteEnd,
                         u32 line, u32 column, ParseHighlightKind kind)
{
    if (!stream || byteEnd <= byteStart || kind == HL_KIND_NONE)
        return false;

    u32 count = HighlightStream_count(stream);
    u32 cap = HighlightStream_capField(stream);
    ParseHighlightSpan *spans = HighlightStream_spansField(stream);
    if (count >= cap) {
        u32 nextCap = cap == 0u ? 128u : cap * 2u;
        ParseHighlightSpan *grown = (ParseHighlightSpan*) MemoryArena_realloc(
            Parse_arena(), spans, (bytes) nextCap * sizeof(ParseHighlightSpan));
        if (!grown)
            return false;

        spans = grown;
        cap = nextCap;
    }

    spans[count].byteStart = byteStart;
    spans[count].byteEnd = byteEnd;
    spans[count].line = line;
    spans[count].column = column;
    spans[count].kind = kind;
    HighlightStream_setSpans(stream, spans, count + 1u, cap);
    return true;
}

;;GETTER
const ParseHighlightSpan *HighlightStream_at(const HighlightStream *stream, u32 index)
{
    if (!stream || index >= HighlightStream_count(stream))
        return nullptr;

    return &HighlightStream_spansField(stream)[index];
}

/**
 * Counts spans matching kind in stream.
 * @param stream target HighlightStream
 * @param kind   highlight category
 * @return count of matching spans
 */
u32 HighlightStream_countOfKind(const HighlightStream *stream, ParseHighlightKind kind)
{
    if (!stream)
        return 0u;

    u32 count = HighlightStream_count(stream);
    const ParseHighlightSpan *spans = HighlightStream_spansField(stream);
    u32 hits = 0u;
    for (u32 i = 0u; i < count; i++) {
        if (spans[i].kind == kind)
            hits = hits + 1u;
    }
    return hits;
}

/**
 * Returns the display string name of a ParseHighlightKind.
 * @param kind highlight kind enum
 * @return static string name
 */
string ParseHighlightKind_name(ParseHighlightKind kind)
{
    switch (kind) {
        case HL_KIND_KEYWORD:        return "keyword";
        case HL_KIND_TYPE:           return "type";
        case HL_KIND_FUNCTION:       return "function";
        case HL_KIND_METHOD:         return "method";
        case HL_KIND_MACRO:          return "macro";
        case HL_KIND_VARIABLE:       return "variable";
        case HL_KIND_VARIABLE_REREF: return "variable_reref";
        case HL_KIND_STATIC_VAR:     return "static_var";
        case HL_KIND_GLOBAL_VAR:     return "global_var";
        case HL_KIND_FIELD:          return "field";
        case HL_KIND_PARAMETER:      return "parameter";
        case HL_KIND_STRING:         return "string";
        case HL_KIND_NUMBER:         return "number";
        case HL_KIND_OPERATOR:       return "operator";
        case HL_KIND_PUNCTUATION:    return "punctuation";
        case HL_KIND_COMMENT:        return "comment";
        case HL_KIND_DOC_COMMENT:    return "doc_comment";
        case HL_KIND_DIRECTIVE:      return "directive";
        case HL_KIND_ANNOTATION:     return "annotation";
        case HL_KIND_HEADING:        return "heading";
        case HL_KIND_LINK:           return "link";
        case HL_KIND_CODE_BLOCK:     return "code_block";
        case HL_KIND_TAG:            return "tag";
        case HL_KIND_ATTRIBUTE:      return "attribute";
        case HL_KIND_KEY:            return "key";
        case HL_KIND_BOLD:           return "bold";
        case HL_KIND_ITALIC:         return "italic";
        case HL_KIND_REGISTER:       return "register";
        default:                     return "none";
    }
}
