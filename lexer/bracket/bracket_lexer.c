#include "vex.h"
#include "lexer/bracket/bracket_lexer.h"
#include "re/primitive/vex-string.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: BracketLexer
 * ============================================================================
 * Shared curly-brace lexer family (lexer/bracket/) powering C/C23, C++,
 * Objective-C, C#, Java, and Rust adapters across all four pillars:
 *   1. metadata/  -- declarations, modifiers, and cross-file usages
 *   2. sequence/  -- variable lifecycles, re-references, aliases, alloc/free
 *   3. grammar/   -- 4-tier diagnostics driven declaratively by BracketLangSpec:
 *                    Tier 1 (hard compile), Tier 2 (hard behavior),
 *                    Tier 3 (suggestive code prose), Tier 4 (prose/metadata)
 *   4. highlight/ -- semantic tokens, comments, and doc comments
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: BracketLexer (lexer/bracket/bracket_lexer.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   BracketLexer_parse                parses curly-brace source into 4 pillars
 * private  BracketLexer_isIdentStart         true for ASCII identifier start char
 * private  BracketLexer_isIdentCont          true for ASCII identifier body char
 * private  BracketLexer_inList               checks word against keyword/type table
 * private  BracketLexer_copySlice            copies bounded slice into utf8 buffer
 * private  BracketLexer_skipSpaces           advances past spaces and tabs
 * private  BracketLexer_lastCodeChar         finds last non-comment char on line
 * private  BracketLexer_checkCondition       detects assign-in-condition & infinite loops
 * private  BracketLexer_checkAssignProse     detects self-assign & x = x + 1 prose
 * private  BracketLexer_checkColRowSwap      detects [col][row] / [x][y] axis swaps
 * private  BracketLexer_handlePreprocessor   parses #include/#define/#import lines
 * private  BracketLexer_inspectParams        extracts parameter metadata & grammar checks
 * ============================================================================
 */

static bool BracketLexer_isIdentStart(u8 c)
{
    return (c >= (u8) 'a' && c <= (u8) 'z') ||
           (c >= (u8) 'A' && c <= (u8) 'Z') ||
           c == (u8) '_';
}

static bool BracketLexer_isIdentCont(u8 c)
{
    return BracketLexer_isIdentStart(c) || (c >= (u8) '0' && c <= (u8) '9');
}

static bool BracketLexer_inList(string word, const string *list, u32 count)
{
    for (u32 i = 0u; i < count; i++) {
        if (string_equals(word, list[i]))
            return true;
    }
    return false;
}

static fn BracketLexer_copySlice(utf8 *dst, bytes cap, string src, bytes len)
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

static bytes BracketLexer_skipSpaces(string s, bytes p, bytes end)
{
    while (p < end && (s[p] == ' ' || s[p] == '\t' || s[p] == '\r'))
        p = p + 1u;

    return p;
}

static u8 BracketLexer_lastCodeChar(string source, bytes lineStart, bytes lineEnd)
{
    bytes end = lineEnd;
    bool inStr = false;
    u8 q = 0u;
    for (bytes s = lineStart; s < lineEnd; s++) {
        u8 ch = (u8) source[s];
        if (inStr) {
            if (ch == (u8) '\\' && s + 1u < lineEnd) {
                s = s + 1u;
                continue;
            }
            if (ch == q)
                inStr = false;

            continue;
        }
        if (ch == (u8) '"' || ch == (u8) '\'') {
            inStr = true;
            q = ch;
            continue;
        }
        if (ch == (u8) '/' && s + 1u < lineEnd &&
            (source[s + 1u] == '/' || source[s + 1u] == '*')) {
            end = s;
            break;
        }
    }
    while (end > lineStart &&
           (source[end - 1u] == ' ' || source[end - 1u] == '\t' || source[end - 1u] == '\r')) {
        end = end - 1u;
    }
    return end > lineStart ? (u8) source[end - 1u] : 0u;
}

static bool BracketLexer_endsWithBackslash(string source, bytes lineStart, bytes lineEnd)
{
    bytes end = lineEnd;
    while (end > lineStart &&
           (source[end - 1u] == ' ' || source[end - 1u] == '\t' || source[end - 1u] == '\r')) {
        end = end - 1u;
    }
    return end > lineStart && source[end - 1u] == '\\';
}

static u8 BracketLexer_nextCodeChar(string source, bytes pos, bytes length)
{
    bytes s = pos;
    while (s < length) {
        u8 ch = (u8) source[s];
        if (ch == (u8) ' ' || ch == (u8) '\t' || ch == (u8) '\r' || ch == (u8) '\n') {
            s = s + 1u;
            continue;
        }
        return ch;
    }
    return 0u;
}

static bool BracketLexer_checkCondition(GrammarReport *gram, ParseLangId lang,
                                        ParseLocation loc, string source,
                                        bytes afterKw, bytes lineEnd, bool isForLoop)
{
    bytes open = BracketLexer_skipSpaces(source, afterKw, lineEnd);
    if (open >= lineEnd || source[open] != '(')
        return false;

    bytes close = open + 1u;
    u32 depth = 1u;
    while (close < lineEnd && depth > 0u) {
        if (source[close] == '(')
            depth = depth + 1u;
        else if (source[close] == ')')
            depth = depth - 1u;

        if (depth > 0u)
            close = close + 1u;
    }
    if (depth != 0u)
        return false;

    if (isForLoop) {
        bytes s = BracketLexer_skipSpaces(source, open + 1u, close);
        if (s < close && source[s] == ';') {
            s = BracketLexer_skipSpaces(source, s + 1u, close);
            if (s < close && source[s] == ';') {
                s = BracketLexer_skipSpaces(source, s + 1u, close);
                if (s == close)
                    return true;
            }
        }
        return false;
    }

    bool inStr = false;
    u8 q = 0u;
    for (bytes s = open + 1u; s < close; s++) {
        u8 ch = (u8) source[s];
        if (inStr) {
            if (ch == (u8) '\\' && s + 1u < close) {
                s = s + 1u;
                continue;
            }
            if (ch == q)
                inStr = false;

            continue;
        }
        if (ch == (u8) '"' || ch == (u8) '\'') {
            inStr = true;
            q = ch;
            continue;
        }
        if (ch == (u8) '=') {
            u8 prev = s > open + 1u ? (u8) source[s - 1u] : 0u;
            u8 next = s + 1u < close ? (u8) source[s + 1u] : 0u;
            if (prev != (u8) '=' && prev != (u8) '!' && prev != (u8) '<' &&
                prev != (u8) '>' && next != (u8) '=') {
                (discard) GrammarReport_emit(
                    gram, GRAMMAR_DIAG_ASSIGN_IN_CONDITION, GRAMMAR_TIER_HARD_BEHAVIOR, lang, loc,
                    "assignment '=' inside condition (did you mean '=='?)",
                    "replace '=' with '==' or wrap intentional assignment in extra parentheses");
                break;
            }
        }
    }

    bytes cStart = BracketLexer_skipSpaces(source, open + 1u, close);
    bytes cEnd = close;
    while (cEnd > cStart && (source[cEnd - 1u] == ' ' || source[cEnd - 1u] == '\t'))
        cEnd = cEnd - 1u;

    utf8 cond[PARSE_NAME_CAP];
    BracketLexer_copySlice(cond, PARSE_NAME_CAP, source + cStart, cEnd - cStart);
    return string_equals(cond, "true") || string_equals(cond, "1") || string_equals(cond, "YES");
}

static fn BracketLexer_checkAssignProse(const BracketLangSpec *spec, GrammarReport *gram,
                                        ParseLocation loc, string varName,
                                        string source, bytes afterEq, bytes lineEnd)
{
    BracketLangSpec cfg = *spec;
    bytes rhsStart = BracketLexer_skipSpaces(source, afterEq, lineEnd);
    bytes rhsEnd = rhsStart;
    while (rhsEnd < lineEnd && BracketLexer_isIdentCont((u8) source[rhsEnd]))
        rhsEnd = rhsEnd + 1u;

    if (rhsEnd == rhsStart)
        return;

    utf8 rhsIdent[PARSE_NAME_CAP];
    BracketLexer_copySlice(rhsIdent, PARSE_NAME_CAP, source + rhsStart, rhsEnd - rhsStart);
    if (!string_equals(rhsIdent, varName))
        return;

    bytes next = BracketLexer_skipSpaces(source, rhsEnd, lineEnd);
    if (next >= lineEnd || source[next] == ';') {
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_SELF_ASSIGNMENT, GRAMMAR_TIER_HARD_BEHAVIOR, cfg.lang, loc,
            "variable assigned to itself (no-op self-assignment)",
            "remove redundant self-assignment or fix target variable");
        return;
    }

    if (source[next] == '+' || source[next] == '-') {
        u8 op = (u8) source[next];
        bytes numStart = BracketLexer_skipSpaces(source, next + 1u, lineEnd);
        bytes numEnd = numStart;
        while (numEnd < lineEnd && BracketLexer_isIdentCont((u8) source[numEnd]))
            numEnd = numEnd + 1u;

        utf8 numTok[PARSE_NAME_CAP];
        BracketLexer_copySlice(numTok, PARSE_NAME_CAP, source + numStart, numEnd - numStart);
        bytes tail = BracketLexer_skipSpaces(source, numEnd, lineEnd);
        if (string_equals(numTok, "1") && (tail >= lineEnd || source[tail] == ';')) {
            string fix = cfg.hasIncrementOp
                ? (op == (u8) '+' ? "use x++ instead of x = x + 1" : "use x-- instead of x = x - 1")
                : (op == (u8) '+' ? "use x += 1 instead of x = x + 1" : "use x -= 1 instead of x = x - 1");
            (discard) GrammarReport_emit(
                gram, GRAMMAR_DIAG_VERBOSE_INCREMENT, GRAMMAR_TIER_SUGGESTIVE, cfg.lang, loc,
                "verbose self-increment/decrement expression", fix);
        }
    }
}

