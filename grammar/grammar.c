#include "vex.h"
#include "grammar/grammar.h"
#include "nio/parse_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: GrammarReport
 * ============================================================================
 * Pillar 3 of most-vexing-parse: per-file 4-tier diagnostic store backed by
 * Parse_arena(). Separates findings into four distinct concerns:
 *   1. GRAMMAR_TIER_HARD_COMPILE  -- hard compile errors (syntax blockers)
 *   2. GRAMMAR_TIER_HARD_BEHAVIOR -- hard behavior warnings (infinite loops, etc.)
 *   3. GRAMMAR_TIER_SUGGESTIVE    -- code-prose suggestions (x = x + 1, col/row)
 *   4. GRAMMAR_TIER_PROSE_GRAMMAR -- metadata/naming/spelling grammar checks
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: GrammarReport (grammar/grammar.c)
 * ============================================================================
 * Growable arena-backed list of 4-tier GrammarDiagnostic records.
 *
 * --FIELDS-------------------------------
 * private  GrammarDiagnostic *diags         owns diagnostic array, 1:N
 * private  u32 diagCount                    active diagnostic count
 * private  u32 diagCap                      allocated diagnostic capacity
 *
 * --CONSTRUCTORS-------------------------
 * public   GrammarReport_0()                allocates empty grammar report
 *
 * --FUNCTIONS----------------------------
 * public   GrammarReport_destroy            frees diagnostics array and report
 * public   GrammarReport_clear              resets diagnostic count to zero
 * public   GrammarReport_emit               appends a tiered diagnostic
 * public   GrammarReport_checkCommentSpelling scans text for common typos
 * public   GrammarReport_countOfKind        counts diagnostics matching kind
 * public   GrammarReport_countOfTier        counts diagnostics matching tier
 * public   GrammarDiagKind_name             kind enum to display string
 * public   GrammarTier_name                 tier enum to display string
 * private  GrammarReport_copyText           bounded string copy helper
 * private  GrammarReport_wordEqualsLower    ASCII case-insensitive compare
 *
 * --GETTERS------------------------------
 * public   GrammarReport_count              returns active diagnostic count
 * public   GrammarReport_at                 returns diagnostic at index
 * ============================================================================
 */

;;GETTER
static GrammarDiagnostic *GrammarReport_diagsField(const GrammarReport *r)
{
    if (!r)
        return nullptr;

    return (*r).diags;
}

;;GETTER
u32 GrammarReport_count(const GrammarReport *r)
{
    if (!r)
        return 0u;

    return (*r).diagCount;
}

;;GETTER
static u32 GrammarReport_capField(const GrammarReport *r)
{
    if (!r)
        return 0u;

    return (*r).diagCap;
}

;;SETTER
static fn GrammarReport_setDiags(GrammarReport *r, GrammarDiagnostic *diags, u32 count, u32 cap)
{
    if (!r)
        return;

    (*r).diags = diags;
    (*r).diagCount = count;
    (*r).diagCap = cap;
}

static fn GrammarReport_copyText(utf8 *dst, bytes cap, string src)
{
    if (!dst || cap == 0u)
        return;

    memset(dst, 0, cap);
    if (!src)
        return;

    bytes len = strlen(src);
    if (len >= cap)
        len = cap - 1u;

    if (len > 0u)
        memcpy(dst, src, len);

    dst[len] = 0u;
}

static bool GrammarReport_wordEqualsLower(string slice, bytes len, string lowerTarget)
{
    if (!slice || !lowerTarget || strlen(lowerTarget) != len)
        return false;

    for (bytes i = 0u; i < len; i++) {
        u8 c = (u8) slice[i];
        if (c >= (u8) 'A' && c <= (u8) 'Z')
            c = (u8) (c + 32u);

        if (c != (u8) lowerTarget[i])
            return false;
    }
    return true;
}

;;CONSTRUCTOR
GrammarReport *GrammarReport_0()
{
    GrammarReport *r = (GrammarReport*) MemoryArena_alloc(
        Parse_arena(), 0, sizeof(GrammarReport));
    if (!r)
        return nullptr;

    memset(r, 0, sizeof(GrammarReport));
    return r;
}

