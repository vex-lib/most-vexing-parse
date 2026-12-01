#ifndef PARSE_METADATA_METADATA_H
#define PARSE_METADATA_METADATA_H

#include "vex.h"

#define PARSE_NAME_CAP 64u
#define PARSE_PATH_CAP 256u
#define PARSE_SIG_CAP  128u

;;CLASSNAME("ParseLangId")

/**
 * Supported language identifiers for multi-language projects.
 */
typedef enum ParseLangId {
    PARSE_LANG_UNKNOWN     = 0,
    PARSE_LANG_C           = 1,
    PARSE_LANG_CPP         = 2,
    PARSE_LANG_OBJC        = 3,
    PARSE_LANG_CSHARP      = 4,
    PARSE_LANG_JAVA        = 5,
    PARSE_LANG_PYTHON      = 6,
    PARSE_LANG_VB          = 7,
    PARSE_LANG_MARKDOWN    = 8,
    PARSE_LANG_RUST        = 9,
    PARSE_LANG_DIFF        = 10,
    PARSE_LANG_HTML        = 11,
    PARSE_LANG_XML         = 12,
    PARSE_LANG_YAML        = 13,
    PARSE_LANG_OBJCPP      = 14,
    PARSE_LANG_JAVASCRIPT  = 15,
    PARSE_LANG_TYPESCRIPT  = 16,
    PARSE_LANG_PHP         = 17,
    PARSE_LANG_ZIG         = 18,
    PARSE_LANG_ODIN        = 19,
    PARSE_LANG_ARDUINO     = 20,
    PARSE_LANG_CSS         = 21,
    PARSE_LANG_JSON        = 22,
    PARSE_LANG_GO          = 23,
    PARSE_LANG_SWIFT       = 24,
    PARSE_LANG_KOTLIN      = 25,
    PARSE_LANG_GLSL        = 26,
    PARSE_LANG_PLAINTEXT   = 27,
    PARSE_LANG_TOML        = 28,
    PARSE_LANG_SHELL       = 29,
    PARSE_LANG_LUA         = 30,
    PARSE_LANG_CMAKE       = 31,
    PARSE_LANG_LEAN        = 32,
    PARSE_LANG_MATHEMATICA = 33,
    PARSE_LANG_SQL         = 34,
    PARSE_LANG_ENV         = 35,
    PARSE_LANG_CSV         = 36,
    PARSE_LANG_ASSEMBLY    = 37
} ParseLangId;

;;CLASSNAME("ParseConfidence")

/**
 * Explicit confidence level for diagnostics so lexical/structural heuristics
 * are never mistaken for compiler-verified proofs.
 *
 * PARSE_CONF_LEXICAL    - direct token/delimiter observation
 * PARSE_CONF_STRUCTURAL - single-pass structural/flow heuristic
 * PARSE_CONF_COMPILER   - verified against an external compiler invocation
 */
typedef enum ParseConfidence {
    PARSE_CONF_LEXICAL    = 1,
    PARSE_CONF_STRUCTURAL = 2,
    PARSE_CONF_COMPILER   = 3
} ParseConfidence;

;;CLASSNAME("ParseLangVersion")

/**
 * Language standard / edition / flavor identifier.
 */
typedef enum ParseLangVersion {
    PARSE_VER_AUTO      = 0,
    PARSE_VER_C89       = 10,
    PARSE_VER_C99       = 11,
    PARSE_VER_C11       = 12,
    PARSE_VER_C17       = 13,
    PARSE_VER_C23       = 14,
    PARSE_VER_JAVA8     = 20,
    PARSE_VER_JAVA14    = 21,
    PARSE_VER_JAVA16    = 22,
    PARSE_VER_JAVA17    = 23,
    PARSE_VER_JAVA21    = 24,
    PARSE_VER_JAVA25    = 25,
    PARSE_VER_RUST2015  = 30,
    PARSE_VER_RUST2018  = 31,
    PARSE_VER_RUST2021  = 32,
    PARSE_VER_RUST2024  = 33
} ParseLangVersion;

;;CLASSNAME("ParseFileKind")

/**
 * Classification of a tracked project file.
 */
