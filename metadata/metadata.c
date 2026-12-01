#include "vex.h"
#include "metadata/metadata.h"
#include "nio/parse_memory.h"
#include "re/primitive/vex-string.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ParseProjectIndex
 * ============================================================================
 * Pillar 1 of most-vexing-parse: global multi-language project metadata and
 * cross-file usage index backed by Parse_arena(). Tracks directories, files
 * (headers, sources, docs, configs), IDE-level declarations (classes,
 * interfaces, protocols, traits, structs, typedefs, functions, methods,
 * abstract members, macros, static/global/local variables, fields, parameters),
 * and resolves cross-file usages across mixed-language projects.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ParseProjectIndex (metadata/metadata.c)
 * ============================================================================
 * Growable arena-backed store for directories, files, metadata declarations,
 * and cross-file usages.
 *
 * --FIELDS-------------------------------
 * private  ParseDirEntry *dirs       owns directory table, 1:N
 * private  u32 dirCount              active directory count
 * private  u32 dirCap                allocated directory capacity
 * private  ParseFileEntry *files     owns file table, 1:N
 * private  u32 fileCount             active file count
 * private  u32 fileCap               allocated file capacity
 * private  ParseMetaEntry *metas     owns declaration table, 1:N
 * private  u32 metaCount             active declaration count
 * private  u32 metaCap               allocated declaration capacity
 * private  ParseUsageEntry *usages   owns usage table, 1:N
 * private  u32 usageCount            active usage count
 * private  u32 usageCap              allocated usage capacity
 *
 * --CONSTRUCTORS-------------------------
 * public   ParseProjectIndex_0()     allocates empty project index
 *
 * --FUNCTIONS----------------------------
 * public   ParseProjectIndex_destroy frees index tables and struct
 * public   ParseProjectIndex_clear   resets all counts to zero
 * public   ParseProjectIndex_registerDir      adds or returns directory id
 * public   ParseProjectIndex_registerFile     adds or updates file entry
 * public   ParseProjectIndex_addMeta          appends declaration metadata
 * public   ParseProjectIndex_addUsage         appends usage site
 * public   ParseProjectIndex_removeFileEntries removes entries for a file
 * public   ParseProjectIndex_resolveUsages    resolves cross-file usages
 * public   ParseProjectIndex_findById         lookup metadata by global id
 * public   ParseProjectIndex_findByName       lookup metadata by name/kind
 * public   ParseProjectIndex_countUsagesOf    counts usages of target id
 * public   ParseProjectIndex_countMetasInDir  counts declarations in dir
 * public   ParseProjectIndex_countMetasInFile counts declarations in file
 * public   ParseLangId_name                   enum to canonical string
 * public   ParseLangId_fromPath               infers language from suffix
 * public   ParseFileKind_fromPath             infers header/source/doc kind
 * public   ParseMetaKind_name                 enum to display string
 * public   ParseUsageKind_name                enum to display string
 *
 * --GETTERS------------------------------
 * public   ParseProjectIndex_dirCount         returns directory count
 * public   ParseProjectIndex_fileCount        returns file count
 * public   ParseProjectIndex_metaCount        returns declaration count
 * public   ParseProjectIndex_usageCount       returns usage count
 * public   ParseProjectIndex_dirAt            returns directory at index
 * public   ParseProjectIndex_fileAt           returns file at index
 * public   ParseProjectIndex_metaAt           returns declaration at index
 * public   ParseProjectIndex_usageAt          returns usage at index
 * ============================================================================
 */

;;GETTER
static ParseDirEntry *ParseProjectIndex_dirsField(const ParseProjectIndex *idx)
{
    if (!idx)
        return nullptr;

    return (*idx).dirs;
}

;;GETTER
u32 ParseProjectIndex_dirCount(const ParseProjectIndex *idx)
{
    if (!idx)
        return 0u;

    return (*idx).dirCount;
}

;;GETTER
static u32 ParseProjectIndex_dirCapField(const ParseProjectIndex *idx)
{
    if (!idx)
        return 0u;

    return (*idx).dirCap;
}

;;SETTER
static fn ParseProjectIndex_setDirs(ParseProjectIndex *idx, ParseDirEntry *dirs, u32 count, u32 cap)
{
    if (!idx)
        return;

    (*idx).dirs = dirs;
    (*idx).dirCount = count;
    (*idx).dirCap = cap;
}

;;GETTER
static ParseFileEntry *ParseProjectIndex_filesField(const ParseProjectIndex *idx)
{
    if (!idx)
        return nullptr;

    return (*idx).files;
}

;;GETTER
u32 ParseProjectIndex_fileCount(const ParseProjectIndex *idx)
{
    if (!idx)
        return 0u;

    return (*idx).fileCount;
}

;;GETTER
static u32 ParseProjectIndex_fileCapField(const ParseProjectIndex *idx)
{
    if (!idx)
        return 0u;

    return (*idx).fileCap;
}

;;SETTER
static fn ParseProjectIndex_setFiles(ParseProjectIndex *idx, ParseFileEntry *files, u32 count, u32 cap)
{
    if (!idx)
        return;

    (*idx).files = files;
    (*idx).fileCount = count;
    (*idx).fileCap = cap;
}

;;GETTER
static ParseMetaEntry *ParseProjectIndex_metasField(const ParseProjectIndex *idx)
{
    if (!idx)
        return nullptr;

    return (*idx).metas;
}

;;GETTER
u32 ParseProjectIndex_metaCount(const ParseProjectIndex *idx)
{
    if (!idx)
        return 0u;

    return (*idx).metaCount;
}

;;GETTER
static u32 ParseProjectIndex_metaCapField(const ParseProjectIndex *idx)
{
    if (!idx)
        return 0u;

    return (*idx).metaCap;
}

;;SETTER
static fn ParseProjectIndex_setMetas(ParseProjectIndex *idx, ParseMetaEntry *metas, u32 count, u32 cap)
{
    if (!idx)
        return;

    (*idx).metas = metas;
    (*idx).metaCount = count;
    (*idx).metaCap = cap;
}

;;GETTER
static ParseUsageEntry *ParseProjectIndex_usagesField(const ParseProjectIndex *idx)
{
    if (!idx)
        return nullptr;

    return (*idx).usages;
}