static fn BracketLexer_checkColRowSwap(GrammarReport *gram, ParseLangId lang,
                                       u32 fileId, u32 lineNum,
                                       string source, bytes lineStart, bytes lineEnd)
{
    bytes s = lineStart;
    while (s < lineEnd) {
        if (source[s] != '[') {
            s = s + 1u;
            continue;
        }
        bytes a0 = BracketLexer_skipSpaces(source, s + 1u, lineEnd);
        bytes a1 = a0;
        while (a1 < lineEnd && BracketLexer_isIdentCont((u8) source[a1]))
            a1 = a1 + 1u;

        bytes c1 = BracketLexer_skipSpaces(source, a1, lineEnd);
        if (c1 >= lineEnd || source[c1] != ']') {
            s = s + 1u;
            continue;
        }
        bytes o2 = BracketLexer_skipSpaces(source, c1 + 1u, lineEnd);
        if (o2 >= lineEnd || source[o2] != '[') {
            s = c1 + 1u;
            continue;
        }
        bytes b0 = BracketLexer_skipSpaces(source, o2 + 1u, lineEnd);
        bytes b1 = b0;
        while (b1 < lineEnd && BracketLexer_isIdentCont((u8) source[b1]))
            b1 = b1 + 1u;

        bytes c2 = BracketLexer_skipSpaces(source, b1, lineEnd);
        if (c2 < lineEnd && source[c2] == ']' && a1 > a0 && b1 > b0) {
            utf8 idxA[PARSE_NAME_CAP];
            utf8 idxB[PARSE_NAME_CAP];
            BracketLexer_copySlice(idxA, PARSE_NAME_CAP, source + a0, a1 - a0);
            BracketLexer_copySlice(idxB, PARSE_NAME_CAP, source + b0, b1 - b0);
            bool colRow = (string_equals(idxA, "col") && string_equals(idxB, "row")) ||
                          (string_equals(idxA, "column") && string_equals(idxB, "row")) ||
                          (string_equals(idxA, "x") && string_equals(idxB, "y"));
            if (colRow) {
                ParseLocation loc;
                loc.fileId = fileId;
                loc.line = lineNum;
                loc.column = (u32) (s - lineStart) + 1u;
                loc.byteStart = (u32) s;
                loc.byteEnd = (u32) (c2 + 1u);
                (discard) GrammarReport_emit(
                    gram, GRAMMAR_DIAG_COL_ROW_SWAP, GRAMMAR_TIER_SUGGESTIVE, lang, loc,
                    "possible column/row index swap ([col][row] or [x][y])",
                    "verify row-major order ([row][col] or [y][x])");
            }
            s = c2 + 1u;
            continue;
        }
        s = c1 + 1u;
    }
}

/**
 * Parses a C/C++/ObjC preprocessor directive (#include, #import, #define).
 * @param lang      owning ParseLangId
 * @param index     global project index
 * @param gram      per-file grammar report
 * @param outResult per-file highlight result
 * @param fileId    1-based file id
 * @param dirId     1-based directory id
 * @param source    source buffer
 * @param lineStart line start byte offset
 * @param lineEnd   line end byte offset
 * @param lineNum   1-based line number
 */
static fn BracketLexer_handlePreprocessor(ParseLangId lang, ParseProjectIndex *index,
                                          GrammarReport *gram, ParseFileResult *outResult,
                                          u32 fileId, u32 dirId, string source,
                                          bytes lineStart, bytes lineEnd, u32 lineNum)
{
    bytes p = BracketLexer_skipSpaces(source, lineStart, lineEnd);
    if (p >= lineEnd || source[p] != '#')
        return;

    bytes hashStart = p;
    p = BracketLexer_skipSpaces(source, p + 1u, lineEnd);
    bytes kwStart = p;
    while (p < lineEnd && BracketLexer_isIdentCont((u8) source[p]))
        p = p + 1u;

    utf8 dirWord[PARSE_NAME_CAP];
    BracketLexer_copySlice(dirWord, PARSE_NAME_CAP, source + kwStart, p - kwStart);
    (discard) ParseFileResult_addSpan(
        outResult, (u32) hashStart, (u32) p, lineNum, (u32) (hashStart - lineStart) + 1u, HL_KIND_DIRECTIVE);

    p = BracketLexer_skipSpaces(source, p, lineEnd);
    if (string_equals(dirWord, "include") || string_equals(dirWord, "import")) {
        bytes incStart = p;
        while (p < lineEnd && source[p] != '\r')
            p = p + 1u;

        if (p > incStart) {
            (discard) ParseFileResult_addSpan(
                outResult, (u32) incStart, (u32) p, lineNum, (u32) (incStart - lineStart) + 1u, HL_KIND_STRING);
            ParseMetaEntry meta;
            memset(&meta, 0, sizeof(ParseMetaEntry));
            meta.fileId = fileId;
            meta.dirId = dirId;
            meta.lang = lang;
            meta.kind = META_KIND_IMPORT;
            meta.flags = META_FLAG_PUBLIC;
            meta.loc.fileId = fileId;
            meta.loc.line = lineNum;
            meta.loc.column = (u32) (incStart - lineStart) + 1u;
            meta.loc.byteStart = (u32) incStart;
            meta.loc.byteEnd = (u32) p;
            BracketLexer_copySlice(meta.name, PARSE_NAME_CAP, source + incStart, p - incStart);
            (discard) ParseProjectIndex_addMeta(index, &meta);
        } else {
            ParseLocation ploc;
            ploc.fileId = fileId;
            ploc.line = lineNum;
            ploc.column = (u32) (hashStart - lineStart) + 1u;
            ploc.byteStart = (u32) hashStart;
            ploc.byteEnd = (u32) lineEnd;
            (discard) GrammarReport_emit(
                gram, GRAMMAR_DIAG_PREPROC_MALFORMED, GRAMMAR_TIER_HARD_COMPILE, lang, ploc,
                "preprocessor #include/#import missing header path",
                "provide \"header.h\" or <header.h>");
        }
        return;
    }

    if (string_equals(dirWord, "define")) {
        bytes mStart = p;
        while (p < lineEnd && BracketLexer_isIdentCont((u8) source[p]))
            p = p + 1u;

        if (p > mStart) {
            bool isFuncMacro = p < lineEnd && source[p] == '(';
            (discard) ParseFileResult_addSpan(
                outResult, (u32) mStart, (u32) p, lineNum, (u32) (mStart - lineStart) + 1u, HL_KIND_MACRO);
            ParseMetaEntry meta;
            memset(&meta, 0, sizeof(ParseMetaEntry));
            meta.fileId = fileId;
            meta.dirId = dirId;
            meta.lang = lang;
            meta.kind = isFuncMacro ? META_KIND_MACRO_FUNC : META_KIND_MACRO_VAR;
            meta.flags = META_FLAG_PUBLIC;
            meta.loc.fileId = fileId;
            meta.loc.line = lineNum;
            meta.loc.column = (u32) (mStart - lineStart) + 1u;
            meta.loc.byteStart = (u32) mStart;
            meta.loc.byteEnd = (u32) p;
            BracketLexer_copySlice(meta.name, PARSE_NAME_CAP, source + mStart, p - mStart);
            BracketLexer_copySlice(meta.signature, PARSE_SIG_CAP, source + p, lineEnd - p);
            (discard) ParseProjectIndex_addMeta(index, &meta);

            if (!isFuncMacro) {
                bool hasLower = false;
                for (bytes s = mStart; s < p; s++) {
                    if (source[s] >= 'a' && source[s] <= 'z') {
                        hasLower = true;
                        break;
                    }
                }
                if (hasLower) {
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_NAMING_STYLE, GRAMMAR_TIER_PROSE_GRAMMAR, lang, meta.loc,
                        "macro constant does not follow UPPER_SNAKE_CASE naming",
                        "rename macro constant to UPPER_SNAKE_CASE");
                }
            }
        } else {
            ParseLocation ploc;
            ploc.fileId = fileId;
            ploc.line = lineNum;
            ploc.column = (u32) (hashStart - lineStart) + 1u;
            ploc.byteStart = (u32) hashStart;
            ploc.byteEnd = (u32) lineEnd;
            (discard) GrammarReport_emit(
                gram, GRAMMAR_DIAG_PREPROC_MALFORMED, GRAMMAR_TIER_HARD_COMPILE, lang, ploc,
                "preprocessor #define missing macro identifier",
                "provide macro name after #define");
        }
    }
}

/**
 * Inspects a function/method parameter list for niche IDE metadata and
 * spec-driven grammar checks (varargs vs array, C-style arrays, const style).
 * @param spec      dialect specification
 * @param index     global project index
 * @param seq       per-file variable sequence tracker
 * @param gram      per-file grammar diagnostic report
 * @param fileId    1-based file id
 * @param dirId     1-based directory id
 * @param fnMetaId  enclosing function symbol id
 * @param source    source buffer
 * @param pStart    start offset after '('
 * @param pEnd      end offset before ')'
 * @param lineNum   1-based line number
 */
