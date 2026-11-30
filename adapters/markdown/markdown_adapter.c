#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/document/document_lexer.h"

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: MarkdownAdapter
 * ============================================================================
 * Hot-swappable Markdown document adapter for most-vexing-parse backed by
 * lexer/document/. Extracts headings, links, inline code, HTML comments, and
 * fenced code blocks.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: MarkdownAdapter (adapters/markdown/markdown_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_markdown  returns the Markdown ParseAdapter vtable
 * ============================================================================
 */

/**
 * Returns the Markdown ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_markdown()
{
    ParseAdapter a;
    a.languageId = "markdown";
    a.lang = PARSE_LANG_MARKDOWN;
    a.parse = DocumentLexer_parseMarkdown;
    return a;
}