;;GETTER
u32 ParseProjectIndex_usageCount(const ParseProjectIndex *idx)
{
    if (!idx)
        return 0u;

    return (*idx).usageCount;
}

;;GETTER
static u32 ParseProjectIndex_usageCapField(const ParseProjectIndex *idx)
{
    if (!idx)
        return 0u;

    return (*idx).usageCap;
}

;;SETTER
static fn ParseProjectIndex_setUsages(ParseProjectIndex *idx, ParseUsageEntry *usages, u32 count, u32 cap)
{
    if (!idx)
        return;

    (*idx).usages = usages;
    (*idx).usageCount = count;
    (*idx).usageCap = cap;
}

/**
 * Copies a NUL-terminated string into a bounded utf8 destination buffer.
 * @param dst destination buffer
 * @param cap destination buffer capacity in bytes
 * @param src source string (nullptr writes empty string)
 */
static fn ParseProjectIndex_copyText(utf8 *dst, bytes cap, string src)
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

/**
 * Checks whether a path ends with a given suffix (case-insensitive ASCII).
 * @param path   file path string
 * @param suffix expected extension suffix including leading dot
 * @return true when path ends with suffix
 */
static bool ParseProjectIndex_endsWithI(string path, string suffix)
{
    if (!path || !suffix)
        return false;

    bytes pLen = strlen(path);
    bytes sLen = strlen(suffix);
    if (sLen == 0u || pLen < sLen)
        return false;

    string tail = path + (pLen - sLen);
    for (bytes i = 0u; i < sLen; i++) {
        u8 a = (u8) tail[i];
        u8 b = (u8) suffix[i];
        if (a >= (u8) 'A' && a <= (u8) 'Z')
            a = (u8) (a + 32u);

        if (b >= (u8) 'A' && b <= (u8) 'Z')
            b = (u8) (b + 32u);

        if (a != b)
            return false;
    }
    return true;
}

;;CONSTRUCTOR
ParseProjectIndex *ParseProjectIndex_0()
{
    ParseProjectIndex *idx = (ParseProjectIndex*) MemoryArena_alloc(
        Parse_arena(), 0, sizeof(ParseProjectIndex));
    if (!idx)
        return nullptr;

    memset(idx, 0, sizeof(ParseProjectIndex));
    return idx;
}

;;DECONSTRUCT
fn ParseProjectIndex_destroy(ParseProjectIndex *index)
{
    if (!index)
        return;

    ParseDirEntry *dirs = ParseProjectIndex_dirsField(index);
    ParseFileEntry *files = ParseProjectIndex_filesField(index);
    ParseMetaEntry *metas = ParseProjectIndex_metasField(index);
    ParseUsageEntry *usages = ParseProjectIndex_usagesField(index);
    if (dirs)
        (discard) MemoryArena_free(Parse_arena(), dirs);

    if (files)
        (discard) MemoryArena_free(Parse_arena(), files);

    if (metas)
        (discard) MemoryArena_free(Parse_arena(), metas);

    if (usages)
        (discard) MemoryArena_free(Parse_arena(), usages);

    (discard) MemoryArena_free(Parse_arena(), index);
}

/**
 * Resets all directory, file, metadata, and usage counts without releasing capacity.
 * @param index target project index
 */
fn ParseProjectIndex_clear(ParseProjectIndex *index)
{
    if (!index)
        return;

    ParseProjectIndex_setDirs(index, ParseProjectIndex_dirsField(index), 0u, ParseProjectIndex_dirCapField(index));
    ParseProjectIndex_setFiles(index, ParseProjectIndex_filesField(index), 0u, ParseProjectIndex_fileCapField(index));
    ParseProjectIndex_setMetas(index, ParseProjectIndex_metasField(index), 0u, ParseProjectIndex_metaCapField(index));
    ParseProjectIndex_setUsages(index, ParseProjectIndex_usagesField(index), 0u, ParseProjectIndex_usageCapField(index));
}

/**
 * Registers a directory path or returns its existing 1-based id.
 * @param index       target project index
 * @param path        directory path
 * @param parentDirId enclosing parent directory id (0 for root)
 * @return 1-based directory id, or 0 on allocation failure
 */
u32 ParseProjectIndex_registerDir(ParseProjectIndex *index, string path, u32 parentDirId)
{
    if (!index || !path)
        return 0u;

    u32 count = ParseProjectIndex_dirCount(index);
    ParseDirEntry *dirs = ParseProjectIndex_dirsField(index);
    for (u32 i = 0u; i < count; i++) {
        if (string_equals(dirs[i].path, path))
            return dirs[i].id;
    }

    u32 cap = ParseProjectIndex_dirCapField(index);
    if (count >= cap) {
        u32 nextCap = cap == 0u ? 16u : cap * 2u;
        ParseDirEntry *grown = (ParseDirEntry*) MemoryArena_realloc(
            Parse_arena(), dirs, (bytes) nextCap * sizeof(ParseDirEntry));
        if (!grown)
            return 0u;

        dirs = grown;
        cap = nextCap;
    }

    u32 id = count + 1u;
    memset(&dirs[count], 0, sizeof(ParseDirEntry));
    dirs[count].id = id;
    dirs[count].parentDirId = parentDirId;
    ParseProjectIndex_copyText(dirs[count].path, PARSE_PATH_CAP, path);
    ParseProjectIndex_setDirs(index, dirs, count + 1u, cap);
    return id;
}

/**
 * Registers a file path or updates its language, kind, and revision if already tracked.
 * @param index    target project index
 * @param path     file path
 * @param dirId    owning directory id
 * @param lang     language id (PARSE_LANG_UNKNOWN infers from path)
 * @param fileKind file kind (PARSE_FILE_UNKNOWN infers from path)
 * @return 1-based file id, or 0 on allocation failure
 */
