#include "vex.h"
#include "adapters/parse_adapter.h"
#include "nio/parse_memory.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ParseEngine
 * ============================================================================
 * Multi-language coordinator for most-vexing-parse. Owns a ParseProjectIndex
 * (Pillar 1), registers hot-swappable ParseAdapter vtables across all 13
 * supported languages, dispatches per-file parsing into ParseFileResult
 * artifacts (VarSequence Pillar 2, GrammarReport Pillar 3, HighlightStream
 * Pillar 4), and runs global cross-file usage resolution.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: ParseEngine & ParseFileResult (adapters/parse_engine.c)
 * ============================================================================
 * Multi-language parse driver and per-file result container.
 *
 * --FIELDS-------------------------------
 * private  ParseProjectIndex *index       owns global project index, 1:1
 * private  ParseAdapter adapters[]        registered language adapters
 * private  u32 adapterCount               active adapter count
 * private  ParseFileResult **fileResults  owns per-file results, 1:N
 * private  u32 fileResultCount            active file result count
 * private  u32 fileResultCap              allocated file result capacity
 *
 * --CONSTRUCTORS-------------------------
 * public   ParseFileResult_2(fileId, lang) allocates per-file result
 * public   ParseEngine_0()                 allocates empty parse engine
 *
 * --FUNCTIONS----------------------------
 * public   ParseFileResult_destroy         frees highlights, sequence, grammar, result
 * public   ParseFileResult_addSpan         appends a syntax highlight span
 * public   ParseFileResult_countSpansOfKind counts spans by highlight kind
 * public   ParseEngine_destroy             frees index, results, and engine
 * public   ParseEngine_registerAdapter     registers or replaces an adapter
 * public   ParseEngine_registerBuiltinAdapters registers all 13 built-ins
 * public   ParseEngine_findAdapter         finds adapter for ParseLangId
 * public   ParseEngine_addDirectory        registers a project directory
 * public   ParseEngine_parseFile           parses a file across all 4 pillars
 * public   ParseEngine_resolveProject      resolves cross-file usages globally
 *
 * --GETTERS------------------------------
 * public   ParseFileResult_highlights      returns owned HighlightStream
 * public   ParseFileResult_sequence        returns owned VarSequence
 * public   ParseFileResult_grammar         returns owned GrammarReport
 * public   ParseFileResult_spanCount       returns highlight span count
 * public   ParseFileResult_spanAt          returns highlight span at index
 * public   ParseFileResult_fileId          returns owning file id
 * public   ParseFileResult_lang            returns language id
 * public   ParseEngine_index               returns owned ParseProjectIndex
 * public   ParseEngine_resultForFile       returns cached ParseFileResult
 * ============================================================================
 */

;;GETTER
u32 ParseFileResult_fileId(const ParseFileResult *res)
{
    if (!res)
        return 0u;

    return (*res).fileId;
}

;;GETTER
ParseLangId ParseFileResult_lang(const ParseFileResult *res)
{
    if (!res)
        return PARSE_LANG_UNKNOWN;

    return (*res).lang;
}

;;GETTER
HighlightStream *ParseFileResult_highlights(const ParseFileResult *res)
{
    if (!res)
        return nullptr;

    return (*res).highlights;
}

;;GETTER
VarSequence *ParseFileResult_sequence(const ParseFileResult *res)
{
    if (!res)
        return nullptr;

    return (*res).sequence;
}

;;GETTER
GrammarReport *ParseFileResult_grammar(const ParseFileResult *res)
{
    if (!res)
        return nullptr;

    return (*res).grammar;
}

;;SETTER
static fn ParseFileResult_setInit(ParseFileResult *res, u32 fileId, ParseLangId lang,
                                  HighlightStream *highlights, VarSequence *sequence,
                                  GrammarReport *grammar)
{
    if (!res)
        return;

    (*res).fileId = fileId;
    (*res).lang = lang;
    (*res).highlights = highlights;
    (*res).sequence = sequence;
    (*res).grammar = grammar;
}

