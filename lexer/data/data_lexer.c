#include "vex.h"
#include "lexer/data/data_lexer.h"
#include "re/primitive/vex-string.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: DataLexer
 * ============================================================================
 * Structured data, stylesheet, query, and assembly lexer family (lexer/data/)
 * covering JSON/JSONC, CSS/SCSS/Less, SQL/SQLite, .env, CSV/TSV/SSV, and
 * Assembly (.s/.asm). Every token, key, register, delimiter, and operator
 * emits an ordered ParseHighlightSpan so all themes apply uniformly.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: DataLexer (lexer/data/data_lexer.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   DataLexer_parseJson      parses JSON and JSONC
 * public   DataLexer_parseCss       parses CSS/SCSS/Less (standalone & in HTML)
 * public   DataLexer_parseSql       parses SQL / SQLite queries
 * public   DataLexer_parseEnv       parses .env KEY=VALUE configs
 * public   DataLexer_parseCsv       parses CSV / TSV / SSV tables
 * public   DataLexer_parseAssembly  parses x86/ARM64 assembly files
 * ============================================================================
 */

static bool DataLexer_isIdentStart(u8 c)
{
    return (c >= (u8) 'a' && c <= (u8) 'z') ||
           (c >= (u8) 'A' && c <= (u8) 'Z') ||
           c == (u8) '_';
}

static bool DataLexer_isIdentCont(u8 c)
{
    return DataLexer_isIdentStart(c) || (c >= (u8) '0' && c <= (u8) '9');
}

static bool DataLexer_eqI(string a, bytes aLen, string b)
{
    bytes bLen = strlen(b);
    if (aLen != bLen)
        return false;

    for (bytes i = 0u; i < aLen; i++) {
        u8 ca = (u8) a[i];
        u8 cb = (u8) b[i];
        if (ca >= (u8) 'A' && ca <= (u8) 'Z')
            ca = (u8) (ca + 32u);

        if (cb >= (u8) 'A' && cb <= (u8) 'Z')
            cb = (u8) (cb + 32u);

        if (ca != cb)
            return false;
    }
    return true;
}

bool DataLexer_parseJson(ParseProjectIndex *index, ParseFileResult *outResult,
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

        bytes p = lineStart;
        while (p < lineEnd) {
            u8 c = (u8) source[p];
            if (c == (u8) ' ' || c == (u8) '\t' || c == (u8) '\r') {
                p = p + 1u;
                continue;
            }
            if (c == (u8) '/' && p + 1u < lineEnd && source[p + 1u] == '/') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) lineEnd, lineNum, (u32) (p - lineStart) + 1u, HL_KIND_COMMENT);
                break;
            }
            if (c == (u8) '"') {
                bytes sStart = p;
                p = p + 1u;
                while (p < lineEnd && source[p] != '"') {
                    if (source[p] == '\\' && p + 1u < lineEnd)
                        p = p + 2u;
                    else
                        p = p + 1u;
                }
                if (p < lineEnd)
                    p = p + 1u;

                bytes after = p;
                while (after < lineEnd && (source[after] == ' ' || source[after] == '\t'))
                    after = after + 1u;

                ParseHighlightKind kind = (after < lineEnd && source[after] == ':')
                    ? HL_KIND_KEY
                    : HL_KIND_STRING;
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) sStart, (u32) p, lineNum, (u32) (sStart - lineStart) + 1u, kind);
                continue;
            }
            if ((c >= (u8) '0' && c <= (u8) '9') ||
                (c == (u8) '-' && p + 1u < lineEnd && source[p + 1u] >= '0' && source[p + 1u] <= '9')) {
                bytes nStart = p;
                p = p + 1u;
                while (p < lineEnd && ((source[p] >= '0' && source[p] <= '9') ||
                       source[p] == '.' || source[p] == 'e' || source[p] == 'E' ||
                       source[p] == '+' || source[p] == '-')) {
                    p = p + 1u;
                }
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) nStart, (u32) p, lineNum, (u32) (nStart - lineStart) + 1u, HL_KIND_NUMBER);
                continue;
            }
            if (DataLexer_isIdentStart(c)) {
                bytes wStart = p;
                while (p < lineEnd && DataLexer_isIdentCont((u8) source[p]))
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) wStart, (u32) p, lineNum, (u32) (wStart - lineStart) + 1u, HL_KIND_KEYWORD);
                continue;
            }
            if (c == (u8) '{' || c == (u8) '}' || c == (u8) '[' || c == (u8) ']' ||
                c == (u8) ':' || c == (u8) ',') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
            }
            p = p + 1u;
        }
        lineNum = lineNum + 1u;
    }
    return true;
}