u32 ParseProjectIndex_registerFile(ParseProjectIndex *index, string path, u32 dirId,
                                   ParseLangId lang, ParseFileKind fileKind)
{
    if (!index || !path)
        return 0u;

    ParseLangId resolvedLang = lang != PARSE_LANG_UNKNOWN ? lang : ParseLangId_fromPath(path);
    ParseFileKind resolvedKind = fileKind != PARSE_FILE_UNKNOWN ? fileKind : ParseFileKind_fromPath(path);

    u32 count = ParseProjectIndex_fileCount(index);
    ParseFileEntry *files = ParseProjectIndex_filesField(index);
    for (u32 i = 0u; i < count; i++) {
        if (string_equals(files[i].path, path)) {
            files[i].dirId = dirId;
            files[i].lang = resolvedLang;
            files[i].fileKind = resolvedKind;
            files[i].revision = files[i].revision + 1u;
            return files[i].id;
        }
    }

    u32 cap = ParseProjectIndex_fileCapField(index);
    if (count >= cap) {
        u32 nextCap = cap == 0u ? 32u : cap * 2u;
        ParseFileEntry *grown = (ParseFileEntry*) MemoryArena_realloc(
            Parse_arena(), files, (bytes) nextCap * sizeof(ParseFileEntry));
        if (!grown)
            return 0u;

        files = grown;
        cap = nextCap;
    }

    u32 id = count + 1u;
    memset(&files[count], 0, sizeof(ParseFileEntry));
    files[count].id = id;
    files[count].dirId = dirId;
    files[count].lang = resolvedLang;
    files[count].fileKind = resolvedKind;
    files[count].revision = 1u;
    ParseProjectIndex_copyText(files[count].path, PARSE_PATH_CAP, path);
    ParseProjectIndex_setFiles(index, files, count + 1u, cap);
    return id;
}

/**
 * Appends a metadata declaration entry and assigns its 1-based global id.
 * @param index target project index
 * @param entry populated declaration record
 * @return assigned 1-based symbol id, or 0 on allocation failure
 */
u32 ParseProjectIndex_addMeta(ParseProjectIndex *index, const ParseMetaEntry *entry)
{
    if (!index || !entry)
        return 0u;

    u32 count = ParseProjectIndex_metaCount(index);
    u32 cap = ParseProjectIndex_metaCapField(index);
    ParseMetaEntry *metas = ParseProjectIndex_metasField(index);
    if (count >= cap) {
        u32 nextCap = cap == 0u ? 64u : cap * 2u;
        ParseMetaEntry *grown = (ParseMetaEntry*) MemoryArena_realloc(
            Parse_arena(), metas, (bytes) nextCap * sizeof(ParseMetaEntry));
        if (!grown)
            return 0u;

        metas = grown;
        cap = nextCap;
    }

    u32 id = count + 1u;
    metas[count] = *entry;
    metas[count].id = id;
    ParseProjectIndex_setMetas(index, metas, count + 1u, cap);
    return id;
}

/**
 * Appends a usage site record to the global usage table.
 * @param index target project index
 * @param usage populated usage entry
 * @return true on success, false on allocation failure
 */
bool ParseProjectIndex_addUsage(ParseProjectIndex *index, const ParseUsageEntry *usage)
{
    if (!index || !usage)
        return false;

    u32 count = ParseProjectIndex_usageCount(index);
    u32 cap = ParseProjectIndex_usageCapField(index);
    ParseUsageEntry *usages = ParseProjectIndex_usagesField(index);
    if (count >= cap) {
        u32 nextCap = cap == 0u ? 128u : cap * 2u;
        ParseUsageEntry *grown = (ParseUsageEntry*) MemoryArena_realloc(
            Parse_arena(), usages, (bytes) nextCap * sizeof(ParseUsageEntry));
        if (!grown)
            return false;

        usages = grown;
        cap = nextCap;
    }

    usages[count] = *usage;
    ParseProjectIndex_setUsages(index, usages, count + 1u, cap);
    return true;
}

/**
 * Removes all metadata declarations and usage sites belonging to fileId so a
 * file can be cleanly re-parsed without duplicate stale records.
 * @param index  target project index
 * @param fileId 1-based file id to purge
 */
fn ParseProjectIndex_removeFileEntries(ParseProjectIndex *index, u32 fileId)
{
    if (!index || fileId == 0u)
        return;

    u32 mCount = ParseProjectIndex_metaCount(index);
    ParseMetaEntry *metas = ParseProjectIndex_metasField(index);
    u32 mOut = 0u;
    for (u32 i = 0u; i < mCount; i++) {
        if (metas[i].fileId != fileId) {
            if (mOut != i)
                metas[mOut] = metas[i];

            mOut = mOut + 1u;
        }
    }
    ParseProjectIndex_setMetas(index, metas, mOut, ParseProjectIndex_metaCapField(index));

    u32 uCount = ParseProjectIndex_usageCount(index);
    ParseUsageEntry *usages = ParseProjectIndex_usagesField(index);
    u32 uOut = 0u;
    for (u32 i = 0u; i < uCount; i++) {
        if (usages[i].fileId != fileId) {
            if (uOut != i)
                usages[uOut] = usages[i];

            uOut = uOut + 1u;
        }
    }
    ParseProjectIndex_setUsages(index, usages, uOut, ParseProjectIndex_usageCapField(index));
}

/**
 * Scores a candidate declaration against a usage site for cross-file resolution.
 * @param meta  candidate declaration
 * @param usage usage site being resolved
 * @return integer priority score (0 means not a match)
 */
static u32 ParseProjectIndex_matchScore(const ParseMetaEntry *meta, const ParseUsageEntry *usage)
{
    if (!meta || !usage)
        return 0u;

    ParseMetaEntry m = *meta;
    ParseUsageEntry u = *usage;
    if (!string_equals(m.name, u.name))
        return 0u;

    u32 score = 10u;
    if (m.fileId == u.fileId)
        score = score + 20u;

    if (u.scopeId != 0u && m.parentId == u.scopeId)
        score = score + 30u;

    if (u.kind == USAGE_KIND_CALL &&
        (m.kind == META_KIND_FUNCTION || m.kind == META_KIND_METHOD ||
         m.kind == META_KIND_ABSTRACT_METHOD || m.kind == META_KIND_CONSTRUCTOR ||
         m.kind == META_KIND_MACRO_FUNC)) {
        score = score + 40u;
    } else if (u.kind == USAGE_KIND_FIELD_ACCESS &&
               (m.kind == META_KIND_FIELD || m.kind == META_KIND_PROPERTY ||
                m.kind == META_KIND_METHOD)) {
        score = score + 40u;
    } else if (u.kind == USAGE_KIND_TYPE_REF &&
               (m.kind == META_KIND_CLASS || m.kind == META_KIND_ABSTRACT_CLASS ||
                m.kind == META_KIND_INTERFACE || m.kind == META_KIND_PROTOCOL ||
                m.kind == META_KIND_TRAIT || m.kind == META_KIND_STRUCT ||
                m.kind == META_KIND_UNION || m.kind == META_KIND_ENUM ||
                m.kind == META_KIND_TYPEDEF)) {
        score = score + 40u;
    } else if (u.kind == USAGE_KIND_MACRO_EXPAND &&
               (m.kind == META_KIND_MACRO_VAR || m.kind == META_KIND_MACRO_FUNC)) {
        score = score + 40u;
    } else if ((u.kind == USAGE_KIND_READ || u.kind == USAGE_KIND_WRITE ||
                u.kind == USAGE_KIND_REREF) &&
               (m.kind == META_KIND_LOCAL_VAR || m.kind == META_KIND_STATIC_VAR ||
                m.kind == META_KIND_GLOBAL_VAR || m.kind == META_KIND_PARAMETER ||
                m.kind == META_KIND_FIELD)) {
        score = score + 35u;
    }

    if ((m.flags & META_FLAG_PUBLIC) != 0u && m.fileId != u.fileId)
        score = score + 5u;

    return score;
}

