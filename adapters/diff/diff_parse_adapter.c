#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/document/document_lexer.h"

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: DiffParseAdapter
 * ============================================================================
 * Hot-swappable Unified Diff document adapter for most-vexing-parse backed by
 * lexer/document/. Classifies diff file headers, @@ hunks, additions, and
 * deletions into syntax highlight spans.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: DiffParseAdapter (adapters/diff/diff_parse_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_diff  returns the Unified Diff ParseAdapter vtable
 * ============================================================================
 */

/**
 * Returns the Unified Diff ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_diff()
{
    ParseAdapter a;
    a.languageId = "diff";
    a.lang = PARSE_LANG_DIFF;
    a.parse = DocumentLexer_parseDiff;
    return a;
}
