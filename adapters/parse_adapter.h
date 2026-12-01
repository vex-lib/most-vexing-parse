#ifndef PARSE_ADAPTERS_PARSE_ADAPTER_H
#define PARSE_ADAPTERS_PARSE_ADAPTER_H

#include "vex.h"
#include "metadata/metadata.h"
#include "sequence/sequence.h"
#include "grammar/grammar.h"
#include "highlight/highlight.h"

#define PARSE_MAX_ADAPTERS 64u

;;CLASSNAME("ParseFileResult")

/**
 * Per-file parse artifact holding syntax highlights, variable sequencing, and
 * grammar/semantic diagnostics. Global declarations and usages are emitted
 * directly into the owning ParseProjectIndex so cross-file queries stay unified.
 *
 * u32 fileId                  - owning file id in ParseProjectIndex
 * ParseLangId lang            - adapter language that produced this result
 * ParseLangVersion version    - detected or configured language version
 * bool hasEntryPoint          - true when file defines a runnable entry point
 * HighlightStream *highlights - owns syntax highlight spans, 1:1
 * VarSequence *sequence       - owns per-file variable sequencing tracker, 1:1
 * GrammarReport *grammar      - owns per-file grammar/semantic diagnostics, 1:1
 */
typedef struct ParseFileResult {
    u32 fileId;
    ParseLangId lang;
    ParseLangVersion version;
    bool hasEntryPoint;
    HighlightStream *highlights;
    VarSequence *sequence;
    GrammarReport *grammar;
} ParseFileResult;

typedef bool (*ParseAdapterRunFn)(ParseProjectIndex *index, ParseFileResult *outResult,
                                  u32 fileId, u32 dirId, string source, bytes length);

;;CLASSNAME("ParseAdapter")

/**
 * Hot-swappable language adapter vtable contract.
 *
 * string languageId       - canonical language id string (e.g. "c", "objc", "java")
 * ParseLangId lang        - enum language id
 * ParseAdapterRunFn parse - parses source into metadata, sequence, grammar, and highlights
 */
typedef struct ParseAdapter {
    string languageId;
    ParseLangId lang;
    ParseAdapterRunFn parse;
} ParseAdapter;

;;CLASSNAME("ParseEngine")

/**
 * Multi-language parse coordinator owning a ParseProjectIndex, registered
 * language adapters, and per-file ParseFileResult cache.
 *
 * ParseProjectIndex *index       - owns global project metadata/usages index, 1:1
 * ParseAdapter adapters[]        - registered language adapter vtables
 * u32 adapterCount               - active adapter count
 * ParseFileResult **fileResults  - owns per-file results, 1:N
 * u32 fileResultCount            - active file result count
 * u32 fileResultCap              - allocated file result capacity
 */
typedef struct ParseEngine {
    ParseProjectIndex *index;
    ParseAdapter adapters[PARSE_MAX_ADAPTERS];
    u32 adapterCount;
    ParseLangVersion langVersions[PARSE_MAX_ADAPTERS];
    ParseFileResult **fileResults;
    u32 fileResultCount;
    u32 fileResultCap;
} ParseEngine;

ParseFileResult *ParseFileResult_2(u32 fileId, ParseLangId lang);
#define ParseFileResult(...) CONSTRUCTOR_DISPATCH(ParseFileResult, __VA_ARGS__)
fn ParseFileResult_destroy(ParseFileResult *res);
bool ParseFileResult_addSpan(ParseFileResult *res, u32 byteStart, u32 byteEnd,
                             u32 line, u32 column, ParseHighlightKind kind);