/**
 * Resolves all recorded usages against all declarations across all files and
 * languages in the project index.
 * @param index target project index
 * @return number of resolved usages
 */
u32 ParseProjectIndex_resolveUsages(ParseProjectIndex *index)
{
    if (!index)
        return 0u;

    u32 uCount = ParseProjectIndex_usageCount(index);
    u32 mCount = ParseProjectIndex_metaCount(index);
    ParseUsageEntry *usages = ParseProjectIndex_usagesField(index);
    ParseMetaEntry *metas = ParseProjectIndex_metasField(index);
    u32 resolvedTotal = 0u;

    for (u32 ui = 0u; ui < uCount; ui++) {
        u32 bestId = 0u;
        u32 bestScore = 0u;
        for (u32 mi = 0u; mi < mCount; mi++) {
            u32 s = ParseProjectIndex_matchScore(&metas[mi], &usages[ui]);
            if (s > bestScore) {
                bestScore = s;
                bestId = metas[mi].id;
            }
        }
        usages[ui].targetId = bestId;
        usages[ui].resolved = bestId != 0u;
        if (usages[ui].resolved)
            resolvedTotal = resolvedTotal + 1u;
    }

    return resolvedTotal;
}

;;GETTER
const ParseDirEntry *ParseProjectIndex_dirAt(const ParseProjectIndex *index, u32 i)
{
    if (!index || i >= ParseProjectIndex_dirCount(index))
        return nullptr;

    return &ParseProjectIndex_dirsField(index)[i];
}

;;GETTER
const ParseFileEntry *ParseProjectIndex_fileAt(const ParseProjectIndex *index, u32 i)
{
    if (!index || i >= ParseProjectIndex_fileCount(index))
        return nullptr;

    return &ParseProjectIndex_filesField(index)[i];
}

;;GETTER
const ParseMetaEntry *ParseProjectIndex_metaAt(const ParseProjectIndex *index, u32 i)
{
    if (!index || i >= ParseProjectIndex_metaCount(index))
        return nullptr;

    return &ParseProjectIndex_metasField(index)[i];
}

;;GETTER
const ParseUsageEntry *ParseProjectIndex_usageAt(const ParseProjectIndex *index, u32 i)
{
    if (!index || i >= ParseProjectIndex_usageCount(index))
        return nullptr;

    return &ParseProjectIndex_usagesField(index)[i];
}

/**
 * Finds a metadata declaration by its 1-based global symbol id.
 * @param index target project index
 * @param id    1-based symbol id
 * @return matching ParseMetaEntry pointer, or nullptr if not found
 */
const ParseMetaEntry *ParseProjectIndex_findById(const ParseProjectIndex *index, u32 id)
{
    if (!index || id == 0u)
        return nullptr;

    u32 count = ParseProjectIndex_metaCount(index);
    const ParseMetaEntry *metas = ParseProjectIndex_metasField(index);
    for (u32 i = 0u; i < count; i++) {
        if (metas[i].id == id)
            return &metas[i];
    }
    return nullptr;
}

/**
 * Finds the first metadata declaration matching name and optional kindFilter.
 * @param index      target project index
 * @param name       symbol identifier spelling
 * @param kindFilter META_KIND_UNKNOWN matches any kind
 * @return matching ParseMetaEntry pointer, or nullptr
 */
const ParseMetaEntry *ParseProjectIndex_findByName(const ParseProjectIndex *index, string name,
                                                   ParseMetaKind kindFilter)
{
    if (!index || !name)
        return nullptr;

    u32 count = ParseProjectIndex_metaCount(index);
    const ParseMetaEntry *metas = ParseProjectIndex_metasField(index);
    for (u32 i = 0u; i < count; i++) {
        if (kindFilter != META_KIND_UNKNOWN && metas[i].kind != kindFilter)
            continue;

        if (string_equals(metas[i].name, name))
            return &metas[i];
    }
    return nullptr;
}

/**
 * Counts how many resolved usages point to targetId across the whole project.
 * @param index    target project index
 * @param targetId 1-based symbol id
 * @return number of usages referencing targetId
 */
u32 ParseProjectIndex_countUsagesOf(const ParseProjectIndex *index, u32 targetId)
{
    if (!index || targetId == 0u)
        return 0u;

    u32 count = ParseProjectIndex_usageCount(index);
    const ParseUsageEntry *usages = ParseProjectIndex_usagesField(index);
    u32 hits = 0u;
    for (u32 i = 0u; i < count; i++) {
        if (usages[i].resolved && usages[i].targetId == targetId)
            hits = hits + 1u;
    }
    return hits;
}

/**
 * Counts metadata declarations inside a given directory with optional kind filter.
 * @param index      target project index
 * @param dirId      1-based directory id
 * @param kindFilter META_KIND_UNKNOWN counts all kinds
 * @return matching declaration count
 */
