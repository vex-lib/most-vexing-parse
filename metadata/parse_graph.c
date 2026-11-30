#include "vex.h"
#include "metadata/parse_graph.h"
#include "nio/parse_memory.h"
#include "re/primitive/vex-string.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ParseGraph
 * ============================================================================
 * Build-graph and IDE compilation-database exporter powered by Pillar 1
 * (ParseProjectIndex). Emits .b/graph.json (consumed directly by b's
 * language-agnostic graph runner) and compile_commands.json (consumed by
 * CLion/clangd) from live parsed metadata without hand-maintained build files.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: ParseGraph (metadata/parse_graph.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseGraph_emitBGraph         writes .b/graph.json from project index
 * public   ParseGraph_emitCompileCommands writes compile_commands.json (-iquote)
 * private  ParseGraph_isCompiledLang     true for compiled languages (C/C++/ObjC/Java/Rust)
 * private  ParseGraph_escapeJson         writes a JSON-escaped quoted string
 * private  ParseGraph_sanitizeName       derives a clean target name from dir + lang
 * private  ParseGraph_fileHasMain        true when file declares main()
 * private  ParseGraph_stripQuotes        trims surrounding quotes/angles from import name
 * private  ParseGraph_endsWithPath       suffix match for resolving #include headers
 * ============================================================================
 */

#define PARSE_GRAPH_MAX_UNITS 128u
#define PARSE_GRAPH_MAX_FILES 256u
#define PARSE_GRAPH_MAX_DEPS  64u

static bool ParseGraph_isCompiledLang(ParseLangId lang)
{
    return lang == PARSE_LANG_C || lang == PARSE_LANG_CPP ||
           lang == PARSE_LANG_OBJC || lang == PARSE_LANG_JAVA ||
           lang == PARSE_LANG_RUST;
}

static fn ParseGraph_escapeJson(FILE *out, string text)
{
    fputc('"', out);
    if (text) {
        for (const u8 *p = (const u8*) text; *p != 0u; p++) {
            if (*p == (u8) '"' || *p == (u8) '\\') {
                fputc('\\', out);
                fputc((i32) *p, out);
            } else if (*p == (u8) '\n') {
                fputs("\\n", out);
            } else if (*p == (u8) '\r') {
                fputs("\\r", out);
            } else if (*p == (u8) '\t') {
                fputs("\\t", out);
            } else {
                fputc((i32) *p, out);
            }
        }
    }
    fputc('"', out);
}

static fn ParseGraph_sanitizeName(utf8 *dst, bytes cap, string dirPath, ParseLangId lang, bool includeLang)
{
    memset(dst, 0, cap);
    bytes used = 0u;
    if (dirPath && dirPath[0] != 0 && !string_equals(dirPath, ".")) {
        for (bytes i = 0u; dirPath[i] != 0 && used + 1u < cap; i++) {
            u8 c = (u8) dirPath[i];
            bool ok = (c >= (u8) 'a' && c <= (u8) 'z') ||
                      (c >= (u8) 'A' && c <= (u8) 'Z') ||
                      (c >= (u8) '0' && c <= (u8) '9');
            dst[used++] = ok ? (utf8) c : '_';
        }
    } else {
        string fallback = "root";
        for (bytes i = 0u; fallback[i] != 0 && used + 1u < cap; i++)
            dst[used++] = fallback[i];
    }
    if (includeLang && used + 2u < cap) {
        dst[used++] = '_';
        string ln = ParseLangId_name(lang);
        for (bytes i = 0u; ln[i] != 0 && used + 1u < cap; i++)
            dst[used++] = ln[i];
    }
    dst[used] = 0u;
}

static bool ParseGraph_fileHasMain(const ParseProjectIndex *index, u32 fileId)
{
    u32 metaCount = ParseProjectIndex_metaCount(index);
    for (u32 i = 0u; i < metaCount; i++) {
        const ParseMetaEntry *m = ParseProjectIndex_metaAt(index, i);
        if (!m)
            continue;

        ParseMetaEntry cur = *m;
        if (cur.fileId != fileId)
            continue;

        if ((cur.kind == META_KIND_FUNCTION || cur.kind == META_KIND_METHOD) &&
            string_equals(cur.name, "main")) {
            return true;
        }
    }
    return false;
}

static fn ParseGraph_stripQuotes(utf8 *dst, bytes cap, string raw)
{
    memset(dst, 0, cap);
    if (!raw)
        return;

    bytes len = strlen(raw);
    bytes start = 0u;
    bytes end = len;
    while (start < end && (raw[start] == ' ' || raw[start] == '"' || raw[start] == '<'))
        start = start + 1u;

    while (end > start && (raw[end - 1u] == ' ' || raw[end - 1u] == '"' || raw[end - 1u] == '>' || raw[end - 1u] == '\r'))
        end = end - 1u;

    bytes outLen = end - start;
    if (outLen >= cap)
        outLen = cap - 1u;

    if (outLen > 0u)
        memcpy(dst, raw + start, outLen);

    dst[outLen] = 0u;
}

static bool ParseGraph_endsWithPath(string fullPath, string suffix)
{
    if (!fullPath || !suffix)
        return false;

    bytes flen = strlen(fullPath);
    bytes slen = strlen(suffix);
    if (slen == 0u || slen > flen)
        return false;

    if (slen == flen)
        return string_equals(fullPath, suffix);

    if (fullPath[flen - slen - 1u] != '/')
        return false;

    return string_equals(fullPath + (flen - slen), suffix);
}

/**
 * Emits a b-compatible .b/graph.json from a resolved ParseProjectIndex.
 * @param index      resolved ParseProjectIndex
 * @param outputPath destination file path
 * @return true on success
 */
bool ParseGraph_emitBGraph(const ParseProjectIndex *index, string outputPath)
{
    if (!index || !outputPath)
        return false;

    u32 unitDirIds[PARSE_GRAPH_MAX_UNITS];
    ParseLangId unitLangs[PARSE_GRAPH_MAX_UNITS];
    bool unitHasMain[PARSE_GRAPH_MAX_UNITS];
    utf8 unitNames[PARSE_GRAPH_MAX_UNITS][PARSE_NAME_CAP];
    u32 unitCount = 0u;

    u32 fileCount = ParseProjectIndex_fileCount(index);
    for (u32 i = 0u; i < fileCount; i++) {
        const ParseFileEntry *f = ParseProjectIndex_fileAt(index, i);
        if (!f)
            continue;

        ParseFileEntry fe = *f;
        if (fe.fileKind != PARSE_FILE_SOURCE || !ParseGraph_isCompiledLang(fe.lang))
            continue;

        bool found = false;
        u32 idx = 0u;
        for (u32 u = 0u; u < unitCount; u++) {
            if (unitDirIds[u] == fe.dirId && unitLangs[u] == fe.lang) {
                found = true;
                idx = u;
                break;
            }
        }
        if (!found) {
            if (unitCount >= PARSE_GRAPH_MAX_UNITS)
                continue;

            idx = unitCount;
            unitDirIds[idx] = fe.dirId;
            unitLangs[idx] = fe.lang;
            unitHasMain[idx] = false;
            unitCount = unitCount + 1u;
        }
        if (ParseGraph_fileHasMain(index, fe.id))
            unitHasMain[idx] = true;
    }

    for (u32 u = 0u; u < unitCount; u++) {
        bool dirHasMultipleLangs = false;
        for (u32 v = 0u; v < unitCount; v++) {
            if (v != u && unitDirIds[v] == unitDirIds[u]) {
                dirHasMultipleLangs = true;
                break;
            }
        }
        utf8 dirPathBuf[PARSE_PATH_CAP];
        memset(dirPathBuf, 0, sizeof(dirPathBuf));
        dirPathBuf[0] = '.';
        u32 dirCount = ParseProjectIndex_dirCount(index);
        for (u32 d = 0u; d < dirCount; d++) {
            const ParseDirEntry *de = ParseProjectIndex_dirAt(index, d);
            if (de) {
                ParseDirEntry dc = *de;
                if (dc.id == unitDirIds[u]) {
                    memcpy(dirPathBuf, dc.path, PARSE_PATH_CAP);
                    break;
                }
            }
        }
        ParseGraph_sanitizeName(unitNames[u], PARSE_NAME_CAP, dirPathBuf, unitLangs[u], dirHasMultipleLangs);
    }

    u32 headerDirIds[PARSE_GRAPH_MAX_UNITS];
    u32 headerDirCount = 0u;
    for (u32 i = 0u; i < fileCount; i++) {
        const ParseFileEntry *f = ParseProjectIndex_fileAt(index, i);
        if (!f)
            continue;

        ParseFileEntry fe = *f;
        if (fe.fileKind != PARSE_FILE_HEADER)
            continue;

        bool seen = false;
        for (u32 h = 0u; h < headerDirCount; h++) {
            if (headerDirIds[h] == fe.dirId) {
                seen = true;
                break;
            }
        }
        if (!seen && headerDirCount < PARSE_GRAPH_MAX_UNITS)
            headerDirIds[headerDirCount++] = fe.dirId;
    }

    utf8 outBase[PARSE_PATH_CAP];
    memset(outBase, 0, sizeof(outBase));
    string lastSlash = strrchr(outputPath, '/');
    if (lastSlash && lastSlash > outputPath) {
        bytes baseLen = (bytes) (lastSlash - outputPath);
        if (baseLen >= PARSE_PATH_CAP)
            baseLen = PARSE_PATH_CAP - 1u;

        memcpy(outBase, outputPath, baseLen);
        outBase[baseLen] = 0u;
    } else {
        memcpy(outBase, ".b", 3u);
    }

    FILE *out = fopen(outputPath, "wb");
    if (!out)
        return false;

    fputs("{\n  \"targets\": [\n", out);
    for (u32 u = 0u; u < unitCount; u++) {
        if (u > 0u)
            fputs(",\n", out);

        ParseLangId lang = unitLangs[u];
        string kind = unitHasMain[u] ? "exe" : "lib";
        if (lang == PARSE_LANG_JAVA)
            kind = "jar";

        utf8 outPath[PARSE_PATH_CAP];
        memset(outPath, 0, sizeof(outPath));
        if (lang == PARSE_LANG_JAVA)
            snprintf(outPath, sizeof(outPath), "%s/out/%s.jar", outBase, unitNames[u]);
        else if (unitHasMain[u])
            snprintf(outPath, sizeof(outPath), "%s/out/%s", outBase, unitNames[u]);
        else
            snprintf(outPath, sizeof(outPath), "%s/out/lib%s.a", outBase, unitNames[u]);

        fputs("    {\n      \"name\": ", out);
        ParseGraph_escapeJson(out, unitNames[u]);
        fputs(",\n      \"kind\": ", out);
        ParseGraph_escapeJson(out, kind);
        fputs(",\n      \"adapter\": ", out);
        ParseGraph_escapeJson(out, ParseLangId_name(lang));
        fputs(",\n      \"output\": ", out);
        ParseGraph_escapeJson(out, outPath);

        fputs(",\n      \"sources\": [", out);
        u32 unitFileIds[PARSE_GRAPH_MAX_FILES];
        u32 unitFileCount = 0u;
        for (u32 i = 0u; i < fileCount; i++) {
            const ParseFileEntry *f = ParseProjectIndex_fileAt(index, i);
            if (!f)
                continue;

            ParseFileEntry fe = *f;
            if (fe.dirId == unitDirIds[u] && fe.lang == lang && fe.fileKind == PARSE_FILE_SOURCE) {
                if (unitFileCount > 0u)
                    fputs(", ", out);

                ParseGraph_escapeJson(out, fe.path);
                if (unitFileCount < PARSE_GRAPH_MAX_FILES)
                    unitFileIds[unitFileCount++] = fe.id;
            }
        }
        fputs("]", out);

        fputs(",\n      \"headers\": [", out);
        u32 hdrFileIds[PARSE_GRAPH_MAX_FILES];
        u32 hdrCount = 0u;
        u32 metaCount = ParseProjectIndex_metaCount(index);
        for (u32 m = 0u; m < metaCount; m++) {
            const ParseMetaEntry *me = ParseProjectIndex_metaAt(index, m);
            if (!me)
                continue;

            ParseMetaEntry mc = *me;
            if (mc.kind != META_KIND_IMPORT)
                continue;

            bool belongs = false;
            for (u32 k = 0u; k < unitFileCount; k++) {
                if (unitFileIds[k] == mc.fileId) {
                    belongs = true;
                    break;
                }
            }
            if (!belongs)
                continue;

            utf8 cleanInc[PARSE_PATH_CAP];
            ParseGraph_stripQuotes(cleanInc, PARSE_PATH_CAP, mc.name);
            for (u32 fi = 0u; fi < fileCount; fi++) {
                const ParseFileEntry *hf = ParseProjectIndex_fileAt(index, fi);
                if (!hf)
                    continue;

                ParseFileEntry hfe = *hf;
                if (hfe.fileKind == PARSE_FILE_HEADER && ParseGraph_endsWithPath(hfe.path, cleanInc)) {
                    bool dup = false;
                    for (u32 h = 0u; h < hdrCount; h++) {
                        if (hdrFileIds[h] == hfe.id) {
                            dup = true;
                            break;
                        }
                    }
                    if (!dup && hdrCount < PARSE_GRAPH_MAX_FILES) {
                        if (hdrCount > 0u)
                            fputs(", ", out);

                        ParseGraph_escapeJson(out, hfe.path);
                        hdrFileIds[hdrCount++] = hfe.id;
                    }
                }
            }
        }
        fputs("]", out);

        fputs(",\n      \"includes\": [", out);
        u32 emittedInc = 0u;
        u32 dirCount = ParseProjectIndex_dirCount(index);
        for (u32 h = 0u; h < headerDirCount; h++) {
            for (u32 d = 0u; d < dirCount; d++) {
                const ParseDirEntry *de = ParseProjectIndex_dirAt(index, d);
                if (de) {
                    ParseDirEntry dc = *de;
                    if (dc.id == headerDirIds[h]) {
                        if (emittedInc > 0u)
                            fputs(", ", out);

                        ParseGraph_escapeJson(out, dc.path);
                        emittedInc = emittedInc + 1u;
                        break;
                    }
                }
            }
        }
        fputs("]", out);

        fputs(",\n      \"options\": [", out);
        if (lang == PARSE_LANG_C || lang == PARSE_LANG_OBJC)
            fputs("\"-std=gnu23\", \"-Wall\", \"-Wextra\"", out);
        else if (lang == PARSE_LANG_CPP)
            fputs("\"-std=c++23\", \"-Wall\", \"-Wextra\"", out);

        fputs("]", out);

        u32 linkUnits[PARSE_GRAPH_MAX_DEPS];
        u32 linkUnitCount = 0u;
        if (unitHasMain[u]) {
            u32 usageCount = ParseProjectIndex_usageCount(index);
            for (u32 ui = 0u; ui < usageCount; ui++) {
                const ParseUsageEntry *ue = ParseProjectIndex_usageAt(index, ui);
                if (!ue)
                    continue;

                ParseUsageEntry uc = *ue;
                if (!uc.resolved || uc.targetId == 0u)
                    continue;

                bool fromUnit = false;
                for (u32 k = 0u; k < unitFileCount; k++) {
                    if (unitFileIds[k] == uc.fileId) {
                        fromUnit = true;
                        break;
                    }
                }
                if (!fromUnit)
                    continue;

                const ParseMetaEntry *targetMeta = ParseProjectIndex_findById(index, uc.targetId);
                if (!targetMeta)
                    continue;

                ParseMetaEntry tmc = *targetMeta;
                for (u32 v = 0u; v < unitCount; v++) {
                    if (v == u || unitHasMain[v])
                        continue;

                    bool matchesUnit = (unitDirIds[v] == tmc.dirId && unitLangs[v] == tmc.lang);
                    if (!matchesUnit && unitLangs[v] == tmc.lang) {
                        for (u32 mi = 0u; mi < metaCount; mi++) {
                            const ParseMetaEntry *dm = ParseProjectIndex_metaAt(index, mi);
                            if (!dm)
                                continue;

                            ParseMetaEntry dmc = *dm;
                            if (dmc.dirId == unitDirIds[v] && dmc.lang == unitLangs[v] &&
                                dmc.kind == tmc.kind && string_equals(dmc.name, tmc.name)) {
                                matchesUnit = true;
                                break;
                            }
                        }
                    }

                    if (matchesUnit) {
                        bool dup = false;
                        for (u32 l = 0u; l < linkUnitCount; l++) {
                            if (linkUnits[l] == v) {
                                dup = true;
                                break;
                            }
                        }
                        if (!dup && linkUnitCount < PARSE_GRAPH_MAX_DEPS)
                            linkUnits[linkUnitCount++] = v;
                    }
                }
            }
        }

        fputs(",\n      \"links\": { \"targets\": [", out);
        for (u32 l = 0u; l < linkUnitCount; l++) {
            if (l > 0u)
                fputs(", ", out);

            ParseGraph_escapeJson(out, unitNames[linkUnits[l]]);
        }
        fputs("], \"flags\": [] }\n    }", out);
    }

    fputs("\n  ]\n}\n", out);
    bool ok = fflush(out) == 0 && ferror(out) == 0;
    if (fclose(out) != 0)
        ok = false;

    return ok;
}

/**
 * Emits a clangd / CLion compile_commands.json with -iquote include roots.
 * @param index      resolved ParseProjectIndex
 * @param projectDir absolute project directory path
 * @param outputPath destination JSON path
 * @return true on success
 */
bool ParseGraph_emitCompileCommands(const ParseProjectIndex *index,
                                    string projectDir, string outputPath)
{
    if (!index || !projectDir || !outputPath)
        return false;

    u32 headerDirIds[PARSE_GRAPH_MAX_UNITS];
    u32 headerDirCount = 0u;
    u32 fileCount = ParseProjectIndex_fileCount(index);
    for (u32 i = 0u; i < fileCount; i++) {
        const ParseFileEntry *f = ParseProjectIndex_fileAt(index, i);
        if (!f)
            continue;

        ParseFileEntry fe = *f;
        if (fe.fileKind != PARSE_FILE_HEADER)
            continue;

        bool seen = false;
        for (u32 h = 0u; h < headerDirCount; h++) {
            if (headerDirIds[h] == fe.dirId) {
                seen = true;
                break;
            }
        }
        if (!seen && headerDirCount < PARSE_GRAPH_MAX_UNITS)
            headerDirIds[headerDirCount++] = fe.dirId;
    }

    FILE *out = fopen(outputPath, "wb");
    if (!out)
        return false;

    fputs("[\n", out);
    u32 emitted = 0u;
    u32 dirCount = ParseProjectIndex_dirCount(index);
    for (u32 i = 0u; i < fileCount; i++) {
        const ParseFileEntry *f = ParseProjectIndex_fileAt(index, i);
        if (!f)
            continue;

        ParseFileEntry fe = *f;
        if (fe.fileKind != PARSE_FILE_SOURCE)
            continue;

        if (fe.lang != PARSE_LANG_C && fe.lang != PARSE_LANG_CPP && fe.lang != PARSE_LANG_OBJC)
            continue;

        if (emitted > 0u)
            fputs(",\n", out);

        emitted = emitted + 1u;
        fputs("  {\n    \"directory\": ", out);
        ParseGraph_escapeJson(out, projectDir);
        fputs(",\n    \"file\": ", out);
        ParseGraph_escapeJson(out, fe.path);
        fputs(",\n    \"arguments\": [", out);
        if (fe.lang == PARSE_LANG_CPP)
            fputs("\"c++\", \"-std=c++23\", \"-Wall\", \"-Wextra\"", out);
        else if (fe.lang == PARSE_LANG_OBJC)
            fputs("\"clang\", \"-std=gnu23\", \"-x\", \"objective-c\", \"-fobjc-arc\", \"-Wall\", \"-Wextra\"", out);
        else
            fputs("\"clang\", \"-std=gnu23\", \"-Wall\", \"-Wextra\"", out);

        for (u32 h = 0u; h < headerDirCount; h++) {
            for (u32 d = 0u; d < dirCount; d++) {
                const ParseDirEntry *de = ParseProjectIndex_dirAt(index, d);
                if (de) {
                    ParseDirEntry dc = *de;
                    if (dc.id == headerDirIds[h]) {
                        fputs(", \"-iquote\", ", out);
                        ParseGraph_escapeJson(out, dc.path);
                        break;
                    }
                }
            }
        }
        fputs(", \"-c\", ", out);
        ParseGraph_escapeJson(out, fe.path);
        fputs("]\n  }", out);
    }

    fputs("\n]\n", out);
    bool ok = fflush(out) == 0 && ferror(out) == 0;
    if (fclose(out) != 0)
        ok = false;

    return ok;
}