static fn BracketLexer_inspectParams(const BracketLangSpec *spec, ParseProjectIndex *index,
                                     ParseFileResult *outResult, VarSequence *seq, GrammarReport *gram,
                                     u32 fileId, u32 dirId, u32 fnMetaId, string source,
                                     bytes lineStart, bytes pStart, bytes pEnd, u32 lineNum)
{
    BracketLangSpec cfg = *spec;
    bytes cur = pStart;
    while (cur < pEnd) {
        bytes segStart = cur;
        while (cur < pEnd && source[cur] != ',')
            cur = cur + 1u;

        bytes segEnd = cur;
        bytes commaPos = (cur < pEnd && source[cur] == ',') ? cur : pEnd;
        if (cur < pEnd && source[cur] == ',')
            cur = cur + 1u;

        bytes a = BracketLexer_skipSpaces(source, segStart, segEnd);
        if (a >= segEnd) {
            if (commaPos < pEnd) {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) commaPos, (u32) (commaPos + 1u),
                    lineNum, (u32) (commaPos - lineStart) + 1u, HL_KIND_PUNCTUATION);
            }
            continue;
        }

        bool hasVarargs = false;
        bool hasArray = false;
        bool arrayAfterName = false;
        bool arrayHasSize = false;
        bool hasConst = false;
        bool isPtr = false;
        u32 identCount = 0u;
        utf8 lastWord[PARSE_NAME_CAP];
        utf8 typeWord[PARSE_NAME_CAP];
        bytes wordStarts[8u];
        bytes wordEnds[8u];
        bool wordIsKw[8u];
        u32 wordCount = 0u;
        memset(lastWord, 0, sizeof(lastWord));
        memset(typeWord, 0, sizeof(typeWord));

        bytes s = a;
        while (s < segEnd) {
            if (s + 2u < segEnd && source[s] == '.' && source[s + 1u] == '.' && source[s + 2u] == '.') {
                hasVarargs = true;
                s = s + 3u;
                continue;
            }
            if (source[s] == '[') {
                hasArray = true;
                if (identCount >= 2u)
                    arrayAfterName = true;

                bytes bScan = s + 1u;
                while (bScan < segEnd && source[bScan] != ']') {
                    if (source[bScan] != ' ' && source[bScan] != '\t')
                        arrayHasSize = true;

                    bScan = bScan + 1u;
                }
                s = bScan < segEnd ? bScan + 1u : segEnd;
                continue;
            }
            if (source[s] == '*') {
                isPtr = true;
                s = s + 1u;
                continue;
            }
            if (BracketLexer_isIdentStart((u8) source[s])) {
                bytes w0 = s;
                while (s < segEnd && BracketLexer_isIdentCont((u8) source[s]))
                    s = s + 1u;

                utf8 w[PARSE_NAME_CAP];
                BracketLexer_copySlice(w, PARSE_NAME_CAP, source + w0, s - w0);
                bool isKw = string_equals(w, "const") || string_equals(w, "params") ||
                            BracketLexer_inList(w, cfg.keywords, cfg.keywordCount);
                if (wordCount < 8u) {
                    wordStarts[wordCount] = w0;
                    wordEnds[wordCount] = s;
                    wordIsKw[wordCount] = isKw;
                    wordCount = wordCount + 1u;
                }
                if (string_equals(w, "const")) {
                    hasConst = true;
                } else if (string_equals(w, "params")) {
                    hasVarargs = true;
                } else {
                    if (lastWord[0] != 0)
                        BracketLexer_copySlice(typeWord, PARSE_NAME_CAP, lastWord, strlen(lastWord));

                    BracketLexer_copySlice(lastWord, PARSE_NAME_CAP, w, strlen(w));
                    identCount = identCount + 1u;
                }
                continue;
            }
            s = s + 1u;
        }

        bytes hs = a;
        u32 wi = 0u;
        u32 nonKwSeen = 0u;
        while (hs < segEnd) {
            if (wi < wordCount && hs == wordStarts[wi]) {
                ParseHighlightKind hk = HL_KIND_TYPE;
                if (wordIsKw[wi]) {
                    hk = HL_KIND_KEYWORD;
                } else {
                    nonKwSeen = nonKwSeen + 1u;
                    if (identCount >= 2u && nonKwSeen == identCount)
                        hk = HL_KIND_PARAMETER;
                    else
                        hk = HL_KIND_TYPE;
                }
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) wordStarts[wi], (u32) wordEnds[wi],
                    lineNum, (u32) (wordStarts[wi] - lineStart) + 1u, hk);
                hs = wordEnds[wi];
                wi = wi + 1u;
                continue;
            }
            u8 ch = (u8) source[hs];
            if (ch == (u8) '*' || ch == (u8) '&' || ch == (u8) '=') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) hs, (u32) (hs + 1u),
                    lineNum, (u32) (hs - lineStart) + 1u, HL_KIND_OPERATOR);
            } else if (ch == (u8) '[' || ch == (u8) ']' || ch == (u8) '.' || ch == (u8) ':') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) hs, (u32) (hs + 1u),
                    lineNum, (u32) (hs - lineStart) + 1u, HL_KIND_PUNCTUATION);
            }
            hs = hs + 1u;
        }
        if (commaPos < pEnd) {
            (discard) ParseFileResult_addSpan(
                outResult, (u32) commaPos, (u32) (commaPos + 1u),
                lineNum, (u32) (commaPos - lineStart) + 1u, HL_KIND_PUNCTUATION);
        }

        if (lastWord[0] == 0 || string_equals(lastWord, "void"))
            continue;

        u32 pFlags = META_FLAG_NONE;
        if (hasVarargs)
            pFlags = pFlags | META_FLAG_VARARGS;

        if (hasArray)
            pFlags = pFlags | META_FLAG_ARRAY_PARAM;

        if (hasConst)
            pFlags = pFlags | META_FLAG_CONST;
        else
            pFlags = pFlags | META_FLAG_NON_CONST_TYPE;

        ParseLocation loc;
        loc.fileId = fileId;
        loc.line = lineNum;
        loc.column = 1u;
        loc.byteStart = (u32) a;
        loc.byteEnd = (u32) segEnd;

        ParseMetaEntry pm;
        memset(&pm, 0, sizeof(ParseMetaEntry));
        pm.fileId = fileId;
        pm.dirId = dirId;
        pm.parentId = fnMetaId;
        pm.lang = cfg.lang;
        pm.kind = META_KIND_PARAMETER;
        pm.flags = pFlags;
        pm.loc = loc;
        BracketLexer_copySlice(pm.name, PARSE_NAME_CAP, lastWord, strlen(lastWord));
        BracketLexer_copySlice(pm.typeName, PARSE_NAME_CAP, typeWord, strlen(typeWord));
        (discard) ParseProjectIndex_addMeta(index, &pm);

        u32 vid = VarSequence_declareVar(
            seq, fnMetaId, lastWord, typeWord, loc, isPtr, false, false);
        (discard) VarSequence_recordEvent(seq, vid, 0u, SEQ_EV_INIT, loc, "");

        if (cfg.preferTypeSideArray && arrayAfterName) {
            (discard) GrammarReport_emit(
                gram, GRAMMAR_DIAG_JAVA_C_STYLE_ARRAY, GRAMMAR_TIER_SUGGESTIVE, cfg.lang, loc,
                "parameter places array brackets after name (T name[]) instead of on the type",
                "use T[] name instead of T name[]");
        }
        if (cfg.forbidArraySizeInDecl && arrayHasSize) {
            (discard) GrammarReport_emit(
                gram, GRAMMAR_DIAG_JAVA_ARRAY_SIZE_DECL, GRAMMAR_TIER_HARD_COMPILE, cfg.lang, loc,
                "array length is not allowed inside parameter declarator brackets",
                "remove size from brackets and use T[]");
        }
        if (cfg.hasJavaVarargs && hasArray && !hasVarargs) {
            (discard) GrammarReport_emit(
                gram, GRAMMAR_DIAG_VARARGS_VS_ARRAY, GRAMMAR_TIER_SUGGESTIVE, cfg.lang, loc,
                "parameter uses array syntax (T[]) where varargs (T...) may be preferred",
                "use T... for variable-arity parameter");
        }
        if (hasConst && isPtr) {
            (discard) GrammarReport_emit(
                gram, GRAMMAR_DIAG_CONST_TYPE_STYLE, GRAMMAR_TIER_SUGGESTIVE, cfg.lang, loc,
                "const-qualified pointer parameter detected",
                "prefer project type alias or non-const style if applicable");
        }
    }
}

/**
 * Parses a curly-brace language file (C/C23, C++, Objective-C, C#, Java, Rust)
 * into global metadata, variable sequencing, 4-tier grammar checks, and highlights.
 * @param spec      dialect specification
 * @param index     global project index
 * @param outResult per-file parse result
 * @param fileId    1-based file id
 * @param dirId     1-based directory id
 * @param source    source buffer
 * @param length    source length in bytes
 * @return true on success
 */
