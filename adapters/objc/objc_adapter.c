#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/bracket/bracket_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ObjcAdapter
 * ============================================================================
 * Hot-swappable Objective-C (.m/.mm) language adapter for most-vexing-parse
 * backed by lexer/bracket/. Supports @interface, @implementation, @protocol,
 * @property, @optional/@required, #import, NS* types, C interop, and manual
 * CFRelease/free/MemoryArena_free flow checks.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: ObjcAdapter (adapters/objc/objc_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_objc  returns the Objective-C ParseAdapter vtable
 * private  objcAdapterParse   runs BracketLexer with the Objective-C spec
 * ============================================================================
 */

static bool objcAdapterParse(ParseProjectIndex *index, ParseFileResult *outResult,
                             u32 fileId, u32 dirId, string source, bytes length)
{
    BracketLangSpec spec;
    memset(&spec, 0, sizeof(BracketLangSpec));
    spec.lang = PARSE_LANG_OBJC;
    spec.hasPreprocessor = true;
    spec.hasObjcAt = true;
    spec.hasManualMemory = true;
    spec.hasIncrementOp = true;
    spec.pascalCaseTypes = true;

    string kws[] = {
        "if", "else", "for", "while", "do", "switch", "case", "default",
        "break", "continue", "return", "struct", "union", "enum", "typedef",
        "static", "extern", "const", "inline", "self", "super", "nil", "Nil",
        "YES", "NO", "BOOL", "id", "Class", "SEL", "IMP", "instancetype",
        "nonatomic", "atomic", "strong", "weak", "assign", "copy", "readonly",
        "readwrite", "nullable", "nonnull"
    };
    spec.keywordCount = (u32) (sizeof(kws) / sizeof(kws[0]));
    for (u32 i = 0u; i < spec.keywordCount; i++)
        spec.keywords[i] = kws[i];

    string types[] = {
        "int", "long", "float", "double", "void", "bool", "NSObject",
        "NSString", "NSWindow", "NSView", "NSTimer", "NSEvent", "NSArray",
        "NSDictionary", "CGFloat", "NSRect", "NSPoint", "NSSize", "NSUInteger",
        "u8", "u32", "u64", "i32", "f32", "d64", "fn", "any", "string"
    };
    spec.typeKeywordCount = (u32) (sizeof(types) / sizeof(types[0]));
    for (u32 i = 0u; i < spec.typeKeywordCount; i++)
        spec.typeKeywords[i] = types[i];

    string allocs[] = { "malloc", "calloc", "MemoryArena_alloc", "CFDataCreate" };
    spec.allocFuncCount = (u32) (sizeof(allocs) / sizeof(allocs[0]));
    for (u32 i = 0u; i < spec.allocFuncCount; i++)
        spec.allocFuncs[i] = allocs[i];

    string frees[] = { "free", "MemoryArena_free", "CFRelease" };
    spec.freeFuncCount = (u32) (sizeof(frees) / sizeof(frees[0]));
    for (u32 i = 0u; i < spec.freeFuncCount; i++)
        spec.freeFuncs[i] = frees[i];

    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

/**
 * Returns the Objective-C ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_objc()
{
    ParseAdapter a;
    a.languageId = "objc";
    a.lang = PARSE_LANG_OBJC;
    a.parse = objcAdapterParse;
    return a;
}