u32 ParseProjectIndex_countMetasInDir(const ParseProjectIndex *index, u32 dirId,
                                      ParseMetaKind kindFilter)
{
    if (!index || dirId == 0u)
        return 0u;

    u32 count = ParseProjectIndex_metaCount(index);
    const ParseMetaEntry *metas = ParseProjectIndex_metasField(index);
    u32 hits = 0u;
    for (u32 i = 0u; i < count; i++) {
        if (metas[i].dirId != dirId)
            continue;

        if (kindFilter != META_KIND_UNKNOWN && metas[i].kind != kindFilter)
            continue;

        hits = hits + 1u;
    }
    return hits;
}

/**
 * Counts metadata declarations inside a given file with optional kind filter.
 * @param index      target project index
 * @param fileId     1-based file id
 * @param kindFilter META_KIND_UNKNOWN counts all kinds
 * @return matching declaration count
 */
u32 ParseProjectIndex_countMetasInFile(const ParseProjectIndex *index, u32 fileId,
                                       ParseMetaKind kindFilter)
{
    if (!index || fileId == 0u)
        return 0u;

    u32 count = ParseProjectIndex_metaCount(index);
    const ParseMetaEntry *metas = ParseProjectIndex_metasField(index);
    u32 hits = 0u;
    for (u32 i = 0u; i < count; i++) {
        if (metas[i].fileId != fileId)
            continue;

        if (kindFilter != META_KIND_UNKNOWN && metas[i].kind != kindFilter)
            continue;

        hits = hits + 1u;
    }
    return hits;
}

/**
 * Returns the canonical string name of a ParseLangId.
 * @param lang language id enum
 * @return static string name
 */
string ParseLangId_name(ParseLangId lang)
{
    switch (lang) {
        case PARSE_LANG_C:           return "c";
        case PARSE_LANG_CPP:         return "cpp";
        case PARSE_LANG_OBJC:        return "objc";
        case PARSE_LANG_OBJCPP:      return "objcpp";
        case PARSE_LANG_CSHARP:      return "csharp";
        case PARSE_LANG_JAVA:        return "java";
        case PARSE_LANG_PYTHON:      return "python";
        case PARSE_LANG_VB:          return "vb";
        case PARSE_LANG_MARKDOWN:    return "markdown";
        case PARSE_LANG_RUST:        return "rust";
        case PARSE_LANG_DIFF:        return "diff";
        case PARSE_LANG_HTML:        return "html";
        case PARSE_LANG_XML:         return "xml";
        case PARSE_LANG_YAML:        return "yaml";
        case PARSE_LANG_JAVASCRIPT:  return "javascript";
        case PARSE_LANG_TYPESCRIPT:  return "typescript";
        case PARSE_LANG_PHP:         return "php";
        case PARSE_LANG_ZIG:         return "zig";
        case PARSE_LANG_ODIN:        return "odin";
        case PARSE_LANG_ARDUINO:     return "arduino";
        case PARSE_LANG_CSS:         return "css";
        case PARSE_LANG_JSON:        return "json";
        case PARSE_LANG_GO:          return "go";
        case PARSE_LANG_SWIFT:       return "swift";
        case PARSE_LANG_KOTLIN:      return "kotlin";
        case PARSE_LANG_GLSL:        return "glsl";
        case PARSE_LANG_PLAINTEXT:   return "plaintext";
        case PARSE_LANG_TOML:        return "toml";
        case PARSE_LANG_SHELL:       return "shell";
        case PARSE_LANG_LUA:         return "lua";
        case PARSE_LANG_CMAKE:       return "cmake";
        case PARSE_LANG_LEAN:        return "lean";
        case PARSE_LANG_MATHEMATICA: return "mathematica";
        case PARSE_LANG_SQL:         return "sql";
        case PARSE_LANG_ENV:         return "env";
        case PARSE_LANG_CSV:         return "csv";
        case PARSE_LANG_ASSEMBLY:    return "assembly";
        default:                     return "unknown";
    }
}

/**
 * Infers a ParseLangId from a file path extension or well-known filename.
 * @param path file path string
 * @return inferred ParseLangId or PARSE_LANG_UNKNOWN
 */