typedef enum ParseFileKind {
    PARSE_FILE_UNKNOWN = 0,
    PARSE_FILE_SOURCE  = 1,
    PARSE_FILE_HEADER  = 2,
    PARSE_FILE_DOC     = 3,
    PARSE_FILE_CONFIG  = 4
} ParseFileKind;

;;CLASSNAME("ParseMetaKind")

/**
 * IDE-level metadata declaration kinds spanning directories, files, types,
 * functions, macros, variables, fields, parameters, and documentation nodes.
 */
typedef enum ParseMetaKind {
    META_KIND_UNKNOWN        = 0,
    META_KIND_DIRECTORY      = 1,
    META_KIND_FILE           = 2,
    META_KIND_HEADER         = 3,
    META_KIND_SOURCE         = 4,
    META_KIND_IMPORT         = 5,
    META_KIND_NAMESPACE      = 6,
    META_KIND_CLASS          = 7,
    META_KIND_ABSTRACT_CLASS = 8,
    META_KIND_INTERFACE      = 9,
    META_KIND_PROTOCOL       = 10,
    META_KIND_TRAIT          = 11,
    META_KIND_STRUCT         = 12,
    META_KIND_UNION          = 13,
    META_KIND_ENUM           = 14,
    META_KIND_ENUM_VALUE     = 15,
    META_KIND_TYPEDEF        = 16,
    META_KIND_FUNCTION       = 17,
    META_KIND_METHOD         = 18,
    META_KIND_ABSTRACT_METHOD = 19,
    META_KIND_CONSTRUCTOR    = 20,
    META_KIND_DESTRUCTOR     = 21,
    META_KIND_MACRO_VAR      = 22,
    META_KIND_MACRO_FUNC     = 23,
    META_KIND_GLOBAL_VAR     = 24,
    META_KIND_STATIC_VAR     = 25,
    META_KIND_LOCAL_VAR      = 26,
    META_KIND_FIELD          = 27,
    META_KIND_PROPERTY       = 28,
    META_KIND_PARAMETER      = 29,
    META_KIND_HEADING        = 30
} ParseMetaKind;

#define META_FLAG_NONE           0u
#define META_FLAG_PUBLIC         (1u << 0u)
#define META_FLAG_PRIVATE        (1u << 1u)
#define META_FLAG_PROTECTED      (1u << 2u)
#define META_FLAG_INTERNAL       (1u << 3u)
#define META_FLAG_STATIC         (1u << 4u)
#define META_FLAG_CONST          (1u << 5u)
#define META_FLAG_EXTERN         (1u << 6u)
#define META_FLAG_INLINE         (1u << 7u)
#define META_FLAG_ABSTRACT       (1u << 8u)
#define META_FLAG_VIRTUAL        (1u << 9u)
#define META_FLAG_OVERRIDE       (1u << 10u)
#define META_FLAG_FINAL          (1u << 11u)
#define META_FLAG_VARARGS        (1u << 12u)
#define META_FLAG_ARRAY_PARAM    (1u << 13u)
#define META_FLAG_NON_CONST_TYPE (1u << 14u)
#define META_FLAG_MUTABLE        (1u << 15u)
#define META_FLAG_OBJC_OPTIONAL  (1u << 16u)
#define META_FLAG_OBJC_REQUIRED  (1u << 17u)
#define META_FLAG_ENTRY_POINT    (1u << 18u)

;;CLASSNAME("ParseUsageKind")

/**
 * Per-file and cross-file usage roles linking references back to metadata declarations.
 */
typedef enum ParseUsageKind {
    USAGE_KIND_UNKNOWN      = 0,
    USAGE_KIND_DECL         = 1,
    USAGE_KIND_DEF          = 2,
    USAGE_KIND_READ         = 3,
    USAGE_KIND_WRITE        = 4,
    USAGE_KIND_REREF        = 5,
    USAGE_KIND_CALL         = 6,
    USAGE_KIND_FIELD_ACCESS = 7,
    USAGE_KIND_TYPE_REF     = 8,
    USAGE_KIND_IMPORT       = 9,
    USAGE_KIND_MACRO_EXPAND = 10,
    USAGE_KIND_ALLOC        = 11,
    USAGE_KIND_FREE         = 12,
    USAGE_KIND_OVERRIDE     = 13,
    USAGE_KIND_IMPLEMENT    = 14
} ParseUsageKind;

