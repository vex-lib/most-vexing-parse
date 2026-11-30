#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/tab/tab_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: YamlAdapter
 * ============================================================================
 * Hot-swappable YAML configuration adapter for most-vexing-parse backed by
 * lexer/tab/. Supports # comments, indentation scopes, boolean/null keywords,
 * string/number values, and key metadata extraction.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: YamlAdapter (adapters/yaml/yaml_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_yaml  returns the YAML ParseAdapter vtable
 * private  yamlAdapterParse   runs TabLexer with the YAML dialect spec
 * ============================================================================
 */

static bool yamlAdapterParse(ParseProjectIndex *index, ParseFileResult *outResult,
                             u32 fileId, u32 dirId, string source, bytes length)
{
    TabLangSpec spec;
    memset(&spec, 0, sizeof(TabLangSpec));
    spec.lang = PARSE_LANG_YAML;
    spec.caseInsensitive = false;
    spec.usesHashComments = true;

    string kws[] = { "true", "false", "null", "yes", "no", "on", "off" };
    spec.keywordCount = (u32) (sizeof(kws) / sizeof(kws[0]));
    for (u32 i = 0u; i < spec.keywordCount; i++)
        spec.keywords[i] = kws[i];

    return TabLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

/**
 * Returns the YAML ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_yaml()
{
    ParseAdapter a;
    a.languageId = "yaml";
    a.lang = PARSE_LANG_YAML;
    a.parse = yamlAdapterParse;
    return a;
}