;;DECONSTRUCT
fn GrammarReport_destroy(GrammarReport *report)
{
    if (!report)
        return;

    GrammarDiagnostic *diags = GrammarReport_diagsField(report);
    if (diags)
        (discard) MemoryArena_free(Parse_arena(), diags);

    (discard) MemoryArena_free(Parse_arena(), report);
}

/**
 * Resets the grammar diagnostic count to zero without freeing capacity.
 * @param report target GrammarReport
 */
fn GrammarReport_clear(GrammarReport *report)
{
    if (!report)
        return;

    GrammarReport_setDiags(report, GrammarReport_diagsField(report), 0u, GrammarReport_capField(report));
}

/**
 * Appends a tiered diagnostic with an optional quick-fix suggestion.
 * @param report     target GrammarReport
 * @param kind       diagnostic category
 * @param tier       1=hard compile, 2=hard behavior, 3=suggestive, 4=prose/metadata
 * @param lang       originating language id
 * @param loc        exact source location
 * @param message    human-readable diagnostic text
 * @param suggestion optional quick-fix hint (may be nullptr)
 * @return true on success, false on allocation failure
 */
bool GrammarReport_emit(GrammarReport *report, GrammarDiagKind kind, GrammarTier tier,
                        ParseLangId lang, ParseLocation loc, string message, string suggestion)
{
    if (!report || kind == GRAMMAR_DIAG_NONE)
        return false;

    u32 count = GrammarReport_count(report);
    u32 cap = GrammarReport_capField(report);
    GrammarDiagnostic *diags = GrammarReport_diagsField(report);
    if (count >= cap) {
        u32 nextCap = cap == 0u ? 32u : cap * 2u;
        GrammarDiagnostic *grown = (GrammarDiagnostic*) MemoryArena_realloc(
            Parse_arena(), diags, (bytes) nextCap * sizeof(GrammarDiagnostic));
        if (!grown)
            return false;

        diags = grown;
        cap = nextCap;
    }

    memset(&diags[count], 0, sizeof(GrammarDiagnostic));
    diags[count].kind = kind;
    diags[count].tier = tier;
    if (kind == GRAMMAR_DIAG_UNBALANCED_BRACES ||
        kind == GRAMMAR_DIAG_UNBALANCED_PARENS ||
        kind == GRAMMAR_DIAG_UNBALANCED_BRACKETS ||
        kind == GRAMMAR_DIAG_UNTERMINATED_STRING ||
        kind == GRAMMAR_DIAG_UNTERMINATED_COMMENT ||
        kind == GRAMMAR_DIAG_MIXED_INDENTATION ||
        kind == GRAMMAR_DIAG_YAML_TAB_INDENT ||
        kind == GRAMMAR_DIAG_MARKUP_UNCLOSED_TAG ||
        kind == GRAMMAR_DIAG_MARKUP_MISMATCHED_TAG ||
        kind == GRAMMAR_DIAG_MARKUP_STRAY_CLOSE ||
        kind == GRAMMAR_DIAG_MARKUP_UNCLOSED_ANGLE ||
        kind == GRAMMAR_DIAG_MD_UNCLOSED_FENCE ||
        kind == GRAMMAR_DIAG_DIFF_MALFORMED_HUNK ||
        kind == GRAMMAR_DIAG_SPELLING) {
        diags[count].confidence = PARSE_CONF_LEXICAL;
    } else {
        diags[count].confidence = PARSE_CONF_STRUCTURAL;
    }
    diags[count].lang = lang;
    diags[count].loc = loc;
    GrammarReport_copyText(diags[count].message, GRAMMAR_MSG_CAP, message ? message : GrammarDiagKind_name(kind));
    GrammarReport_copyText(diags[count].suggestion, GRAMMAR_FIX_CAP, suggestion ? suggestion : "");
    GrammarReport_setDiags(report, diags, count + 1u, cap);
    return true;
}

