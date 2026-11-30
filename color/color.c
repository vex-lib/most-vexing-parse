#include "vex.h"
#include "color/color.h"
#include "re/primitive/vex-string.h"

#include <stdio.h>
#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ParseTheme (parse/color/color.c)
 * ============================================================================
 * Theme and syntax color palette system for most-vexing-parse. Ships the
 * author's Dark_copy1.icls palette as the default theme alongside built-in
 * Darcula and Light presets. Every ParseHighlightKind -- including types,
 * parameters, variables, operators, and punctuation symbols -- has its own
 * independently modifiable foreground, background (0 = transparent), and style.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: ParseTheme (color/color.c)
 * ============================================================================
 * --CONSTRUCTORS-------------------------
 * public   ParseTheme_default   Dark_copy1.icls palette (transparent bg)
 * public   ParseTheme_darcula   classic Darcula preset
 * public   ParseTheme_light     high-contrast Light preset
 * public   ParseTheme_byName    resolves preset by name ("default", "darcula", "light")
 *
 * --GETTERS & SETTERS--------------------
 * public   ParseTheme_slot      returns ParseTokenColor for ParseHighlightKind
 * public   ParseTheme_setSlot   modifies one token slot at runtime
 * public   ParseTheme_name      returns theme name string
 * ============================================================================
 */

;;GETTER
string ParseTheme_name(const ParseTheme *theme)
{
    if (!theme)
        return "default";

    return (*theme).name;
}

;;GETTER
ParseTokenColor ParseTheme_slot(const ParseTheme *theme, ParseHighlightKind kind)
{
    ParseTokenColor fallback;
    fallback.fg = 0xBCBEC4FFu;
    fallback.bg = PARSE_COLOR_TRANSPARENT;
    fallback.style = PARSE_STYLE_NONE;
    if (!theme)
        return fallback;

    u32 idx = (u32) kind;
    if (idx >= PARSE_HL_KIND_COUNT)
        idx = (u32) HL_KIND_NONE;

    return (*theme).slots[idx];
}

;;SETTER
bool ParseTheme_setSlot(ParseTheme *theme, ParseHighlightKind kind, u32 fg, u32 bg, u16 style)
{
    if (!theme)
        return false;

    u32 idx = (u32) kind;
    if (idx >= PARSE_HL_KIND_COUNT)
        return false;

    (*theme).slots[idx].fg = fg;
    (*theme).slots[idx].bg = bg;
    (*theme).slots[idx].style = style;
    return true;
}

;;CONSTRUCTOR
/**
 * Builds the default ParseTheme copied verbatim from Dark_copy1.icls with
 * transparent backgrounds so terminal hosts preserve transparency.
 * @return initialized default ParseTheme
 */
ParseTheme ParseTheme_default()
{
    ParseTheme t;
    memset(&t, 0, sizeof(ParseTheme));
    snprintf(t.name, sizeof(t.name), "default");

    t.lineNumberFg = 0x4B5059FFu;
    t.caretLineNumberFg = 0xA1A3ABFFu;
    t.errorFg = 0xFA6675FFu;
    t.warningFg = 0xF2C55CFFu;
    t.suggestiveFg = 0x56A8F5FFu;
    t.proseFg = 0x7EC482FFu;

    (discard) ParseTheme_setSlot(&t, HL_KIND_NONE, 0xBCBEC4FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_KEYWORD, 0x008000FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_TYPE, 0x00FF00FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_FUNCTION, 0x50AAFFFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_METHOD, 0x90EEFFFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_MACRO, 0xFFFFAAFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_VARIABLE, 0x90EEFFFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_VARIABLE_REREF, 0x90EEFFFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_UNDERLINE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_STATIC_VAR, 0x90EEFFFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_ITALIC);
    (discard) ParseTheme_setSlot(&t, HL_KIND_GLOBAL_VAR, 0x90EEFFFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_FIELD, 0x90EEFFFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_ITALIC);
    (discard) ParseTheme_setSlot(&t, HL_KIND_PARAMETER, 0x90EEFFFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_STRING, 0xAAFFAAFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_NUMBER, 0xAAFFAAFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_OPERATOR, 0xFFFFFFFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_PUNCTUATION, 0xFFFFFFFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_COMMENT, 0x7F7F7FFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_DOC_COMMENT, 0x5F826BFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_ITALIC);
    (discard) ParseTheme_setSlot(&t, HL_KIND_DIRECTIVE, 0xFFFFAAFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_ANNOTATION, 0xFFFFAAFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_HEADING, 0xD5B778FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_LINK, 0x56A8F5FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_UNDERLINE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_CODE_BLOCK, 0xAAFFAAFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_TAG, 0xD5B778FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_ATTRIBUTE, 0xBCBEC4FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_KEY, 0xCF8E6DFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_BOLD, 0xE5E9F0FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_ITALIC, 0xE5E9F0FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_ITALIC);
    (discard) ParseTheme_setSlot(&t, HL_KIND_REGISTER, 0x56B6C2FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    return t;
}

;;CONSTRUCTOR
ParseTheme ParseTheme_darcula()
{
    ParseTheme t = ParseTheme_default();
    snprintf(t.name, sizeof(t.name), "darcula");
    (discard) ParseTheme_setSlot(&t, HL_KIND_KEYWORD, 0xCF8E6DFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_TYPE, 0xD5B778FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_FUNCTION, 0x56A8F5FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_METHOD, 0x56A8F5FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_MACRO, 0xB3AE60FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_VARIABLE, 0xBCBEC4FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_PARAMETER, 0xBCBEC4FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_FIELD, 0xC77DBBFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_STRING, 0x6AAB73FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_NUMBER, 0x2AACB8FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_OPERATOR, 0xBCBEC4FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_PUNCTUATION, 0xBCBEC4FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_COMMENT, 0x7A7E85FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_ITALIC);
    return t;
}

;;CONSTRUCTOR
ParseTheme ParseTheme_light()
{
    ParseTheme t = ParseTheme_default();
    snprintf(t.name, sizeof(t.name), "light");
    t.lineNumberFg = 0x8C8C8CFFu;
    t.caretLineNumberFg = 0x222222FFu;
    (discard) ParseTheme_setSlot(&t, HL_KIND_NONE, 0x1E1F22FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_KEYWORD, 0x0033B3FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_TYPE, 0x00627AFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_FUNCTION, 0x00627AFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_METHOD, 0x00627AFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_MACRO, 0x871094FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_VARIABLE, 0x1E1F22FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_PARAMETER, 0x1E1F22FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_FIELD, 0x871094FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_STRING, 0x067D17FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_NUMBER, 0x1750EBFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_OPERATOR, 0x1E1F22FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_NONE);
    (discard) ParseTheme_setSlot(&t, HL_KIND_PUNCTUATION, 0x1E1F22FFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_BOLD);
    (discard) ParseTheme_setSlot(&t, HL_KIND_COMMENT, 0x8C8C8CFFu, PARSE_COLOR_TRANSPARENT, PARSE_STYLE_ITALIC);
    return t;
}

/**
 * Resolves a built-in ParseTheme by name ("default", "dark-copy1", "darcula", "light").
 * @param name theme preset name
 * @return matching ParseTheme (falls back to ParseTheme_default)
 */
ParseTheme ParseTheme_byName(string name)
{
    if (!name || name[0] == 0)
        return ParseTheme_default();

    if (string_equals(name, "darcula"))
        return ParseTheme_darcula();

    if (string_equals(name, "light"))
        return ParseTheme_light();

    return ParseTheme_default();
}
