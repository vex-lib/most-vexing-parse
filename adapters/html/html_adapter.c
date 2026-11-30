#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/markup/markup_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: HtmlAdapter
 * ============================================================================
 * Hot-swappable HTML markup adapter for most-vexing-parse backed by
 * lexer/markup/. Extracts tags, attributes, href/src links, <!DOCTYPE>, and
 * HTML comments.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: HtmlAdapter (adapters/html/html_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_html  returns the HTML ParseAdapter vtable
 * private  htmlAdapterParse   runs MarkupLexer with the HTML dialect spec
 * ============================================================================
 */

static bool htmlAdapterParse(ParseProjectIndex *index, ParseFileResult *outResult,
                             u32 fileId, u32 dirId, string source, bytes length)
{
    MarkupLangSpec spec;
    memset(&spec, 0, sizeof(MarkupLangSpec));
    spec.lang = PARSE_LANG_HTML;
    spec.allowProcessing = false;
    return MarkupLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

/**
 * Returns the HTML ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_html()
{
    ParseAdapter a;
    a.languageId = "html";
    a.lang = PARSE_LANG_HTML;
    a.parse = htmlAdapterParse;
    return a;
}