bool DataLexer_parseCss(ParseProjectIndex *index, ParseFileResult *outResult,
                        u32 fileId, u32 dirId, string source, bytes length)
{
    (discard) index;
    (discard) fileId;
    (discard) dirId;
    if (!outResult || !source)
        return false;

    bool inBlockComment = false;
    u32 braceDepth = 0u;
    u32 lineNum = 1u;
    bytes i = 0u;

    while (i < length) {
        bytes lineStart = i;
        while (i < length && source[i] != '\n')
            i = i + 1u;

        bytes lineEnd = i;
        if (i < length && source[i] == '\n')
            i = i + 1u;

        bytes p = lineStart;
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

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) cStart, (u32) p, lineNum, (u32) (cStart - lineStart) + 1u, HL_KIND_COMMENT);
                continue;
            }

            u8 c = (u8) source[p];
            if (c == (u8) ' ' || c == (u8) '\t' || c == (u8) '\r') {
                p = p + 1u;
                continue;
            }
            if (c == (u8) '/' && p + 1u < lineEnd && source[p + 1u] == '*') {
                inBlockComment = true;
                continue;
            }
            if (c == (u8) '/' && p + 1u < lineEnd && source[p + 1u] == '/') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) lineEnd, lineNum, (u32) (p - lineStart) + 1u, HL_KIND_COMMENT);
                break;
            }
            if (c == (u8) '"' || c == (u8) '\'') {
                u8 q = c;
                bytes sStart = p;
                p = p + 1u;
                while (p < lineEnd && (u8) source[p] != q) {
                    if (source[p] == '\\' && p + 1u < lineEnd)
                        p = p + 2u;
                    else
                        p = p + 1u;
                }
                if (p < lineEnd)
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) sStart, (u32) p, lineNum, (u32) (sStart - lineStart) + 1u, HL_KIND_STRING);
                continue;
            }
            if (c == (u8) '@') {
                bytes aStart = p;
                p = p + 1u;
                while (p < lineEnd && (DataLexer_isIdentCont((u8) source[p]) || source[p] == '-'))
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) aStart, (u32) p, lineNum, (u32) (aStart - lineStart) + 1u, HL_KIND_DIRECTIVE);
                continue;
            }
            if (c == (u8) '#') {
                bytes hStart = p;
                p = p + 1u;
                while (p < lineEnd && (DataLexer_isIdentCont((u8) source[p]) || source[p] == '-'))
                    p = p + 1u;

                ParseHighlightKind hk = braceDepth > 0u ? HL_KIND_NUMBER : HL_KIND_TYPE;
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) hStart, (u32) p, lineNum, (u32) (hStart - lineStart) + 1u, hk);
                continue;
            }
            if (c == (u8) '.' && braceDepth == 0u && p + 1u < lineEnd && DataLexer_isIdentStart((u8) source[p + 1u])) {
                bytes cStart = p;
                p = p + 1u;
                while (p < lineEnd && (DataLexer_isIdentCont((u8) source[p]) || source[p] == '-'))
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) cStart, (u32) p, lineNum, (u32) (cStart - lineStart) + 1u, HL_KIND_TYPE);
                continue;
            }
            if (c >= (u8) '0' && c <= (u8) '9') {
                bytes nStart = p;
                while (p < lineEnd && ((source[p] >= '0' && source[p] <= '9') ||
                       source[p] == '.' || source[p] == '%' ||
                       (source[p] >= 'a' && source[p] <= 'z'))) {
                    p = p + 1u;
                }
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) nStart, (u32) p, lineNum, (u32) (nStart - lineStart) + 1u, HL_KIND_NUMBER);
                continue;
            }
            if (DataLexer_isIdentStart(c) || c == (u8) '-') {
                bytes wStart = p;
                p = p + 1u;
                while (p < lineEnd && (DataLexer_isIdentCont((u8) source[p]) || source[p] == '-'))
                    p = p + 1u;

                bytes after = p;
                while (after < lineEnd && (source[after] == ' ' || source[after] == '\t'))
                    after = after + 1u;

                ParseHighlightKind kind = HL_KIND_VARIABLE;
                if (braceDepth == 0u)
                    kind = HL_KIND_TAG;
                else if (after < lineEnd && source[after] == ':')
                    kind = HL_KIND_KEY;
                else if (after < lineEnd && source[after] == '(')
                    kind = HL_KIND_FUNCTION;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) wStart, (u32) p, lineNum, (u32) (wStart - lineStart) + 1u, kind);
                continue;
            }
            if (c == (u8) '{') {
                braceDepth = braceDepth + 1u;
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
            } else if (c == (u8) '}') {
                if (braceDepth > 0u)
                    braceDepth = braceDepth - 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
            } else if (c == (u8) ':' || c == (u8) ';' || c == (u8) ',' || c == (u8) '(' || c == (u8) ')') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
            }
            p = p + 1u;
        }
        lineNum = lineNum + 1u;
    }
    return true;
}

