#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/bracket/bracket_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: BracketExtAdapters
 * ============================================================================
 * Extended curly-brace language adapters backed by lexer/bracket/:
 * Objective-C++ (.mm), JavaScript (.js/.jsx), TypeScript (.ts/.tsx), PHP,
 * Zig, Odin, Arduino (.ino), Go, Swift, Kotlin, and GLSL/Metal shaders.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: BracketExtAdapters (adapters/bracket_ext/bracket_ext_adapters.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_objcpp      Objective-C++ (.mm)
 * public   ParseAdapter_javascript  JavaScript (.js/.mjs/.cjs/.jsx)
 * public   ParseAdapter_typescript  TypeScript (.ts/.mts/.cts/.tsx)
 * public   ParseAdapter_php         PHP (.php/.phtml)
 * public   ParseAdapter_zig         Zig (.zig)
 * public   ParseAdapter_odin        Odin (.odin)
 * public   ParseAdapter_arduino     Arduino (.ino/.pde)
 * public   ParseAdapter_go          Go (.go)
 * public   ParseAdapter_swift       Swift (.swift)
 * public   ParseAdapter_kotlin      Kotlin (.kt/.kts)
 * public   ParseAdapter_glsl        GLSL / Metal shaders
 * ============================================================================
 */

static fn BracketExt_fillSpec(BracketLangSpec *spec, ParseLangId lang,
                              const string *kws, u32 kwCount,
                              const string *types, u32 typeCount)
{
    memset(spec, 0, sizeof(BracketLangSpec));
    (*spec).lang = lang;
    (*spec).keywordCount = kwCount < BRACKET_SPEC_MAX_WORDS ? kwCount : BRACKET_SPEC_MAX_WORDS;
    for (u32 i = 0u; i < (*spec).keywordCount; i++)
        (*spec).keywords[i] = kws[i];

    (*spec).typeKeywordCount = typeCount < BRACKET_SPEC_MAX_WORDS ? typeCount : BRACKET_SPEC_MAX_WORDS;
    for (u32 i = 0u; i < (*spec).typeKeywordCount; i++)
        (*spec).typeKeywords[i] = types[i];
}

static bool BracketExt_parseObjcpp(ParseProjectIndex *index, ParseFileResult *outResult,
                                   u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "if", "else", "for", "while", "do", "switch", "case", "default",
        "break", "continue", "return", "class", "struct", "union", "enum",
        "namespace", "using", "template", "typename", "public", "private",
        "protected", "virtual", "override", "final", "static", "const",
        "constexpr", "inline", "extern", "new", "delete", "nullptr", "true",
        "false", "auto", "YES", "NO", "nil", "self", "super", "try", "catch"
    };
    static const string types[] = {
        "void", "bool", "int", "long", "short", "float", "double", "id",
        "SEL", "IMP", "Class", "BOOL", "NSInteger", "NSUInteger", "NSString",
        "NSObject", "NSArray", "NSDictionary", "std", "size_t", "u8", "u16",
        "u32", "u64", "i8", "i16", "i32", "i64", "f32", "d64", "bytes", "string", "fn"
    };
    BracketLangSpec spec;
    BracketExt_fillSpec(&spec, PARSE_LANG_OBJCPP, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                        types, (u32) (sizeof(types) / sizeof(types[0])));
    spec.hasPreprocessor = true;
    spec.hasObjcAt = true;
    spec.hasManualMemory = true;
    spec.hasIncrementOp = true;
    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool BracketExt_parseJavascript(ParseProjectIndex *index, ParseFileResult *outResult,
                                       u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "if", "else", "for", "while", "do", "switch", "case", "default",
        "break", "continue", "return", "function", "class", "extends",
        "constructor", "const", "let", "var", "import", "export", "from",
        "async", "await", "try", "catch", "finally", "throw", "new", "this",
        "super", "typeof", "instanceof", "in", "of", "true", "false", "null", "undefined"
    };
    static const string types[] = {
        "Array", "Object", "String", "Number", "Boolean", "Promise", "Map",
        "Set", "Date", "RegExp", "Error", "Symbol", "BigInt", "Window", "Document", "console"
    };
    BracketLangSpec spec;
    BracketExt_fillSpec(&spec, PARSE_LANG_JAVASCRIPT, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                        types, (u32) (sizeof(types) / sizeof(types[0])));
    spec.hasIncrementOp = true;
    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool BracketExt_parseTypescript(ParseProjectIndex *index, ParseFileResult *outResult,
                                       u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "if", "else", "for", "while", "do", "switch", "case", "default",
        "break", "continue", "return", "function", "class", "interface",
        "type", "enum", "extends", "implements", "public", "private",
        "protected", "readonly", "abstract", "override", "const", "let",
        "var", "import", "export", "from", "as", "async", "await", "try",
        "catch", "finally", "throw", "new", "this", "super", "true", "false", "null", "undefined"
    };
    static const string types[] = {
        "string", "number", "boolean", "void", "any", "unknown", "never",
        "object", "bigint", "symbol", "Array", "Promise", "Record", "Partial", "Map", "Set"
    };
    BracketLangSpec spec;
    BracketExt_fillSpec(&spec, PARSE_LANG_TYPESCRIPT, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                        types, (u32) (sizeof(types) / sizeof(types[0])));
    spec.hasIncrementOp = true;
    spec.pascalCaseTypes = true;
    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool BracketExt_parsePhp(ParseProjectIndex *index, ParseFileResult *outResult,
                                u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "if", "else", "elseif", "for", "foreach", "while", "do", "switch",
        "case", "default", "break", "continue", "return", "function", "class",
        "interface", "trait", "enum", "extends", "implements", "public",
        "private", "protected", "static", "abstract", "final", "readonly",
        "namespace", "use", "new", "echo", "print", "try", "catch", "finally",
        "throw", "match", "fn", "true", "false", "null", "require", "include"
    };
    static const string types[] = {
        "int", "float", "string", "bool", "array", "object", "callable",
        "iterable", "mixed", "void", "never", "self", "parent"
    };
    BracketLangSpec spec;
    BracketExt_fillSpec(&spec, PARSE_LANG_PHP, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                        types, (u32) (sizeof(types) / sizeof(types[0])));
    spec.hasIncrementOp = true;
    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool BracketExt_parseZig(ParseProjectIndex *index, ParseFileResult *outResult,
                                u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "pub", "fn", "const", "var", "struct", "enum", "union", "error",
        "if", "else", "switch", "while", "for", "break", "continue", "return",
        "defer", "errdefer", "try", "catch", "orelse", "comptime", "inline",
        "extern", "export", "test", "usingnamespace", "and", "or", "true", "false", "null", "undefined"
    };
    static const string types[] = {
        "void", "bool", "u8", "u16", "u32", "u64", "usize", "i8", "i16",
        "i32", "i64", "isize", "f32", "f64", "anyerror", "anytype", "type", "noreturn"
    };
    BracketLangSpec spec;
    BracketExt_fillSpec(&spec, PARSE_LANG_ZIG, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                        types, (u32) (sizeof(types) / sizeof(types[0])));
    spec.hasTripleSlashDoc = true;
    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool BracketExt_parseOdin(ParseProjectIndex *index, ParseFileResult *outResult,
                                 u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "package", "import", "foreign", "proc", "struct", "union", "enum",
        "bit_set", "map", "dynamic", "if", "else", "when", "for", "switch",
        "case", "break", "continue", "fallthrough", "return", "defer",
        "using", "distinct", "cast", "transmute", "auto_cast", "in", "not_in",
        "or_else", "or_return", "true", "false", "nil", "context"
    };
    static const string types[] = {
        "bool", "b8", "b32", "int", "uint", "uintptr", "i8", "i16", "i32",
        "i64", "u8", "u16", "u32", "u64", "f32", "f64", "string", "cstring",
        "rune", "rawptr", "any", "typeid"
    };
    BracketLangSpec spec;
    BracketExt_fillSpec(&spec, PARSE_LANG_ODIN, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                        types, (u32) (sizeof(types) / sizeof(types[0])));
    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool BracketExt_parseArduino(ParseProjectIndex *index, ParseFileResult *outResult,
                                    u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "if", "else", "for", "while", "do", "switch", "case", "default",
        "break", "continue", "return", "struct", "class", "enum", "typedef",
        "static", "const", "constexpr", "volatile", "inline", "extern",
        "true", "false", "HIGH", "LOW", "INPUT", "OUTPUT", "INPUT_PULLUP"
    };
    static const string types[] = {
        "void", "bool", "boolean", "byte", "int", "long", "short", "float",
        "double", "word", "String", "uint8_t", "uint16_t", "uint32_t",
        "int8_t", "int16_t", "int32_t", "size_t", "Serial", "Wire", "SPI"
    };
    BracketLangSpec spec;
    BracketExt_fillSpec(&spec, PARSE_LANG_ARDUINO, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                        types, (u32) (sizeof(types) / sizeof(types[0])));
    spec.hasPreprocessor = true;
    spec.hasIncrementOp = true;
    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool BracketExt_parseGo(ParseProjectIndex *index, ParseFileResult *outResult,
                               u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "package", "import", "func", "type", "struct", "interface", "map",
        "chan", "var", "const", "if", "else", "for", "range", "switch", "case",
        "default", "select", "break", "continue", "return", "defer", "go",
        "goto", "fallthrough", "true", "false", "nil", "iota"
    };
    static const string types[] = {
        "bool", "string", "int", "int8", "int16", "int32", "int64", "uint",
        "uint8", "uint16", "uint32", "uint64", "uintptr", "byte", "rune",
        "float32", "float64", "error", "any"
    };
    BracketLangSpec spec;
    BracketExt_fillSpec(&spec, PARSE_LANG_GO, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                        types, (u32) (sizeof(types) / sizeof(types[0])));
    spec.hasIncrementOp = true;
    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool BracketExt_parseSwift(ParseProjectIndex *index, ParseFileResult *outResult,
                                  u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "import", "func", "struct", "class", "enum", "protocol", "extension",
        "actor", "let", "var", "if", "else", "guard", "switch", "case",
        "default", "for", "in", "while", "repeat", "break", "continue",
        "return", "throw", "throws", "try", "catch", "async", "await",
        "public", "private", "internal", "fileprivate", "open", "static",
        "final", "override", "mutating", "init", "deinit", "self", "super", "true", "false", "nil"
    };
    static const string types[] = {
        "Void", "Bool", "Int", "UInt", "Int32", "Int64", "Float", "Double",
        "String", "Character", "Array", "Dictionary", "Set", "Optional", "Any"
    };
    BracketLangSpec spec;
    BracketExt_fillSpec(&spec, PARSE_LANG_SWIFT, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                        types, (u32) (sizeof(types) / sizeof(types[0])));
    spec.hasTripleSlashDoc = true;
    spec.pascalCaseTypes = true;
    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool BracketExt_parseKotlin(ParseProjectIndex *index, ParseFileResult *outResult,
                                   u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "package", "import", "fun", "class", "interface", "object", "data",
        "sealed", "enum", "val", "var", "if", "else", "when", "for", "while",
        "do", "break", "continue", "return", "try", "catch", "finally",
        "throw", "public", "private", "protected", "internal", "open",
        "abstract", "override", "suspend", "inline", "companion", "this", "super", "true", "false", "null"
    };
    static const string types[] = {
        "Unit", "Boolean", "Byte", "Short", "Int", "Long", "Float", "Double",
        "String", "Any", "Nothing", "List", "Map", "Set", "Array"
    };
    BracketLangSpec spec;
    BracketExt_fillSpec(&spec, PARSE_LANG_KOTLIN, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                        types, (u32) (sizeof(types) / sizeof(types[0])));
    spec.hasIncrementOp = true;
    spec.pascalCaseTypes = true;
    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool BracketExt_parseGlsl(ParseProjectIndex *index, ParseFileResult *outResult,
                                 u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "if", "else", "for", "while", "do", "switch", "case", "default",
        "break", "continue", "return", "discard", "struct", "uniform", "in",
        "out", "inout", "layout", "const", "buffer", "kernel", "vertex",
        "fragment", "device", "constant", "thread", "threadgroup", "true", "false"
    };
    static const string types[] = {
        "void", "bool", "int", "uint", "float", "double", "half",
        "vec2", "vec3", "vec4", "ivec2", "ivec3", "ivec4", "uvec2", "uvec3", "uvec4",
        "mat2", "mat3", "mat4", "float2", "float3", "float4", "float4x4",
        "sampler2D", "texture2d", "sampler"
    };
    BracketLangSpec spec;
    BracketExt_fillSpec(&spec, PARSE_LANG_GLSL, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                        types, (u32) (sizeof(types) / sizeof(types[0])));
    spec.hasPreprocessor = true;
    spec.hasIncrementOp = true;
    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

ParseAdapter ParseAdapter_objcpp()
{
    ParseAdapter a;
    a.languageId = "objcpp";
    a.lang = PARSE_LANG_OBJCPP;
    a.parse = BracketExt_parseObjcpp;
    return a;
}

ParseAdapter ParseAdapter_javascript()
{
    ParseAdapter a;
    a.languageId = "javascript";
    a.lang = PARSE_LANG_JAVASCRIPT;
    a.parse = BracketExt_parseJavascript;
    return a;
}

ParseAdapter ParseAdapter_typescript()
{
    ParseAdapter a;
    a.languageId = "typescript";
    a.lang = PARSE_LANG_TYPESCRIPT;
    a.parse = BracketExt_parseTypescript;
    return a;
}

ParseAdapter ParseAdapter_php()
{
    ParseAdapter a;
    a.languageId = "php";
    a.lang = PARSE_LANG_PHP;
    a.parse = BracketExt_parsePhp;
    return a;
}

ParseAdapter ParseAdapter_zig()
{
    ParseAdapter a;
    a.languageId = "zig";
    a.lang = PARSE_LANG_ZIG;
    a.parse = BracketExt_parseZig;
    return a;
}

ParseAdapter ParseAdapter_odin()
{
    ParseAdapter a;
    a.languageId = "odin";
    a.lang = PARSE_LANG_ODIN;
    a.parse = BracketExt_parseOdin;
    return a;
}

ParseAdapter ParseAdapter_arduino()
{
    ParseAdapter a;
    a.languageId = "arduino";
    a.lang = PARSE_LANG_ARDUINO;
    a.parse = BracketExt_parseArduino;
    return a;
}

ParseAdapter ParseAdapter_go()
{
    ParseAdapter a;
    a.languageId = "go";
    a.lang = PARSE_LANG_GO;
    a.parse = BracketExt_parseGo;
    return a;
}

ParseAdapter ParseAdapter_swift()
{
    ParseAdapter a;
    a.languageId = "swift";
    a.lang = PARSE_LANG_SWIFT;
    a.parse = BracketExt_parseSwift;
    return a;
}

ParseAdapter ParseAdapter_kotlin()
{
    ParseAdapter a;
    a.languageId = "kotlin";
    a.lang = PARSE_LANG_KOTLIN;
    a.parse = BracketExt_parseKotlin;
    return a;
}

ParseAdapter ParseAdapter_glsl()
{
    ParseAdapter a;
    a.languageId = "glsl";
    a.lang = PARSE_LANG_GLSL;
    a.parse = BracketExt_parseGlsl;
    return a;
}