;;CONSTRUCTOR
ParseFileResult *ParseFileResult_2(u32 fileId, ParseLangId lang)
{
    ParseFileResult *res = (ParseFileResult*) MemoryArena_alloc(
        Parse_arena(), 0, sizeof(ParseFileResult));
    if (!res)
        return nullptr;

    memset(res, 0, sizeof(ParseFileResult));
    HighlightStream *highlights = HighlightStream();
    VarSequence *sequence = VarSequence();
    GrammarReport *grammar = GrammarReport();
    if (!highlights || !sequence || !grammar) {
        HighlightStream_destroy(highlights);
        VarSequence_destroy(sequence);
        GrammarReport_destroy(grammar);
        (discard) MemoryArena_free(Parse_arena(), res);
        return nullptr;
    }

    ParseFileResult_setInit(res, fileId, lang, highlights, sequence, grammar);
    return res;
}

;;DECONSTRUCT
fn ParseFileResult_destroy(ParseFileResult *res)
{
    if (!res)
        return;

    HighlightStream_destroy(ParseFileResult_highlights(res));
    VarSequence_destroy(ParseFileResult_sequence(res));
    GrammarReport_destroy(ParseFileResult_grammar(res));
    (discard) MemoryArena_free(Parse_arena(), res);
}

/**
 * Appends a syntax highlight span to a per-file parse result's HighlightStream.
 * @param res       target ParseFileResult
 * @param byteStart 0-based inclusive start byte offset
 * @param byteEnd   0-based exclusive end byte offset
 * @param line      1-based line number
 * @param column    1-based column number
 * @param kind      semantic highlight role
 * @return true on success, false on allocation failure
 */
bool ParseFileResult_addSpan(ParseFileResult *res, u32 byteStart, u32 byteEnd,
                             u32 line, u32 column, ParseHighlightKind kind)
{
    if (!res)
        return false;

    return HighlightStream_add(ParseFileResult_highlights(res),
                               byteStart, byteEnd, line, column, kind);
}

;;GETTER
u32 ParseFileResult_spanCount(const ParseFileResult *res)
{
    if (!res)
        return 0u;

    return HighlightStream_count(ParseFileResult_highlights(res));
}

;;GETTER
const ParseHighlightSpan *ParseFileResult_spanAt(const ParseFileResult *res, u32 i)
{
    if (!res)
        return nullptr;

    return HighlightStream_at(ParseFileResult_highlights(res), i);
}

/**
 * Counts highlight spans matching kind in res.
 * @param res  target ParseFileResult
 * @param kind highlight category
 * @return count of matching spans
 */
u32 ParseFileResult_countSpansOfKind(const ParseFileResult *res, ParseHighlightKind kind)
{
    if (!res)
        return 0u;

    return HighlightStream_countOfKind(ParseFileResult_highlights(res), kind);
}

;;GETTER
ParseProjectIndex *ParseEngine_index(const ParseEngine *engine)
{
    if (!engine)
        return nullptr;

    return (*engine).index;
}

;;SETTER
static fn ParseEngine_setIndexField(ParseEngine *engine, ParseProjectIndex *idx)
{
    if (engine)
        (*engine).index = idx;
}

;;GETTER
static u32 ParseEngine_adapterCountField(const ParseEngine *engine)
{
    if (!engine)
        return 0u;

    return (*engine).adapterCount;
}

;;SETTER
static fn ParseEngine_setAdapterCountField(ParseEngine *engine, u32 count)
{
    if (engine)
        (*engine).adapterCount = count;
}

;;GETTER
static const ParseAdapter *ParseEngine_adapterAtPtr(const ParseEngine *engine, u32 i)
{
    if (!engine || i >= PARSE_MAX_ADAPTERS)
        return nullptr;

    return &(*engine).adapters[i];
}

;;SETTER
static fn ParseEngine_setAdapterAt(ParseEngine *engine, u32 i, ParseAdapter adapter)
{
    if (engine && i < PARSE_MAX_ADAPTERS)
        (*engine).adapters[i] = adapter;
}

;;GETTER
static ParseFileResult **ParseEngine_resultsField(const ParseEngine *engine)
{
    if (!engine)
        return nullptr;

    return (*engine).fileResults;
}

;;GETTER
static u32 ParseEngine_resultCountField(const ParseEngine *engine)
{
    if (!engine)
        return 0u;

    return (*engine).fileResultCount;
}