u32 ParseFileResult_spanCount(const ParseFileResult *res);
const ParseHighlightSpan *ParseFileResult_spanAt(const ParseFileResult *res, u32 i);
u32 ParseFileResult_countSpansOfKind(const ParseFileResult *res, ParseHighlightKind kind);
HighlightStream *ParseFileResult_highlights(const ParseFileResult *res);
VarSequence *ParseFileResult_sequence(const ParseFileResult *res);
GrammarReport *ParseFileResult_grammar(const ParseFileResult *res);
u32 ParseFileResult_fileId(const ParseFileResult *res);
ParseLangId ParseFileResult_lang(const ParseFileResult *res);
ParseLangVersion ParseFileResult_version(const ParseFileResult *res);
fn ParseFileResult_setVersion(ParseFileResult *res, ParseLangVersion version);
bool ParseFileResult_hasEntryPoint(const ParseFileResult *res);
fn ParseFileResult_setHasEntryPoint(ParseFileResult *res, bool hasEntryPoint);

ParseEngine *ParseEngine_0();
#define ParseEngine(...) CONSTRUCTOR_DISPATCH(ParseEngine, __VA_ARGS__)
fn ParseEngine_destroy(ParseEngine *engine);
bool ParseEngine_registerAdapter(ParseEngine *engine, ParseAdapter adapter);
fn ParseEngine_registerBuiltinAdapters(ParseEngine *engine);
const ParseAdapter *ParseEngine_findAdapter(const ParseEngine *engine, ParseLangId lang);
fn ParseEngine_setLangVersion(ParseEngine *engine, ParseLangId lang, ParseLangVersion ver);
ParseLangVersion ParseEngine_langVersion(const ParseEngine *engine, ParseLangId lang);
bool ParseEngine_loadProjectConfig(ParseEngine *engine, string configPath);

u32 ParseEngine_addDirectory(ParseEngine *engine, string path, u32 parentDirId);
ParseFileResult *ParseEngine_parseFile(ParseEngine *engine, u32 dirId, string path,
                                       ParseLangId explicitLang, string source, bytes length);
u32 ParseEngine_resolveProject(ParseEngine *engine);
ParseProjectIndex *ParseEngine_index(const ParseEngine *engine);
const ParseFileResult *ParseEngine_resultForFile(const ParseEngine *engine, u32 fileId);

/** Built-in multi-language adapters (each in its own adapters/<lang>/ directory). */
ParseAdapter ParseAdapter_c();
ParseAdapter ParseAdapter_cpp();
ParseAdapter ParseAdapter_objc();
ParseAdapter ParseAdapter_csharp();
ParseAdapter ParseAdapter_java();
ParseAdapter ParseAdapter_python();
ParseAdapter ParseAdapter_vb();
ParseAdapter ParseAdapter_yaml();
ParseAdapter ParseAdapter_html();
ParseAdapter ParseAdapter_xml();
ParseAdapter ParseAdapter_markdown();
ParseAdapter ParseAdapter_rust();
ParseAdapter ParseAdapter_diff();
ParseAdapter ParseAdapter_objcpp();
ParseAdapter ParseAdapter_javascript();
ParseAdapter ParseAdapter_typescript();
ParseAdapter ParseAdapter_php();
ParseAdapter ParseAdapter_zig();
ParseAdapter ParseAdapter_odin();
ParseAdapter ParseAdapter_arduino();
ParseAdapter ParseAdapter_css();
ParseAdapter ParseAdapter_json();
ParseAdapter ParseAdapter_go();
ParseAdapter ParseAdapter_swift();
ParseAdapter ParseAdapter_kotlin();
ParseAdapter ParseAdapter_glsl();
ParseAdapter ParseAdapter_plaintext();
ParseAdapter ParseAdapter_toml();
ParseAdapter ParseAdapter_shell();
ParseAdapter ParseAdapter_lua();
ParseAdapter ParseAdapter_cmake();
ParseAdapter ParseAdapter_lean();
ParseAdapter ParseAdapter_mathematica();
ParseAdapter ParseAdapter_sql();
ParseAdapter ParseAdapter_env();
ParseAdapter ParseAdapter_csv();
ParseAdapter ParseAdapter_assembly();

#endif
