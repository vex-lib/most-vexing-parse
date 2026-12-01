#include "vex.h"
#include "adapters/parse_adapter.h"
#include "adapters/java/keywords.h"
#include "adapters/java/source.h"
#include "lexer/bracket/bracket_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: JavaAdapter
 * ============================================================================
 * Hot-swappable Java (8/14/16/17/21/25) language adapter backed by
 * lexer/bracket/ and version-tagged adapters/java/keywords.h + source.h.
 * Supports packages, imports, final/abstract/sealed classes, records,
 * interfaces, annotations, JNI native methods, and Java 25 compact void main().
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: JavaAdapter (adapters/java/java_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_java  returns the Java ParseAdapter vtable
 * private  javaAdapterParse   runs BracketLexer with version-filtered Java spec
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

    ParseLangVersion ver = ParseFileResult_version(outResult);
    u32 kwCount = 0u;
    for (u32 i = 0u; i < PARSE_JAVA_KEYWORD_COUNT && kwCount < BRACKET_SPEC_MAX_WORDS; i++) {
        if (ver == PARSE_VER_AUTO || PARSE_JAVA_KEYWORDS[i].minVer <= ver) {
            spec.keywords[kwCount] = PARSE_JAVA_KEYWORDS[i].word;
            kwCount = kwCount + 1u;
        }
    }
    spec.keywordCount = kwCount;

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