;;GETTER
static u32 ParseEngine_resultCapField(const ParseEngine *engine)
{
    if (!engine)
        return 0u;

    return (*engine).fileResultCap;
}

;;SETTER
static fn ParseEngine_setResults(ParseEngine *engine, ParseFileResult **results, u32 count, u32 cap)
{
    if (!engine)
        return;

    (*engine).fileResults = results;
    (*engine).fileResultCount = count;
    (*engine).fileResultCap = cap;
}

;;CONSTRUCTOR
ParseEngine *ParseEngine_0()
{
    ParseEngine *engine = (ParseEngine*) MemoryArena_alloc(
        Parse_arena(), 0, sizeof(ParseEngine));
    if (!engine)
        return nullptr;

    memset(engine, 0, sizeof(ParseEngine));
    ParseProjectIndex *idx = ParseProjectIndex();
    if (!idx) {
        (discard) MemoryArena_free(Parse_arena(), engine);
        return nullptr;
    }

    ParseEngine_setIndexField(engine, idx);
    return engine;
}

;;DECONSTRUCT
fn ParseEngine_destroy(ParseEngine *engine)
{
    if (!engine)
        return;

    u32 count = ParseEngine_resultCountField(engine);
    ParseFileResult **results = ParseEngine_resultsField(engine);
    for (u32 i = 0u; i < count; i++)
        ParseFileResult_destroy(results[i]);

    if (results)
        (discard) MemoryArena_free(Parse_arena(), results);

    ParseProjectIndex_destroy(ParseEngine_index(engine));
    (discard) MemoryArena_free(Parse_arena(), engine);
}

/**
 * Registers or replaces a language adapter in engine.
 * @param engine  target ParseEngine
 * @param adapter adapter vtable to install
 * @return true on success, false if adapter invalid or table full
 */
bool ParseEngine_registerAdapter(ParseEngine *engine, ParseAdapter adapter)
{
    if (!engine || !adapter.parse || adapter.lang == PARSE_LANG_UNKNOWN)
        return false;

    u32 count = ParseEngine_adapterCountField(engine);
    for (u32 i = 0u; i < count; i++) {
        const ParseAdapter *existing = ParseEngine_adapterAtPtr(engine, i);
        if (existing) {
            ParseAdapter cur = *existing;
            if (cur.lang == adapter.lang) {
                ParseEngine_setAdapterAt(engine, i, adapter);
                return true;
            }
        }
    }

    if (count >= PARSE_MAX_ADAPTERS)
        return false;

    ParseEngine_setAdapterAt(engine, count, adapter);
    ParseEngine_setAdapterCountField(engine, count + 1u);
    return true;
}

/**
 * Registers all 13 built-in language adapters (C, C++, Objective-C, C#, Java,
 * Rust, Python, Visual Basic, YAML, HTML, XML, Markdown, and Diff).
 * @param engine target ParseEngine
 */
fn ParseEngine_registerBuiltinAdapters(ParseEngine *engine)
{
    if (!engine)
        return;

    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_c());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_cpp());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_objc());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_objcpp());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_csharp());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_java());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_python());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_vb());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_yaml());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_html());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_xml());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_markdown());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_rust());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_diff());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_javascript());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_typescript());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_php());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_zig());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_odin());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_arduino());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_css());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_json());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_go());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_swift());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_kotlin());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_glsl());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_plaintext());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_toml());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_shell());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_lua());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_cmake());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_lean());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_mathematica());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_sql());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_env());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_csv());
    (discard) ParseEngine_registerAdapter(engine, ParseAdapter_assembly());
}

/**
 * Finds the registered ParseAdapter matching lang.
 * @param engine target ParseEngine
 * @param lang   language id to look up
 * @return pointer to ParseAdapter, or nullptr if unregistered
 */
const ParseAdapter *ParseEngine_findAdapter(const ParseEngine *engine, ParseLangId lang)
{
    if (!engine || lang == PARSE_LANG_UNKNOWN)
        return nullptr;

    u32 count = ParseEngine_adapterCountField(engine);
    for (u32 i = 0u; i < count; i++) {
        const ParseAdapter *a = ParseEngine_adapterAtPtr(engine, i);
        if (a) {
            ParseAdapter cur = *a;
            if (cur.lang == lang)
                return a;
        }
    }
    return nullptr;
}

