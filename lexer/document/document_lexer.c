#include "vex.h"
#include "lexer/document/document_lexer.h"
#include "re/primitive/vex-string.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: DocumentLexer
 * ============================================================================
 * Document and line-structured lexer family (lexer/document/) handling
 * Markdown (with inline **bold**, *italic*, `code`, [link](url), and embedded
 * HTML <tag attr="val">), Unified Diffs, and Plaintext (pure HL_KIND_NONE
 * white/default spans that remain theme-modifiable).
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: DocumentLexer (lexer/document/document_lexer.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   DocumentLexer_parseMarkdown  parses Markdown + inline styles + <tag>
 * public   DocumentLexer_parseDiff      parses Unified Diff with hunk checks
 * public   DocumentLexer_parsePlaintext emits clean HL_KIND_NONE spans
 * private  DocumentLexer_copySlice      copies bounded slice into utf8 buffer
 * private  DocumentLexer_emitInlineTag  emits HL_KIND_TAG / ATTRIBUTE / STRING
 * ============================================================================
 */

static fn DocumentLexer_copySlice(utf8 *dst, bytes cap, string src, bytes len)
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

static bool DocumentLexer_isTagChar(u8 c)
{
    return (c >= (u8) 'a' && c <= (u8) 'z') ||
           (c >= (u8) 'A' && c <= (u8) 'Z') ||
           (c >= (u8) '0' && c <= (u8) '9') ||
           c == (u8) '_' || c == (u8) '-' || c == (u8) ':';
}

static bytes DocumentLexer_emitInlineTag(ParseFileResult *outResult, string source,
                                         bytes lineStart, bytes p, bytes lineEnd, u32 lineNum)
{
    bytes close = p + 1u;
    while (close < lineEnd && source[close] != '>')
        close = close + 1u;

    if (close >= lineEnd)
        return p + 1u;

    (discard) ParseFileResult_addSpan(
        outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_TAG);
    bytes s = p + 1u;
    if (s < close && source[s] == '/') {
        (discard) ParseFileResult_addSpan(
            outResult, (u32) s, (u32) (s + 1u), lineNum, (u32) (s - lineStart) + 1u, HL_KIND_TAG);
        s = s + 1u;
    }

    bytes nameStart = s;
    while (s < close && DocumentLexer_isTagChar((u8) source[s]))
        s = s + 1u;

    if (s > nameStart) {
        (discard) ParseFileResult_addSpan(
            outResult, (u32) nameStart, (u32) s, lineNum, (u32) (nameStart - lineStart) + 1u, HL_KIND_TAG);
    }

    bool afterEq = false;
    while (s < close) {
        u8 ch = (u8) source[s];
        if (ch == (u8) '"' || ch == (u8) '\'') {
            u8 q = ch;
            bytes vStart = s;
            s = s + 1u;
            while (s < close && (u8) source[s] != q)
                s = s + 1u;

            if (s < close)
                s = s + 1u;

            (discard) ParseFileResult_addSpan(
                outResult, (u32) vStart, (u32) s, lineNum, (u32) (vStart - lineStart) + 1u, HL_KIND_STRING);
            afterEq = false;
            continue;
        }
        if (DocumentLexer_isTagChar(ch)) {
            bytes aStart = s;
            while (s < close && DocumentLexer_isTagChar((u8) source[s]))
                s = s + 1u;

            (discard) ParseFileResult_addSpan(
                outResult, (u32) aStart, (u32) s, lineNum, (u32) (aStart - lineStart) + 1u,
                afterEq ? HL_KIND_VARIABLE : HL_KIND_ATTRIBUTE);
            afterEq = false;
            continue;
        }
        if (ch == (u8) '/') {
            (discard) ParseFileResult_addSpan(
                outResult, (u32) s, (u32) (s + 1u), lineNum, (u32) (s - lineStart) + 1u, HL_KIND_TAG);
            afterEq = false;
        } else if (ch == (u8) '=') {
            (discard) ParseFileResult_addSpan(
                outResult, (u32) s, (u32) (s + 1u), lineNum, (u32) (s - lineStart) + 1u, HL_KIND_OPERATOR);
            afterEq = true;
        }
        s = s + 1u;
    }

    (discard) ParseFileResult_addSpan(
        outResult, (u32) close, (u32) (close + 1u), lineNum, (u32) (close - lineStart) + 1u, HL_KIND_TAG);
    return close + 1u;
}

bool DocumentLexer_parseMarkdown(ParseProjectIndex *index, ParseFileResult *outResult,
                                 u32 fileId, u32 dirId, string source, bytes length)
{
    if (!index || !outResult || !source)
        return false;

    GrammarReport *gram = ParseFileResult_grammar(outResult);
    bool inFence = false;
    ParseLocation fenceOpenLoc;
    memset(&fenceOpenLoc, 0, sizeof(ParseLocation));
    u32 lineNum = 1u;
    bytes i = 0u;

    while (i < length) {
        bytes lineStart = i;
        while (i < length && source[i] != '\n')
            i = i + 1u;

        bytes lineEnd = i;
        if (i < length && source[i] == '\n')
            i = i + 1u;

        bytes lineLen = lineEnd - lineStart;
        if (lineLen >= 3u &&
            source[lineStart] == '`' &&
            source[lineStart + 1u] == '`' &&
            source[lineStart + 2u] == '`') {
            inFence = !inFence;
            if (inFence) {
                fenceOpenLoc.fileId = fileId;
                fenceOpenLoc.line = lineNum;
                fenceOpenLoc.column = 1u;
                fenceOpenLoc.byteStart = (u32) lineStart;
                fenceOpenLoc.byteEnd = (u32) lineEnd;
            }
            (discard) ParseFileResult_addSpan(
                outResult, (u32) lineStart, (u32) lineEnd, lineNum, 1u, HL_KIND_CODE_BLOCK);
            lineNum = lineNum + 1u;
            continue;
        }

        if (inFence) {
            if (lineLen > 0u) {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) lineStart, (u32) lineEnd, lineNum, 1u, HL_KIND_CODE_BLOCK);
            }
            lineNum = lineNum + 1u;
            continue;
        }

        if (lineLen > 0u && source[lineStart] == '#') {
            bytes h = lineStart;
            while (h < lineEnd && source[h] == '#')
                h = h + 1u;

            while (h < lineEnd && (source[h] == ' ' || source[h] == '\t'))
                h = h + 1u;

            (discard) ParseFileResult_addSpan(
                outResult, (u32) lineStart, (u32) lineEnd, lineNum, 1u, HL_KIND_HEADING);

            ParseMetaEntry meta;
            memset(&meta, 0, sizeof(ParseMetaEntry));
            meta.fileId = fileId;
            meta.dirId = dirId;
            meta.lang = PARSE_LANG_MARKDOWN;
            meta.kind = META_KIND_HEADING;
            meta.flags = META_FLAG_PUBLIC;
            meta.loc.fileId = fileId;
            meta.loc.line = lineNum;
            meta.loc.column = 1u;
            meta.loc.byteStart = (u32) lineStart;
            meta.loc.byteEnd = (u32) lineEnd;
            DocumentLexer_copySlice(meta.name, PARSE_NAME_CAP, source + h, lineEnd - h);
            (discard) ParseProjectIndex_addMeta(index, &meta);
            lineNum = lineNum + 1u;
            continue;
        }

        if (lineLen >= 4u &&
            source[lineStart] == '<' && source[lineStart + 1u] == '!' &&
            source[lineStart + 2u] == '-' && source[lineStart + 3u] == '-') {
            (discard) ParseFileResult_addSpan(
                outResult, (u32) lineStart, (u32) lineEnd, lineNum, 1u, HL_KIND_COMMENT);
            lineNum = lineNum + 1u;
            continue;
        }

        bytes p = lineStart;
        while (p < lineEnd) {
            if (source[p] == '`') {
                bytes codeStart = p;
                p = p + 1u;
                while (p < lineEnd && source[p] != '`')
                    p = p + 1u;

                if (p < lineEnd)
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) codeStart, (u32) p,
                    lineNum, (u32) (codeStart - lineStart) + 1u, HL_KIND_CODE_BLOCK);
                continue;
            }

            if (source[p] == '*' && p + 1u < lineEnd && source[p + 1u] == '*') {
                bytes bStart = p;
                bytes scan = p + 2u;
                bool found = false;
                while (scan + 1u < lineEnd) {
                    if (source[scan] == '*' && source[scan + 1u] == '*') {
                        scan = scan + 2u;
                        found = true;
                        break;
                    }
                    scan = scan + 1u;
                }
                if (found) {
                    (discard) ParseFileResult_addSpan(
                        outResult, (u32) bStart, (u32) scan,
                        lineNum, (u32) (bStart - lineStart) + 1u, HL_KIND_BOLD);
                    p = scan;
                    continue;
                }
            }

            if ((source[p] == '*' || source[p] == '_') &&
                (p + 1u < lineEnd && source[p + 1u] != ' ' && source[p + 1u] != source[p])) {
                u8 marker = (u8) source[p];
                bytes iStart = p;
                bytes scan = p + 1u;
                bool found = false;
                while (scan < lineEnd) {
                    if ((u8) source[scan] == marker) {
                        scan = scan + 1u;
                        found = true;
                        break;
                    }
                    scan = scan + 1u;
                }
                if (found) {
                    (discard) ParseFileResult_addSpan(
                        outResult, (u32) iStart, (u32) scan,
                        lineNum, (u32) (iStart - lineStart) + 1u, HL_KIND_ITALIC);
                    p = scan;
                    continue;
                }
            }

            if (source[p] == '<' && p + 1u < lineEnd &&
                (source[p + 1u] == '/' || DocumentLexer_isTagChar((u8) source[p + 1u]))) {
                p = DocumentLexer_emitInlineTag(outResult, source, lineStart, p, lineEnd, lineNum);
                continue;
            }

            if (source[p] == '[') {
                bytes linkStart = p;
                bytes closeBracket = p + 1u;
                while (closeBracket < lineEnd && source[closeBracket] != ']')
                    closeBracket = closeBracket + 1u;

                if (closeBracket + 1u < lineEnd && source[closeBracket + 1u] == '(') {
                    bytes urlStart = closeBracket + 2u;
                    bytes closeParen = urlStart;
                    while (closeParen < lineEnd && source[closeParen] != ')')
                        closeParen = closeParen + 1u;

                    if (closeParen < lineEnd) {
                        (discard) ParseFileResult_addSpan(
                            outResult, (u32) linkStart, (u32) (closeParen + 1u),
                            lineNum, (u32) (linkStart - lineStart) + 1u, HL_KIND_LINK);

                        ParseUsageEntry usage;
                        memset(&usage, 0, sizeof(ParseUsageEntry));
                        usage.fileId = fileId;
                        usage.kind = USAGE_KIND_IMPORT;
                        usage.loc.fileId = fileId;
                        usage.loc.line = lineNum;
                        usage.loc.column = (u32) (linkStart - lineStart) + 1u;
                        usage.loc.byteStart = (u32) linkStart;
                        usage.loc.byteEnd = (u32) (closeParen + 1u);
                        DocumentLexer_copySlice(usage.name, PARSE_NAME_CAP, source + urlStart, closeParen - urlStart);
                        (discard) ParseProjectIndex_addUsage(index, &usage);
                        p = closeParen + 1u;
                        continue;
                    }

                    ParseLocation lloc;
                    lloc.fileId = fileId;
                    lloc.line = lineNum;
                    lloc.column = (u32) (linkStart - lineStart) + 1u;
                    lloc.byteStart = (u32) linkStart;
                    lloc.byteEnd = (u32) lineEnd;
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_MD_BROKEN_LINK, GRAMMAR_TIER_HARD_COMPILE, PARSE_LANG_MARKDOWN, lloc,
                        "malformed Markdown link missing closing ')'", "add closing ')' to link URL");
                    p = lineEnd;
                    continue;
                }
            }

            p = p + 1u;
        }

        lineNum = lineNum + 1u;
    }

    if (inFence) {
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_MD_UNCLOSED_FENCE, GRAMMAR_TIER_HARD_COMPILE, PARSE_LANG_MARKDOWN, fenceOpenLoc,
            "unclosed Markdown fenced code block at end of file", "add closing ``` fence");
    }

    return true;
}

