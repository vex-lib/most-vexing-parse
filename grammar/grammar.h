#ifndef PARSE_GRAMMAR_GRAMMAR_H
#define PARSE_GRAMMAR_GRAMMAR_H

#include "vex.h"
#include "metadata/metadata.h"

#define GRAMMAR_MSG_CAP 160u
#define GRAMMAR_FIX_CAP 96u

;;CLASSNAME("GrammarTier")

/**
 * Four diagnostic tiers separating hard compile blockers, runtime behavior
 * hazards, code-prose suggestions, and metadata/naming/spelling grammar:
 *   1. GRAMMAR_TIER_HARD_COMPILE  -- cannot compile until fixed
 *   2. GRAMMAR_TIER_HARD_BEHAVIOR -- compiles, but likely misbehaves (e.g. infinite loop)
 *   3. GRAMMAR_TIER_SUGGESTIVE    -- code-prose idiom suggestions (x = x + 1 vs x++, col/row)
 *   4. GRAMMAR_TIER_PROSE_GRAMMAR -- metadata-only naming/spelling/doc grammar
 */
typedef enum GrammarTier {
    GRAMMAR_TIER_HARD_COMPILE  = 1,
    GRAMMAR_TIER_HARD_BEHAVIOR = 2,
    GRAMMAR_TIER_SUGGESTIVE    = 3,
    GRAMMAR_TIER_PROSE_GRAMMAR = 4
} GrammarTier;

;;CLASSNAME("GrammarDiagKind")

/**
 * Language-specific grammar, behavior, prose, and metadata diagnostic kinds
 * (Pillar 3), covering bracket, tab, markup, and document language families.
 */
typedef enum GrammarDiagKind {
    GRAMMAR_DIAG_NONE                  = 0,
    GRAMMAR_DIAG_JAVA_C_STYLE_ARRAY    = 1,
    GRAMMAR_DIAG_JAVA_ARRAY_SIZE_DECL  = 2,
    GRAMMAR_DIAG_VARARGS_VS_ARRAY      = 3,
    GRAMMAR_DIAG_CONST_TYPE_STYLE      = 4,
    GRAMMAR_DIAG_UNBALANCED_BRACES     = 5,
    GRAMMAR_DIAG_UNBALANCED_PARENS     = 6,
    GRAMMAR_DIAG_UNBALANCED_BRACKETS   = 7,
    GRAMMAR_DIAG_UNTERMINATED_STRING   = 8,
    GRAMMAR_DIAG_UNTERMINATED_COMMENT  = 9,
    GRAMMAR_DIAG_MISSING_SEMICOLON     = 10,
    GRAMMAR_DIAG_PREPROC_MALFORMED     = 11,
    GRAMMAR_DIAG_OBJC_UNCLOSED_BLOCK   = 12,
    GRAMMAR_DIAG_OBJC_STRAY_END        = 13,
    GRAMMAR_DIAG_PYTHON_MISSING_COLON  = 14,
    GRAMMAR_DIAG_MIXED_INDENTATION     = 15,
    GRAMMAR_DIAG_VB_UNCLOSED_BLOCK     = 16,
    GRAMMAR_DIAG_YAML_TAB_INDENT       = 17,
    GRAMMAR_DIAG_YAML_MISSING_COLON    = 18,
    GRAMMAR_DIAG_MARKUP_UNCLOSED_TAG   = 19,
    GRAMMAR_DIAG_MARKUP_MISMATCHED_TAG = 20,
    GRAMMAR_DIAG_MARKUP_STRAY_CLOSE    = 21,
    GRAMMAR_DIAG_MARKUP_UNCLOSED_ANGLE = 22,
    GRAMMAR_DIAG_MD_UNCLOSED_FENCE     = 23,
    GRAMMAR_DIAG_MD_BROKEN_LINK        = 24,
    GRAMMAR_DIAG_DIFF_MALFORMED_HUNK   = 25,
    GRAMMAR_DIAG_INFINITE_LOOP_NO_BREAK = 26,
    GRAMMAR_DIAG_ASSIGN_IN_CONDITION   = 27,
    GRAMMAR_DIAG_SELF_ASSIGNMENT       = 28,
    GRAMMAR_DIAG_VERBOSE_INCREMENT     = 29,
    GRAMMAR_DIAG_COL_ROW_SWAP          = 30,
    GRAMMAR_DIAG_NAMING_STYLE          = 31,
    GRAMMAR_DIAG_SPELLING              = 32
} GrammarDiagKind;

;;CLASSNAME("GrammarDiagnostic")

/**
 * One diagnostic record with its 4-tier classification and quick-fix hint.
 *
 * GrammarDiagKind kind - diagnostic category
 * GrammarTier tier     - 1=hard compile, 2=hard behavior, 3=suggestive, 4=prose/metadata
 * ParseLangId lang     - originating language
 * ParseLocation loc    - exact source location
 * utf8 message[]       - human-readable explanation
 * utf8 suggestion[]    - optional suggested replacement or quick-fix hint
 */
typedef struct GrammarDiagnostic {
    GrammarDiagKind kind;
    GrammarTier tier;
    ParseConfidence confidence;
    ParseLangId lang;
    ParseLocation loc;
    utf8 message[GRAMMAR_MSG_CAP];
    utf8 suggestion[GRAMMAR_FIX_CAP];
} GrammarDiagnostic;

;;CLASSNAME("GrammarReport")

/**
 * Pillar 3: per-file 4-tier diagnostic collection.
 *
 * GrammarDiagnostic *diags - owns emitted diagnostics, 1:N
 * u32 diagCount            - active diagnostic count
 * u32 diagCap              - allocated diagnostic capacity
 */
typedef struct GrammarReport {
    GrammarDiagnostic *diags;
    u32 diagCount;
    u32 diagCap;
} GrammarReport;

GrammarReport *GrammarReport_0();
#define GrammarReport(...) CONSTRUCTOR_DISPATCH(GrammarReport, __VA_ARGS__)
fn GrammarReport_destroy(GrammarReport *report);
fn GrammarReport_clear(GrammarReport *report);

bool GrammarReport_emit(GrammarReport *report, GrammarDiagKind kind, GrammarTier tier,
                        ParseLangId lang, ParseLocation loc, string message, string suggestion);
fn GrammarReport_checkCommentSpelling(GrammarReport *report, ParseLangId lang,
                                      ParseLocation loc, string text, bytes length);
u32 GrammarReport_count(const GrammarReport *report);
const GrammarDiagnostic *GrammarReport_at(const GrammarReport *report, u32 index);
u32 GrammarReport_countOfKind(const GrammarReport *report, GrammarDiagKind kind);
u32 GrammarReport_countOfTier(const GrammarReport *report, GrammarTier tier);
string GrammarDiagKind_name(GrammarDiagKind kind);
string GrammarTier_name(GrammarTier tier);

#endif