bool DataLexer_parseSql(ParseProjectIndex *index, ParseFileResult *outResult,
                        u32 fileId, u32 dirId, string source, bytes length)
{
    (discard) index;
    (discard) fileId;
    (discard) dirId;
    if (!outResult || !source)
        return false;

    static const string sqlKeywords[] = {
        "select", "from", "where", "insert", "into", "values", "update", "set",
        "delete", "create", "table", "drop", "alter", "index", "view", "trigger",
        "primary", "key", "foreign", "references", "unique", "check", "default",
        "not", "null", "and", "or", "in", "is", "like", "between", "as", "on",
        "join", "left", "right", "inner", "outer", "group", "order", "by",
        "having", "limit", "offset", "distinct", "union", "all", "begin",
        "commit", "rollback", "transaction", "pragma", "if", "exists", "case",
        "when", "then", "else", "end", "asc", "desc", "autoincrement", "returning"
    };
    static const string sqlTypes[] = {
        "integer", "int", "bigint", "smallint", "real", "float", "double",
        "numeric", "decimal", "text", "varchar", "char", "blob", "boolean",
        "bool", "date", "time", "timestamp", "json", "jsonb", "uuid"
    };

    u32 lineNum = 1u;
    bytes i = 0u;
    while (i < length) {
        bytes lineStart = i;
        while (i < length && source[i] != '\n')
            i = i + 1u;

        bytes lineEnd = i;
        if (i < length && source[i] == '\n')
            i = i + 1u;

        bytes p = lineStart;
        while (p < lineEnd) {
            u8 c = (u8) source[p];
            if (c == (u8) ' ' || c == (u8) '\t' || c == (u8) '\r') {
                p = p + 1u;
                continue;
            }
            if (c == (u8) '-' && p + 1u < lineEnd && source[p + 1u] == '-') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) lineEnd, lineNum, (u32) (p - lineStart) + 1u, HL_KIND_COMMENT);
                break;
            }
            if (c == (u8) '\'' || c == (u8) '"') {
                u8 q = c;
                bytes sStart = p;
                p = p + 1u;
                while (p < lineEnd && (u8) source[p] != q)
                    p = p + 1u;

                if (p < lineEnd)
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) sStart, (u32) p, lineNum, (u32) (sStart - lineStart) + 1u, HL_KIND_STRING);
                continue;
            }
            if (c >= (u8) '0' && c <= (u8) '9') {
                bytes nStart = p;
                while (p < lineEnd && ((source[p] >= '0' && source[p] <= '9') || source[p] == '.'))
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) nStart, (u32) p, lineNum, (u32) (nStart - lineStart) + 1u, HL_KIND_NUMBER);
                continue;
            }
            if (DataLexer_isIdentStart(c)) {
                bytes wStart = p;
                while (p < lineEnd && DataLexer_isIdentCont((u8) source[p]))
                    p = p + 1u;

                bytes wLen = p - wStart;
                ParseHighlightKind kind = HL_KIND_VARIABLE;
                bool matched = false;
                for (bytes k = 0u; k < sizeof(sqlKeywords) / sizeof(sqlKeywords[0]); k++) {
                    if (DataLexer_eqI(source + wStart, wLen, sqlKeywords[k])) {
                        kind = HL_KIND_KEYWORD;
                        matched = true;
                        break;
                    }
                }
                if (!matched) {
                    for (bytes t = 0u; t < sizeof(sqlTypes) / sizeof(sqlTypes[0]); t++) {
                        if (DataLexer_eqI(source + wStart, wLen, sqlTypes[t])) {
                            kind = HL_KIND_TYPE;
                            matched = true;
                            break;
                        }
                    }
                }
                if (!matched && p < lineEnd && source[p] == '(')
                    kind = HL_KIND_FUNCTION;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) wStart, (u32) p, lineNum, (u32) (wStart - lineStart) + 1u, kind);
                continue;
            }
            if (c == (u8) '(' || c == (u8) ')' || c == (u8) ',' || c == (u8) ';' || c == (u8) '.') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
            } else if (c == (u8) '=' || c == (u8) '<' || c == (u8) '>' || c == (u8) '!' ||
                       c == (u8) '*' || c == (u8) '+' || c == (u8) '-' || c == (u8) '/') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_OPERATOR);
            }
            p = p + 1u;
        }
        lineNum = lineNum + 1u;
    }
    return true;
}