bool DocumentLexer_parseDiff(ParseProjectIndex *index, ParseFileResult *outResult,
                             u32 fileId, u32 dirId, string source, bytes length)
{
    (discard) index;
    (discard) dirId;
    if (!outResult || !source)
        return false;

    GrammarReport *gram = ParseFileResult_grammar(outResult);
    u32 lineNum = 1u;
    bytes i = 0u;
    while (i < length) {
        bytes lineStart = i;
        while (i < length && source[i] != '\n')
            i = i + 1u;

        bytes lineEnd = i;
        if (i < length && source[i] == '\n')
            i = i + 1u;

        bytes lineLen = lineEnd - lineStart;
        if (lineLen > 0u) {
            ParseHighlightKind kind = HL_KIND_COMMENT;
            if (lineLen >= 3u && source[lineStart] == '+' &&
                source[lineStart + 1u] == '+' && source[lineStart + 2u] == '+') {
                kind = HL_KIND_DIRECTIVE;
            } else if (lineLen >= 3u && source[lineStart] == '-' &&
                       source[lineStart + 1u] == '-' && source[lineStart + 2u] == '-') {
                kind = HL_KIND_DIRECTIVE;
            } else if (lineLen >= 2u && source[lineStart] == '@' && source[lineStart + 1u] == '@') {
                kind = HL_KIND_HEADING;
                bool hasClosing = false;
                for (bytes s = lineStart + 2u; s + 1u < lineEnd; s++) {
                    if (source[s] == '@' && source[s + 1u] == '@') {
                        hasClosing = true;
                        break;
                    }
                }
                if (!hasClosing) {
                    ParseLocation hloc;
                    hloc.fileId = fileId;
                    hloc.line = lineNum;
                    hloc.column = 1u;
                    hloc.byteStart = (u32) lineStart;
                    hloc.byteEnd = (u32) lineEnd;
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_DIFF_MALFORMED_HUNK, GRAMMAR_TIER_HARD_COMPILE, PARSE_LANG_DIFF, hloc,
                        "malformed diff hunk header missing closing '@@'", "close hunk header with @@");
                }
            } else if (source[lineStart] == '+') {
                kind = HL_KIND_STRING;
            } else if (source[lineStart] == '-') {
                kind = HL_KIND_MACRO;
            }
            (discard) ParseFileResult_addSpan(
                outResult, (u32) lineStart, (u32) lineEnd, lineNum, 1u, kind);
        }

        lineNum = lineNum + 1u;
    }

    return true;
}

/**
 * Emits clean HL_KIND_NONE spans for plaintext files so they render in the
 * theme's default text color (modifiable via ParseTheme).
 * @param index     global project index (unused)
 * @param outResult per-file parse result
 * @param fileId    1-based file id
 * @param dirId     1-based directory id
 * @param source    UTF-8 text buffer
 * @param length    length in bytes
 * @return true on success
 */
bool DocumentLexer_parsePlaintext(ParseProjectIndex *index, ParseFileResult *outResult,
                                  u32 fileId, u32 dirId, string source, bytes length)
{
    (discard) index;
    (discard) fileId;
    (discard) dirId;
    if (!outResult || !source)
        return false;

    u32 lineNum = 1u;
    bytes i = 0u;
    while (i < length) {
        bytes lineStart = i;
        while (i < length && source[i] != '\n')
            i = i + 1u;

        bytes lineEnd = i;
        if (i < length && source[i] == '\n')
            i = i + 1u;

        if (lineEnd > lineStart) {
            (discard) ParseFileResult_addSpan(
                outResult, (u32) lineStart, (u32) lineEnd, lineNum, 1u, HL_KIND_NONE);
        }
        lineNum = lineNum + 1u;
    }
    return true;
}
