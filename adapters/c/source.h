#ifndef PARSE_ADAPTERS_C_SOURCE_H
#define PARSE_ADAPTERS_C_SOURCE_H

#include "vex.h"
#include "metadata/metadata.h"

;;CLASSNAME("CSourceConstruct")

/**
 * Structural C source-file construct descriptor (declarations, storage
 * classes, preprocessor forms, and C23 attributes).
 *
 * string name             - canonical construct name
 * ParseMetaKind metaKind  - mapped Pillar 1 metadata kind
 * u32 defaultFlags        - implied META_FLAG_* modifiers
 * ParseLangVersion minVer - earliest C standard supporting this construct
 */
typedef struct CSourceConstruct {
    string name;
    ParseMetaKind metaKind;
    u32 defaultFlags;
    ParseLangVersion minVer;
} CSourceConstruct;

static const CSourceConstruct PARSE_C_CONSTRUCTS[] = {
    { "function",        META_KIND_FUNCTION,   META_FLAG_PUBLIC,                  PARSE_VER_C89 },
    { "static_function", META_KIND_FUNCTION,   META_FLAG_STATIC | META_FLAG_PRIVATE, PARSE_VER_C89 },
    { "inline_function", META_KIND_FUNCTION,   META_FLAG_INLINE,                  PARSE_VER_C99 },
    { "struct",          META_KIND_STRUCT,     META_FLAG_PUBLIC,                  PARSE_VER_C89 },
    { "union",           META_KIND_UNION,      META_FLAG_PUBLIC,                  PARSE_VER_C89 },
    { "enum",            META_KIND_ENUM,       META_FLAG_PUBLIC,                  PARSE_VER_C89 },
    { "typedef",         META_KIND_TYPEDEF,    META_FLAG_PUBLIC,                  PARSE_VER_C89 },
    { "global_var",      META_KIND_GLOBAL_VAR, META_FLAG_PUBLIC,                  PARSE_VER_C89 },
    { "static_var",      META_KIND_STATIC_VAR, META_FLAG_STATIC | META_FLAG_PRIVATE, PARSE_VER_C89 },
    { "extern_var",      META_KIND_GLOBAL_VAR, META_FLAG_EXTERN | META_FLAG_PUBLIC,  PARSE_VER_C89 },
    { "macro_var",       META_KIND_MACRO_VAR,  META_FLAG_PUBLIC,                  PARSE_VER_C89 },
    { "macro_func",      META_KIND_MACRO_FUNC, META_FLAG_PUBLIC,                  PARSE_VER_C89 },
    { "include",         META_KIND_IMPORT,     META_FLAG_PUBLIC,                  PARSE_VER_C89 },
    { "constexpr_var",   META_KIND_GLOBAL_VAR, META_FLAG_CONST,                   PARSE_VER_C23 },
    { "main_entry",      META_KIND_FUNCTION,   META_FLAG_PUBLIC | META_FLAG_ENTRY_POINT, PARSE_VER_C89 }
};

#define PARSE_C_CONSTRUCT_COUNT ((u32) (sizeof(PARSE_C_CONSTRUCTS) / sizeof(PARSE_C_CONSTRUCTS[0])))

#endif
