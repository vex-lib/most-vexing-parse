#ifndef PARSE_ADAPTERS_RUST_SOURCE_H
#define PARSE_ADAPTERS_RUST_SOURCE_H

#include "vex.h"
#include "metadata/metadata.h"

;;CLASSNAME("RustSourceConstruct")

/**
 * Structural Rust source-file construct descriptor (structs, enums, traits,
 * impl blocks, functions, async/unsafe/extern FFI functions, macros, modules).
 *
 * string name             - canonical construct name
 * ParseMetaKind metaKind  - mapped Pillar 1 metadata kind
 * u32 defaultFlags        - implied META_FLAG_* modifiers
 * ParseLangVersion minVer - earliest Rust edition supporting this construct
 */
typedef struct RustSourceConstruct {
    string name;
    ParseMetaKind metaKind;
    u32 defaultFlags;
    ParseLangVersion minVer;
} RustSourceConstruct;

static const RustSourceConstruct PARSE_RUST_CONSTRUCTS[] = {
    { "struct",         META_KIND_STRUCT,    META_FLAG_PUBLIC,   PARSE_VER_RUST2015 },
    { "enum",           META_KIND_ENUM,      META_FLAG_PUBLIC,   PARSE_VER_RUST2015 },
    { "trait",          META_KIND_TRAIT,     META_FLAG_PUBLIC,   PARSE_VER_RUST2015 },
    { "fn",             META_KIND_FUNCTION,  META_FLAG_PRIVATE,  PARSE_VER_RUST2015 },
    { "pub_fn",         META_KIND_FUNCTION,  META_FLAG_PUBLIC,   PARSE_VER_RUST2015 },
    { "extern_c_fn",    META_KIND_FUNCTION,  META_FLAG_EXTERN,   PARSE_VER_RUST2015 },
    { "mod",            META_KIND_NAMESPACE, META_FLAG_PUBLIC,   PARSE_VER_RUST2015 },
    { "use",            META_KIND_IMPORT,    META_FLAG_PRIVATE,  PARSE_VER_RUST2015 },
    { "async_fn",       META_KIND_FUNCTION,  META_FLAG_PUBLIC,   PARSE_VER_RUST2018 },
    { "gen_fn",         META_KIND_FUNCTION,  META_FLAG_PUBLIC,   PARSE_VER_RUST2024 },
    { "main_entry",     META_KIND_FUNCTION,  META_FLAG_PUBLIC | META_FLAG_ENTRY_POINT, PARSE_VER_RUST2015 }
};

#define PARSE_RUST_CONSTRUCT_COUNT ((u32) (sizeof(PARSE_RUST_CONSTRUCTS) / sizeof(PARSE_RUST_CONSTRUCTS[0])))

#endif