bool DataLexer_parseEnv(ParseProjectIndex *index, ParseFileResult *outResult,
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

        bytes p = lineStart;
        while (p < lineEnd && (source[p] == ' ' || source[p] == '\t'))
            p = p + 1u;

        if (p < lineEnd && source[p] == '#') {
            (discard) ParseFileResult_addSpan(
                outResult, (u32) p, (u32) lineEnd, lineNum, (u32) (p - lineStart) + 1u, HL_KIND_COMMENT);
            lineNum = lineNum + 1u;
            continue;
        }

        bytes eq = p;
        while (eq < lineEnd && source[eq] != '=')
            eq = eq + 1u;

        if (eq > p && eq < lineEnd) {
            (discard) ParseFileResult_addSpan(
                outResult, (u32) p, (u32) eq, lineNum, (u32) (p - lineStart) + 1u, HL_KIND_KEY);
            (discard) ParseFileResult_addSpan(
                outResult, (u32) eq, (u32) (eq + 1u), lineNum, (u32) (eq - lineStart) + 1u, HL_KIND_OPERATOR);
            bytes valStart = eq + 1u;
            if (valStart < lineEnd) {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) valStart, (u32) lineEnd, lineNum, (u32) (valStart - lineStart) + 1u, HL_KIND_STRING);
            }
        }
        lineNum = lineNum + 1u;
    }
    return true;
}

bool DataLexer_parseCsv(ParseProjectIndex *index, ParseFileResult *outResult,
                        u32 fileId, u32 dirId, string source, bytes length)
{
    (discard) index;
    (discard) fileId;
    (discard) dirId;
    if (!outResult || !source)
        return false;

    u8 delim = (u8) ',';
    for (bytes s = 0u; s < length && source[s] != '\n'; s++) {
        if (source[s] == '\t') {
            delim = (u8) '\t';
            break;
        }
        if (source[s] == ';') {
            delim = (u8) ';';
            break;
        }
    }

    static const ParseHighlightKind colKinds[5u] = {
        HL_KIND_KEY, HL_KIND_STRING, HL_KIND_VARIABLE, HL_KIND_NUMBER, HL_KIND_TYPE
    };

    u32 lineNum = 1u;
    bytes i = 0u;
    while (i < length) {
        bytes lineStart = i;
        while (i < length && source[i] != '\n')
            i = i + 1u;

        bytes lineEnd = i;
        if (i < length && source[i] == '\n')
            i = i + 1u;

        u32 col = 0u;
        bytes p = lineStart;
        while (p < lineEnd) {
            bytes cellStart = p;
            bool inQuotes = false;
            while (p < lineEnd) {
                if (source[p] == '"')
                    inQuotes = !inQuotes;
                else if (!inQuotes && (u8) source[p] == delim)
                    break;

                p = p + 1u;
            }
            if (p > cellStart) {
                ParseHighlightKind hk = (lineNum == 1u) ? HL_KIND_BOLD : colKinds[col % 5u];
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) cellStart, (u32) p,
                    lineNum, (u32) (cellStart - lineStart) + 1u, hk);
            }
            if (p < lineEnd && (u8) source[p] == delim) {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u),
                    lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
                p = p + 1u;
                col = col + 1u;
            }
        }
        lineNum = lineNum + 1u;
    }
    return true;
}

