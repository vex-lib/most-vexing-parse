#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/tab/tab_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: TabExtAdapters
 * ============================================================================
 * Extended keyword/indentation language adapters backed by lexer/tab/:
 * TOML, Shell (.sh/.zsh/.bash/.fish), Lua, CMake/Make, Lean 4, and
 * Mathematica / Wolfram Language (.wl/.wls/.nb).
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: TabExtAdapters (adapters/tab_ext/tab_ext_adapters.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_toml         TOML config files
 * public   ParseAdapter_shell        POSIX / zsh / bash shell scripts
 * public   ParseAdapter_lua          Lua scripts
 * public   ParseAdapter_cmake        CMakeLists.txt and Makefiles
 * public   ParseAdapter_lean         Lean 4 theorem prover
 * public   ParseAdapter_mathematica  Wolfram Language / Mathematica
 * ============================================================================
 */

static fn TabExt_fillSpec(TabLangSpec *spec, ParseLangId lang, bool hashComments,
                          const string *kws, u32 kwCount,
                          const string *types, u32 typeCount)
{
    memset(spec, 0, sizeof(TabLangSpec));
    (*spec).lang = lang;
    (*spec).usesHashComments = hashComments;
    (*spec).keywordCount = kwCount < TAB_SPEC_MAX_WORDS ? kwCount : TAB_SPEC_MAX_WORDS;
    for (u32 i = 0u; i < (*spec).keywordCount; i++)
        (*spec).keywords[i] = kws[i];

    (*spec).typeKeywordCount = typeCount < TAB_SPEC_MAX_WORDS ? typeCount : TAB_SPEC_MAX_WORDS;
    for (u32 i = 0u; i < (*spec).typeKeywordCount; i++)
        (*spec).typeKeywords[i] = types[i];
}

static bool TabExt_parseToml(ParseProjectIndex *index, ParseFileResult *outResult,
                             u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = { "true", "false" };
    TabLangSpec spec;
    TabExt_fillSpec(&spec, PARSE_LANG_TOML, true, kws, 2u, nullptr, 0u);
    return TabLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool TabExt_parseShell(ParseProjectIndex *index, ParseFileResult *outResult,
                              u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "if", "then", "else", "elif", "fi", "for", "in", "do", "done",
        "while", "until", "case", "esac", "function", "return", "exit",
        "local", "export", "readonly", "set", "unset", "shift", "exec",
        "eval", "source", "break", "continue", "true", "false"
    };
    static const string types[] = {
        "echo", "printf", "cd", "pwd", "mkdir", "rm", "cp", "mv", "ls",
        "find", "grep", "sed", "awk", "cat", "chmod", "clang", "cmake"
    };
    TabLangSpec spec;
    TabExt_fillSpec(&spec, PARSE_LANG_SHELL, true, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                    types, (u32) (sizeof(types) / sizeof(types[0])));
    return TabLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool TabExt_parseLua(ParseProjectIndex *index, ParseFileResult *outResult,
                            u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "and", "break", "do", "else", "elseif", "end", "false", "for",
        "function", "goto", "if", "in", "local", "nil", "not", "or",
        "repeat", "return", "then", "true", "until", "while"
    };
    static const string types[] = {
        "table", "string", "math", "io", "os", "coroutine", "debug",
        "package", "utf8", "pairs", "ipairs", "require", "print", "type"
    };
    TabLangSpec spec;
    TabExt_fillSpec(&spec, PARSE_LANG_LUA, false, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                    types, (u32) (sizeof(types) / sizeof(types[0])));
    return TabLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool TabExt_parseCmake(ParseProjectIndex *index, ParseFileResult *outResult,
                              u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "cmake_minimum_required", "project", "set", "unset", "option",
        "if", "elseif", "else", "endif", "foreach", "endforeach", "while",
        "endwhile", "function", "endfunction", "macro", "endmacro", "return",
        "add_library", "add_executable", "add_test", "target_link_libraries",
        "target_compile_options", "target_include_directories", "find_library",
        "find_path", "file", "list", "string", "message", "include", "enable_testing"
    };
    static const string types[] = {
        "PUBLIC", "PRIVATE", "INTERFACE", "STATIC", "SHARED", "OBJECT",
        "MODULE", "REQUIRED", "TRUE", "FALSE", "ON", "OFF", "APPLE", "UNIX", "WIN32"
    };
    TabLangSpec spec;
    TabExt_fillSpec(&spec, PARSE_LANG_CMAKE, true, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                    types, (u32) (sizeof(types) / sizeof(types[0])));
    spec.caseInsensitive = true;
    return TabLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool TabExt_parseLean(ParseProjectIndex *index, ParseFileResult *outResult,
                             u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "import", "open", "namespace", "section", "end", "def", "theorem",
        "lemma", "example", "inductive", "structure", "class", "instance",
        "where", "let", "in", "have", "show", "by", "fun", "match", "with",
        "if", "then", "else", "do", "return", "forall", "exists", "sorry",
        "simp", "rw", "exact", "apply", "intro", "cases", "induction", "rfl", "omega"
    };
    static const string types[] = {
        "Type", "Prop", "Sort", "Nat", "Int", "Bool", "String", "List",
        "Array", "Option", "IO", "Float", "Char"
    };
    TabLangSpec spec;
    TabExt_fillSpec(&spec, PARSE_LANG_LEAN, false, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                    types, (u32) (sizeof(types) / sizeof(types[0])));
    return TabLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

static bool TabExt_parseMathematica(ParseProjectIndex *index, ParseFileResult *outResult,
                                    u32 fileId, u32 dirId, string source, bytes length)
{
    static const string kws[] = {
        "Module", "Block", "With", "If", "Which", "Switch", "For", "While",
        "Do", "Table", "Map", "Apply", "Function", "Return", "Break",
        "Continue", "BeginPackage", "Begin", "End", "EndPackage", "True", "False", "Null"
    };
    static const string types[] = {
        "List", "Association", "Rule", "Integer", "Real", "Complex", "Rational",
        "String", "Symbol", "Plot", "Solve", "Integrate", "D", "Simplify",
        "FullSimplify", "Expand", "Factor", "MatrixForm", "Print"
    };
    TabLangSpec spec;
    TabExt_fillSpec(&spec, PARSE_LANG_MATHEMATICA, false, kws, (u32) (sizeof(kws) / sizeof(kws[0])),
                    types, (u32) (sizeof(types) / sizeof(types[0])));
    return TabLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

ParseAdapter ParseAdapter_toml()
{
    ParseAdapter a;
    a.languageId = "toml";
    a.lang = PARSE_LANG_TOML;
    a.parse = TabExt_parseToml;
    return a;
}

ParseAdapter ParseAdapter_shell()
{
    ParseAdapter a;
    a.languageId = "shell";
    a.lang = PARSE_LANG_SHELL;
    a.parse = TabExt_parseShell;
    return a;
}

ParseAdapter ParseAdapter_lua()
{
    ParseAdapter a;
    a.languageId = "lua";
    a.lang = PARSE_LANG_LUA;
    a.parse = TabExt_parseLua;
    return a;
}

ParseAdapter ParseAdapter_cmake()
{
    ParseAdapter a;
    a.languageId = "cmake";
    a.lang = PARSE_LANG_CMAKE;
    a.parse = TabExt_parseCmake;
    return a;
}

ParseAdapter ParseAdapter_lean()
{
    ParseAdapter a;
    a.languageId = "lean";
    a.lang = PARSE_LANG_LEAN;
    a.parse = TabExt_parseLean;
    return a;
}

ParseAdapter ParseAdapter_mathematica()
{
    ParseAdapter a;
    a.languageId = "mathematica";
    a.lang = PARSE_LANG_MATHEMATICA;
    a.parse = TabExt_parseMathematica;
    return a;
}
