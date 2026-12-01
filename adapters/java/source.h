#ifndef PARSE_ADAPTERS_JAVA_SOURCE_H
#define PARSE_ADAPTERS_JAVA_SOURCE_H

#include "vex.h"
#include "metadata/metadata.h"

;;CLASSNAME("JavaSourceConstruct")

/**
 * Structural Java source-file construct descriptor (final/abstract/sealed
 * classes, interfaces, annotations, records, enums, JNI native methods, and
 * Java 25 compact instance void main() entry points).
 *
 * string name             - canonical construct name
 * ParseMetaKind metaKind  - mapped Pillar 1 metadata kind
 * u32 defaultFlags        - implied META_FLAG_* modifiers
 * ParseLangVersion minVer - earliest Java release supporting this construct
 */
typedef struct JavaSourceConstruct {
    string name;
    ParseMetaKind metaKind;
    u32 defaultFlags;
    ParseLangVersion minVer;
} JavaSourceConstruct;

static const JavaSourceConstruct PARSE_JAVA_CONSTRUCTS[] = {
    { "class",           META_KIND_CLASS,          META_FLAG_PUBLIC,    PARSE_VER_JAVA8 },
    { "final_class",     META_KIND_CLASS,          META_FLAG_FINAL,     PARSE_VER_JAVA8 },
    { "abstract_class",  META_KIND_ABSTRACT_CLASS, META_FLAG_ABSTRACT,  PARSE_VER_JAVA8 },
    { "interface",       META_KIND_INTERFACE,      META_FLAG_PUBLIC,    PARSE_VER_JAVA8 },
    { "annotation_type", META_KIND_INTERFACE,      META_FLAG_PUBLIC,    PARSE_VER_JAVA8 },
    { "enum",            META_KIND_ENUM,           META_FLAG_FINAL,     PARSE_VER_JAVA8 },
    { "native_method",   META_KIND_METHOD,         META_FLAG_EXTERN,    PARSE_VER_JAVA8 },
    { "record",          META_KIND_CLASS,          META_FLAG_FINAL,     PARSE_VER_JAVA16 },
    { "sealed_class",    META_KIND_CLASS,          META_FLAG_FINAL,     PARSE_VER_JAVA17 },
    { "main_method",     META_KIND_METHOD,         META_FLAG_PUBLIC | META_FLAG_STATIC | META_FLAG_ENTRY_POINT, PARSE_VER_JAVA8 },
    { "compact_main",    META_KIND_FUNCTION,       META_FLAG_PUBLIC | META_FLAG_ENTRY_POINT, PARSE_VER_JAVA25 }
};

#define PARSE_JAVA_CONSTRUCT_COUNT ((u32) (sizeof(PARSE_JAVA_CONSTRUCTS) / sizeof(PARSE_JAVA_CONSTRUCTS[0])))

#endif