bool BracketLexer_parse(const BracketLangSpec *spec, ParseProjectIndex *index,
                        ParseFileResult *outResult, u32 fileId, u32 dirId,
                        string source, bytes length)
{
    if (!spec || !index || !outResult || !source)
        return false;

    BracketLangSpec cfg = *spec;
    ParseLangId lang = cfg.lang;
    VarSequence *seq = ParseFileResult_sequence(outResult);
    GrammarReport *gram = ParseFileResult_grammar(outResult);

    u32 braceDepth = 0u;
    u32 parenDepth = 0u;
    u32 bracketDepth = 0u;
    u32 activeTypeId = 0u;
    u32 activeTypeDepth = 0u;
    u32 activeFnId = 0u;
    u32 activeFnDepth = 0u;
    u32 objcOpenBlocks = 0u;
    ParseLocation lastObjcOpenLoc;
    ParseLocation lastParenLoc;
    ParseLocation lastBracketLoc;
    ParseLocation blockCommentLoc;
    memset(&lastObjcOpenLoc, 0, sizeof(ParseLocation));
    memset(&lastParenLoc, 0, sizeof(ParseLocation));
    memset(&lastBracketLoc, 0, sizeof(ParseLocation));
    memset(&blockCommentLoc, 0, sizeof(ParseLocation));

    bool inBlockComment = false;
    bool inDocComment = false;
    bool inPreprocCont = false;
    u32 pendingBranchDepths[16u];
    u32 pendingBranchCount = 0u;
    bool sawIfKeyword = false;

    bool pendingInfLoop = false;
    ParseLocation pendingInfLoopLoc;
    memset(&pendingInfLoopLoc, 0, sizeof(ParseLocation));
    u32 infLoopDepths[8u];
    bool infLoopHasExit[8u];
    ParseLocation infLoopLocs[8u];
    u32 infLoopCount = 0u;

    u32 lineNum = 1u;
    bytes i = 0u;

    while (i < length) {
        bytes lineStart = i;
        while (i < length && source[i] != '\n')
            i = i + 1u;

        bytes lineEnd = i;
        if (i < length && source[i] == '\n')
            i = i + 1u;

        bytes p = BracketLexer_skipSpaces(source, lineStart, lineEnd);
        if (p >= lineEnd) {
            lineNum = lineNum + 1u;
            continue;
        }

        bool lineIsMacroBody = inPreprocCont;
        if (!inBlockComment && cfg.hasPreprocessor && source[p] == '#') {
            BracketLexer_handlePreprocessor(lang, index, gram, outResult, fileId, dirId, source, lineStart, lineEnd, lineNum);
            inPreprocCont = BracketLexer_endsWithBackslash(source, lineStart, lineEnd);
            lineNum = lineNum + 1u;
            continue;
        }
        if (inPreprocCont)
            inPreprocCont = BracketLexer_endsWithBackslash(source, lineStart, lineEnd);

        if (!inBlockComment)
            BracketLexer_checkColRowSwap(gram, lang, fileId, lineNum, source, p, lineEnd);

        u32 modFlags = META_FLAG_NONE;
        ParseMetaKind pendingTypeDecl = META_KIND_UNKNOWN;
        bool sawTypeWord = false;
        bool sawPtrStar = false;
        bool sawTypedef = false;
        bool sawRustFn = false;
        bool sawRustLet = false;
        bool prevMemberOp = false;
        bool lineNeedsSemi = false;
        utf8 lastTypeWord[PARSE_NAME_CAP];
        utf8 prevIdent[PARSE_NAME_CAP];
        memset(lastTypeWord, 0, sizeof(lastTypeWord));
        memset(prevIdent, 0, sizeof(prevIdent));

        while (p < lineEnd) {
            if (inBlockComment) {
                bytes cStart = p;
                while (p + 1u < lineEnd) {
                    if (source[p] == '*' && source[p + 1u] == '/') {
                        p = p + 2u;
                        inBlockComment = false;
                        break;
                    }
                    p = p + 1u;
                }
                if (inBlockComment)
                    p = lineEnd;

                ParseLocation cloc;
                cloc.fileId = fileId;
                cloc.line = lineNum;
                cloc.column = (u32) (cStart - lineStart) + 1u;
                cloc.byteStart = (u32) cStart;
                cloc.byteEnd = (u32) p;
                GrammarReport_checkCommentSpelling(gram, lang, cloc, source + cStart, p - cStart);
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) cStart, (u32) p, lineNum, (u32) (cStart - lineStart) + 1u,
                    inDocComment ? HL_KIND_DOC_COMMENT : HL_KIND_COMMENT);
                if (!inBlockComment)
                    inDocComment = false;

                continue;
            }

            u8 c = (u8) source[p];
            if (c == (u8) ' ' || c == (u8) '\t' || c == (u8) '\r') {
                p = p + 1u;
                continue;
            }

            if (c == (u8) '/' && p + 1u < lineEnd && source[p + 1u] == '/') {
                ParseHighlightKind ck = HL_KIND_COMMENT;
                if (cfg.hasTripleSlashDoc && p + 2u < lineEnd && source[p + 2u] == '/')
                    ck = HL_KIND_DOC_COMMENT;

                ParseLocation cloc;
                cloc.fileId = fileId;
                cloc.line = lineNum;
                cloc.column = (u32) (p - lineStart) + 1u;
                cloc.byteStart = (u32) p;
                cloc.byteEnd = (u32) lineEnd;
                GrammarReport_checkCommentSpelling(gram, lang, cloc, source + p, lineEnd - p);
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) lineEnd, lineNum, (u32) (p - lineStart) + 1u, ck);
                break;
            }

            if (c == (u8) '/' && p + 1u < lineEnd && source[p + 1u] == '*') {
                bytes cStart = p;
                bool isDoc = (p + 2u < lineEnd && source[p + 2u] == '*' &&
                              (p + 3u >= lineEnd || source[p + 3u] != '/'));
                inBlockComment = true;
                inDocComment = isDoc;
                blockCommentLoc.fileId = fileId;
                blockCommentLoc.line = lineNum;
                blockCommentLoc.column = (u32) (cStart - lineStart) + 1u;
                blockCommentLoc.byteStart = (u32) cStart;
                blockCommentLoc.byteEnd = (u32) lineEnd;
                p = p + 2u;
                while (p + 1u < lineEnd) {
                    if (source[p] == '*' && source[p + 1u] == '/') {
                        p = p + 2u;
                        inBlockComment = false;
                        inDocComment = false;
                        break;
                    }
                    p = p + 1u;
                }
                if (inBlockComment)
                    p = lineEnd;

                GrammarReport_checkCommentSpelling(gram, lang, blockCommentLoc, source + cStart, p - cStart);
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) cStart, (u32) p, lineNum, (u32) (cStart - lineStart) + 1u,
                    isDoc ? HL_KIND_DOC_COMMENT : HL_KIND_COMMENT);
                continue;
            }

            if (c == (u8) ';' && p + 1u < lineEnd && source[p + 1u] == ';') {
                bytes aStart = p;
                p = p + 2u;
                while (p < lineEnd && BracketLexer_isIdentCont((u8) source[p]))
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) aStart, (u32) p, lineNum, (u32) (aStart - lineStart) + 1u, HL_KIND_ANNOTATION);
                continue;
            }

            if (c == (u8) '"' || (c == (u8) '\'' && !cfg.singleQuoteLifetimes)) {
                u8 q = c;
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
                } else {
                    ParseLocation sloc;
                    sloc.fileId = fileId;
                    sloc.line = lineNum;
                    sloc.column = (u32) (sStart - lineStart) + 1u;
                    sloc.byteStart = (u32) sStart;
                    sloc.byteEnd = (u32) lineEnd;
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_UNTERMINATED_STRING, GRAMMAR_TIER_HARD_COMPILE, lang, sloc,
                        "unterminated string or char literal", "add closing quote");
                }

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) sStart, (u32) p, lineNum, (u32) (sStart - lineStart) + 1u, HL_KIND_STRING);
                prevMemberOp = false;
                continue;
            }

            if (c == (u8) '(') {
                parenDepth = parenDepth + 1u;
                lastParenLoc.fileId = fileId;
                lastParenLoc.line = lineNum;
                lastParenLoc.column = (u32) (p - lineStart) + 1u;
                lastParenLoc.byteStart = (u32) p;
                lastParenLoc.byteEnd = (u32) (p + 1u);
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
                p = p + 1u;
                continue;
            }

            if (c == (u8) ')') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
                if (parenDepth > 0u) {
                    parenDepth = parenDepth - 1u;
                } else if (!lineIsMacroBody) {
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

            if (c == (u8) '@') {
                bytes atStart = p;
                p = p + 1u;
                bytes w0 = p;
                while (p < lineEnd && BracketLexer_isIdentCont((u8) source[p]))
                    p = p + 1u;

                utf8 atWord[PARSE_NAME_CAP];
                BracketLexer_copySlice(atWord, PARSE_NAME_CAP, source + w0, p - w0);
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) atStart, (u32) p, lineNum, (u32) (atStart - lineStart) + 1u,
                    cfg.hasObjcAt ? HL_KIND_KEYWORD : HL_KIND_ANNOTATION);

                if (cfg.hasObjcAt) {
                    if (string_equals(atWord, "interface") || string_equals(atWord, "implementation")) {
                        pendingTypeDecl = META_KIND_CLASS;
                        objcOpenBlocks = objcOpenBlocks + 1u;
                        lastObjcOpenLoc.fileId = fileId;
                        lastObjcOpenLoc.line = lineNum;
                        lastObjcOpenLoc.column = (u32) (atStart - lineStart) + 1u;
                        lastObjcOpenLoc.byteStart = (u32) atStart;
                        lastObjcOpenLoc.byteEnd = (u32) p;
                    } else if (string_equals(atWord, "protocol")) {
                        pendingTypeDecl = META_KIND_PROTOCOL;
                        objcOpenBlocks = objcOpenBlocks + 1u;
                        lastObjcOpenLoc.fileId = fileId;
                        lastObjcOpenLoc.line = lineNum;
                        lastObjcOpenLoc.column = (u32) (atStart - lineStart) + 1u;
                        lastObjcOpenLoc.byteStart = (u32) atStart;
                        lastObjcOpenLoc.byteEnd = (u32) p;
                    } else if (string_equals(atWord, "property")) {
                        pendingTypeDecl = META_KIND_PROPERTY;
                    } else if (string_equals(atWord, "optional")) {
                        modFlags = modFlags | META_FLAG_OBJC_OPTIONAL;
                    } else if (string_equals(atWord, "required")) {
                        modFlags = modFlags | META_FLAG_OBJC_REQUIRED;
                    } else if (string_equals(atWord, "end")) {
                        activeTypeId = 0u;
                        if (objcOpenBlocks > 0u) {
                            objcOpenBlocks = objcOpenBlocks - 1u;
                        } else {
                            ParseLocation eloc;
                            eloc.fileId = fileId;
                            eloc.line = lineNum;
                            eloc.column = (u32) (atStart - lineStart) + 1u;
                            eloc.byteStart = (u32) atStart;
                            eloc.byteEnd = (u32) p;
                            (discard) GrammarReport_emit(
                                gram, GRAMMAR_DIAG_OBJC_STRAY_END, GRAMMAR_TIER_HARD_COMPILE, lang, eloc,
                                "stray Objective-C @end without matching @interface/@protocol/@implementation",
                                "remove stray @end");
                        }
                    }
                } else if (string_equals(atWord, "Override")) {
                    modFlags = modFlags | META_FLAG_OVERRIDE;
                }
                continue;
            }

            if (c == (u8) '[' && cfg.forbidArraySizeInDecl && sawTypeWord) {
                bytes bStart = p;
                bytes bScan = p + 1u;
                bool hasInnerSize = false;
                while (bScan < lineEnd && source[bScan] != ']') {
                    if (source[bScan] != ' ' && source[bScan] != '\t')
                        hasInnerSize = true;

                    bScan = bScan + 1u;
                }
                if (hasInnerSize) {
                    ParseLocation gloc;
                    gloc.fileId = fileId;
                    gloc.line = lineNum;
                    gloc.column = (u32) (bStart - lineStart) + 1u;
                    gloc.byteStart = (u32) bStart;
                    gloc.byteEnd = (u32) (bScan < lineEnd ? bScan + 1u : lineEnd);
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_JAVA_ARRAY_SIZE_DECL, GRAMMAR_TIER_HARD_COMPILE, lang, gloc,
                        "array length is not allowed inside type declaration brackets",
                        "allocate length with new T[N] instead of T[N] name");
                }
                if (bScan >= lineEnd) {
                    ParseLocation bloc;
                    bloc.fileId = fileId;
                    bloc.line = lineNum;
                    bloc.column = (u32) (bStart - lineStart) + 1u;
                    bloc.byteStart = (u32) bStart;
                    bloc.byteEnd = (u32) lineEnd;
                    (discard) GrammarReport_emit(
                        gram, GRAMMAR_DIAG_UNBALANCED_BRACKETS, GRAMMAR_TIER_HARD_COMPILE, lang, bloc,
                        "unclosed '[' in array type declarator", "add closing ']'");
                }
                p = bScan < lineEnd ? bScan + 1u : lineEnd;
                continue;
            }

            if (c == (u8) '[') {
                bracketDepth = bracketDepth + 1u;
                lastBracketLoc.fileId = fileId;
                lastBracketLoc.line = lineNum;
                lastBracketLoc.column = (u32) (p - lineStart) + 1u;
                lastBracketLoc.byteStart = (u32) p;
                lastBracketLoc.byteEnd = (u32) (p + 1u);
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
                p = p + 1u;
                continue;
            }

            if (c == (u8) ']') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
                if (bracketDepth > 0u) {
                    bracketDepth = bracketDepth - 1u;
                } else if (!lineIsMacroBody) {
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

            if (c == (u8) '{') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
                braceDepth = braceDepth + 1u;
                if (pendingInfLoop && infLoopCount < 8u) {
                    infLoopDepths[infLoopCount] = braceDepth;
                    infLoopHasExit[infLoopCount] = false;
                    infLoopLocs[infLoopCount] = pendingInfLoopLoc;
                    infLoopCount = infLoopCount + 1u;
                    pendingInfLoop = false;
                }
                if (sawIfKeyword && activeFnId != 0u && pendingBranchCount < 16u) {
                    pendingBranchDepths[pendingBranchCount] = braceDepth;
                    pendingBranchCount = pendingBranchCount + 1u;
                    ParseLocation bloc;
                    memset(&bloc, 0, sizeof(ParseLocation));
                    bloc.fileId = fileId;
                    bloc.line = lineNum;
                    (discard) VarSequence_recordEvent(seq, 1u, 0u, SEQ_EV_BRANCH_PUSH, bloc, "");
                    sawIfKeyword = false;
                }
                p = p + 1u;
                continue;
            }

            if (c == (u8) '}') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
                if (braceDepth == 0u) {
                    if (!lineIsMacroBody) {
                        ParseLocation bloc;
                        bloc.fileId = fileId;
                        bloc.line = lineNum;
                        bloc.column = (u32) (p - lineStart) + 1u;
                        bloc.byteStart = (u32) p;
                        bloc.byteEnd = (u32) (p + 1u);
                        (discard) GrammarReport_emit(
                            gram, GRAMMAR_DIAG_UNBALANCED_BRACES, GRAMMAR_TIER_HARD_COMPILE, lang, bloc,
                            "unexpected '}' without matching '{'", "remove stray '}'");
                    }
                    p = p + 1u;
                    continue;
                }
                if (infLoopCount > 0u && infLoopDepths[infLoopCount - 1u] == braceDepth) {
                    infLoopCount = infLoopCount - 1u;
                    if (!infLoopHasExit[infLoopCount]) {
                        (discard) GrammarReport_emit(
                            gram, GRAMMAR_DIAG_INFINITE_LOOP_NO_BREAK, GRAMMAR_TIER_HARD_BEHAVIOR,
                            lang, infLoopLocs[infLoopCount],
                            "unconditional loop has no break, return, or exit statement",
                            "add a break/return exit condition or change loop predicate");
                    }
                }
                if (pendingBranchCount > 0u && pendingBranchDepths[pendingBranchCount - 1u] == braceDepth) {
                    pendingBranchCount = pendingBranchCount - 1u;
                    ParseLocation bloc;
                    memset(&bloc, 0, sizeof(ParseLocation));
                    bloc.fileId = fileId;
                    bloc.line = lineNum;
                    (discard) VarSequence_recordEvent(seq, 1u, 0u, SEQ_EV_BRANCH_POP, bloc, "");
                }
                if (activeFnId != 0u && braceDepth == activeFnDepth) {
                    u32 vc = VarSequence_varCount(seq);
                    ParseLocation eloc;
                    memset(&eloc, 0, sizeof(ParseLocation));
                    eloc.fileId = fileId;
                    eloc.line = lineNum;
                    for (u32 vi = 0u; vi < vc; vi++) {
                        const SeqVarNode *vn = VarSequence_varAt(seq, vi);
                        if (vn) {
                            SeqVarNode vCopy = *vn;
                            if (vCopy.scopeId == activeFnId)
                                (discard) VarSequence_recordEvent(seq, vCopy.varId, 0u, SEQ_EV_SCOPE_EXIT, eloc, "");
                        }
                    }
                    activeFnId = 0u;
                }
                if (activeTypeId != 0u && braceDepth == activeTypeDepth)
                    activeTypeId = 0u;

                braceDepth = braceDepth - 1u;
                p = p + 1u;
                continue;
            }

            if (c == (u8) '*') {
                sawPtrStar = true;
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_OPERATOR);
                p = p + 1u;
                continue;
            }

            if (c == (u8) '.') {
                prevMemberOp = true;
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
                p = p + 1u;
                continue;
            }

            if (c == (u8) '-' && p + 1u < lineEnd && source[p + 1u] == '>') {
                prevMemberOp = true;
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 2u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_OPERATOR);
                p = p + 2u;
                continue;
            }

            if (c >= (u8) '0' && c <= (u8) '9') {
                bytes nStart = p;
                while (p < lineEnd && (BracketLexer_isIdentCont((u8) source[p]) || source[p] == '.'))
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) nStart, (u32) p, lineNum, (u32) (nStart - lineStart) + 1u, HL_KIND_NUMBER);
                prevMemberOp = false;
                continue;
            }

            if (BracketLexer_isIdentStart(c)) {
                bytes wStart = p;
                while (p < lineEnd && BracketLexer_isIdentCont((u8) source[p]))
                    p = p + 1u;

                utf8 word[PARSE_NAME_CAP];
                BracketLexer_copySlice(word, PARSE_NAME_CAP, source + wStart, p - wStart);

                ParseLocation loc;
                loc.fileId = fileId;
                loc.line = lineNum;
                loc.column = (u32) (wStart - lineStart) + 1u;
                loc.byteStart = (u32) wStart;
                loc.byteEnd = (u32) p;

                if (pendingTypeDecl != META_KIND_UNKNOWN) {
                    ParseMetaEntry tm;
                    memset(&tm, 0, sizeof(ParseMetaEntry));
                    tm.fileId = fileId;
                    tm.dirId = dirId;
                    tm.lang = lang;
                    tm.kind = pendingTypeDecl;
                    tm.flags = (modFlags != META_FLAG_NONE) ? modFlags : META_FLAG_PUBLIC;
                    if (tm.kind == META_KIND_CLASS && (tm.flags & META_FLAG_ABSTRACT) != 0u)
                        tm.kind = META_KIND_ABSTRACT_CLASS;

                    if (tm.kind == META_KIND_PROPERTY)
                        tm.parentId = activeTypeId;

                    tm.loc = loc;
                    BracketLexer_copySlice(tm.name, PARSE_NAME_CAP, word, strlen(word));
                    u32 tid = ParseProjectIndex_addMeta(index, &tm);
                    if (cfg.pascalCaseTypes &&
                        (tm.kind == META_KIND_CLASS || tm.kind == META_KIND_ABSTRACT_CLASS ||
                         tm.kind == META_KIND_INTERFACE || tm.kind == META_KIND_PROTOCOL ||
                         tm.kind == META_KIND_TRAIT) &&
                        word[0] >= 'a' && word[0] <= 'z') {
                        (discard) GrammarReport_emit(
                            gram, GRAMMAR_DIAG_NAMING_STYLE, GRAMMAR_TIER_PROSE_GRAMMAR, lang, loc,
                            "type declaration should start with an uppercase letter (PascalCase)",
                            "capitalize the type name");
                    }
                    bool opensTypeBody = cfg.hasObjcAt &&
                        (tm.kind == META_KIND_CLASS || tm.kind == META_KIND_PROTOCOL);
                    if (!opensTypeBody && tm.kind != META_KIND_PROPERTY && tm.kind != META_KIND_IMPORT) {
                        for (bytes scan = p; scan < lineEnd; scan++) {
                            if (source[scan] == '{') {
                                opensTypeBody = true;
                                break;
                            }
                            if (source[scan] == ';')
                                break;
                        }
                    }
                    if (opensTypeBody) {
                        activeTypeId = tid;
                        activeTypeDepth = braceDepth + 1u;
                    }
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column,
                        tm.kind == META_KIND_PROPERTY ? HL_KIND_FIELD : HL_KIND_TYPE);
                    pendingTypeDecl = META_KIND_UNKNOWN;
                    BracketLexer_copySlice(prevIdent, PARSE_NAME_CAP, word, strlen(word));
                    prevMemberOp = false;
                    continue;
                }

                if (string_equals(word, "public") || string_equals(word, "pub")) {
                    modFlags = modFlags | META_FLAG_PUBLIC;
                } else if (string_equals(word, "private")) {
                    modFlags = modFlags | META_FLAG_PRIVATE;
                } else if (string_equals(word, "protected")) {
                    modFlags = modFlags | META_FLAG_PROTECTED;
                } else if (string_equals(word, "static")) {
                    modFlags = modFlags | META_FLAG_STATIC | META_FLAG_PRIVATE;
                } else if (string_equals(word, "const") || string_equals(word, "readonly")) {
                    modFlags = modFlags | META_FLAG_CONST;
                } else if (string_equals(word, "extern")) {
                    modFlags = modFlags | META_FLAG_EXTERN | META_FLAG_PUBLIC;
                } else if (string_equals(word, "abstract")) {
                    modFlags = modFlags | META_FLAG_ABSTRACT;
                } else if (string_equals(word, "virtual")) {
                    modFlags = modFlags | META_FLAG_VIRTUAL;
                } else if (string_equals(word, "override")) {
                    modFlags = modFlags | META_FLAG_OVERRIDE;
                } else if (string_equals(word, "final") || string_equals(word, "sealed")) {
                    modFlags = modFlags | META_FLAG_FINAL;
                } else if (string_equals(word, "mut")) {
                    modFlags = modFlags | META_FLAG_MUTABLE;
                } else if (string_equals(word, "if")) {
                    sawIfKeyword = true;
                    (discard) BracketLexer_checkCondition(gram, lang, loc, source, p, lineEnd, false);
                } else if (string_equals(word, "while")) {
                    if (BracketLexer_checkCondition(gram, lang, loc, source, p, lineEnd, false)) {
                        pendingInfLoop = true;
                        pendingInfLoopLoc = loc;
                    }
                } else if (string_equals(word, "for")) {
                    if (BracketLexer_checkCondition(gram, lang, loc, source, p, lineEnd, true)) {
                        pendingInfLoop = true;
                        pendingInfLoopLoc = loc;
                    }
                } else if (string_equals(word, "loop")) {
                    pendingInfLoop = true;
                    pendingInfLoopLoc = loc;
                } else if (string_equals(word, "break") || string_equals(word, "goto") || string_equals(word, "throw")) {
                    if (infLoopCount > 0u)
                        infLoopHasExit[infLoopCount - 1u] = true;
                } else if (string_equals(word, "else")) {
                    if (activeFnId != 0u)
                        (discard) VarSequence_recordEvent(seq, 1u, 0u, SEQ_EV_BRANCH_ELSE, loc, "");
                } else if (string_equals(word, "return")) {
                    if (infLoopCount > 0u)
                        infLoopHasExit[infLoopCount - 1u] = true;

                    if (activeFnId != 0u) {
                        lineNeedsSemi = true;
                        bytes rScan = BracketLexer_skipSpaces(source, p, lineEnd);
                        if (rScan < lineEnd && BracketLexer_isIdentStart((u8) source[rScan])) {
                            bytes rEnd = rScan;
                            while (rEnd < lineEnd && BracketLexer_isIdentCont((u8) source[rEnd]))
                                rEnd = rEnd + 1u;

                            utf8 retVar[PARSE_NAME_CAP];
                            BracketLexer_copySlice(retVar, PARSE_NAME_CAP, source + rScan, rEnd - rScan);
                            u32 rvid = VarSequence_findVar(seq, activeFnId, retVar);
                            if (rvid != 0u)
                                (discard) VarSequence_recordEvent(seq, rvid, 0u, SEQ_EV_ESCAPE, loc, "");
                        }
                        (discard) VarSequence_recordEvent(seq, 1u, 0u, SEQ_EV_EARLY_RETURN, loc, "");
                    }
                } else if (string_equals(word, "class")) {
                    pendingTypeDecl = META_KIND_CLASS;
                } else if (string_equals(word, "interface")) {
                    pendingTypeDecl = META_KIND_INTERFACE;
                } else if (string_equals(word, "trait")) {
                    pendingTypeDecl = META_KIND_TRAIT;
                } else if (string_equals(word, "struct")) {
                    pendingTypeDecl = META_KIND_STRUCT;
                } else if (string_equals(word, "union")) {
                    pendingTypeDecl = META_KIND_UNION;
                } else if (string_equals(word, "enum")) {
                    pendingTypeDecl = META_KIND_ENUM;
                } else if (string_equals(word, "namespace") || string_equals(word, "package") ||
                           string_equals(word, "mod")) {
                    pendingTypeDecl = META_KIND_NAMESPACE;
                } else if (string_equals(word, "import") || string_equals(word, "using") ||
                           string_equals(word, "use")) {
                    pendingTypeDecl = META_KIND_IMPORT;
                } else if (string_equals(word, "typedef")) {
                    sawTypedef = true;
                } else if (string_equals(word, "fn")) {
                    sawRustFn = true;
                } else if (string_equals(word, "let")) {
                    sawRustLet = true;
                }

                if (BracketLexer_inList(word, cfg.keywords, cfg.keywordCount)) {
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_KEYWORD);
                    prevMemberOp = false;
                    continue;
                }

                if (BracketLexer_inList(word, cfg.typeKeywords, cfg.typeKeywordCount)) {
                    if (parenDepth == 0u) {
                        sawTypeWord = true;
                        BracketLexer_copySlice(lastTypeWord, PARSE_NAME_CAP, word, strlen(word));
                    }
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_TYPE);
                    prevMemberOp = false;
                    continue;
                }

                bytes look = BracketLexer_skipSpaces(source, p, lineEnd);
                bool isMacroCall = cfg.hasRustMacros && look < lineEnd && source[look] == '!';
                bool isCall = look < lineEnd && source[look] == '(';
                bool isAssign = look < lineEnd && source[look] == '=' &&
                                (look + 1u >= lineEnd || source[look + 1u] != '=');

                if (isMacroCall) {
                    ParseUsageEntry mu;
                    memset(&mu, 0, sizeof(ParseUsageEntry));
                    mu.fileId = fileId;
                    mu.scopeId = activeFnId;
                    mu.kind = USAGE_KIND_MACRO_EXPAND;
                    mu.loc = loc;
                    BracketLexer_copySlice(mu.name, PARSE_NAME_CAP, word, strlen(word));
                    (discard) ParseProjectIndex_addUsage(index, &mu);
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_MACRO);
                    BracketLexer_copySlice(prevIdent, PARSE_NAME_CAP, word, strlen(word));
                    prevMemberOp = false;
                    continue;
                }

                if (sawTypedef && look < lineEnd && source[look] == ';') {
                    ParseMetaEntry td;
                    memset(&td, 0, sizeof(ParseMetaEntry));
                    td.fileId = fileId;
                    td.dirId = dirId;
                    td.lang = lang;
                    td.kind = META_KIND_TYPEDEF;
                    td.flags = META_FLAG_PUBLIC;
                    td.loc = loc;
                    BracketLexer_copySlice(td.name, PARSE_NAME_CAP, word, strlen(word));
                    BracketLexer_copySlice(td.typeName, PARSE_NAME_CAP, lastTypeWord, strlen(lastTypeWord));
                    (discard) ParseProjectIndex_addMeta(index, &td);
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_TYPE);
                    sawTypedef = false;
                    continue;
                }

                if (isCall && activeFnId == 0u && (sawTypeWord || sawRustFn || (modFlags != META_FLAG_NONE))) {
                    bytes closeParen = look + 1u;
                    u32 pNest = 1u;
                    while (closeParen < lineEnd && pNest > 0u) {
                        if (source[closeParen] == '(')
                            pNest = pNest + 1u;
                        else if (source[closeParen] == ')')
                            pNest = pNest - 1u;

                        if (pNest > 0u)
                            closeParen = closeParen + 1u;
                    }

                    ParseMetaEntry fm;
                    memset(&fm, 0, sizeof(ParseMetaEntry));
                    fm.fileId = fileId;
                    fm.dirId = dirId;
                    fm.parentId = activeTypeId;
                    fm.lang = lang;
                    if ((modFlags & META_FLAG_ABSTRACT) != 0u)
                        fm.kind = META_KIND_ABSTRACT_METHOD;
                    else if (activeTypeId != 0u)
                        fm.kind = META_KIND_METHOD;
                    else
                        fm.kind = META_KIND_FUNCTION;

                    fm.flags = (modFlags != META_FLAG_NONE) ? modFlags : META_FLAG_PUBLIC;
                    fm.loc = loc;
                    BracketLexer_copySlice(fm.name, PARSE_NAME_CAP, word, strlen(word));
                    BracketLexer_copySlice(fm.typeName, PARSE_NAME_CAP, lastTypeWord, strlen(lastTypeWord));
                    if (pNest == 0u && closeParen > look + 1u)
                        BracketLexer_copySlice(fm.signature, PARSE_SIG_CAP, source + look + 1u, closeParen - (look + 1u));

                    u32 fid = ParseProjectIndex_addMeta(index, &fm);
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_FUNCTION);
                    (discard) ParseFileResult_addSpan(
                        outResult, (u32) look, (u32) (look + 1u), lineNum, (u32) (look - lineStart) + 1u, HL_KIND_PUNCTUATION);

                    if (pNest == 0u) {
                        bytes afterParen = BracketLexer_skipSpaces(source, closeParen + 1u, lineEnd);
                        bool isProto = false;
                        for (bytes scan = afterParen; scan < lineEnd; scan++) {
                            if (source[scan] == '{')
                                break;

                            if (source[scan] == ';') {
                                isProto = true;
                                break;
                            }
                        }
                        if (!isProto && (fm.flags & META_FLAG_ABSTRACT) == 0u) {
                            activeFnId = fid;
                            activeFnDepth = braceDepth + 1u;
                        }
                        BracketLexer_inspectParams(spec, index, outResult, seq, gram, fileId, dirId, fid,
                                                   source, lineStart, look + 1u, closeParen, lineNum);
                        (discard) ParseFileResult_addSpan(
                            outResult, (u32) closeParen, (u32) (closeParen + 1u),
                            lineNum, (u32) (closeParen - lineStart) + 1u, HL_KIND_PUNCTUATION);
                        p = closeParen + 1u;
                    } else {
                        parenDepth = parenDepth + 1u;
                        lastParenLoc.fileId = fileId;
                        lastParenLoc.line = lineNum;
                        lastParenLoc.column = (u32) (look - lineStart) + 1u;
                        lastParenLoc.byteStart = (u32) look;
                        lastParenLoc.byteEnd = (u32) (look + 1u);
                        if ((fm.flags & META_FLAG_ABSTRACT) == 0u) {
                            activeFnId = fid;
                            activeFnDepth = braceDepth + 1u;
                        }
                        p = look + 1u;
                    }
                    sawTypeWord = false;
                    sawRustFn = false;
                    continue;
                }

                if (isCall) {
                    ParseUsageEntry cu;
                    memset(&cu, 0, sizeof(ParseUsageEntry));
                    cu.fileId = fileId;
                    cu.scopeId = activeFnId;
                    cu.kind = USAGE_KIND_CALL;
                    cu.loc = loc;
                    BracketLexer_copySlice(cu.name, PARSE_NAME_CAP, word, strlen(word));
                    if (prevMemberOp)
                        BracketLexer_copySlice(cu.ownerName, PARSE_NAME_CAP, prevIdent, strlen(prevIdent));

                    (discard) ParseProjectIndex_addUsage(index, &cu);
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column,
                        prevMemberOp ? HL_KIND_METHOD : HL_KIND_FUNCTION);

                    if (cfg.hasManualMemory && activeFnId != 0u &&
                        BracketLexer_inList(word, cfg.freeFuncs, cfg.freeFuncCount)) {
                        bytes scan = look + 1u;
                        u32 argDepth = 1u;
                        utf8 argName[PARSE_NAME_CAP];
                        memset(argName, 0, sizeof(argName));
                        while (scan < lineEnd && argDepth > 0u) {
                            if (source[scan] == '(') {
                                argDepth = argDepth + 1u;
                                scan = scan + 1u;
                                continue;
                            }
                            if (source[scan] == ')') {
                                argDepth = argDepth - 1u;
                                scan = scan + 1u;
                                continue;
                            }
                            if (argDepth == 1u && BracketLexer_isIdentStart((u8) source[scan])) {
                                bytes a0 = scan;
                                while (scan < lineEnd && BracketLexer_isIdentCont((u8) source[scan]))
                                    scan = scan + 1u;

                                BracketLexer_copySlice(argName, PARSE_NAME_CAP, source + a0, scan - a0);
                                continue;
                            }
                            scan = scan + 1u;
                        }

                        if (argName[0] != 0) {
                            u32 fvid = VarSequence_findVar(seq, activeFnId, argName);
                            if (fvid != 0u) {
                                (discard) VarSequence_recordEvent(seq, fvid, 0u, SEQ_EV_FREE, loc, word);
                                ParseUsageEntry fu;
                                memset(&fu, 0, sizeof(ParseUsageEntry));
                                fu.fileId = fileId;
                                fu.scopeId = activeFnId;
                                fu.kind = USAGE_KIND_FREE;
                                fu.loc = loc;
                                BracketLexer_copySlice(fu.name, PARSE_NAME_CAP, argName, strlen(argName));
                                (discard) ParseProjectIndex_addUsage(index, &fu);
                            }
                        }
                        p = scan;
                    }

                    BracketLexer_copySlice(prevIdent, PARSE_NAME_CAP, word, strlen(word));
                    prevMemberOp = false;
                    continue;
                }

                if (prevMemberOp) {
                    ParseUsageEntry fu;
                    memset(&fu, 0, sizeof(ParseUsageEntry));
                    fu.fileId = fileId;
                    fu.scopeId = activeFnId;
                    fu.kind = USAGE_KIND_FIELD_ACCESS;
                    fu.loc = loc;
                    BracketLexer_copySlice(fu.name, PARSE_NAME_CAP, word, strlen(word));
                    BracketLexer_copySlice(fu.ownerName, PARSE_NAME_CAP, prevIdent, strlen(prevIdent));
                    (discard) ParseProjectIndex_addUsage(index, &fu);
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_FIELD);

                    if (activeFnId != 0u && prevIdent[0] != 0) {
                        u32 ovar = VarSequence_findVar(seq, activeFnId, prevIdent);
                        if (ovar != 0u) {
                            (discard) VarSequence_recordEvent(
                                seq, ovar, 0u, isAssign ? SEQ_EV_FIELD_WRITE : SEQ_EV_FIELD_READ, loc, word);
                        }
                    }

                    BracketLexer_copySlice(prevIdent, PARSE_NAME_CAP, word, strlen(word));
                    prevMemberOp = false;
                    continue;
                }

                if (sawTypeWord || sawRustLet) {
                    if (activeFnId != 0u)
                        lineNeedsSemi = true;

                    if (cfg.preferTypeSideArray && look < lineEnd && source[look] == '[') {
                        bytes bScan = look + 1u;
                        bool hasInnerSize = false;
                        while (bScan < lineEnd && source[bScan] != ']') {
                            if (source[bScan] != ' ' && source[bScan] != '\t')
                                hasInnerSize = true;

                            bScan = bScan + 1u;
                        }
                        (discard) GrammarReport_emit(
                            gram, GRAMMAR_DIAG_JAVA_C_STYLE_ARRAY, GRAMMAR_TIER_SUGGESTIVE, lang, loc,
                            "C-style array brackets after variable name (T name[])",
                            "use T[] name instead of T name[]");
                        if (cfg.forbidArraySizeInDecl && hasInnerSize) {
                            (discard) GrammarReport_emit(
                                gram, GRAMMAR_DIAG_JAVA_ARRAY_SIZE_DECL, GRAMMAR_TIER_HARD_COMPILE, lang, loc,
                                "array length is not allowed inside variable declarator brackets",
                                "use T[] name = new T[N];");
                        }
                    }

                    bool isStatic = (modFlags & META_FLAG_STATIC) != 0u;
                    bool isGlobal = activeFnId == 0u && activeTypeId == 0u;
                    ParseMetaKind vKind = META_KIND_LOCAL_VAR;
                    if (activeTypeId != 0u && activeFnId == 0u)
                        vKind = META_KIND_FIELD;
                    else if (isStatic)
                        vKind = META_KIND_STATIC_VAR;
                    else if (isGlobal)
                        vKind = META_KIND_GLOBAL_VAR;

                    ParseMetaEntry vm;
                    memset(&vm, 0, sizeof(ParseMetaEntry));
                    vm.fileId = fileId;
                    vm.dirId = dirId;
                    vm.parentId = activeFnId != 0u ? activeFnId : activeTypeId;
                    vm.lang = lang;
                    vm.kind = vKind;
                    vm.flags = modFlags != META_FLAG_NONE ? modFlags : (isGlobal ? META_FLAG_PUBLIC : META_FLAG_PRIVATE);
                    vm.loc = loc;
                    BracketLexer_copySlice(vm.name, PARSE_NAME_CAP, word, strlen(word));
                    BracketLexer_copySlice(vm.typeName, PARSE_NAME_CAP, lastTypeWord, strlen(lastTypeWord));
                    (discard) ParseProjectIndex_addMeta(index, &vm);

                    u32 vid = VarSequence_declareVar(
                        seq, activeFnId, word, lastTypeWord, loc, sawPtrStar, isStatic, isGlobal);
                    if (isAssign) {
                        bytes rhsStart = BracketLexer_skipSpaces(source, look + 1u, lineEnd);
                        bytes rhsEnd = rhsStart;
                        while (rhsEnd < lineEnd && BracketLexer_isIdentCont((u8) source[rhsEnd]))
                            rhsEnd = rhsEnd + 1u;

                        utf8 rhsWord[PARSE_NAME_CAP];
                        BracketLexer_copySlice(rhsWord, PARSE_NAME_CAP, source + rhsStart, rhsEnd - rhsStart);
                        if (cfg.hasManualMemory && BracketLexer_inList(rhsWord, cfg.allocFuncs, cfg.allocFuncCount)) {
                            (discard) VarSequence_recordEvent(seq, vid, 0u, SEQ_EV_ALLOC, loc, rhsWord);
                        } else {
                            u32 srcVar = VarSequence_findVar(seq, activeFnId, rhsWord);
                            if (srcVar != 0u && sawPtrStar)
                                (discard) VarSequence_recordEvent(seq, vid, srcVar, SEQ_EV_ALIAS, loc, rhsWord);
                            else
                                (discard) VarSequence_recordEvent(seq, vid, 0u, SEQ_EV_INIT, loc, rhsWord);
                        }
                    }

                    ParseHighlightKind vhl = HL_KIND_VARIABLE;
                    if (vKind == META_KIND_FIELD)
                        vhl = HL_KIND_FIELD;
                    else if (isStatic)
                        vhl = HL_KIND_STATIC_VAR;
                    else if (isGlobal)
                        vhl = HL_KIND_GLOBAL_VAR;

                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, vhl);
                    sawTypeWord = false;
                    sawPtrStar = false;
                    sawRustLet = false;
                    BracketLexer_copySlice(prevIdent, PARSE_NAME_CAP, word, strlen(word));
                    continue;
                }

                u32 existingVar = VarSequence_findVar(seq, activeFnId, word);
                if (existingVar != 0u && isAssign) {
                    BracketLexer_checkAssignProse(spec, gram, loc, word, source, look + 1u, lineEnd);
                    bytes rhsStart = BracketLexer_skipSpaces(source, look + 1u, lineEnd);
                    bytes rhsEnd = rhsStart;
                    while (rhsEnd < lineEnd && BracketLexer_isIdentCont((u8) source[rhsEnd]))
                        rhsEnd = rhsEnd + 1u;

                    utf8 rhsWord[PARSE_NAME_CAP];
                    BracketLexer_copySlice(rhsWord, PARSE_NAME_CAP, source + rhsStart, rhsEnd - rhsStart);
                    (discard) VarSequence_recordEvent(seq, existingVar, 0u, SEQ_EV_REASSIGN, loc, rhsWord);
                    ParseUsageEntry ru;
                    memset(&ru, 0, sizeof(ParseUsageEntry));
                    ru.fileId = fileId;
                    ru.scopeId = activeFnId;
                    ru.kind = USAGE_KIND_REREF;
                    ru.loc = loc;
                    BracketLexer_copySlice(ru.name, PARSE_NAME_CAP, word, strlen(word));
                    (discard) ParseProjectIndex_addUsage(index, &ru);
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_VARIABLE_REREF);
                } else if (existingVar != 0u) {
                    (discard) VarSequence_recordEvent(seq, existingVar, 0u, SEQ_EV_READ, loc, "");
                    ParseUsageEntry ru;
                    memset(&ru, 0, sizeof(ParseUsageEntry));
                    ru.fileId = fileId;
                    ru.scopeId = activeFnId;
                    ru.kind = USAGE_KIND_READ;
                    ru.loc = loc;
                    BracketLexer_copySlice(ru.name, PARSE_NAME_CAP, word, strlen(word));
                    (discard) ParseProjectIndex_addUsage(index, &ru);
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_VARIABLE);
                } else if (word[0] >= 'A' && word[0] <= 'Z') {
                    if (parenDepth == 0u) {
                        sawTypeWord = true;
                        BracketLexer_copySlice(lastTypeWord, PARSE_NAME_CAP, word, strlen(word));
                    }
                    ParseUsageEntry tu;
                    memset(&tu, 0, sizeof(ParseUsageEntry));
                    tu.fileId = fileId;
                    tu.scopeId = activeFnId;
                    tu.kind = USAGE_KIND_TYPE_REF;
                    tu.loc = loc;
                    BracketLexer_copySlice(tu.name, PARSE_NAME_CAP, word, strlen(word));
                    (discard) ParseProjectIndex_addUsage(index, &tu);
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_TYPE);
                } else {
                    (discard) ParseFileResult_addSpan(
                        outResult, loc.byteStart, loc.byteEnd, loc.line, loc.column, HL_KIND_VARIABLE);
                }

                BracketLexer_copySlice(prevIdent, PARSE_NAME_CAP, word, strlen(word));
                prevMemberOp = false;
                continue;
            }

            if (c == (u8) ';' || c == (u8) ',' || c == (u8) ':') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
            } else if (c == (u8) '=' || c == (u8) '+' || c == (u8) '-' || c == (u8) '/' ||
                       c == (u8) '%' || c == (u8) '!' || c == (u8) '<' || c == (u8) '>' ||
                       c == (u8) '&' || c == (u8) '|' || c == (u8) '^' || c == (u8) '~' || c == (u8) '?') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_OPERATOR);
            }
            prevMemberOp = false;
            p = p + 1u;
        }

        if (lineNeedsSemi && !inBlockComment && !lineIsMacroBody && parenDepth == 0u && bracketDepth == 0u) {
            u8 lastCh = BracketLexer_lastCodeChar(source, lineStart, lineEnd);
            u8 nextCh = BracketLexer_nextCodeChar(source, i, length);
            bool endsContinuation = (lastCh == 0u || lastCh == (u8) ';' || lastCh == (u8) '{' ||
                lastCh == (u8) '}' || lastCh == (u8) ',' || lastCh == (u8) '(' ||
                lastCh == (u8) '[' || lastCh == (u8) ':' || lastCh == (u8) '\\' ||
                lastCh == (u8) '=' || lastCh == (u8) '+' || lastCh == (u8) '-' ||
                lastCh == (u8) '*' || lastCh == (u8) '/' || lastCh == (u8) '%' ||
                lastCh == (u8) '&' || lastCh == (u8) '|' || lastCh == (u8) '^' ||
                lastCh == (u8) '?' || lastCh == (u8) '!' || lastCh == (u8) '<' ||
                lastCh == (u8) '>' || lastCh == (u8) '.');
            bool nextContinues = (nextCh == (u8) '&' || nextCh == (u8) '|' ||
                nextCh == (u8) '?' || nextCh == (u8) ':' || nextCh == (u8) '+' ||
                nextCh == (u8) '-' || nextCh == (u8) '*' || nextCh == (u8) '/' ||
                nextCh == (u8) '%' || nextCh == (u8) '=' || nextCh == (u8) '!' ||
                nextCh == (u8) '<' || nextCh == (u8) '>' || nextCh == (u8) '.' ||
                nextCh == (u8) ')' || nextCh == (u8) ']' || nextCh == (u8) ',' ||
                nextCh == (u8) ';' || nextCh == (u8) '"');
            if (!endsContinuation && !nextContinues) {
                ParseLocation sloc;
                sloc.fileId = fileId;
                sloc.line = lineNum;
                sloc.column = (u32) (lineEnd - lineStart) + 1u;
                sloc.byteStart = (u32) lineStart;
                sloc.byteEnd = (u32) lineEnd;
                (discard) GrammarReport_emit(
                    gram, GRAMMAR_DIAG_MISSING_SEMICOLON, GRAMMAR_TIER_HARD_COMPILE, lang, sloc,
                    "statement appears to be missing a terminating ';'",
                    "add ';' at end of statement");
            }
        }

        lineNum = lineNum + 1u;
    }

    if (inBlockComment) {
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_UNTERMINATED_COMMENT, GRAMMAR_TIER_HARD_COMPILE, lang, blockCommentLoc,
            "unterminated block comment at end of file", "close block comment");
    }
    if (cfg.hasObjcAt && objcOpenBlocks > 0u) {
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_OBJC_UNCLOSED_BLOCK, GRAMMAR_TIER_HARD_COMPILE, lang, lastObjcOpenLoc,
            "Objective-C @interface/@protocol/@implementation missing closing @end",
            "add @end");
    }
    if (braceDepth > 0u) {
        ParseLocation eofLoc;
        memset(&eofLoc, 0, sizeof(ParseLocation));
        eofLoc.fileId = fileId;
        eofLoc.line = lineNum > 1u ? lineNum - 1u : 1u;
        eofLoc.column = 1u;
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_UNBALANCED_BRACES, GRAMMAR_TIER_HARD_COMPILE, lang, eofLoc,
            "unclosed '{' block at end of file",
            "add matching '}'");
    }
    if (parenDepth > 0u) {
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_UNBALANCED_PARENS, GRAMMAR_TIER_HARD_COMPILE, lang, lastParenLoc,
            "unclosed '(' at end of file",
            "add matching ')'");
    }
    if (bracketDepth > 0u) {
        (discard) GrammarReport_emit(
            gram, GRAMMAR_DIAG_UNBALANCED_BRACKETS, GRAMMAR_TIER_HARD_COMPILE, lang, lastBracketLoc,
            "unclosed '[' at end of file",
            "add matching ']'");
    }

    return true;
}