;;CLASSNAME("ParseLocation")

/**
 * Exact file-relative location in line/column and byte offsets.
 *
 * u32 fileId    - owning ParseFileEntry id (1-based)
 * u32 line      - 1-based line number
 * u32 column    - 1-based column number
 * u32 byteStart - 0-based inclusive start byte offset
 * u32 byteEnd   - 0-based exclusive end byte offset
 */
typedef struct ParseLocation {
    u32 fileId;
    u32 line;
    u32 column;
    u32 byteStart;
    u32 byteEnd;
} ParseLocation;

;;CLASSNAME("ParseDirEntry")

/**
 * Tracked directory node inside a ParseProjectIndex.
 *
 * u32 id                 - 1-based directory id
 * u32 parentDirId        - parent directory id (0 for project root)
 * utf8 path[]            - normalized directory path
 */
typedef struct ParseDirEntry {
    u32 id;
    u32 parentDirId;
    utf8 path[PARSE_PATH_CAP];
} ParseDirEntry;

;;CLASSNAME("ParseFileEntry")

/**
 * Tracked file node inside a ParseProjectIndex.
 *
 * u32 id                 - 1-based file id
 * u32 dirId              - owning ParseDirEntry id
 * ParseLangId lang       - resolved language adapter id
 * ParseFileKind fileKind - source, header, doc, or config
 * u64 revision           - monotonic parse revision
 * utf8 path[]            - normalized file path
 */
typedef struct ParseFileEntry {
    u32 id;
    u32 dirId;
    ParseLangId lang;
    ParseFileKind fileKind;
    u64 revision;
    utf8 path[PARSE_PATH_CAP];
} ParseFileEntry;

;;CLASSNAME("ParseMetaEntry")

/**
 * One IDE-level declaration or metadata record (class, interface, protocol,
 * struct, typedef, function, macro, variable, field, parameter, import).
 *
 * u32 id                   - 1-based global symbol id
 * u32 parentId             - enclosing symbol id (0 if file/global scope)
 * u32 fileId               - owning file id
 * u32 dirId                - owning directory id
 * ParseLangId lang         - originating language
 * ParseMetaKind kind       - declaration kind
 * u32 flags                - META_FLAG_* bitmask
 * ParseLocation loc        - exact source location
 * utf8 name[]              - symbol identifier
 * utf8 typeName[]          - declared type or return type spelling
 * utf8 signature[]         - parameter list or macro/import payload
 */
typedef struct ParseMetaEntry {
    u32 id;
    u32 parentId;
    u32 fileId;
    u32 dirId;
    ParseLangId lang;
    ParseMetaKind kind;
    u32 flags;
    ParseLocation loc;
    utf8 name[PARSE_NAME_CAP];
    utf8 typeName[PARSE_NAME_CAP];
    utf8 signature[PARSE_SIG_CAP];
} ParseMetaEntry;

;;CLASSNAME("ParseUsageEntry")

/**
 * One usage site (function call, field access, variable read/re-reference,
 * type reference, macro expansion, import, alloc/free) resolved globally.
 *
 * u32 targetId        - resolved ParseMetaEntry id (0 if unresolved)
 * u32 fileId          - file containing this usage
 * u32 scopeId         - enclosing function/class ParseMetaEntry id (0 if global)
 * ParseUsageKind kind - usage classification
 * ParseLocation loc   - exact source location of the usage
 * utf8 name[]         - referenced identifier spelling
 * utf8 ownerName[]    - optional receiver/qualifier name (for field/method access)
 * bool resolved       - true once resolved to a ParseMetaEntry across the project
 */
typedef struct ParseUsageEntry {
    u32 targetId;
    u32 fileId;
    u32 scopeId;
    ParseUsageKind kind;
    ParseLocation loc;
    utf8 name[PARSE_NAME_CAP];
    utf8 ownerName[PARSE_NAME_CAP];
    bool resolved;
} ParseUsageEntry;

;;CLASSNAME("ParseProjectIndex")