/**
 * Scans comment or doc-comment text for common English/code misspellings and
 * emits Tier 4 (GRAMMAR_TIER_PROSE_GRAMMAR) metadata-only spelling hints.
 * @param report target GrammarReport
 * @param lang   originating language id
 * @param loc    comment start location
 * @param text   comment text slice
 * @param length byte length of text
 */
fn GrammarReport_checkCommentSpelling(GrammarReport *report, ParseLangId lang,
                                      ParseLocation loc, string text, bytes length)
{
    if (!report || !text || length == 0u)
        return;

    static const string typos[] = {
        "teh", "recieve", "seperate", "occured", "definitly",
        "lenght", "widht", "heigth", "retunr", "fucntion",
        "paramter", "arguement", "adress", "calback"
    };
    static const string fixes[] = {
        "did you mean 'the'?", "did you mean 'receive'?", "did you mean 'separate'?",
        "did you mean 'occurred'?", "did you mean 'definitely'?", "did you mean 'length'?",
        "did you mean 'width'?", "did you mean 'height'?", "did you mean 'return'?",
        "did you mean 'function'?", "did you mean 'parameter'?", "did you mean 'argument'?",
        "did you mean 'address'?", "did you mean 'callback'?"
    };

    bytes i = 0u;
    while (i < length) {
        u8 c = (u8) text[i];
        bool isAlpha = (c >= (u8) 'a' && c <= (u8) 'z') || (c >= (u8) 'A' && c <= (u8) 'Z');
        if (!isAlpha) {
            i = i + 1u;
            continue;
        }
        bytes wStart = i;
        while (i < length) {
            u8 ch = (u8) text[i];
            if (!((ch >= (u8) 'a' && ch <= (u8) 'z') || (ch >= (u8) 'A' && ch <= (u8) 'Z')))
                break;

            i = i + 1u;
        }
        bytes wLen = i - wStart;
        for (u32 t = 0u; t < 14u; t++) {
            if (GrammarReport_wordEqualsLower(text + wStart, wLen, typos[t])) {
                (discard) GrammarReport_emit(
                    report, GRAMMAR_DIAG_SPELLING, GRAMMAR_TIER_PROSE_GRAMMAR, lang, loc,
                    "possible spelling typo in comment/documentation", fixes[t]);
                break;
            }
        }
    }
}

;;GETTER
const GrammarDiagnostic *GrammarReport_at(const GrammarReport *report, u32 index)
{
    if (!report || index >= GrammarReport_count(report))
        return nullptr;

    return &GrammarReport_diagsField(report)[index];
}

/**
 * Counts diagnostics in report matching kind.
 * @param report target GrammarReport
 * @param kind   diagnostic category
 * @return matching diagnostic count
 */
u32 GrammarReport_countOfKind(const GrammarReport *report, GrammarDiagKind kind)
{
    if (!report)
        return 0u;

    u32 count = GrammarReport_count(report);
    const GrammarDiagnostic *diags = GrammarReport_diagsField(report);
    u32 hits = 0u;
    for (u32 i = 0u; i < count; i++) {
        if (diags[i].kind == kind)
            hits = hits + 1u;
    }
    return hits;
}

/**
 * Counts diagnostics in report matching tier (1..4).
 * @param report target GrammarReport
 * @param tier   diagnostic tier
 * @return matching diagnostic count
 */
u32 GrammarReport_countOfTier(const GrammarReport *report, GrammarTier tier)
{
    if (!report)
        return 0u;

    u32 count = GrammarReport_count(report);
    const GrammarDiagnostic *diags = GrammarReport_diagsField(report);
    u32 hits = 0u;
    for (u32 i = 0u; i < count; i++) {
        if (diags[i].tier == tier)
            hits = hits + 1u;
    }
    return hits;
}

/**
 * Returns the display string name of a GrammarDiagKind.
 * @param kind diagnostic enum
 * @return static string name
 */