ParseLangId ParseLangId_fromPath(string path)
{
    if (!path)
        return PARSE_LANG_UNKNOWN;

    if (ParseProjectIndex_endsWithI(path, ".c") || ParseProjectIndex_endsWithI(path, ".h"))
        return PARSE_LANG_C;

    if (ParseProjectIndex_endsWithI(path, ".cpp") || ParseProjectIndex_endsWithI(path, ".cc") ||
        ParseProjectIndex_endsWithI(path, ".cxx") || ParseProjectIndex_endsWithI(path, ".hpp") ||
        ParseProjectIndex_endsWithI(path, ".hh") || ParseProjectIndex_endsWithI(path, ".hxx")) {
        return PARSE_LANG_CPP;
    }

    if (ParseProjectIndex_endsWithI(path, ".mm"))
        return PARSE_LANG_OBJCPP;

    if (ParseProjectIndex_endsWithI(path, ".m"))
        return PARSE_LANG_OBJC;

    if (ParseProjectIndex_endsWithI(path, ".cs"))
        return PARSE_LANG_CSHARP;

    if (ParseProjectIndex_endsWithI(path, ".java"))
        return PARSE_LANG_JAVA;

    if (ParseProjectIndex_endsWithI(path, ".py") || ParseProjectIndex_endsWithI(path, ".pyi"))
        return PARSE_LANG_PYTHON;

    if (ParseProjectIndex_endsWithI(path, ".vb") || ParseProjectIndex_endsWithI(path, ".bas"))
        return PARSE_LANG_VB;

    if (ParseProjectIndex_endsWithI(path, ".md") || ParseProjectIndex_endsWithI(path, ".markdown"))
        return PARSE_LANG_MARKDOWN;

    if (ParseProjectIndex_endsWithI(path, ".rs"))
        return PARSE_LANG_RUST;

    if (ParseProjectIndex_endsWithI(path, ".diff") || ParseProjectIndex_endsWithI(path, ".patch"))
        return PARSE_LANG_DIFF;

    if (ParseProjectIndex_endsWithI(path, ".html") || ParseProjectIndex_endsWithI(path, ".htm") ||
        ParseProjectIndex_endsWithI(path, ".xhtml")) {
        return PARSE_LANG_HTML;
    }

    if (ParseProjectIndex_endsWithI(path, ".xml") || ParseProjectIndex_endsWithI(path, ".svg") ||
        ParseProjectIndex_endsWithI(path, ".plist") || ParseProjectIndex_endsWithI(path, ".icls") ||
        ParseProjectIndex_endsWithI(path, ".xsd") || ParseProjectIndex_endsWithI(path, ".xsl")) {
        return PARSE_LANG_XML;
    }

    if (ParseProjectIndex_endsWithI(path, ".yaml") || ParseProjectIndex_endsWithI(path, ".yml"))
        return PARSE_LANG_YAML;

    if (ParseProjectIndex_endsWithI(path, ".js") || ParseProjectIndex_endsWithI(path, ".mjs") ||
        ParseProjectIndex_endsWithI(path, ".cjs") || ParseProjectIndex_endsWithI(path, ".jsx")) {
        return PARSE_LANG_JAVASCRIPT;
    }

    if (ParseProjectIndex_endsWithI(path, ".ts") || ParseProjectIndex_endsWithI(path, ".mts") ||
        ParseProjectIndex_endsWithI(path, ".cts") || ParseProjectIndex_endsWithI(path, ".tsx")) {
        return PARSE_LANG_TYPESCRIPT;
    }

    if (ParseProjectIndex_endsWithI(path, ".php") || ParseProjectIndex_endsWithI(path, ".phtml"))
        return PARSE_LANG_PHP;

    if (ParseProjectIndex_endsWithI(path, ".zig"))
        return PARSE_LANG_ZIG;

    if (ParseProjectIndex_endsWithI(path, ".odin"))
        return PARSE_LANG_ODIN;

    if (ParseProjectIndex_endsWithI(path, ".ino") || ParseProjectIndex_endsWithI(path, ".pde"))
        return PARSE_LANG_ARDUINO;

    if (ParseProjectIndex_endsWithI(path, ".css") || ParseProjectIndex_endsWithI(path, ".scss") ||
        ParseProjectIndex_endsWithI(path, ".less")) {
        return PARSE_LANG_CSS;
    }

    if (ParseProjectIndex_endsWithI(path, ".json") || ParseProjectIndex_endsWithI(path, ".jsonc"))
        return PARSE_LANG_JSON;

    if (ParseProjectIndex_endsWithI(path, ".go"))
        return PARSE_LANG_GO;

    if (ParseProjectIndex_endsWithI(path, ".swift"))
        return PARSE_LANG_SWIFT;

    if (ParseProjectIndex_endsWithI(path, ".kt") || ParseProjectIndex_endsWithI(path, ".kts"))
        return PARSE_LANG_KOTLIN;

    if (ParseProjectIndex_endsWithI(path, ".glsl") || ParseProjectIndex_endsWithI(path, ".vert") ||
        ParseProjectIndex_endsWithI(path, ".frag") || ParseProjectIndex_endsWithI(path, ".metal")) {
        return PARSE_LANG_GLSL;
    }

    if (ParseProjectIndex_endsWithI(path, ".toml"))
        return PARSE_LANG_TOML;

    if (ParseProjectIndex_endsWithI(path, ".sh") || ParseProjectIndex_endsWithI(path, ".zsh") ||
        ParseProjectIndex_endsWithI(path, ".bash") || ParseProjectIndex_endsWithI(path, ".fish")) {
        return PARSE_LANG_SHELL;
    }

    if (ParseProjectIndex_endsWithI(path, ".lua"))
        return PARSE_LANG_LUA;

    if (ParseProjectIndex_endsWithI(path, "CMakeLists.txt") || ParseProjectIndex_endsWithI(path, ".cmake") ||
        ParseProjectIndex_endsWithI(path, "Makefile") || ParseProjectIndex_endsWithI(path, ".mk")) {
        return PARSE_LANG_CMAKE;
    }

    if (ParseProjectIndex_endsWithI(path, ".lean"))
        return PARSE_LANG_LEAN;

    if (ParseProjectIndex_endsWithI(path, ".wl") || ParseProjectIndex_endsWithI(path, ".wls") ||
        ParseProjectIndex_endsWithI(path, ".nb")) {
        return PARSE_LANG_MATHEMATICA;
    }

    if (ParseProjectIndex_endsWithI(path, ".sql") || ParseProjectIndex_endsWithI(path, ".sqlite"))
        return PARSE_LANG_SQL;

    if (ParseProjectIndex_endsWithI(path, ".env") || strstr(path, ".env.") != nullptr)
        return PARSE_LANG_ENV;

    if (ParseProjectIndex_endsWithI(path, ".csv") || ParseProjectIndex_endsWithI(path, ".tsv") ||
        ParseProjectIndex_endsWithI(path, ".ssv")) {
        return PARSE_LANG_CSV;
    }

    if (ParseProjectIndex_endsWithI(path, ".s") || ParseProjectIndex_endsWithI(path, ".asm"))
        return PARSE_LANG_ASSEMBLY;

    if (ParseProjectIndex_endsWithI(path, ".txt") || ParseProjectIndex_endsWithI(path, ".log") ||
        ParseProjectIndex_endsWithI(path, "LICENSE") || ParseProjectIndex_endsWithI(path, ".gitignore")) {
        return PARSE_LANG_PLAINTEXT;
    }

    return PARSE_LANG_UNKNOWN;
}

/**
 * Classifies a path into header, source, doc, or config file kind.
 * @param path file path string
 * @return inferred ParseFileKind
 */
ParseFileKind ParseFileKind_fromPath(string path)
{
    if (!path)
        return PARSE_FILE_UNKNOWN;

    if (ParseProjectIndex_endsWithI(path, ".h") || ParseProjectIndex_endsWithI(path, ".hpp") ||
        ParseProjectIndex_endsWithI(path, ".hh") || ParseProjectIndex_endsWithI(path, ".hxx") ||
        ParseProjectIndex_endsWithI(path, ".pyi")) {
        return PARSE_FILE_HEADER;
    }

    if (ParseProjectIndex_endsWithI(path, ".md") || ParseProjectIndex_endsWithI(path, ".markdown") ||
        ParseProjectIndex_endsWithI(path, ".txt")) {
        return PARSE_FILE_DOC;
    }

    if (ParseProjectIndex_endsWithI(path, ".json") || ParseProjectIndex_endsWithI(path, ".toml") ||
        ParseProjectIndex_endsWithI(path, ".yml") || ParseProjectIndex_endsWithI(path, ".yaml")) {
        return PARSE_FILE_CONFIG;
    }

    return PARSE_FILE_SOURCE;
}

