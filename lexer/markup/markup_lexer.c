#include "vex.h"
#include "lexer/markup/markup_lexer.h"
#include "re/primitive/vex-string.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: MarkupLexer
 * ============================================================================
 * Angle-bracket markup lexer family (lexer/markup/) powering HTML, XML, SVG,
 * and JetBrains .icls files. Emits HL_KIND_TAG, HL_KIND_ATTRIBUTE,
 * HL_KIND_STRING, HL_KIND_PUNCTUATION, comments, directives, and supports
 * embedded polyglot sub-parsing inside HTML:
 *   - <script>...</script> -> ParseAdapter_javascript()
 *   - <style>...</style>   -> ParseAdapter_css()
 *   - <?php ... ?>         -> ParseAdapter_php()
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: MarkupLexer (lexer/markup/markup_lexer.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   MarkupLexer_parse        parses HTML/XML + embedded JS/CSS/PHP
 * private  MarkupLexer_isTagChar    true for valid tag/attribute char
 * private  MarkupLexer_tagEquals    compares tag names (HTML case-insensitive)
 * private  MarkupLexer_isVoidHtmlTag true for self-void HTML5 elements
 * private  MarkupLexer_copySlice    copies bounded slice into utf8 buffer
 * private  MarkupLexer_runEmbedded  runs sub-adapter on slice and shifts spans
 * private  MarkupLexer_findCloseTag finds </script> or </style> closing tag
 * ============================================================================
 */

#define MARKUP_TAG_STACK_MAX 64u

static bool MarkupLexer_isTagChar(u8 c)
{
    return (c >= (u8) 'a' && c <= (u8) 'z') ||
           (c >= (u8) 'A' && c <= (u8) 'Z') ||
           (c >= (u8) '0' && c <= (u8) '9') ||
           c == (u8) '_' || c == (u8) '-' || c == (u8) ':';
}

static bool MarkupLexer_tagEquals(string a, string b, bool ignoreCase)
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

static bool MarkupLexer_isVoidHtmlTag(string name)
{
    static const string voids[] = {
        "area", "base", "br", "col", "embed", "hr", "img",
        "input", "link", "meta", "param", "source", "track", "wbr"
    };
    for (u32 i = 0u; i < 14u; i++) {
        if (MarkupLexer_tagEquals(name, voids[i], true))
            return true;
    }
    return false;
}

static fn MarkupLexer_copySlice(utf8 *dst, bytes cap, string src, bytes len)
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

static fn MarkupLexer_runEmbedded(ParseAdapter subAdapter, ParseProjectIndex *index,
                                  ParseFileResult *outResult, u32 fileId, u32 dirId,
                                  string source, bytes bodyStart, bytes bodyLen, u32 baseLine)
{
    if (!subAdapter.parse || bodyLen == 0u)
        return;

    ParseFileResult *subRes = ParseFileResult(fileId, subAdapter.lang);
    if (!subRes)
        return;

    (discard) subAdapter.parse(index, subRes, fileId, dirId, source + bodyStart, bodyLen);

    u32 count = ParseFileResult_spanCount(subRes);
    for (u32 s = 0u; s < count; s++) {
        const ParseHighlightSpan *sp = ParseFileResult_spanAt(subRes, s);
        if (!sp)
            continue;

        ParseHighlightSpan sc = *sp;
        (discard) ParseFileResult_addSpan(
            outResult,
            (u32) (bodyStart + (bytes) sc.byteStart),
            (u32) (bodyStart + (bytes) sc.byteEnd),
            baseLine + sc.line - 1u,
            sc.column,
            sc.kind);
    }

    ParseFileResult_destroy(subRes);
}

static bytes MarkupLexer_findCloseTag(string source, bytes start, bytes length, string tagName)
{
    bytes tLen = strlen(tagName);
    for (bytes s = start; s + 2u + tLen < length; s++) {
        if (source[s] == '<' && source[s + 1u] == '/') {
            utf8 cand[PARSE_NAME_CAP];
            MarkupLexer_copySlice(cand, PARSE_NAME_CAP, source + s + 2u, tLen);
            if (MarkupLexer_tagEquals(cand, tagName, true)) {
                u8 after = (u8) source[s + 2u + tLen];
                if (after == (u8) '>' || after == (u8) ' ' || after == (u8) '\t' || after == (u8) '\r' || after == (u8) '\n')
                    return s;
            }
        }
    }
    return length;
}

bool MarkupLexer_parse(const MarkupLangSpec *spec, ParseProjectIndex *index,
                       ParseFileResult *outResult, u32 fileId, u32 dirId,
                       string source, bytes length)
{
    if (!spec || !index || !outResult || !source)
        return false;

    MarkupLangSpec cfg = *spec;
    ParseLangId lang = cfg.lang;
    bool isHtml = lang == PARSE_LANG_HTML;
    GrammarReport *gram = ParseFileResult_grammar(outResult);

    utf8 openTags[MARKUP_TAG_STACK_MAX][PARSE_NAME_CAP];
    ParseLocation openLocs[MARKUP_TAG_STACK_MAX];
    u32 openCount = 0u;

    u32 lineNum = 1u;
    u32 colNum = 1u;
    bytes i = 0u;

    while (i < length) {
        u8 c = (u8) source[i];
        if (c == (u8) '\n') {
            lineNum = lineNum + 1u;
            colNum = 1u;
            i = i + 1u;
            continue;
        }

        if (c != (u8) '<') {
            colNum = colNum + 1u;
            i = i + 1u;
            continue;
        }

        if (i + 3u < length && source[i + 1u] == '!' &&
            source[i + 2u] == '-' && source[i + 3u] == '-') {
            bytes cStart = i;
            u32 startLine = lineNum;
            u32 startCol = colNum;
            bool closed = false;
            i = i + 4u;
            colNum = colNum + 4u;
            while (i + 2u < length) {
                if (source[i] == '-' && source[i + 1u] == '-' && source[i + 2u] == '>') {
                    i = i + 3u;
                    colNum = colNum + 3u;
                    closed = true;
                    break;
                }
                if (source[i] == '\n') {
                    lineNum = lineNum + 1u;
                    colNum = 1u;
                } else {
                    colNum = colNum + 1u;
                }
                i = i + 1u;
            }
            if (!closed) {
                i = length;
                ParseLocation cloc;
                cloc.fileId = fileId;
                cloc.line = startLine;
                cloc.column = startCol;
                cloc.byteStart = (u32) cStart;
                cloc.byteEnd = (u32) i;
                (discard) GrammarReport_emit(
                    gram, GRAMMAR_DIAG_UNTERMINATED_COMMENT, GRAMMAR_TIER_HARD_COMPILE, lang, cloc,
                    "unterminated markup comment block", "close comment block");
            }
            (discard) ParseFileResult_addSpan(
                outResult, (u32) cStart, (u32) i, startLine, startCol, HL_KIND_COMMENT);
            continue;
        }

        if (isHtml && i + 4u < length && source[i + 1u] == '?' &&
            (source[i + 2u] == 'p' || source[i + 2u] == 'P') &&
            (source[i + 3u] == 'h' || source[i + 3u] == 'H') &&
            (source[i + 4u] == 'p' || source[i + 4u] == 'P')) {
            bytes openEnd = i + 5u;
            (discard) ParseFileResult_addSpan(
                outResult, (u32) i, (u32) openEnd, lineNum, colNum, HL_KIND_DIRECTIVE);
            bytes bodyStart = openEnd;
            u32 bodyLine = lineNum;
            bytes scan = openEnd;
            while (scan + 1u < length && !(source[scan] == '?' && source[scan + 1u] == '>')) {
                if (source[scan] == '\n') {
                    lineNum = lineNum + 1u;
                    colNum = 1u;
                } else {
                    colNum = colNum + 1u;
                }
                scan = scan + 1u;
            }
            MarkupLexer_runEmbedded(ParseAdapter_php(), index, outResult, fileId, dirId,
                                    source, bodyStart, scan - bodyStart, bodyLine);
            if (scan + 1u < length) {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) scan, (u32) (scan + 2u), lineNum, colNum, HL_KIND_DIRECTIVE);
                i = scan + 2u;
                colNum = colNum + 2u;
            } else {
                i = length;
            }
            continue;
        }

        if (i + 1u < length && (source[i + 1u] == '!' || (cfg.allowProcessing && source[i + 1u] == '?'))) {
            bytes dStart = i;
            u32 startLine = lineNum;
            u32 startCol = colNum;
            while (i < length && source[i] != '>') {
                if (source[i] == '\n') {
                    lineNum = lineNum + 1u;
                    colNum = 1u;
                } else {
                    colNum = colNum + 1u;
                }
                i = i + 1u;
            }
            if (i < length) {
                i = i + 1u;
                colNum = colNum + 1u;
            } else {
                ParseLocation dloc;
                dloc.fileId = fileId;
                dloc.line = startLine;
                dloc.column = startCol;
                dloc.byteStart = (u32) dStart;
                dloc.byteEnd = (u32) i;
                (discard) GrammarReport_emit(
                    gram, GRAMMAR_DIAG_MARKUP_UNCLOSED_ANGLE, GRAMMAR_TIER_HARD_COMPILE, lang, dloc,
                    "unclosed markup directive missing '>'", "add closing '>'");
            }
            (discard) ParseFileResult_addSpan(
                outResult, (u32) dStart, (u32) i, startLine, startCol, HL_KIND_DIRECTIVE);
            continue;
        }

        bytes angleStart = i;
        u32 angleLine = lineNum;
        u32 angleCol = colNum;
        (discard) ParseFileResult_addSpan(
            outResult, (u32) i, (u32) (i + 1u), lineNum, colNum, HL_KIND_TAG);
        i = i + 1u;
        colNum = colNum + 1u;
        bool isClosing = false;
        if (i < length && source[i] == '/') {
            isClosing = true;
            (discard) ParseFileResult_addSpan(
                outResult, (u32) i, (u32) (i + 1u), lineNum, colNum, HL_KIND_TAG);
            i = i + 1u;
            colNum = colNum + 1u;
        }

        bytes tagStart = i;
        u32 tagLine = lineNum;
        u32 tagCol = colNum;
        while (i < length && MarkupLexer_isTagChar((u8) source[i])) {
            i = i + 1u;
            colNum = colNum + 1u;
        }

        u32 tagMetaId = 0u;
        utf8 tagName[PARSE_NAME_CAP];
        memset(tagName, 0, sizeof(tagName));
        ParseLocation tagLoc;
        memset(&tagLoc, 0, sizeof(ParseLocation));
        if (i > tagStart) {
            MarkupLexer_copySlice(tagName, PARSE_NAME_CAP, source + tagStart, i - tagStart);
            tagLoc.fileId = fileId;
            tagLoc.line = tagLine;
            tagLoc.column = tagCol;
            tagLoc.byteStart = (u32) tagStart;
            tagLoc.byteEnd = (u32) i;
            (discard) ParseFileResult_addSpan(
                outResult, (u32) tagStart, (u32) i, tagLine, tagCol, HL_KIND_TAG);

            if (!isClosing) {
                ParseMetaEntry meta;
                memset(&meta, 0, sizeof(ParseMetaEntry));
                meta.fileId = fileId;
                meta.dirId = dirId;
                meta.lang = lang;
                meta.kind = META_KIND_CLASS;
                meta.flags = META_FLAG_PUBLIC;
                meta.loc = tagLoc;
                MarkupLexer_copySlice(meta.name, PARSE_NAME_CAP, tagName, strlen(tagName));
                tagMetaId = ParseProjectIndex_addMeta(index, &meta);
            }
        }

        bool selfClosing = false;
        bool afterEq = false;
        utf8 lastAttr[PARSE_NAME_CAP];
        memset(lastAttr, 0, sizeof(lastAttr));
        while (i < length && source[i] != '>') {
            u8 ch = (u8) source[i];
            if (ch == (u8) '\n') {
                lineNum = lineNum + 1u;
                colNum = 1u;
                i = i + 1u;
                continue;
            }
            if (ch == (u8) '/' && i + 1u < length && source[i + 1u] == '>') {
                selfClosing = true;
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) i, (u32) (i + 1u), lineNum, colNum, HL_KIND_TAG);
                i = i + 1u;
                colNum = colNum + 1u;
                break;
            }
            if (ch == (u8) '=') {
                afterEq = true;
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) i, (u32) (i + 1u), lineNum, colNum, HL_KIND_OPERATOR);
                i = i + 1u;
                colNum = colNum + 1u;
                continue;
            }
            if (ch == (u8) '"' || ch == (u8) '\'') {
                u8 q = ch;
                bytes vStart = i;
                u32 vLine = lineNum;
                u32 vCol = colNum;
                i = i + 1u;
                colNum = colNum + 1u;
                while (i < length && (u8) source[i] != q) {
                    if (source[i] == '\n') {
                        lineNum = lineNum + 1u;
                        colNum = 1u;
                    } else {
                        colNum = colNum + 1u;
                    }
                    i = i + 1u;
                }
                if (i < length) {
                    i = i + 1u;
                    colNum = colNum + 1u;
                } else {
                    ParseLocation sloc;
                    sloc.fileId = fileId;
                    sloc.line = vLine;
                    sloc.column = vCol;
                    sloc.byteStart = (u32) vStart;
                    sloc.byteEnd = (u32) i;
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_UNTERMINATED_STRING, GRAMMAR_TIER_HARD_COMPILE, lang, sloc,
                        "unterminated attribute string literal", "add closing quote");
                }
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) vStart, (u32) i, vLine, vCol, HL_KIND_STRING);

                if (string_equals(lastAttr, "href") || string_equals(lastAttr, "src")) {
                    ParseUsageEntry usage;
                    memset(&usage, 0, sizeof(ParseUsageEntry));
                    usage.fileId = fileId;
                    usage.scopeId = tagMetaId;
                    usage.kind = USAGE_KIND_IMPORT;
                    usage.loc.fileId = fileId;
                    usage.loc.line = vLine;
                    usage.loc.column = vCol;
                    usage.loc.byteStart = (u32) vStart;
                    usage.loc.byteEnd = (u32) i;
                    bytes innerLen = (i > vStart + 2u) ? (i - vStart - 2u) : 0u;
                    MarkupLexer_copySlice(usage.name, PARSE_NAME_CAP, source + vStart + 1u, innerLen);
                    (discard) ParseProjectIndex_addUsage(index, &usage);
                }
                memset(lastAttr, 0, sizeof(lastAttr));
                afterEq = false;
                continue;
            }
            if (MarkupLexer_isTagChar(ch)) {
                bytes aStart = i;
                u32 aLine = lineNum;
                u32 aCol = colNum;
                while (i < length && MarkupLexer_isTagChar((u8) source[i])) {
                    i = i + 1u;
                    colNum = colNum + 1u;
                }
                MarkupLexer_copySlice(lastAttr, PARSE_NAME_CAP, source + aStart, i - aStart);
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) aStart, (u32) i, aLine, aCol,
                    afterEq ? HL_KIND_VARIABLE : HL_KIND_ATTRIBUTE);
                if (!afterEq) {
                    ParseMetaEntry attrMeta;
                    memset(&attrMeta, 0, sizeof(ParseMetaEntry));
                    attrMeta.fileId = fileId;
                    attrMeta.dirId = dirId;
                    attrMeta.parentId = tagMetaId;
                    attrMeta.lang = lang;
                    attrMeta.kind = META_KIND_FIELD;
                    attrMeta.flags = META_FLAG_PUBLIC;
                    attrMeta.loc.fileId = fileId;
                    attrMeta.loc.line = aLine;
                    attrMeta.loc.column = aCol;
                    attrMeta.loc.byteStart = (u32) aStart;
                    attrMeta.loc.byteEnd = (u32) i;
                    MarkupLexer_copySlice(attrMeta.name, PARSE_NAME_CAP, lastAttr, strlen(lastAttr));
                    (discard) ParseProjectIndex_addMeta(index, &attrMeta);
                }
                afterEq = false;
                continue;
            }
            i = i + 1u;
            colNum = colNum + 1u;
        }

        if (i < length && source[i] == '>') {
            (discard) ParseFileResult_addSpan(
                outResult, (u32) i, (u32) (i + 1u), lineNum, colNum, HL_KIND_TAG);
            i = i + 1u;
            colNum = colNum + 1u;
        } else {
            ParseLocation aloc;
            aloc.fileId = fileId;
            aloc.line = angleLine;
            aloc.column = angleCol;
            aloc.byteStart = (u32) angleStart;
            aloc.byteEnd = (u32) i;
            (discard) GrammarReport_emit(
                gram, GRAMMAR_DIAG_MARKUP_UNCLOSED_ANGLE, GRAMMAR_TIER_HARD_COMPILE, lang, aloc,
                "unclosed markup tag missing '>'", "add closing '>'");
        }

        if (tagName[0] != 0) {
            if (isClosing) {
                if (openCount == 0u) {
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_MARKUP_STRAY_CLOSE, GRAMMAR_TIER_HARD_COMPILE, lang, tagLoc,
                        "stray closing tag without matching open tag", "remove stray closing tag");
                } else if (MarkupLexer_tagEquals(openTags[openCount - 1u], tagName, isHtml)) {
                    openCount = openCount - 1u;
                } else {
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_MARKUP_MISMATCHED_TAG, GRAMMAR_TIER_HARD_COMPILE, lang, tagLoc,
                        "mismatched closing tag does not match most recent open tag",
                        "match closing tag name to open tag");
                    for (u32 s = openCount; s > 0u; s--) {
                        if (MarkupLexer_tagEquals(openTags[s - 1u], tagName, isHtml)) {
                            openCount = s - 1u;
                            break;
                        }
                    }
                }
            } else if (!selfClosing && !(isHtml && MarkupLexer_isVoidHtmlTag(tagName))) {
                if (openCount < MARKUP_TAG_STACK_MAX) {
                    MarkupLexer_copySlice(openTags[openCount], PARSE_NAME_CAP, tagName, strlen(tagName));
                    openLocs[openCount] = tagLoc;
                    openCount = openCount + 1u;
                }

                if (isHtml && (MarkupLexer_tagEquals(tagName, "script", true) ||
                               MarkupLexer_tagEquals(tagName, "style", true))) {
                    bool isScript = MarkupLexer_tagEquals(tagName, "script", true);
                    bytes bodyStart = i;
                    u32 bodyLine = lineNum;
                    bytes closePos = MarkupLexer_findCloseTag(source, bodyStart, length, tagName);
                    if (closePos > bodyStart) {
                        ParseAdapter sub = isScript ? ParseAdapter_javascript() : ParseAdapter_css();
                        MarkupLexer_runEmbedded(sub, index, outResult, fileId, dirId,
                                                source, bodyStart, closePos - bodyStart, bodyLine);
                    }
                    for (bytes adv = bodyStart; adv < closePos; adv++) {
                        if (source[adv] == '\n') {
                            lineNum = lineNum + 1u;
                            colNum = 1u;
                        } else {
                            colNum = colNum + 1u;
                        }
                    }
                    i = closePos;
                }
            }
        }
    }

    for (u32 u = 0u; u < openCount; u++) {
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_MARKUP_UNCLOSED_TAG, GRAMMAR_TIER_HARD_COMPILE, lang, openLocs[u],
            "unclosed markup element at end of file", "add matching closing tag");
    }

    return true;
}
