#include "vex.h"
#include "analysis/syntax_span.h"

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: SyntaxSpan
 * ============================================================================
 * SyntaxSpan is the language-neutral result of classification: one byte range,
 * the role the adapter assigned to it, and an optional adapter style key. It is
 * a value, not a node in a tree; an adapter emits a flat, ordered sequence of
 * spans and a host paints them. A null styleKey means "use the role's core
 * key", which is what lets a host render a language it has no adapter for.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: SyntaxSpan (analysis/syntax_span.c)
 * STRUCT FIELDS (Mirroring analysis/syntax_span.h)
 *   SourceRange range     // half-open byte range classified by the adapter
 *   SyntaxRole role       // shared syntactic vocabulary
 *   string styleKey  // borrowed adapter override, nullable
 *
 * FUNCTION REGISTRY
 *   constructors: SyntaxSpan_0, SyntaxSpan_3, SyntaxSpan(...), SyntaxSpan_zero
 *   getters:      SyntaxSpan_getStyleKey, SyntaxSpan_resolvedStyleKey
 *   projections:  SyntaxSpan_toString, SyntaxSpan_toStringStruct
 *
 * CONTRACT
 *   styleKey is borrowed and must outlive the span's consumers. resolvedStyleKey
 *   returns the override when present, otherwise SyntaxRole_styleKey(role), and
 *   "text" for a null self. The span owns no allocation and mutates nothing.
 * ============================================================================
 */

SyntaxSpan SyntaxSpan_0()
{
    return (SyntaxSpan) {0};
}
SyntaxSpan SyntaxSpan_zero()
{
    return SyntaxSpan_0();
}
SyntaxSpan SyntaxSpan_3(SourceRange range, SyntaxRole role, string styleKey) {
    return (SyntaxSpan) {.range = range, .role = role, .styleKey = styleKey};
}
;;GETTER
static inline SyntaxRole SyntaxSpan_role(const SyntaxSpan *self)
{
    return (*self).role;
}
;;GETTER
static inline SourceRange SyntaxSpan_range(const SyntaxSpan *self)
{
    return (*self).range;
}

;;GETTER
string SyntaxSpan_getStyleKey(const SyntaxSpan *self) {
    return self == nullptr ? nullptr : (*self).styleKey;
}
string SyntaxSpan_resolvedStyleKey(const SyntaxSpan *self) {
    if (self == nullptr)
        return "text";
    string styleKey = SyntaxSpan_getStyleKey(self);
    return styleKey == nullptr ? SyntaxRole_styleKey(SyntaxSpan_role(self)) : styleKey;
}
BoundedText SyntaxSpan_toString(const SyntaxSpan *self) {
    if (self == nullptr)
        return BoundedText_1("nullptr");
    SourceRange range = SyntaxSpan_range(self);
    return BoundedText_format("%s [%llu,%llu)", SyntaxRole_name(SyntaxSpan_role(self)),
        (u64) range.startByte, (u64) range.endByte);
}
BoundedText SyntaxSpan_toStringStruct(const SyntaxSpan *self) {
    if (self == nullptr)
        return BoundedText_1("nullptr");
    string styleKey = SyntaxSpan_getStyleKey(self);
    return BoundedText_format("SyntaxSpan { role=%s, styleKey=%s }", SyntaxRole_name(SyntaxSpan_role(self)),
        styleKey == nullptr ? "nullptr" : styleKey);
}