/**
 * Returns the display string name of a ParseMetaKind.
 * @param kind metadata kind enum
 * @return static string name
 */
string ParseMetaKind_name(ParseMetaKind kind)
{
    switch (kind) {
        case META_KIND_DIRECTORY:       return "directory";
        case META_KIND_FILE:            return "file";
        case META_KIND_HEADER:          return "header";
        case META_KIND_SOURCE:          return "source";
        case META_KIND_IMPORT:          return "import";
        case META_KIND_NAMESPACE:       return "namespace";
        case META_KIND_CLASS:           return "class";
        case META_KIND_ABSTRACT_CLASS:  return "abstract_class";
        case META_KIND_INTERFACE:       return "interface";
        case META_KIND_PROTOCOL:        return "protocol";
        case META_KIND_TRAIT:           return "trait";
        case META_KIND_STRUCT:          return "struct";
        case META_KIND_UNION:           return "union";
        case META_KIND_ENUM:            return "enum";
        case META_KIND_ENUM_VALUE:      return "enum_value";
        case META_KIND_TYPEDEF:         return "typedef";
        case META_KIND_FUNCTION:        return "function";
        case META_KIND_METHOD:          return "method";
        case META_KIND_ABSTRACT_METHOD: return "abstract_method";
        case META_KIND_CONSTRUCTOR:     return "constructor";
        case META_KIND_DESTRUCTOR:      return "destructor";
        case META_KIND_MACRO_VAR:       return "macro_var";
        case META_KIND_MACRO_FUNC:      return "macro_func";
        case META_KIND_GLOBAL_VAR:      return "global_var";
        case META_KIND_STATIC_VAR:      return "static_var";
        case META_KIND_LOCAL_VAR:       return "local_var";
        case META_KIND_FIELD:           return "field";
        case META_KIND_PROPERTY:        return "property";
        case META_KIND_PARAMETER:       return "parameter";
        case META_KIND_HEADING:         return "heading";
        default:                        return "unknown";
    }
}

/**
 * Returns the display string name of a ParseUsageKind.
 * @param kind usage kind enum
 * @return static string name
 */
string ParseUsageKind_name(ParseUsageKind kind)
{
    switch (kind) {
        case USAGE_KIND_DECL:         return "decl";
        case USAGE_KIND_DEF:          return "def";
        case USAGE_KIND_READ:         return "read";
        case USAGE_KIND_WRITE:        return "write";
        case USAGE_KIND_REREF:        return "reref";
        case USAGE_KIND_CALL:         return "call";
        case USAGE_KIND_FIELD_ACCESS: return "field_access";
        case USAGE_KIND_TYPE_REF:     return "type_ref";
        case USAGE_KIND_IMPORT:       return "import";
        case USAGE_KIND_MACRO_EXPAND: return "macro_expand";
        case USAGE_KIND_ALLOC:        return "alloc";
        case USAGE_KIND_FREE:         return "free";
        case USAGE_KIND_OVERRIDE:     return "override";
        case USAGE_KIND_IMPLEMENT:    return "implement";
        default:                      return "unknown";
    }
}

/**
 * Resolves a canonical language string (e.g. "c", "java", "rust") to ParseLangId.
 * @param name language name string
 * @return matching ParseLangId or PARSE_LANG_UNKNOWN
 */
ParseLangId ParseLangId_fromName(string name)
{
    if (!name)
        return PARSE_LANG_UNKNOWN;

    for (u32 id = 1u; id <= (u32) PARSE_LANG_ASSEMBLY; id++) {
        if (string_equals(ParseLangId_name((ParseLangId) id), name))
            return (ParseLangId) id;
    }
    return PARSE_LANG_UNKNOWN;
}

/**
 * Returns the display string name of a ParseConfidence level.
 * @param conf confidence enum
 * @return static string name
 */
string ParseConfidence_name(ParseConfidence conf)
{
    switch (conf) {
        case PARSE_CONF_LEXICAL:    return "lexical";
        case PARSE_CONF_STRUCTURAL: return "structural";
        case PARSE_CONF_COMPILER:   return "compiler";
        default:                    return "unknown";
    }
}

/**
 * Returns the canonical string tag of a ParseLangVersion.
 * @param ver language version enum
 * @return static string tag
 */
string ParseLangVersion_name(ParseLangVersion ver)
{
    switch (ver) {
        case PARSE_VER_C89:      return "c89";
        case PARSE_VER_C99:      return "c99";
        case PARSE_VER_C11:      return "c11";
        case PARSE_VER_C17:      return "c17";
        case PARSE_VER_C23:      return "c23";
        case PARSE_VER_JAVA8:    return "java8";
        case PARSE_VER_JAVA14:   return "java14";
        case PARSE_VER_JAVA16:   return "java16";
        case PARSE_VER_JAVA17:   return "java17";
        case PARSE_VER_JAVA21:   return "java21";
        case PARSE_VER_JAVA25:   return "java25";
        case PARSE_VER_RUST2015: return "rust2015";
        case PARSE_VER_RUST2018: return "rust2018";
        case PARSE_VER_RUST2021: return "rust2021";
        case PARSE_VER_RUST2024: return "rust2024";
        default:                 return "auto";
    }
}

/**
 * Parses a canonical version tag string into a ParseLangVersion enum.
 * @param name version tag string (e.g. "c23", "java25", "rust2024")
 * @return matching ParseLangVersion or PARSE_VER_AUTO
 */
ParseLangVersion ParseLangVersion_fromName(string name)
{
    if (!name)
        return PARSE_VER_AUTO;

    if (string_equals(name, "c89") || string_equals(name, "c90"))
        return PARSE_VER_C89;

    if (string_equals(name, "c99"))
        return PARSE_VER_C99;

    if (string_equals(name, "c11"))
        return PARSE_VER_C11;

    if (string_equals(name, "c17") || string_equals(name, "c18"))
        return PARSE_VER_C17;

    if (string_equals(name, "c23") || string_equals(name, "gnu23"))
        return PARSE_VER_C23;

    if (string_equals(name, "java8"))
        return PARSE_VER_JAVA8;

    if (string_equals(name, "java14"))
        return PARSE_VER_JAVA14;

    if (string_equals(name, "java16"))
        return PARSE_VER_JAVA16;

    if (string_equals(name, "java17"))
        return PARSE_VER_JAVA17;

    if (string_equals(name, "java21"))
        return PARSE_VER_JAVA21;

    if (string_equals(name, "java25"))
        return PARSE_VER_JAVA25;

    if (string_equals(name, "rust2015"))
        return PARSE_VER_RUST2015;

    if (string_equals(name, "rust2018"))
        return PARSE_VER_RUST2018;

    if (string_equals(name, "rust2021"))
        return PARSE_VER_RUST2021;

    if (string_equals(name, "rust2024"))
        return PARSE_VER_RUST2024;

    return PARSE_VER_AUTO;
}

