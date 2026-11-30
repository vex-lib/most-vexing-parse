#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/markup/markup_lexer.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: XmlAdapter
 * ============================================================================
 * Hot-swappable XML/SVG/plist markup adapter for most-vexing-parse backed by
 * lexer/markup/. Supports <?xml ...?> processing instructions, tags,
 * attributes, comments, and href/src usages.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: XmlAdapter (adapters/xml/xml_adapter.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_xml  returns the XML ParseAdapter vtable
 * private  xmlAdapterParse   runs MarkupLexer with the XML dialect spec
 * ============================================================================
 */

static bool xmlAdapterParse(ParseProjectIndex *index, ParseFileResult *outResult,
                            u32 fileId, u32 dirId, string source, bytes length)
{
    MarkupLangSpec spec;
    memset(&spec, 0, sizeof(MarkupLangSpec));
    spec.lang = PARSE_LANG_XML;
    spec.allowProcessing = true;
    return MarkupLexer_parse(&spec, index, outResult, fileId, dirId, source, length);
}

/**
 * Returns the XML ParseAdapter vtable.
 * @return populated ParseAdapter
 */
ParseAdapter ParseAdapter_xml()
{
    ParseAdapter a;
    a.languageId = "xml";
    a.lang = PARSE_LANG_XML;
    a.parse = xmlAdapterParse;
    return a;
}