/**
 * Registers a directory in the engine's global ParseProjectIndex.
 * @param engine      target ParseEngine
 * @param path        directory path
 * @param parentDirId parent directory id (0 for root)
 * @return 1-based directory id
 */
u32 ParseEngine_addDirectory(ParseEngine *engine, string path, u32 parentDirId)
{
    if (!engine)
        return 0u;

    return ParseProjectIndex_registerDir(ParseEngine_index(engine), path, parentDirId);
}

/**
 * Parses a source file using its explicit or path-inferred adapter, updating
 * global project metadata, variable sequencing, grammar diagnostics, and
 * syntax highlights.
 * @param engine       target ParseEngine
 * @param dirId        owning directory id
 * @param path         file path
 * @param explicitLang explicit ParseLangId (PARSE_LANG_UNKNOWN infers from path)
 * @param source       source text buffer
 * @param length       source length in bytes
 * @return cached ParseFileResult pointer, or nullptr on failure
 */
ParseFileResult *ParseEngine_parseFile(ParseEngine *engine, u32 dirId, string path,
                                       ParseLangId explicitLang, string source, bytes length)
{
    if (!engine || !path || !source)
        return nullptr;

    ParseLangId lang = explicitLang != PARSE_LANG_UNKNOWN ? explicitLang : ParseLangId_fromPath(path);
    const ParseAdapter *adapter = ParseEngine_findAdapter(engine, lang);
    if (!adapter)
        return nullptr;

    ParseProjectIndex *idx = ParseEngine_index(engine);
    ParseFileKind fKind = ParseFileKind_fromPath(path);
    u32 fileId = ParseProjectIndex_registerFile(idx, path, dirId, lang, fKind);
    if (fileId == 0u)
        return nullptr;

    ParseProjectIndex_removeFileEntries(idx, fileId);

    ParseFileResult *res = ParseFileResult(fileId, lang);
    if (!res)
        return nullptr;

    ParseAdapter activeAdapter = *adapter;
    if (!activeAdapter.parse(idx, res, fileId, dirId, source, length)) {
        ParseFileResult_destroy(res);
        return nullptr;
    }

    (discard) VarSequence_analyze(ParseFileResult_sequence(res));

    u32 count = ParseEngine_resultCountField(engine);
    ParseFileResult **results = ParseEngine_resultsField(engine);
    for (u32 i = 0u; i < count; i++) {
        if (ParseFileResult_fileId(results[i]) == fileId) {
            ParseFileResult_destroy(results[i]);
            results[i] = res;
            return res;
        }
    }

    u32 cap = ParseEngine_resultCapField(engine);
    if (count >= cap) {
        u32 nextCap = cap == 0u ? 32u : cap * 2u;
        ParseFileResult **grown = (ParseFileResult**) MemoryArena_realloc(
            Parse_arena(), results, (bytes) nextCap * sizeof(ParseFileResult*));
        if (!grown) {
            ParseFileResult_destroy(res);
            return nullptr;
        }

        results = grown;
        cap = nextCap;
    }

    results[count] = res;
    ParseEngine_setResults(engine, results, count + 1u, cap);
    return res;
}

/**
 * Resolves all cross-file usages across every parsed file and language in engine.
 * @param engine target ParseEngine
 * @return total resolved usages
 */
u32 ParseEngine_resolveProject(ParseEngine *engine)
{
    if (!engine)
        return 0u;

    return ParseProjectIndex_resolveUsages(ParseEngine_index(engine));
}

/**
 * Retrieves the cached ParseFileResult for fileId.
 * @param engine target ParseEngine
 * @param fileId 1-based file id
 * @return cached ParseFileResult pointer, or nullptr
 */
const ParseFileResult *ParseEngine_resultForFile(const ParseEngine *engine, u32 fileId)
{
    if (!engine || fileId == 0u)
        return nullptr;

    u32 count = ParseEngine_resultCountField(engine);
    ParseFileResult **results = ParseEngine_resultsField(engine);
    for (u32 i = 0u; i < count; i++) {
        if (ParseFileResult_fileId(results[i]) == fileId)
            return results[i];
    }
    return nullptr;
}
