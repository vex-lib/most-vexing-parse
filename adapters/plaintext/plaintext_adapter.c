#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/document/document_lexer.h"

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: PlaintextAdapter
 * ============================================================================
 * Plaintext adapter emitting clean HL_KIND_NONE spans (default white, still
 * theme-modifiable via ParseTheme) for .txt, .log, LICENSE, and .gitignore.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: PlaintextAdapter (adapters/plaintext/plaintext_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_plaintext  returns the Plaintext ParseAdapter vtable
 * ============================================================================
 */

ParseAdapter ParseAdapter_plaintext()
{
    ParseAdapter a;
    a.languageId = "plaintext";
    a.lang = PARSE_LANG_PLAINTEXT;
    a.parse = DocumentLexer_parsePlaintext;
    return a;
}