string GrammarDiagKind_name(GrammarDiagKind kind)
{
    switch (kind) {
        case GRAMMAR_DIAG_JAVA_C_STYLE_ARRAY:     return "java_c_style_array";
        case GRAMMAR_DIAG_JAVA_ARRAY_SIZE_DECL:   return "java_array_size_decl";
        case GRAMMAR_DIAG_VARARGS_VS_ARRAY:       return "varargs_vs_array";
        case GRAMMAR_DIAG_CONST_TYPE_STYLE:       return "const_type_style";
        case GRAMMAR_DIAG_UNBALANCED_BRACES:      return "unbalanced_braces";
        case GRAMMAR_DIAG_UNBALANCED_PARENS:      return "unbalanced_parens";
        case GRAMMAR_DIAG_UNBALANCED_BRACKETS:    return "unbalanced_brackets";
        case GRAMMAR_DIAG_UNTERMINATED_STRING:    return "unterminated_string";
        case GRAMMAR_DIAG_UNTERMINATED_COMMENT:   return "unterminated_comment";
        case GRAMMAR_DIAG_MISSING_SEMICOLON:      return "missing_semicolon";
        case GRAMMAR_DIAG_PREPROC_MALFORMED:      return "preproc_malformed";
        case GRAMMAR_DIAG_OBJC_UNCLOSED_BLOCK:    return "objc_unclosed_block";
        case GRAMMAR_DIAG_OBJC_STRAY_END:         return "objc_stray_end";
        case GRAMMAR_DIAG_PYTHON_MISSING_COLON:   return "python_missing_colon";
        case GRAMMAR_DIAG_MIXED_INDENTATION:      return "mixed_indentation";
        case GRAMMAR_DIAG_VB_UNCLOSED_BLOCK:      return "vb_unclosed_block";
        case GRAMMAR_DIAG_YAML_TAB_INDENT:        return "yaml_tab_indent";
        case GRAMMAR_DIAG_YAML_MISSING_COLON:     return "yaml_missing_colon";
        case GRAMMAR_DIAG_MARKUP_UNCLOSED_TAG:    return "markup_unclosed_tag";
        case GRAMMAR_DIAG_MARKUP_MISMATCHED_TAG:  return "markup_mismatched_tag";
        case GRAMMAR_DIAG_MARKUP_STRAY_CLOSE:     return "markup_stray_close";
        case GRAMMAR_DIAG_MARKUP_UNCLOSED_ANGLE:  return "markup_unclosed_angle";
        case GRAMMAR_DIAG_MD_UNCLOSED_FENCE:      return "md_unclosed_fence";
        case GRAMMAR_DIAG_MD_BROKEN_LINK:         return "md_broken_link";
        case GRAMMAR_DIAG_DIFF_MALFORMED_HUNK:    return "diff_malformed_hunk";
        case GRAMMAR_DIAG_INFINITE_LOOP_NO_BREAK: return "infinite_loop_no_break";
        case GRAMMAR_DIAG_ASSIGN_IN_CONDITION:    return "assign_in_condition";
        case GRAMMAR_DIAG_SELF_ASSIGNMENT:        return "self_assignment";
        case GRAMMAR_DIAG_VERBOSE_INCREMENT:      return "verbose_increment";
        case GRAMMAR_DIAG_COL_ROW_SWAP:           return "col_row_swap";
        case GRAMMAR_DIAG_NAMING_STYLE:           return "naming_style";
        case GRAMMAR_DIAG_SPELLING:               return "spelling";
        default:                                  return "none";
    }
}

/**
 * Returns the display string name of a GrammarTier.
 * @param tier diagnostic tier enum
 * @return static string name
 */
string GrammarTier_name(GrammarTier tier)
{
    switch (tier) {
        case GRAMMAR_TIER_HARD_COMPILE:  return "hard_compile";
        case GRAMMAR_TIER_HARD_BEHAVIOR: return "hard_behavior";
        case GRAMMAR_TIER_SUGGESTIVE:    return "suggestive";
        case GRAMMAR_TIER_PROSE_GRAMMAR: return "prose_grammar";
        default:                         return "unknown";
    }
}
