#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/bracket/bracket_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: JavaAdapter
 * ============================================================================
 * Hot-swappable Java language adapter for most-vexing-parse backed by
 * lexer/bracket/. Supports packages, imports, classes, abstract classes,
 * interfaces, enums, @Override annotations, Javadoc comments, and niche
 * String... varargs vs String[] array parameter metadata.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: JavaAdapter (adapters/java/java_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_java  returns the Java ParseAdapter vtable
 * private  javaAdapterParse   runs BracketLexer with the Java dialect spec
 * ============================================================================
 */

static bool javaAdapterParse(ParseProjectIndex *index, ParseFileResult *outResult,
                             u32 fileId, u32 dirId, string source, bytes length)
{
    BracketLangSpec spec;
    memset(&spec, 0, sizeof(BracketLangSpec));
    spec.lang = PARSE_LANG_JAVA;
    spec.hasJavaVarargs = true;
    spec.preferTypeSideArray = true;
    spec.forbidArraySizeInDecl = true;
    spec.hasIncrementOp = true;
    spec.pascalCaseTypes = true;

    string kws[] = {
        "if", "else", "for", "while", "do", "switch", "case", "default",
        "break", "continue", "return", "package", "import", "class",
        "interface", "enum", "record", "extends", "implements", "public",
        "private", "protected", "static", "abstract", "final", "synchronized",
        "throws", "throw", "try", "catch", "finally", "new", "null", "true", "false"
    };
    spec.keywordCount = (u32) (sizeof(kws) / sizeof(kws[0]));
    for (u32 i = 0u; i < spec.keywordCount; i++)
        spec.keywords[i] = kws[i];

    string types[] = {
        "int", "long", "short", "byte", "float", "double", "boolean", "void",
        "String", "Object", "Integer", "List", "Map"
    };
    spec.typeKeywordCount = (u32) (sizeof(types) / sizeof(types[0]));
    for (u32 i = 0u; i < spec.typeKeywordCount; i++)
        spec.typeKeywords[i] = types[i];

    return BracketLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

/**
 * Returns the Java ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_java()
{
    ParseAdapter a;
    a.languageId = "java";
    a.lang = PARSE_LANG_JAVA;
    a.parse = javaAdapterParse;
    return a;
}
