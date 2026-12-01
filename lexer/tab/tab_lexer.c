#include "vex.h"
#include "lexer/tab/tab_lexer.h"
#include "re/primitive/vex-string.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TabLexer
 * ============================================================================
 * Shared indentation and keyword-block lexer family (lexer/tab/) powering
 * Python, Visual Basic, and YAML adapters across all four pillars:
 *   1. metadata/  -- imports, classes, modules, interfaces, methods, vars
 *   2. sequence/  -- variable lifecycles and re-referenced mutations
 *   3. grammar/   -- Python missing colon & mixed indent, VB unclosed blocks,
 *                    YAML tab indent & missing colon, unterminated strings/
 *                    docstrings, and unbalanced parens/brackets
 *   4. highlight/ -- comments, doc comments, decorators, keywords, variables
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: TabLexer (lexer/tab/tab_lexer.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   TabLexer_parse             parses Python/VB/YAML into all 4 pillars
 * private  TabLexer_isIdentStart            true for ASCII identifier lead char
 * private  TabLexer_isIdentCont             true for ASCII identifier body char
 * private  TabLexer_equals                  case-sensitive or case-insensitive compare
 * private  TabLexer_inList                  checks word against keyword/type table
 * private  TabLexer_isPyBlockHeader         true for Python colon-terminated keywords
 * private  TabLexer_copySlice               copies bounded slice into utf8 buffer
 * ============================================================================
 */

static bool TabLexer_isIdentStart(u8 c)
{
    return (c >= (u8) 'a' && c <= (u8) 'z') ||
           (c >= (u8) 'A' && c <= (u8) 'Z') ||
           c == (u8) '_';
}

static bool TabLexer_isIdentCont(u8 c)
{
    return TabLexer_isIdentStart(c) || (c >= (u8) '0' && c <= (u8) '9');
}

static bool TabLexer_equals(string a, string b, bool ignoreCase)
{
    if (!a || !b)
        return false;

    if (!ignoreCase)
        return string_equals(a, b);

    bytes i = 0u;
    while (a[i] != 0 && b[i] != 0) {
        u8 ca = (u8) a[i];
        u8 cb = (u8) b[i];
        if (ca >= (u8) 'A' && ca <= (u8) 'Z')
            ca = (u8) (ca + 32u);

        if (cb >= (u8) 'A' && cb <= (u8) 'Z')
            cb = (u8) (cb + 32u);

        if (ca != cb)
            return false;

        i = i + 1u;
    }
    return a[i] == 0 && b[i] == 0;
}

static bool TabLexer_inList(string word, const string *list, u32 count, bool ignoreCase)
{
    for (u32 i = 0u; i < count; i++) {
        if (TabLexer_equals(word, list[i], ignoreCase))
            return true;
    }
    return false;
}

static bool TabLexer_isPyBlockHeader(string word)
{
    static const string headers[] = {
        "def", "class", "if", "elif", "else", "for", "while",
        "try", "except", "finally", "with"
    };
    return TabLexer_inList(word, headers, 11u, false);
}

static fn TabLexer_copySlice(utf8 *dst, bytes cap, string src, bytes len)
{
    if (!dst || cap == 0u)
        return;

    memset(dst, 0, cap);
    if (!src || len == 0u)
        return;

    if (len >= cap)
        len = cap - 1u;

    memcpy(dst, src, len);
    dst[len] = 0u;
}

/**
 * Parses a Python, Visual Basic, or YAML file into global metadata, usages,
 * variable sequencing, grammar diagnostics, and syntax highlights.
 * @param spec      dialect specification (Python, VB, or YAML)
 * @param index     global project index
 * @param outResult per-file parse result
 * @param fileId    1-based file id
 * @param dirId     1-based directory id
 * @param source    source text buffer
 * @param length    source length in bytes
 * @return true on success
 */
bool TabLexer_parse(const TabLangSpec *spec, ParseProjectIndex *index,
                    ParseFileResult *outResult, u32 fileId, u32 dirId,
                    string source, bytes length)
{
    if (!spec || !index || !outResult || !source)
        return false;

    TabLangSpec cfg = *spec;
    bool ic = cfg.caseInsensitive;
    ParseLangId lang = cfg.lang;
    VarSequence *seq = ParseFileResult_sequence(outResult);
    GrammarReport *gram = ParseFileResult_grammar(outResult);

    u32 activeClassId = 0u;
    u32 activeScopeId = 0u;
    u32 vbOpenBlocks = 0u;
    u32 parenDepth = 0u;
    u32 bracketDepth = 0u;
    ParseLocation lastVbOpenLoc;
    ParseLocation lastDocOpenLoc;
    ParseLocation lastParenLoc;
    ParseLocation lastBracketLoc;
    memset(&lastVbOpenLoc, 0, sizeof(ParseLocation));
    memset(&lastDocOpenLoc, 0, sizeof(ParseLocation));
    memset(&lastParenLoc, 0, sizeof(ParseLocation));
    memset(&lastBracketLoc, 0, sizeof(ParseLocation));

    bool pendingAbstract = false;
    bool inTripleDoc = false;
    u8 tripleDocQuote = (u8) '"';
    bool inYamlBlockScalar = false;
    u32 yamlBlockIndent = 0u;
    u32 lineNum = 1u;
    bytes i = 0u;

    while (i < length) {
        bytes lineStart = i;
        while (i < length && source[i] != '\n')
            i = i + 1u;

        bytes lineEnd = i;
        if (i < length && source[i] == '\n')
            i = i + 1u;

        bool indentSpaces = false;
        bool indentTabs = false;
        bytes p = lineStart;
        while (p < lineEnd && (source[p] == ' ' || source[p] == '\t')) {
            if (source[p] == ' ')
                indentSpaces = true;
            else
                indentTabs = true;

            p = p + 1u;
        }

        u32 indent = (u32) (p - lineStart);
        if (p < lineEnd) {
            ParseLocation iloc;
            iloc.fileId = fileId;
            iloc.line = lineNum;
            iloc.column = 1u;
            iloc.byteStart = (u32) lineStart;
            iloc.byteEnd = (u32) p;
            if (lang == PARSE_LANG_YAML && indentTabs) {
                (discard) GrammarReport_emit(
                    gram, GRAMMAR_DIAG_YAML_TAB_INDENT, GRAMMAR_TIER_HARD_COMPILE, lang, iloc,
                    "YAML forbids tab characters in indentation",
                    "replace leading tabs with spaces");
            } else if (lang == PARSE_LANG_PYTHON && indentSpaces && indentTabs) {
                (discard) GrammarReport_emit(
                    gram, GRAMMAR_DIAG_MIXED_INDENTATION, GRAMMAR_TIER_HARD_COMPILE, lang, iloc,
                    "mixed tabs and spaces in Python indentation",
                    "use consistent spaces for indentation");
            }
        }

        if (lang == PARSE_LANG_PYTHON && indent == 0u && p < lineEnd &&
            source[p] != '#' && source[p] != '@') {
            activeScopeId = 0u;
            activeClassId = 0u;
        }

        if (inTripleDoc) {
            bytes q = p;
            while (q + 2u < lineEnd) {
                if ((u8) source[q] == tripleDocQuote &&
                    (u8) source[q + 1u] == tripleDocQuote &&
                    (u8) source[q + 2u] == tripleDocQuote) {
                    inTripleDoc = false;
                    q = q + 3u;
                    break;
                }
                q = q + 1u;
            }
            (discard) ParseFileResult_addSpan(
                outResult, (u32) lineStart, (u32) lineEnd, lineNum, 1u, HL_KIND_DOC_COMMENT);
            lineNum = lineNum + 1u;
            continue;
        }

        if (p >= lineEnd) {
            lineNum = lineNum + 1u;
            continue;
        }

        if (cfg.usesHashComments && source[p] == '#') {
            ParseHighlightKind cKind = (p + 1u < lineEnd && source[p + 1u] == '#')
                ? HL_KIND_DOC_COMMENT : HL_KIND_COMMENT;
            (discard) ParseFileResult_addSpan(
                outResult, (u32) p, (u32) lineEnd, lineNum, indent + 1u, cKind);
            lineNum = lineNum + 1u;
            continue;
        }

        if (!cfg.usesHashComments && source[p] == '\'') {
            ParseHighlightKind cKind = HL_KIND_COMMENT;
            if (cfg.usesTripleTickDoc && p + 2u < lineEnd &&
                source[p + 1u] == '\'' && source[p + 2u] == '\'') {
                cKind = HL_KIND_DOC_COMMENT;
            }
            (discard) ParseFileResult_addSpan(
                outResult, (u32) p, (u32) lineEnd, lineNum, indent + 1u, cKind);
            lineNum = lineNum + 1u;
            continue;
        }

        if (cfg.usesTripleQuoteDoc && p + 2u < lineEnd &&
            source[p] == '"' && source[p + 1u] == '"' && source[p + 2u] == '"') {
            bool closed = false;
            bytes q = p + 3u;
            while (q + 2u < lineEnd) {
                if (source[q] == '"' && source[q + 1u] == '"' && source[q + 2u] == '"') {
                    closed = true;
                    break;
                }
                q = q + 1u;
            }
            if (!closed) {
                inTripleDoc = true;
                lastDocOpenLoc.fileId = fileId;
                lastDocOpenLoc.line = lineNum;
                lastDocOpenLoc.column = indent + 1u;
                lastDocOpenLoc.byteStart = (u32) p;
                lastDocOpenLoc.byteEnd = (u32) lineEnd;
            }

            (discard) ParseFileResult_addSpan(
                outResult, (u32) p, (u32) lineEnd, lineNum, indent + 1u, HL_KIND_DOC_COMMENT);
            lineNum = lineNum + 1u;
            continue;
        }

        if (lang == PARSE_LANG_YAML) {
            if (inYamlBlockScalar) {
                if (indent > yamlBlockIndent) {
                    (discard) ParseFileResult_addSpan(
                        outResult, (u32) p, (u32) lineEnd, lineNum, indent + 1u, HL_KIND_STRING);
                    lineNum = lineNum + 1u;
                    continue;
                }
                inYamlBlockScalar = false;
            }
            bool isListOrDoc = source[p] == '-' ||
                               (p + 2u < lineEnd && source[p] == '.' && source[p + 1u] == '.' && source[p + 2u] == '.');
            bytes colonPos = lineEnd;
            for (bytes s = p; s < lineEnd; s++) {
                if (source[s] == '#')
                    break;

                if (source[s] == ':') {
                    colonPos = s;
                    break;
                }
            }
            if (colonPos < lineEnd) {
                bytes v = colonPos + 1u;
                while (v < lineEnd && (source[v] == ' ' || source[v] == '\t'))
                    v = v + 1u;

                if (v < lineEnd && (source[v] == '|' || source[v] == '>')) {
                    inYamlBlockScalar = true;
                    yamlBlockIndent = indent;
                }
            } else if (!isListOrDoc) {
                ParseLocation yloc;
                yloc.fileId = fileId;
                yloc.line = lineNum;
                yloc.column = indent + 1u;
                yloc.byteStart = (u32) p;
                yloc.byteEnd = (u32) lineEnd;
                (discard) GrammarReport_emit(
                    gram, GRAMMAR_DIAG_YAML_MISSING_COLON, GRAMMAR_TIER_HARD_COMPILE, lang, yloc,
                    "YAML mapping entry missing ':' separator",
                    "add ': value' after key");
            }
        }

        if (lang == PARSE_LANG_PYTHON && parenDepth == 0u && bracketDepth == 0u && TabLexer_isIdentStart((u8) source[p])) {
            bytes kwEnd = p;
            while (kwEnd < lineEnd && TabLexer_isIdentCont((u8) source[kwEnd]))
                kwEnd = kwEnd + 1u;

            utf8 firstKw[PARSE_NAME_CAP];
            TabLexer_copySlice(firstKw, PARSE_NAME_CAP, source + p, kwEnd - p);
            if (TabLexer_isPyBlockHeader(firstKw)) {
                bytes trimEnd = lineEnd;
                bool inStr = false;
                u8 strQ = 0u;
                for (bytes s = p; s < lineEnd; s++) {
                    u8 ch = (u8) source[s];
                    if (inStr) {
                        if (ch == (u8) '\\' && s + 1u < lineEnd) {
                            s = s + 1u;
                            continue;
                        }
                        if (ch == strQ)
                            inStr = false;

                        continue;
                    }
                    if (ch == (u8) '"' || ch == (u8) '\'') {
                        inStr = true;
                        strQ = ch;
                        continue;
                    }
                    if (ch == (u8) '#') {
                        trimEnd = s;
                        break;
                    }
                }
                while (trimEnd > p &&
                       (source[trimEnd - 1u] == ' ' || source[trimEnd - 1u] == '\t' || source[trimEnd - 1u] == '\r')) {
                    trimEnd = trimEnd - 1u;
                }
                if (trimEnd > p) {
                    i32 lineParenBal = 0;
                    for (bytes ps = p; ps < trimEnd; ps++) {
                        if (source[ps] == '(' || source[ps] == '[' || source[ps] == '{')
                            lineParenBal = lineParenBal + 1;
                        else if (source[ps] == ')' || source[ps] == ']' || source[ps] == '}')
                            lineParenBal = lineParenBal - 1;
                    }
                    u8 lastCh = (u8) source[trimEnd - 1u];
                    if (lineParenBal == 0 && lastCh != (u8) ':' && lastCh != (u8) '\\' &&
                        lastCh != (u8) '(' && lastCh != (u8) '[' && lastCh != (u8) ',') {
                        ParseLocation ploc;
                        ploc.fileId = fileId;
                        ploc.line = lineNum;
                        ploc.column = (u32) (trimEnd - lineStart);
                        ploc.byteStart = (u32) p;
                        ploc.byteEnd = (u32) trimEnd;
                        (discard) GrammarReport_emit(
                            gram, GRAMMAR_DIAG_PYTHON_MISSING_COLON, GRAMMAR_TIER_HARD_COMPILE, lang, ploc,
                            "Python compound statement header missing trailing ':'",
                            "add ':' at end of header line");
                    }
                }
            }
        }

        if (source[p] == '@') {
            bytes aEnd = p + 1u;
            while (aEnd < lineEnd && (TabLexer_isIdentCont((u8) source[aEnd]) || source[aEnd] == '.'))
                aEnd = aEnd + 1u;

            utf8 ann[PARSE_NAME_CAP];
            TabLexer_copySlice(ann, PARSE_NAME_CAP, source + p + 1u, aEnd - (p + 1u));
            if (TabLexer_equals(ann, "abstractmethod", true))
                pendingAbstract = true;

            (discard) ParseFileResult_addSpan(
                outResult, (u32) p, (u32) aEnd, lineNum, indent + 1u, HL_KIND_ANNOTATION);
            lineNum = lineNum + 1u;
            continue;
        }

        u32 lineFlags = META_FLAG_PUBLIC;
        bool expectDeclName = false;
        ParseMetaKind pendingDeclKind = META_KIND_UNKNOWN;
        bool prevDot = false;
        utf8 prevOwner[PARSE_NAME_CAP];
        memset(prevOwner, 0, sizeof(prevOwner));

        while (p < lineEnd) {
            u8 c = (u8) source[p];
            if (c == (u8) ' ' || c == (u8) '\t' || c == (u8) '\r') {
                p = p + 1u;
                continue;
            }

            if (cfg.usesHashComments && c == (u8) '#') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) lineEnd, lineNum, (u32) (p - lineStart) + 1u, HL_KIND_COMMENT);
                break;
            }

            if (!cfg.usesHashComments && c == (u8) '\'') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) lineEnd, lineNum, (u32) (p - lineStart) + 1u, HL_KIND_COMMENT);
                break;
            }

            if (c == (u8) '(') {
                parenDepth = parenDepth + 1u;
                lastParenLoc.fileId = fileId;
                lastParenLoc.line = lineNum;
                lastParenLoc.column = (u32) (p - lineStart) + 1u;
                lastParenLoc.byteStart = (u32) p;
                lastParenLoc.byteEnd = (u32) (p + 1u);
                p = p + 1u;
                continue;
            }

            if (c == (u8) ')') {
                if (parenDepth > 0u) {
                    parenDepth = parenDepth - 1u;
                } else if (lang != PARSE_LANG_SHELL) {
                    ParseLocation ploc;
                    ploc.fileId = fileId;
                    ploc.line = lineNum;
                    ploc.column = (u32) (p - lineStart) + 1u;
                    ploc.byteStart = (u32) p;
                    ploc.byteEnd = (u32) (p + 1u);
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_UNBALANCED_PARENS, GRAMMAR_TIER_HARD_COMPILE, lang, ploc,
                        "unexpected ')' without matching '('", "remove extra ')'");
                }
                p = p + 1u;
                continue;
            }

            if (c == (u8) '[') {
                bracketDepth = bracketDepth + 1u;
                lastBracketLoc.fileId = fileId;
                lastBracketLoc.line = lineNum;
                lastBracketLoc.column = (u32) (p - lineStart) + 1u;
                lastBracketLoc.byteStart = (u32) p;
                lastBracketLoc.byteEnd = (u32) (p + 1u);
                p = p + 1u;
                continue;
            }

            if (c == (u8) ']') {
                if (bracketDepth > 0u) {
                    bracketDepth = bracketDepth - 1u;
                } else {
                    ParseLocation bloc;
                    bloc.fileId = fileId;
                    bloc.line = lineNum;
                    bloc.column = (u32) (p - lineStart) + 1u;
                    bloc.byteStart = (u32) p;
                    bloc.byteEnd = (u32) (p + 1u);
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_UNBALANCED_BRACKETS, GRAMMAR_TIER_HARD_COMPILE, lang, bloc,
                        "unexpected ']' without matching '['", "remove extra ']'");
                }
                p = p + 1u;
                continue;
            }

            if (c == (u8) '"' || (lang == PARSE_LANG_PYTHON && c == (u8) '\'')) {
                u8 q = c;
                if (cfg.usesTripleQuoteDoc && p + 2u < lineEnd &&
                    (u8) source[p + 1u] == q && (u8) source[p + 2u] == q) {
                    bytes sStart = p;
                    p = p + 3u;
                    bool closed = false;
                    while (p + 2u < lineEnd) {
                        if ((u8) source[p] == q && (u8) source[p + 1u] == q && (u8) source[p + 2u] == q) {
                            p = p + 3u;
                            closed = true;
                            break;
                        }
                        p = p + 1u;
                    }
                    if (!closed) {
                        p = lineEnd;
                        inTripleDoc = true;
                        tripleDocQuote = q;
                        lastDocOpenLoc.fileId = fileId;
                        lastDocOpenLoc.line = lineNum;
                        lastDocOpenLoc.column = (u32) (sStart - lineStart) + 1u;
                        lastDocOpenLoc.byteStart = (u32) sStart;
                        lastDocOpenLoc.byteEnd = (u32) lineEnd;
                    }
                    (discard) ParseFileResult_addSpan(
                        outResult, (u32) sStart, (u32) p, lineNum, (u32) (sStart - lineStart) + 1u, HL_KIND_STRING);
                    prevDot = false;
                    continue;
                }
                bytes sStart = p;
                p = p + 1u;
                while (p < lineEnd && (u8) source[p] != q) {
                    if (source[p] == '\\' && p + 1u < lineEnd)
                        p = p + 2u;
                    else
                        p = p + 1u;
                }
                if (p < lineEnd) {
                    p = p + 1u;
                } else if (lang != PARSE_LANG_SHELL && lang != PARSE_LANG_TOML) {
                    ParseLocation sloc;
                    sloc.fileId = fileId;
                    sloc.line = lineNum;
                    sloc.column = (u32) (sStart - lineStart) + 1u;
                    sloc.byteStart = (u32) sStart;
                    sloc.byteEnd = (u32) lineEnd;
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_UNTERMINATED_STRING, GRAMMAR_TIER_HARD_COMPILE, lang, sloc,
                        "unterminated string literal", "add closing quote");
                }

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) sStart, (u32) p, lineNum, (u32) (sStart - lineStart) + 1u, HL_KIND_STRING);
                prevDot = false;
                continue;
            }

            if (c >= (u8) '0' && c <= (u8) '9') {
                bytes nStart = p;
                while (p < lineEnd && (TabLexer_isIdentCont((u8) source[p]) || source[p] == '.'))
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) nStart, (u32) p, lineNum, (u32) (nStart - lineStart) + 1u, HL_KIND_NUMBER);
                prevDot = false;
                continue;
            }

            if (c == (u8) '.') {
                prevDot = true;
                p = p + 1u;
                continue;
            }

            if (TabLexer_isIdentStart(c)) {
                bytes wStart = p;
                while (p < lineEnd && TabLexer_isIdentCont((u8) source[p]))
                    p = p + 1u;

                bytes wLen = p - wStart;
                utf8 word[PARSE_NAME_CAP];
                TabLexer_copySlice(word, PARSE_NAME_CAP, source + wStart, wLen);

                ParseLocation loc;
                loc.fileId = fileId;
                loc.line = lineNum;
                loc.column = (u32) (wStart - lineStart) + 1u;
                loc.byteStart = (u32) wStart;
                loc.byteEnd = (u32) p;

                if (expectDeclName) {
                    ParseMetaEntry meta;
                    memset(&meta, 0, sizeof(ParseMetaEntry));
                    meta.fileId = fileId;
                    meta.dirId = dirId;
                    meta.lang = lang;
                    meta.kind = pendingDeclKind;
                    meta.flags = lineFlags;
                    if (pendingAbstract) {
                        meta.flags = meta.flags | META_FLAG_ABSTRACT;
                        if (meta.kind == META_KIND_METHOD || meta.kind == META_KIND_FUNCTION)
                            meta.kind = META_KIND_ABSTRACT_METHOD;

                        pendingAbstract = false;
                    }
                    if (meta.kind == META_KIND_FUNCTION && activeClassId != 0u) {
                        meta.kind = (meta.flags & META_FLAG_ABSTRACT) != 0u
                            ? META_KIND_ABSTRACT_METHOD : META_KIND_METHOD;
                        meta.parentId = activeClassId;
                    }
                    meta.loc = loc;
                    TabLexer_copySlice(meta.name, PARSE_NAME_CAP, word, strlen(word));
                    u32 mid = ParseProjectIndex_addMeta(index, &meta);

                    if (lang == PARSE_LANG_VB &&
                        (meta.kind == META_KIND_CLASS || meta.kind == META_KIND_ABSTRACT_CLASS ||
                         meta.kind == META_KIND_INTERFACE || meta.kind == META_KIND_NAMESPACE ||
                         meta.kind == META_KIND_FUNCTION || meta.kind == META_KIND_METHOD)) {
                        vbOpenBlocks = vbOpenBlocks + 1u;
                        lastVbOpenLoc = loc;
                    }

                    if (meta.kind == META_KIND_CLASS || meta.kind == META_KIND_ABSTRACT_CLASS ||
                        meta.kind == META_KIND_INTERFACE || meta.kind == META_KIND_NAMESPACE) {
                        activeClassId = mid;
                        (discard) ParseFileResult_addSpan(
                            outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_TYPE);
                    } else if (meta.kind == META_KIND_FUNCTION || meta.kind == META_KIND_METHOD ||
                               meta.kind == META_KIND_ABSTRACT_METHOD) {
                        activeScopeId = mid;
                        (discard) ParseFileResult_addSpan(
                            outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_FUNCTION);
                    } else if (meta.kind == META_KIND_IMPORT) {
                        (discard) ParseFileResult_addSpan(
                            outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_DIRECTIVE);
                    } else {
                        (discard) ParseFileResult_addSpan(
                            outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_VARIABLE);
                        u32 vid = VarSequence_declareVar(
                            seq, activeScopeId, word, "", loc, false,
                            (lineFlags & META_FLAG_STATIC) != 0u, activeScopeId == 0u);
                        (discard) VarSequence_recordEvent(seq, vid, 0u, SEQ_EV_INIT, loc, "");
                    }
                    expectDeclName = false;
                    pendingDeclKind = META_KIND_UNKNOWN;
                    TabLexer_copySlice(prevOwner, PARSE_NAME_CAP, word, strlen(word));
                    prevDot = false;
                    continue;
                }

                if (TabLexer_equals(word, "Private", ic)) {
                    lineFlags = (lineFlags & ~META_FLAG_PUBLIC) | META_FLAG_PRIVATE;
                } else if (TabLexer_equals(word, "Public", ic)) {
                    lineFlags = (lineFlags & ~META_FLAG_PRIVATE) | META_FLAG_PUBLIC;
                } else if (TabLexer_equals(word, "Shared", ic) || TabLexer_equals(word, "Static", ic)) {
                    lineFlags = lineFlags | META_FLAG_STATIC;
                } else if (TabLexer_equals(word, "MustInherit", ic) || TabLexer_equals(word, "MustOverride", ic)) {
                    lineFlags = lineFlags | META_FLAG_ABSTRACT;
                    pendingAbstract = true;
                } else if (TabLexer_equals(word, "Overrides", ic)) {
                    lineFlags = lineFlags | META_FLAG_OVERRIDE;
                } else if (TabLexer_equals(word, "ParamArray", ic)) {
                    lineFlags = lineFlags | META_FLAG_VARARGS;
                }

                if (TabLexer_equals(word, "End", ic)) {
                    activeScopeId = 0u;
                    if (lang == PARSE_LANG_VB && vbOpenBlocks > 0u)
                        vbOpenBlocks = vbOpenBlocks - 1u;

                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_KEYWORD);
                    break;
                } else if (TabLexer_equals(word, "class", ic)) {
                    expectDeclName = true;
                    pendingDeclKind = (lineFlags & META_FLAG_ABSTRACT) != 0u
                        ? META_KIND_ABSTRACT_CLASS : META_KIND_CLASS;
                } else if (TabLexer_equals(word, "interface", ic)) {
                    expectDeclName = true;
                    pendingDeclKind = META_KIND_INTERFACE;
                } else if (TabLexer_equals(word, "module", ic)) {
                    expectDeclName = true;
                    pendingDeclKind = META_KIND_NAMESPACE;
                } else if (TabLexer_equals(word, "def", ic) || TabLexer_equals(word, "Sub", ic) || TabLexer_equals(word, "Function", ic)) {
                    expectDeclName = true;
                    pendingDeclKind = META_KIND_FUNCTION;
                } else if (TabLexer_equals(word, "import", ic) || TabLexer_equals(word, "Imports", ic)) {
                    expectDeclName = true;
                    pendingDeclKind = META_KIND_IMPORT;
                } else if (TabLexer_equals(word, "Dim", ic)) {
                    expectDeclName = true;
                    pendingDeclKind = activeScopeId == 0u ? META_KIND_GLOBAL_VAR : META_KIND_LOCAL_VAR;
                }

                if (TabLexer_inList(word, cfg.keywords, cfg.keywordCount, ic)) {
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_KEYWORD);
                } else if (TabLexer_inList(word, cfg.typeKeywords, cfg.typeKeywordCount, ic)) {
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_TYPE);
                } else {
                    bytes look = p;
                    while (look < lineEnd && (source[look] == ' ' || source[look] == '\t'))
                        look = look + 1u;

                    bool isCall = look < lineEnd && source[look] == '(';
                    bool isAssign = look < lineEnd && source[look] == '=' &&
                                    (look + 1u >= lineEnd || source[look + 1u] != '=');

                    if (prevDot) {
                        ParseUsageEntry usage;
                        memset(&usage, 0, sizeof(ParseUsageEntry));
                        usage.fileId = fileId;
                        usage.scopeId = activeScopeId;
                        usage.kind = isCall ? USAGE_KIND_CALL : USAGE_KIND_FIELD_ACCESS;
                        usage.loc = loc;
                        TabLexer_copySlice(usage.name, PARSE_NAME_CAP, word, strlen(word));
                        TabLexer_copySlice(usage.ownerName, PARSE_NAME_CAP, prevOwner, strlen(prevOwner));
                        (discard) ParseProjectIndex_addUsage(index, &usage);
                        (discard) ParseFileResult_addSpan(
                            outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column,
                            isCall ? HL_KIND_METHOD : HL_KIND_FIELD);
                    } else if (isCall) {
                        ParseUsageEntry usage;
                        memset(&usage, 0, sizeof(ParseUsageEntry));
                        usage.fileId = fileId;
                        usage.scopeId = activeScopeId;
                        usage.kind = USAGE_KIND_CALL;
                        usage.loc = loc;
                        TabLexer_copySlice(usage.name, PARSE_NAME_CAP, word, strlen(word));
                        (discard) ParseProjectIndex_addUsage(index, &usage);
                        (discard) ParseFileResult_addSpan(
                            outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_FUNCTION);
                    } else if (isAssign) {
                        u32 existing = VarSequence_findVar(seq, activeScopeId, word);
                        if (existing != 0u) {
                            (discard) VarSequence_recordEvent(seq, existing, 0u, SEQ_EV_REASSIGN, loc, "");
                            ParseUsageEntry usage;
                            memset(&usage, 0, sizeof(ParseUsageEntry));
                            usage.fileId = fileId;
                            usage.scopeId = activeScopeId;
                            usage.kind = USAGE_KIND_REREF;
                            usage.loc = loc;
                            TabLexer_copySlice(usage.name, PARSE_NAME_CAP, word, strlen(word));
                            (discard) ParseProjectIndex_addUsage(index, &usage);
                            (discard) ParseFileResult_addSpan(
                                outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_VARIABLE_REREF);
                        } else {
                            u32 vid = VarSequence_declareVar(
                                seq, activeScopeId, word, "", loc, false, false, activeScopeId == 0u);
                            (discard) VarSequence_recordEvent(seq, vid, 0u, SEQ_EV_INIT, loc, "");
                            ParseMetaEntry meta;
                            memset(&meta, 0, sizeof(ParseMetaEntry));
                            meta.fileId = fileId;
                            meta.dirId = dirId;
                            meta.lang = lang;
                            meta.parentId = activeScopeId;
                            meta.kind = activeScopeId == 0u ? META_KIND_GLOBAL_VAR : META_KIND_LOCAL_VAR;
                            meta.flags = lineFlags;
                            meta.loc = loc;
                            TabLexer_copySlice(meta.name, PARSE_NAME_CAP, word, strlen(word));
                            (discard) ParseProjectIndex_addMeta(index, &meta);
                            (discard) ParseFileResult_addSpan(
                                outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_VARIABLE);
                        }
                    } else {
                        u32 existing = VarSequence_findVar(seq, activeScopeId, word);
                        if (existing != 0u) {
                            (discard) VarSequence_recordEvent(seq, existing, 0u, SEQ_EV_READ, loc, "");
                            ParseUsageEntry usage;
                            memset(&usage, 0, sizeof(ParseUsageEntry));
                            usage.fileId = fileId;
                            usage.scopeId = activeScopeId;
                            usage.kind = USAGE_KIND_READ;
                            usage.loc = loc;
                            TabLexer_copySlice(usage.name, PARSE_NAME_CAP, word, strlen(word));
                            (discard) ParseProjectIndex_addUsage(index, &usage);
                        }
                        (discard) ParseFileResult_addSpan(
                            outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_VARIABLE);
                    }
                }

                TabLexer_copySlice(prevOwner, PARSE_NAME_CAP, word, strlen(word));
                prevDot = false;
                continue;
            }

            prevDot = false;
            p = p + 1u;
        }

        lineNum = lineNum + 1u;
    }

    if (inTripleDoc) {
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_UNTERMINATED_COMMENT, GRAMMAR_TIER_HARD_COMPILE, lang, lastDocOpenLoc,
            "unterminated triple-quoted docstring at end of file", "close docstring with \"\"\"");
    }
    if (lang == PARSE_LANG_VB && vbOpenBlocks > 0u) {
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_VB_UNCLOSED_BLOCK, GRAMMAR_TIER_HARD_COMPILE, lang, lastVbOpenLoc,
            "Visual Basic block missing closing End statement", "add matching End statement");
    }
    if (parenDepth > 0u) {
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_UNBALANCED_PARENS, GRAMMAR_TIER_HARD_COMPILE, lang, lastParenLoc,
            "unclosed '(' at end of file", "add matching ')'");
    }
    if (bracketDepth > 0u) {
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_UNBALANCED_BRACKETS, GRAMMAR_TIER_HARD_COMPILE, lang, lastBracketLoc,
            "unclosed '[' at end of file", "add matching ']'");
    }

    return true;
}