static bool DataLexer_isAsmReg(string w, bytes len)
{
    if (len < 2u || len > 5u)
        return false;

    if (w[0] == '%')
        return true;

    if ((w[0] == 'x' || w[0] == 'w' || w[0] == 'v' || w[0] == 'r') &&
        w[1] >= '0' && w[1] <= '9') {
        return true;
    }

    return DataLexer_eqI(w, len, "sp") || DataLexer_eqI(w, len, "lr") ||
           DataLexer_eqI(w, len, "fp") || DataLexer_eqI(w, len, "pc") ||
           DataLexer_eqI(w, len, "xzr") || DataLexer_eqI(w, len, "wzr") ||
           DataLexer_eqI(w, len, "rax") || DataLexer_eqI(w, len, "rbx") ||
           DataLexer_eqI(w, len, "rcx") || DataLexer_eqI(w, len, "rdx") ||
           DataLexer_eqI(w, len, "rsi") || DataLexer_eqI(w, len, "rdi") ||
           DataLexer_eqI(w, len, "rsp") || DataLexer_eqI(w, len, "rbp") ||
           DataLexer_eqI(w, len, "eax") || DataLexer_eqI(w, len, "ebx") ||
           DataLexer_eqI(w, len, "ecx") || DataLexer_eqI(w, len, "edx");
}

bool DataLexer_parseAssembly(ParseProjectIndex *index, ParseFileResult *outResult,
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

        bool sawMnemonic = false;
        bytes p = lineStart;
        while (p < lineEnd) {
            u8 c = (u8) source[p];
            if (c == (u8) ' ' || c == (u8) '\t' || c == (u8) '\r') {
                p = p + 1u;
                continue;
            }
            if (c == (u8) ';' || (c == (u8) '/' && p + 1u < lineEnd && source[p + 1u] == '/')) {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) lineEnd, lineNum, (u32) (p - lineStart) + 1u, HL_KIND_COMMENT);
                break;
            }
            if (c == (u8) '"') {
                bytes sStart = p;
                p = p + 1u;
                while (p < lineEnd && source[p] != '"')
                    p = p + 1u;

                if (p < lineEnd)
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) sStart, (u32) p, lineNum, (u32) (sStart - lineStart) + 1u, HL_KIND_STRING);
                continue;
            }
            if (c == (u8) '.') {
                bytes dStart = p;
                p = p + 1u;
                while (p < lineEnd && (DataLexer_isIdentCont((u8) source[p]) || source[p] == '.'))
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) dStart, (u32) p, lineNum, (u32) (dStart - lineStart) + 1u, HL_KIND_DIRECTIVE);
                sawMnemonic = true;
                continue;
            }
            if (c == (u8) '#' || c == (u8) '$' || (c >= (u8) '0' && c <= (u8) '9')) {
                bytes nStart = p;
                p = p + 1u;
                while (p < lineEnd && (DataLexer_isIdentCont((u8) source[p]) || source[p] == '-'))
                    p = p + 1u;

                (discard) ParseFileResult_addSpan(
                    outResult, (u32) nStart, (u32) p, lineNum, (u32) (nStart - lineStart) + 1u, HL_KIND_NUMBER);
                continue;
            }
            if (c == (u8) '%' || DataLexer_isIdentStart(c)) {
                bytes wStart = p;
                p = p + 1u;
                while (p < lineEnd && (DataLexer_isIdentCont((u8) source[p]) || source[p] == '.'))
                    p = p + 1u;

                ParseHighlightKind kind = HL_KIND_VARIABLE;
                if (p < lineEnd && source[p] == ':') {
                    kind = HL_KIND_FUNCTION;
                } else if (DataLexer_isAsmReg(source + wStart, p - wStart)) {
                    kind = HL_KIND_REGISTER;
                } else if (!sawMnemonic) {
                    kind = HL_KIND_KEYWORD;
                    sawMnemonic = true;
                }
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) wStart, (u32) p, lineNum, (u32) (wStart - lineStart) + 1u, kind);
                continue;
            }
            if (c == (u8) ',' || c == (u8) ':' || c == (u8) '[' || c == (u8) ']' ||
                c == (u8) '(' || c == (u8) ')') {
                (discard) ParseFileResult_addSpan(
                    outResult, (u32) p, (u32) (p + 1u), lineNum, (u32) (p - lineStart) + 1u, HL_KIND_PUNCTUATION);
            }
            p = p + 1u;
        }
        lineNum = lineNum + 1u;
    }
    return true;
}