/**
 * Global multi-language project metadata and cross-file usage index.
 *
 * ParseDirEntry *dirs     - owns directory table, 1:N
 * u32 dirCount            - active directory count
 * u32 dirCap              - allocated directory capacity
 * ParseFileEntry *files   - owns file table, 1:N
 * u32 fileCount           - active file count
 * u32 fileCap             - allocated file capacity
 * ParseMetaEntry *metas   - owns global metadata declarations, 1:N
 * u32 metaCount           - active declaration count
 * u32 metaCap             - allocated declaration capacity
 * ParseUsageEntry *usages - owns global usage sites, 1:N
 * u32 usageCount          - active usage count
 * u32 usageCap            - allocated usage capacity
 */
typedef struct ParseProjectIndex {
    ParseDirEntry *dirs;
    u32 dirCount;
    u32 dirCap;
    ParseFileEntry *files;
    u32 fileCount;
    u32 fileCap;
    ParseMetaEntry *metas;
    u32 metaCount;
    u32 metaCap;
    ParseUsageEntry *usages;
    u32 usageCount;
    u32 usageCap;
} ParseProjectIndex;

ParseProjectIndex *ParseProjectIndex_0();
#define ParseProjectIndex(...) CONSTRUCTOR_DISPATCH(ParseProjectIndex, __VA_ARGS__)
fn ParseProjectIndex_destroy(ParseProjectIndex *index);
fn ParseProjectIndex_clear(ParseProjectIndex *index);

u32 ParseProjectIndex_registerDir(ParseProjectIndex *index, string path, u32 parentDirId);
u32 ParseProjectIndex_registerFile(ParseProjectIndex *index, string path, u32 dirId,
                                   ParseLangId lang, ParseFileKind fileKind);
u32 ParseProjectIndex_addMeta(ParseProjectIndex *index, const ParseMetaEntry *entry);
bool ParseProjectIndex_addUsage(ParseProjectIndex *index, const ParseUsageEntry *usage);
fn ParseProjectIndex_removeFileEntries(ParseProjectIndex *index, u32 fileId);
u32 ParseProjectIndex_resolveUsages(ParseProjectIndex *index);

u32 ParseProjectIndex_dirCount(const ParseProjectIndex *index);
u32 ParseProjectIndex_fileCount(const ParseProjectIndex *index);
u32 ParseProjectIndex_metaCount(const ParseProjectIndex *index);
u32 ParseProjectIndex_usageCount(const ParseProjectIndex *index);

const ParseDirEntry     *ParseProjectIndex_dirAt        (const ParseProjectIndex *index, u32 i);
const ParseFileEntry    *ParseProjectIndex_fileAt       (const ParseProjectIndex *index, u32 i);
const ParseMetaEntry    *ParseProjectIndex_metaAt       (const ParseProjectIndex *index, u32 i);
const ParseUsageEntry   *ParseProjectIndex_usageAt      (const ParseProjectIndex *index, u32 i);
const ParseMetaEntry    *ParseProjectIndex_findById     (const ParseProjectIndex *index, u32 id);
const ParseMetaEntry    *ParseProjectIndex_findByName   (const ParseProjectIndex *index, string name, ParseMetaKind kindFilter);


u32 ParseProjectIndex_countUsagesOf(const ParseProjectIndex *index, u32 targetId);
u32 ParseProjectIndex_countMetasInDir(const ParseProjectIndex *index, u32 dirId,
                                      ParseMetaKind kindFilter);
u32 ParseProjectIndex_countMetasInFile(const ParseProjectIndex *index, u32 fileId,
                                       ParseMetaKind kindFilter);

string ParseLangId_name(ParseLangId lang);
ParseLangId ParseLangId_fromName(string name);
ParseLangId ParseLangId_fromPath(string path);
ParseFileKind ParseFileKind_fromPath(string path);
string ParseMetaKind_name(ParseMetaKind kind);
string ParseUsageKind_name(ParseUsageKind kind);
string ParseConfidence_name(ParseConfidence conf);
string ParseLangVersion_name(ParseLangVersion ver);
ParseLangVersion ParseLangVersion_fromName(string name);
ParseLangVersion ParseLangVersion_detect(ParseLangId lang, string source, bytes length);

#endif
