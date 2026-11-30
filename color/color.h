#ifndef PARSE_COLOR_H
#define PARSE_COLOR_H

#include "vex.h"
#include "highlight/highlight.h"

#define PARSE_HL_KIND_COUNT  32u
#define PARSE_THEME_NAME_CAP 64u

#define PARSE_STYLE_NONE      0x00u
#define PARSE_STYLE_DIM       0x01u
#define PARSE_STYLE_BOLD      0x02u
#define PARSE_STYLE_UNDERLINE 0x04u
#define PARSE_STYLE_ITALIC    0x08u

#define PARSE_COLOR_TRANSPARENT 0u

;;CLASSNAME("ParseTokenColor")

/**
 * Per-token-kind color and font style entry inside a ParseTheme.
 *
 * u32 fg    - packed 0xRRGGBBAA foreground (0 = terminal default)
 * u32 bg    - packed 0xRRGGBBAA background (0 = transparent)
 * u16 style - PARSE_STYLE_* bitmask
 */
typedef struct ParseTokenColor {
    u32 fg;
    u32 bg;
    u16 style;
} ParseTokenColor;

;;CLASSNAME("ParseTheme")

/**
 * Modifiable syntax color scheme owned by most-vexing-parse (parse/color/).
 * Every ParseHighlightKind -- including parameters, variables, operators, and
 * punctuation symbols -- has its own independent slot.
 *
 * utf8 name[]               - theme identifier (e.g. "default", "darcula", "light")
 * ParseTokenColor slots[]   - indexed by ParseHighlightKind (0..PARSE_HL_KIND_COUNT-1)
 * u32 lineNumberFg          - inactive line number foreground (0xRRGGBBAA)
 * u32 caretLineNumberFg     - active cursor line number foreground (0xRRGGBBAA)
 * u32 errorFg               - Tier 1 hard compile error color
 * u32 warningFg             - Tier 2 hard behavior warning color
 * u32 suggestiveFg          - Tier 3 suggestive prose color
 * u32 proseFg               - Tier 4 prose/grammar metadata color
 */
typedef struct ParseTheme {
    utf8 name[PARSE_THEME_NAME_CAP];
    ParseTokenColor slots[PARSE_HL_KIND_COUNT];
    u32 lineNumberFg;
    u32 caretLineNumberFg;
    u32 errorFg;
    u32 warningFg;
    u32 suggestiveFg;
    u32 proseFg;
} ParseTheme;

ParseTheme ParseTheme_default();
ParseTheme ParseTheme_darcula();
ParseTheme ParseTheme_light();
ParseTheme ParseTheme_byName(string name);

ParseTokenColor ParseTheme_slot(const ParseTheme *theme, ParseHighlightKind kind);
bool ParseTheme_setSlot(ParseTheme *theme, ParseHighlightKind kind, u32 fg, u32 bg, u16 style);
string ParseTheme_name(const ParseTheme *theme);

#endif
