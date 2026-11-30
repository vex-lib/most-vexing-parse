#include "vex.h"
#include "adapters/parse_adapter.h"
#include "lexer/data/data_lexer.h"

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: DataExtAdapters
 * ============================================================================
 * Language adapter vtables backed by lexer/data/: JSON/JSONC, CSS/SCSS/Less,
 * SQL/SQLite, .env, CSV/TSV/SSV, and Assembly (.s/.asm).
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: DataExtAdapters (adapters/data_ext/data_ext_adapters.c)
 * ============================================================================
 * --FUNCTIONS----------------------------
 * public   ParseAdapter_json      returns JSON/JSONC adapter vtable
 * public   ParseAdapter_css       returns CSS/SCSS/Less adapter vtable
 * public   ParseAdapter_sql       returns SQL/SQLite adapter vtable
 * public   ParseAdapter_env       returns .env adapter vtable
 * public   ParseAdapter_csv       returns CSV/TSV/SSV adapter vtable
 * public   ParseAdapter_assembly  returns Assembly adapter vtable
 * ============================================================================
 */

ParseAdapter ParseAdapter_json()
{
    ParseAdapter a;
    a.languageId = "json";
    a.lang = PARSE_LANG_JSON;
    a.parse = DataLexer_parseJson;
    return a;
}

ParseAdapter ParseAdapter_css()
{
    ParseAdapter a;
    a.languageId = "css";
    a.lang = PARSE_LANG_CSS;
    a.parse = DataLexer_parseCss;
    return a;
}

ParseAdapter ParseAdapter_sql()
{
    ParseAdapter a;
    a.languageId = "sql";
    a.lang = PARSE_LANG_SQL;
    a.parse = DataLexer_parseSql;
    return a;
}

ParseAdapter ParseAdapter_env()
{
    ParseAdapter a;
    a.languageId = "env";
    a.lang = PARSE_LANG_ENV;
    a.parse = DataLexer_parseEnv;
    return a;
}

ParseAdapter ParseAdapter_csv()
{
    ParseAdapter a;
    a.languageId = "csv";
    a.lang = PARSE_LANG_CSV;
    a.parse = DataLexer_parseCsv;
    return a;
}

ParseAdapter ParseAdapter_assembly()
{
    ParseAdapter a;
    a.languageId = "assembly";
    a.lang = PARSE_LANG_ASSEMBLY;
    a.parse = DataLexer_parseAssembly;
    return a;
}