static bool ParseLangVersion_hasWord(string src, bytes len, string word)
{
    if (!src || !word)
        return false;

    bytes wlen = strlen(word);
    if (wlen == 0u || len < wlen)
        return false;

    for (bytes i = 0u; i + wlen <= len; i++) {
        if (memcmp(src + i, word, wlen) != 0)
            continue;

        bool leftOk = (i == 0u);
        if (!leftOk) {
            u8 l = (u8) src[i - 1u];
            leftOk = !((l >= (u8) 'a' && l <= (u8) 'z') ||
                       (l >= (u8) 'A' && l <= (u8) 'Z') ||
                       (l >= (u8) '0' && l <= (u8) '9') || l == (u8) '_');
        }
        bool rightOk = (i + wlen == len);
        if (!rightOk) {
            u8 r = (u8) src[i + wlen];
            rightOk = !((r >= (u8) 'a' && r <= (u8) 'z') ||
                        (r >= (u8) 'A' && r <= (u8) 'Z') ||
                        (r >= (u8) '0' && r <= (u8) '9') || r == (u8) '_');
        }
        if (leftOk && rightOk)
            return true;
    }
    return false;
}

static bool ParseLangVersion_hasSubstr(string src, bytes len, string sub)
{
    if (!src || !sub)
        return false;

    bytes slen = strlen(sub);
    if (slen == 0u || len < slen)
        return false;

    for (bytes i = 0u; i + slen <= len; i++) {
        if (memcmp(src + i, sub, slen) == 0)
            return true;
    }
    return false;
}

/**
 * Auto-detects the language standard / edition / flavor from source content.
 * @param lang   parsed ParseLangId
 * @param source source text buffer
 * @param length byte length of source
 * @return detected ParseLangVersion, or PARSE_VER_AUTO when unversioned
 */
ParseLangVersion ParseLangVersion_detect(ParseLangId lang, string source, bytes length)
{
    if (!source || length == 0u)
        return PARSE_VER_AUTO;

    if (lang == PARSE_LANG_C) {
        if (ParseLangVersion_hasWord(source, length, "nullptr") ||
            ParseLangVersion_hasWord(source, length, "constexpr") ||
            ParseLangVersion_hasWord(source, length, "typeof") ||
            ParseLangVersion_hasWord(source, length, "typeof_unqual") ||
            ParseLangVersion_hasSubstr(source, length, "[[") ||
            ParseLangVersion_hasSubstr(source, length, ";;") ||
            ParseLangVersion_hasSubstr(source, length, "#embed")) {
            return PARSE_VER_C23;
        }
        if (ParseLangVersion_hasWord(source, length, "_Static_assert") ||
            ParseLangVersion_hasWord(source, length, "_Generic") ||
            ParseLangVersion_hasWord(source, length, "_Alignas") ||
            ParseLangVersion_hasWord(source, length, "_Alignof") ||
            ParseLangVersion_hasWord(source, length, "_Atomic") ||
            ParseLangVersion_hasWord(source, length, "_Thread_local") ||
            ParseLangVersion_hasSubstr(source, length, "<stdatomic.h>")) {
            return PARSE_VER_C11;
        }
        if (ParseLangVersion_hasWord(source, length, "inline") ||
            ParseLangVersion_hasWord(source, length, "restrict") ||
            ParseLangVersion_hasWord(source, length, "_Bool") ||
            ParseLangVersion_hasSubstr(source, length, "<stdint.h>") ||
            ParseLangVersion_hasSubstr(source, length, "<stdbool.h>") ||
            ParseLangVersion_hasSubstr(source, length, "//")) {
            return PARSE_VER_C99;
        }
        return PARSE_VER_C89;
    }

    if (lang == PARSE_LANG_JAVA) {
        bool hasCompactMain = ParseLangVersion_hasSubstr(source, length, "void main()") &&
                              !ParseLangVersion_hasWord(source, length, "class");
        if (hasCompactMain ||
            ParseLangVersion_hasSubstr(source, length, "import module ") ||
            ParseLangVersion_hasSubstr(source, length, "IO.println(")) {
            return PARSE_VER_JAVA25;
        }
        if (ParseLangVersion_hasSubstr(source, length, "Thread.ofVirtual") ||
            ParseLangVersion_hasWord(source, length, "SequencedCollection") ||
            (ParseLangVersion_hasWord(source, length, "case") &&
             ParseLangVersion_hasWord(source, length, "when"))) {
            return PARSE_VER_JAVA21;
        }
        if (ParseLangVersion_hasWord(source, length, "sealed") ||
            ParseLangVersion_hasWord(source, length, "permits")) {
            return PARSE_VER_JAVA17;
        }
        if (ParseLangVersion_hasWord(source, length, "record")) {
            return PARSE_VER_JAVA16;
        }
        if (ParseLangVersion_hasWord(source, length, "yield") ||
            ParseLangVersion_hasSubstr(source, length, "->")) {
            return PARSE_VER_JAVA14;
        }
        return PARSE_VER_JAVA8;
    }

    if (lang == PARSE_LANG_RUST) {
        if (ParseLangVersion_hasWord(source, length, "gen") ||
            ParseLangVersion_hasSubstr(source, length, "unsafe extern")) {
            return PARSE_VER_RUST2024;
        }
        if (ParseLangVersion_hasSubstr(source, length, "extern crate ") ||
            ParseLangVersion_hasSubstr(source, length, "try!(")) {
            return PARSE_VER_RUST2015;
        }
        return PARSE_VER_RUST2021;
    }

    return PARSE_VER_AUTO;
}
