/**
 * Consolidated automated owner test suite for vex/language.
 * Usage: language_test [token|diagnostic|syntax_span|style_key_registry|text_style|line_index|source_range|text_document|text_snapshot|build_target|language_project|project_configuration|project_file|language_adapter|language_engine|language_lex_result|language_registry|c23_adapter|diff_adapter|c23_highlights|c23_inlay_hints|c23_lex_step|c23_lexer|reference|symbol|dependency_graph|file_analysis|project_index|bounded_text|role|token_stream]
 */

#include "vex.h"
#include "token/token.h"
#include <assert.h>
#include "analysis/diagnostic.h"
#include "analysis/syntax_span.h"
#include "style/style_key_registry.h"
#include "style/text_style.h"
#include "document/line_index.h"
#include "document/source_range.h"
#include "document/text_document.h"
#include "document/text_snapshot.h"
#include "project/build_target.h"
#include "project/language_project.h"
#include "project/project_configuration.h"
#include "project/project_file.h"
#include "adapters/c23/c23_adapter.h"
#include "lang/language_adapter.h"
#include "lang/language_engine.h"
#include "lang/language_lex_result.h"
#include "lang/language_registry.h"
#include "adapters/diff/diff_adapter.h"
#include "adapters/c/c23_highlights.h"
#include "adapters/c/c23_inlay_hints.h"
#include "adapters/c/c23_lex_step.h"
#include "adapters/c/c23_lexer.h"
#include "semantic/reference.h"
#include "semantic/symbol.h"
#include "index/dependency_graph.h"
#include "index/file_analysis.h"
#include "index/project_index.h"
#include "text/bounded_text.h"
#include "syntax/role.h"
#include "syntax/token_stream.h"
#include <stdio.h>
#include <string.h>
#include "test/language_test.h"

/** Suite: token (from token/token_test.c). */
static i32 suite_token() {
    Token empty = Token();
    Token zero = Token_zero();
    assert(Token_getKind(&empty) == TOKEN_KIND_UNKNOWN);
    assert(Token_getKind(&zero) == TOKEN_KIND_UNKNOWN);
    SourceRange range = SourceRange(1, 4, 8);
    Token token = Token(TOKEN_KIND_IDENTIFIER, range);
    assert(Token_getKind(&token) == TOKEN_KIND_IDENTIFIER);
    SourceRange tokenRange = Token_getRange(&token);
    assert(SourceRange_getStartByte(&tokenRange) == 4);
    Token_setKind(&token, TOKEN_KIND_KEYWORD);
    assert(Token_getKind(&token) == TOKEN_KIND_KEYWORD);
    assert(Token_getKind(nullptr) == TOKEN_KIND_UNKNOWN);
    return 0;
}

/** Suite: diagnostic (from analysis/diagnostic_test.c). */
static i32 suite_diagnostic() {
    Diagnostic empty = Diagnostic();
    assert(empty.severity == DIAGNOSTIC_SEVERITY_HINT);
    assert(empty.code == DIAGNOSTIC_CODE_NONE);
    assert(empty.message.length == 0u);
    Diagnostic diagnostic = Diagnostic(SourceRange(1u, 4u, 5u),
                                        DIAGNOSTIC_SEVERITY_WARNING,
                                        DIAGNOSTIC_CODE_UNNECESSARY_SEMICOLON,
                                        BoundedText("unnecessary semicolon"));
    assert(strcmp(DiagnosticSeverity_name(diagnostic.severity), "warning") == 0);
    assert(strcmp(DiagnosticCode_name(diagnostic.code), "unnecessary-semicolon") == 0);
    assert(Diagnostic_toString(&diagnostic).length > 0u);
    assert(Diagnostic_toString(nullptr).length == 7u);
    return 0;
}

/** Suite: syntax_span (from analysis/syntax_span_test.c). */
static i32 suite_syntax_span() {
    SyntaxSpan span = SyntaxSpan(SourceRange(1u, 2u, 3u), SYNTAX_ROLE_DEREFERENCE, nullptr);
    assert(strcmp(SyntaxSpan_resolvedStyleKey(&span), "operator.deref") == 0);
    SyntaxSpan cspan = SyntaxSpan(SourceRange(1u, 2u, 3u), SYNTAX_ROLE_DEREFERENCE, "c.pointer");
    assert(strcmp(SyntaxSpan_resolvedStyleKey(&cspan), "c.pointer") == 0);
    assert(strcmp(SyntaxSpan_resolvedStyleKey(nullptr), "text") == 0);
    return 0;
}

/** Suite: style_key_registry (from style/style_key_registry_test.c). */
static i32 suite_style_key_registry() {
    StyleKeyRegistry core = StyleKeyRegistry();
    assert(StyleKeyRegistry_count(&core) == StyleKeyRegistry_coreCount());
    assert(StyleKeyRegistry_isCore(&core, "text"));
    assert(StyleKeyRegistry_name(&core, 0u) != nullptr);
    assert(StyleKeyRegistry_name(&core, StyleKeyRegistry_coreCount()) == nullptr);
    assert(!StyleKeyRegistry_isAdapter(&core, "c.pointer"));
    const StyleKeyEntry entries[] = {
        {"c.pointer", "operator.pointer"},
        {"c.annotation", "annotation"}
    };
    StyleKeyRegistry registry = StyleKeyRegistry(entries, 2u);
    assert(StyleKeyRegistry_isValid(&registry));
    assert(StyleKeyRegistry_isCore(&registry, "type"));
    assert(StyleKeyRegistry_isAdapter(&registry, "c.pointer"));
    assert(StyleKeyRegistry_resolve(&registry, "c.pointer") != nullptr);
    assert(StyleKeyRegistry_fallback(&registry, "c.pointer")[0] == 'o');
    assert(StyleKeyRegistry_count(&registry) == StyleKeyRegistry_coreCount() + 2u);
    const StyleKeyEntry bad[] = {{"c.bad", "not-a-core-key"}};
    StyleKeyRegistry invalid = StyleKeyRegistry(bad, 1u);
    assert(!StyleKeyRegistry_isValid(&invalid));
    return 0;
}

/** Suite: text_style (from style/text_style_test.c). */
static i32 suite_text_style() {
    TextStyle empty = TextStyle();
    assert(TextStyle_getForeground(&empty) == TEXT_STYLE_COLOR_DEFAULT);
    assert(TextStyle_getBackground(&empty) == TEXT_STYLE_COLOR_DEFAULT);
    assert(TextStyle_getDecorationColor(&empty) == TEXT_STYLE_COLOR_DEFAULT);
    assert(TextStyle_getFlags(&empty) == 0u);
    assert(TextStyle_getDecoration(&empty) == TEXT_DECORATION_NONE);
    TextStyle base = TextStyle(0x112233FFu, TEXT_STYLE_COLOR_DEFAULT);
    TextStyle warning = TextStyle(TEXT_STYLE_COLOR_DEFAULT, TEXT_STYLE_COLOR_DEFAULT,
                                  0xFFFF00FFu, TEXT_STYLE_ITALIC,
                                  TEXT_DECORATION_CURLY_UNDERLINE);
    TextStyle result = TextStyle_overlay(base, warning);
    assert(TextStyle_getForeground(&result) == 0x112233FFu);
    assert(TextStyle_getDecorationColor(&result) == 0xFFFF00FFu);
    assert(TextStyle_hasFlag(&result, TEXT_STYLE_ITALIC));
    assert(TextStyle_getDecoration(&result) == TEXT_DECORATION_CURLY_UNDERLINE);
    TextStyle error = TextStyle(0xFF0000FFu, TEXT_STYLE_COLOR_DEFAULT);
    result = TextStyle_overlay(result, error);
    assert(TextStyle_getForeground(&result) == 0xFF0000FFu);
    assert(TextStyle_getForeground(nullptr) == TEXT_STYLE_COLOR_DEFAULT);
    return 0;
}

/** Suite: line_index (from document/line_index_test.c). */
static i32 suite_line_index() {
    const char text[] = "a😀\r\nβ";
    TextSnapshot *snapshot = TextSnapshot(31u, 4u, text, sizeof text - 1u);
    assert(snapshot != nullptr);
    LineIndex *index = LineIndex_1(snapshot);
    assert(index != nullptr && TextSnapshot_getReferenceCount(snapshot) == 2u);
    assert(LineIndex_getLineCount(index) == 2u);
    assert(LineIndex_getDocumentId(index) == 31u && LineIndex_getRevision(index) == 4u);
    TextSnapshot_free(snapshot);

    SourcePosition position = LineIndex_positionAtByte(index, 5u, POSITION_ENCODING_UTF8);
    assert(position.valid && position.line == 0u && position.character == 5u);
    position = LineIndex_positionAtByte(index, 5u, POSITION_ENCODING_UTF16);
    assert(position.valid && position.character == 3u);
    position = LineIndex_positionAtByte(index, 5u, POSITION_ENCODING_UTF32);
    assert(position.valid && position.character == 2u);
    position = LineIndex_positionAtByte(index, 6u, POSITION_ENCODING_UTF16);
    assert(position.valid && position.line == 0u && position.character == 3u);
    position = LineIndex_positionAtByte(index, 7u, POSITION_ENCODING_UTF16);
    assert(position.valid && position.line == 1u && position.character == 0u);
    position = LineIndex_positionAtByte(index, 9u, POSITION_ENCODING_UTF8);
    assert(position.valid && position.line == 1u && position.character == 2u);
    assert(!LineIndex_positionAtByte(index, 2u, POSITION_ENCODING_UTF16).valid);
    assert(!LineIndex_positionAtByte(index, 10u, POSITION_ENCODING_UTF16).valid);
    LineIndex_free(index);

    snapshot = TextSnapshot(32u, 1u, nullptr, 0u);
    index = LineIndex_1(snapshot);
    assert(index != nullptr && LineIndex_getLineCount(index) == 1u);
    position = LineIndex_positionAtByte(index, 0u, POSITION_ENCODING_UTF16);
    assert(position.valid && position.line == 0u && position.character == 0u);
    LineIndex_free(index);
    TextSnapshot_free(snapshot);
    return 0;
}

/** Suite: source_range (from document/source_range_test.c). */
static i32 suite_source_range() {
    SourceRange empty = SourceRange();
    SourceRange zero = SourceRange_zero();
    assert(!SourceRange_isValid(&empty));
    assert(!SourceRange_isValid(&zero));
    SourceRange range = SourceRange(7, 2, 9);
    assert(SourceRange_isValid(&range));
    assert(SourceRange_getDocumentId(&range) == 7);
    SourceRange_setStartByte(&range, 10);
    assert(!SourceRange_isValid(&range));
    assert(SourceRange_getEndByte(nullptr) == 0);
    SourceRange_setEndByte(nullptr, 4);
    return 0;
}

/** Suite: text_document (from document/text_document_test.c). */
static i32 suite_text_document() {
    TextDocument *document = TextDocument(10u, "old", 3u);
    assert(document != nullptr);
    assert(TextDocument_getDocumentId(document) == 10u);
    assert(TextDocument_getRevision(document) == 1u);
    TextSnapshot *old = TextDocument_snapshot(document);
    assert(old != nullptr && TextSnapshot_getReferenceCount(old) == 2u);
    assert(TextDocument_update(document, "newer", 5u));
    assert(TextDocument_getRevision(document) == 2u);
    assert(strcmp(TextSnapshot_getBytes(old), "old") == 0);
    TextSnapshot *current = TextDocument_snapshot(document);
    assert(TextSnapshot_getRevision(current) == 2u);
    assert(strcmp(TextSnapshot_getBytes(current), "newer") == 0);
    assert(!TextDocument_update(document, nullptr, 1u));
    assert(TextDocument_getRevision(document) == 2u);
    assert(strcmp(TextSnapshot_getBytes(current), "newer") == 0);
    assert(TextDocument_update(document, nullptr, 0u));
    assert(TextDocument_getRevision(document) == 3u);
    TextSnapshot *empty = TextDocument_snapshot(document);
    assert(TextSnapshot_getLength(empty) == 0u);
    TextSnapshot_free(old);
    TextSnapshot_free(current);
    TextSnapshot_free(empty);
    TextDocument_free(document);
    return 0;
}

/** Suite: text_snapshot (from document/text_snapshot_test.c). */
static i32 suite_text_snapshot() {
    char source[] = {'a', '\0', 'b'};
    TextSnapshot *snapshot = TextSnapshot(8u, 2u, source, sizeof source);
    assert(snapshot != nullptr);
    assert(TextSnapshot_getDocumentId(snapshot) == 8u);
    assert(TextSnapshot_getRevision(snapshot) == 2u);
    assert(TextSnapshot_getLength(snapshot) == sizeof source);
    source[0] = 'z';
    assert(memcmp(TextSnapshot_getBytes(snapshot), "a\0b.sh", 3u) == 0);
    assert(TextSnapshot_getReferenceCount(snapshot) == 1u);
    assert(TextSnapshot_retain(snapshot));
    assert(TextSnapshot_getReferenceCount(snapshot) == 2u);
    TextSnapshot_release(snapshot);
    assert(TextSnapshot_getReferenceCount(snapshot) == 1u);
    TextSnapshot_free(snapshot);
    assert(TextSnapshot_getBytes(nullptr) == nullptr);
    return 0;
}

/** Suite: build_target (from project/build_target_test.c). */
static i32 suite_build_target() {
    char name[] = "app";
    BuildTarget *target = BuildTarget_3(4u, name, "c23");
    assert(target != nullptr);
    name[0] = 'X';
    assert(BuildTarget_getId(target) == 4u);
    assert(strcmp(BuildTarget_getName(target), "app") == 0);
    assert(strcmp(BuildTarget_getLanguageId(target), "c23") == 0);
    assert(BuildTarget_addSourceFile(target, 2u));
    assert(BuildTarget_addSourceFile(target, 9u));
    assert(!BuildTarget_addSourceFile(target, 2u));
    assert(BuildTarget_getSourceCount(target) == 2u);
    assert(BuildTarget_getSourceAt(target, 1u) == 9u);
    assert(BuildTarget_getSourceAt(target, 2u) == 0u);
    assert(BuildTarget_addDependency(target, 7u));
    assert(!BuildTarget_addDependency(target, 0u));
    assert(BuildTarget_getDependencyCount(target) == 1u);
    assert(BuildTarget_addCompilerOption(target, "-std=c23"));
    assert(BuildTarget_addCompilerOption(target, "-Iinclude"));
    assert(BuildTarget_getCompilerOptionCount(target) == 2u);
    assert(strcmp(BuildTarget_getCompilerOptionAt(target, 0u), "-std=c23") == 0);
    assert(BuildTarget_getCompilerOptionAt(target, 2u) == nullptr);
    assert(!BuildTarget_addCompilerOption(target, ""));
    assert(BuildTarget_getCompilerOptionCount(target) == 2u);
    BuildTarget_free(target);
    return 0;
}

/** Suite: language_project (from project/language_project_test.c). */
static i32 suite_language_project() {
    LanguageProject *project = LanguageProject_2(90u, "/work/sample");
    assert(project != nullptr);
    assert(LanguageProject_getId(project) == 90u);
    assert(strcmp(LanguageProject_getRootPath(project), "/work/sample") == 0);
    assert(LanguageProject_getFileCount(project) == 0u);

    const ProjectFile *source = LanguageProject_addFile(
        project, "src/main.c", PROJECT_FILE_KIND_TEXT, "c23");
    const ProjectFile *header = LanguageProject_addFile(
        project, "include/api.h", PROJECT_FILE_KIND_TEXT, "c23");
    const ProjectFile *asset = LanguageProject_addFile(
        project, "assets/logo.png", PROJECT_FILE_KIND_BINARY, nullptr);
    const ProjectFile *legacy = LanguageProject_addFile(
        project, "compat/legacy.c", PROJECT_FILE_KIND_TEXT, "c99");
    assert(source != nullptr && header != nullptr && asset != nullptr && legacy != nullptr);
    assert(ProjectFile_getId(source) == 1u && ProjectFile_getId(header) == 2u);
    assert(ProjectFile_getId(asset) == 3u && ProjectFile_getId(legacy) == 4u);
    assert(LanguageProject_getFileCount(project) == 4u);
    assert(LanguageProject_findFile(project, "include/api.h") == header);
    assert(LanguageProject_getFileAt(project, 0u) == source);
    assert(LanguageProject_getFileAt(project, 4u) == nullptr);
    assert(LanguageProject_findFile(project, "missing.c") == nullptr);
    assert(LanguageProject_addFile(project, "src/main.c", PROJECT_FILE_KIND_TEXT, "c23") == nullptr);
    assert(LanguageProject_getFileCount(project) == 4u);

    ProjectConfiguration *configuration = LanguageProject_getConfiguration(project);
    assert(configuration != nullptr);
    assert(ProjectConfiguration_setDetectedLanguage(configuration, "c23"));
    assert(strcmp(ProjectConfiguration_getLanguageId(configuration), "c23") == 0);
    BuildTarget *app = LanguageProject_addTarget(project, "app", "c23");
    BuildTarget *library = LanguageProject_addTarget(project, "library", "c23");
    assert(app != nullptr && library != nullptr);
    assert(LanguageProject_getTargetCount(project) == 2u);
    assert(LanguageProject_findTarget(project, "app") == app);
    assert(LanguageProject_getTargetAt(project, 1u) == library);
    assert(LanguageProject_getTargetAt(project, 2u) == nullptr);
    assert(LanguageProject_addSourceToTarget(project, BuildTarget_getId(app),
                                             ProjectFile_getId(source)));
    assert(LanguageProject_addSourceToTarget(project, BuildTarget_getId(app),
                                             ProjectFile_getId(header)));
    assert(!LanguageProject_addSourceToTarget(project, BuildTarget_getId(app),
                                              ProjectFile_getId(asset)));
    assert(!LanguageProject_addSourceToTarget(project, BuildTarget_getId(app),
                                              ProjectFile_getId(legacy)));
    assert(LanguageProject_addTargetDependency(project, BuildTarget_getId(app),
                                               BuildTarget_getId(library)));
    assert(!LanguageProject_addTargetDependency(project, BuildTarget_getId(app), 99u));
    assert(LanguageProject_addTarget(project, "app", "c23") == nullptr);
    LanguageProject_free(project);
    return 0;
}

/** Suite: project_configuration (from project/project_configuration_test.c). */
static i32 suite_project_configuration() {
    ProjectConfiguration *configuration = ProjectConfiguration_0();
    assert(configuration != nullptr);
    assert(ProjectConfiguration_getLanguageId(configuration) == nullptr);
    assert(ProjectConfiguration_getLanguageOrigin(configuration) == CONFIGURATION_ORIGIN_NONE);
    assert(ProjectConfiguration_setDetectedLanguage(configuration, "c99"));
    assert(strcmp(ProjectConfiguration_getLanguageId(configuration), "c99") == 0);
    assert(ProjectConfiguration_getLanguageOrigin(configuration) == CONFIGURATION_ORIGIN_DETECTED);
    assert(ProjectConfiguration_setUserLanguage(configuration, "c23"));
    assert(strcmp(ProjectConfiguration_getLanguageId(configuration), "c23") == 0);
    assert(ProjectConfiguration_getLanguageOrigin(configuration) == CONFIGURATION_ORIGIN_USER);
    assert(ProjectConfiguration_setDetectedLanguage(configuration, "c11"));
    assert(strcmp(ProjectConfiguration_getLanguageId(configuration), "c23") == 0);
    assert(!ProjectConfiguration_setUserLanguage(configuration, ""));
    assert(strcmp(ProjectConfiguration_getLanguageId(configuration), "c23") == 0);
    ProjectConfiguration_clearUserLanguage(configuration);
    assert(strcmp(ProjectConfiguration_getLanguageId(configuration), "c11") == 0);
    assert(ProjectConfiguration_getLanguageOrigin(configuration) == CONFIGURATION_ORIGIN_DETECTED);
    ProjectConfiguration_free(configuration);
    return 0;
}

/** Suite: project_file (from project/project_file_test.c). */
static i32 suite_project_file() {
    ProjectFile *file = ProjectFile_4(5u, "src/main.c", PROJECT_FILE_KIND_TEXT, "c23");
    assert(file != nullptr);
    assert(ProjectFile_getId(file) == 5u);
    assert(strcmp(ProjectFile_getRelativePath(file), "src/main.c") == 0);
    assert(ProjectFile_getKind(file) == PROJECT_FILE_KIND_TEXT);
    assert(strcmp(ProjectFile_getLanguageId(file), "c23") == 0);
    assert(ProjectFile_getAnalysisStatus(file) == PROJECT_FILE_ANALYSIS_PENDING);
    assert(ProjectFile_setAnalysisStatus(file, PROJECT_FILE_ANALYSIS_CURRENT));
    assert(ProjectFile_getAnalysisStatus(file) == PROJECT_FILE_ANALYSIS_CURRENT);
    ProjectFile_free(file);

    file = ProjectFile_4(6u, "assets/icon.bin", PROJECT_FILE_KIND_BINARY, nullptr);
    assert(file != nullptr);
    assert(ProjectFile_getAnalysisStatus(file) == PROJECT_FILE_ANALYSIS_UNSUPPORTED);
    assert(!ProjectFile_setAnalysisStatus(file, PROJECT_FILE_ANALYSIS_CURRENT));
    assert(ProjectFile_getAnalysisStatus(file) == PROJECT_FILE_ANALYSIS_UNSUPPORTED);
    ProjectFile_free(file);
    assert(ProjectFile_4(7u, "../outside.c", PROJECT_FILE_KIND_TEXT, "c23") == nullptr);
    return 0;
}

/** Suite: language_adapter (from lang/language_adapter_test.c). */
static i32 suite_language_adapter() {
    const LanguageAdapter *adapter = C23Adapter_adapter();
    assert(LanguageAdapter_isValid(adapter));
    assert(strcmp(LanguageAdapter_getLanguageId(adapter), "c23") == 0);
    LanguageAdapter invalid = {0};
    assert(!LanguageAdapter_isValid(&invalid));
    assert(LanguageAdapter_getLanguageId(&invalid) == nullptr);
    return 0;
}

/** Suite: language_engine (from lang/language_engine_test.c). */
static i32 suite_language_engine() {
    char source[] = "nullptr x";

    TextSnapshot *snapshot = TextSnapshot(3u, 17u, source, sizeof source - 1u);

    assert(snapshot != nullptr && TextSnapshot_getReferenceCount(snapshot) == 1u);

    LanguageRegistry *registry = LanguageRegistry_0();

    assert(registry != nullptr);

    assert(LanguageRegistry_register(registry, C23Adapter_adapter()));

    LanguageEngine *engine = LanguageEngine_1(registry);

    assert(engine != nullptr);

    assert(LanguageEngine_open(engine, "c23", 91u, snapshot));

    assert(LanguageEngine_getDocumentId(engine) == 3u);

    assert(LanguageEngine_getDocumentRevision(engine) == 17u);

    assert(LanguageEngine_getCompilationContextId(engine) == 91u);

    assert(TextSnapshot_getReferenceCount(snapshot) == 2u);

    TextSnapshot_free(snapshot);

    source[0] = 'X';

    LanguageLexResult result = LanguageEngine_next(engine);

    assert(result.hasSpan && result.span.role == SYNTAX_ROLE_KEYWORD);

    SourceRange resultRange = result.span.range;

    assert(resultRange.documentId == 3u);

    assert(result.documentRevision == 17u && result.compilationContextId == 91u);

    TextSnapshot *other = TextSnapshot(4u, 1u, "x", 1u);

    assert(other != nullptr);

    assert(!LanguageEngine_open(engine, "c99", 92u, other));

    assert(!LanguageEngine_open(engine, "c23", 0u, other));

    TextSnapshot_free(other);

    assert(strcmp(LanguageEngine_getLanguageId(engine), "c23") == 0);

    assert(LanguageEngine_getDocumentId(engine) == 3u);

    assert(LanguageEngine_getCompilationContextId(engine) == 91u);

    LanguageEngine_close(engine);

    assert(LanguageEngine_getDocumentId(engine) == 0u);

    assert(!LanguageEngine_next(engine).hasSpan);

    LanguageEngine_free(engine);

    LanguageRegistry_free(registry);

    return 0;
}

/** Suite: language_lex_result (from lang/language_lex_result_test.c). */
static i32 suite_language_lex_result() {
    LanguageLexResult empty = LanguageLexResult_0();

    assert(!empty.hasSpan);

    SourceRange emptyRange = empty.span.range;

    assert(emptyRange.documentId == 0u);

    SyntaxSpan span = SyntaxSpan_3(SourceRange_3(7u, 2u, 5u), SYNTAX_ROLE_KEYWORD, nullptr);

    LanguageLexResult full = LanguageLexResult_2(true, span);

    assert(full.hasSpan);

    SourceRange fullRange = full.span.range;

    assert(fullRange.documentId == 7u);

    assert(LanguageLexResult_2(false, span).span.range.documentId == 0u);

    full = LanguageLexResult_4(true, span, 5u, 12u);

    assert(full.documentRevision == 5u && full.compilationContextId == 12u);

    full = LanguageLexResult_withContext(full, 8u, 14u);

    assert(full.documentRevision == 8u && full.compilationContextId == 14u);

    LanguageLexResult end = LanguageLexResult_4(false, span, 9u, 15u);

    assert(!end.hasSpan);

    SourceRange endRange = end.span.range;

    assert(endRange.documentId == 0u);

    assert(end.documentRevision == 9u && end.compilationContextId == 15u);

    end = LanguageLexResult_withContext(LanguageLexResult_0(), 10u, 16u);

    assert(!end.hasSpan);

    SourceRange emptyEndRange = end.span.range;

    assert(emptyEndRange.documentId == 0u);

    assert(end.documentRevision == 10u && end.compilationContextId == 16u);

    return 0;
}

/** Suite: language_registry (from lang/language_registry_test.c). */
static i32 suite_language_registry() {
    LanguageRegistry *registry = LanguageRegistry_0();
    assert(registry != nullptr && LanguageRegistry_getCount(registry) == 0u);
    const LanguageAdapter *adapter = C23Adapter_adapter();
    assert(LanguageRegistry_register(registry, adapter));
    assert(LanguageRegistry_getCount(registry) == 1u);
    assert(LanguageRegistry_find(registry, "c23") == adapter);
    assert(LanguageRegistry_find(registry, "c99") == nullptr);
    assert(!LanguageRegistry_register(registry, adapter));
    assert(LanguageRegistry_getCount(registry) == 1u);
    LanguageRegistry_free(registry);

    registry = LanguageRegistry_0();
    assert(registry != nullptr);
    LanguageAdapter copies[32];
    char ids[32][8];
    for (bytes index = 0u; index < 32u; ++index) {
        copies[index] = *adapter;
        (discard) snprintf(ids[index], sizeof ids[index], "lang%zu", index);
        copies[index].languageId = ids[index];
        assert(LanguageRegistry_register(registry, &copies[index]));
    }
    assert(LanguageRegistry_getCount(registry) == 32u);
    assert(LanguageRegistry_getExhaustionCount(registry) == 0u);
    assert(LanguageRegistry_find(registry, "lang31") == &copies[31]);
    assert(!LanguageRegistry_register(registry, &copies[0]));
    assert(LanguageRegistry_getCount(registry) == 32u);
    LanguageRegistry_free(registry);
    return 0;
}

/** Suite: c23_adapter (from adapters/c23/c23_adapter_test.c). */
static i32 suite_c23_adapter() {
    const char source[] = "nullptr typeof_unqual int value;";

    TextSnapshot *snapshot = TextSnapshot(42u, 6u, source, sizeof source - 1u);

    assert(snapshot != nullptr);

    LanguageRegistry *registry = LanguageRegistry_0();

    assert(registry != nullptr);

    const LanguageAdapter *adapter = C23Adapter_adapter();

    assert(LanguageAdapter_isValid(adapter));

    assert(strcmp(LanguageAdapter_getLanguageId(adapter), "c23") == 0);

    assert(LanguageRegistry_register(registry, adapter));

    assert(LanguageRegistry_find(registry, "c23") == adapter);

    assert(LanguageRegistry_find(registry, "c99") == nullptr);

    LanguageEngine *engine = LanguageEngine_1(registry);

    assert(engine != nullptr);

    assert(LanguageEngine_open(engine, "c23", 7u, snapshot));

    TextSnapshot_free(snapshot);

    assert(strcmp(LanguageEngine_getLanguageId(engine), "c23") == 0);

    LanguageLexResult token = LanguageEngine_next(engine);

    assert(token.hasSpan && token.span.role == SYNTAX_ROLE_KEYWORD);

    SourceRange tokenRange = token.span.range;

    assert(tokenRange.documentId == 42u);

    assert(token.documentRevision == 6u && token.compilationContextId == 7u);

    assert(tokenRange.startByte == 0u && tokenRange.endByte == 7u);

    token = LanguageEngine_next(engine);

    assert(token.hasSpan && token.span.role == SYNTAX_ROLE_KEYWORD);

    SourceRange secondRange = token.span.range;

    assert(secondRange.startByte == 8u && secondRange.endByte == 21u);

    TextSnapshot *other = TextSnapshot(43u, 7u, source, sizeof source - 1u);

    assert(other != nullptr);

    assert(!LanguageEngine_open(engine, "c99", 8u, other));

    TextSnapshot_free(other);

    assert(strcmp(LanguageEngine_getLanguageId(engine), "c23") == 0);

    token = LanguageEngine_next(engine);

    assert(token.hasSpan && token.span.role == SYNTAX_ROLE_KEYWORD);

    SourceRange thirdRange = token.span.range;

    assert(thirdRange.startByte == 22u && thirdRange.endByte == 25u);

    token = LanguageEngine_next(engine);

    assert(token.hasSpan && token.span.role == SYNTAX_ROLE_IDENTIFIER);

    token = LanguageEngine_next(engine);

    assert(token.hasSpan && token.span.role == SYNTAX_ROLE_PUNCTUATION);

    assert(!LanguageEngine_next(engine).hasSpan);

    LanguageEngine_close(engine);

    LanguageEngine_free(engine);

    LanguageRegistry_free(registry);

    return 0;
}

/** Suite: diff_adapter (from adapters/diff/diff_adapter_test.c). */
static i32 suite_diff_adapter() {
    bool inHunk = false;
    Token token = Token(TOKEN_KIND_COMMENT);
    assert(DiffAdapter_classifyLine(&inHunk, 3, 0, "diff --git a/a.c b.sh/a.c", 22, &token));
    assert(Token_getKind(&token) == TOKEN_KIND_DIFF_FILE);
    assert(!inHunk);
    assert(DiffAdapter_classifyLine(&inHunk, 3, 22, "--- a/a.c", 9, &token));
    assert(Token_getKind(&token) == TOKEN_KIND_DIFF_FILE);
    assert(DiffAdapter_classifyLine(&inHunk, 3, 31, "+++ b.sh/a.c", 9, &token));
    assert(Token_getKind(&token) == TOKEN_KIND_DIFF_FILE);
    assert(DiffAdapter_classifyLine(&inHunk, 3, 40, "@@ -1,2 +1,2 @@", 15, &token));
    assert(Token_getKind(&token) == TOKEN_KIND_DIFF_HUNK);
    assert(inHunk);

    assert(DiffAdapter_classifyLine(&inHunk, 3, 55, "-old", 4, &token));
    assert(Token_getKind(&token) == TOKEN_KIND_DIFF_REMOVAL);
    assert(DiffAdapter_classifyLine(&inHunk, 3, 59, "+new\r", 5, &token));
    assert(Token_getKind(&token) == TOKEN_KIND_DIFF_ADDITION);
    assert(DiffAdapter_classifyLine(&inHunk, 3, 64, " context", 8, &token));
    assert(Token_getKind(&token) == TOKEN_KIND_DIFF_CONTEXT);
    assert(DiffAdapter_classifyLine(&inHunk, 3, 72, "\\ No newline at end of file", 27, &token));
    assert(Token_getKind(&token) == TOKEN_KIND_DIFF_METADATA);
    assert(DiffAdapter_classifyLine(&inHunk, 3, 99, "diff --git a/b.sh.c b.sh/b.sh.c", 22, &token));
    assert(Token_getKind(&token) == TOKEN_KIND_DIFF_FILE);
    assert(!inHunk);

    Token before = token;
    assert(!DiffAdapter_classifyLine(&inHunk, 3, 121, "not a diff line", 15, &token));
    assert(Token_getKind(&token) == Token_getKind(&before));
    assert(!inHunk);
    assert(!DiffAdapter_classifyLine(&inHunk, 3, UINT64_MAX, "+x", 2, &token));
    assert(Token_getKind(&token) == Token_getKind(&before));
    assert(!inHunk);
    assert(!DiffAdapter_classifyLine(nullptr, 3, 0, "+x", 2, &token));
    assert(!DiffAdapter_classifyLine(&inHunk, 3, 0, nullptr, 2, &token));
    assert(!DiffAdapter_classifyLine(&inHunk, 3, 0, "+x", 2, nullptr));
    assert(!DiffAdapter_classifyLine(&inHunk, 0, 0, "+x", 2, &token));
    assert(!DiffAdapter_classifyLine(&inHunk, 3, 0, "+x", 0, &token));
    assert(!DiffAdapter_classifyLine(&inHunk, 3, 0, "\r", 1, &token));
    const char embeddedNul[] = {'+', '\0', 'x'};
    assert(!DiffAdapter_classifyLine(&inHunk, 3, 0, embeddedNul, sizeof(embeddedNul), &token));
    assert(Token_getKind(&token) == Token_getKind(&before));
    assert(!inHunk);

    assert(DiffAdapter_classifyLine(&inHunk, 3, UINT64_MAX - 2, "@@", 2, &token));
    assert(Token_getKind(&token) == TOKEN_KIND_DIFF_HUNK);
    SourceRange edgeRange = Token_getRange(&token);
    assert(SourceRange_getEndByte(&edgeRange) == UINT64_MAX);
    assert(DiffAdapter_classifyLine(&inHunk, 3, 0, "diff --git a/c b.sh/c", 18, &token));
    assert(!inHunk);
    return 0;
}

/** Suite: c23_highlights (from adapters/c/c23_highlights_test.c). */


static SyntaxRole roleOf(C23Highlights *highlights, const char *source, const char *needle) {
    const char *found = strstr(source, needle);
    assert(found != nullptr);
    return C23Highlights_roleAt(highlights, (bytes) (found - source));
}

static fn testClassification() {
    const char source[] =
        "#include <stdio.h>\n"
        "#include \"annotation/debug.h\"\n"
        "#define STR(x) #x\n"
        "/** doc */\n"
        "int add(int left, int right); // regular\n"
        "typedef u8 Byte;\n"
        "THROW(\"boom\");\n"
        "Console_log(message);\n"
        "value.field = 1;\n"
        "int lower = left < right;\n";
    char original[sizeof source];
    memcpy(original, source, sizeof source);
    bytes length = sizeof source - 1u;
    C23Highlights *highlights = C23Highlights(1u, source, length);
    assert(highlights != nullptr);
    assert(C23Highlights_getDocumentId(highlights) == 1u);
    assert(C23Highlights_getCount(highlights) > 20u);
    assert(roleOf(highlights, source, "#include") == SYNTAX_ROLE_MACRO);
    assert(roleOf(highlights, source, "include") == SYNTAX_ROLE_MACRO);
    assert(roleOf(highlights, source, "#define") == SYNTAX_ROLE_MACRO);
    assert(roleOf(highlights, source, "define") == SYNTAX_ROLE_MACRO);
    assert(roleOf(highlights, source, "<stdio.h>") == SYNTAX_ROLE_STRING);
    assert(roleOf(highlights, source, "stdio") == SYNTAX_ROLE_STRING);
    assert(roleOf(highlights, source, "annotation/debug.h") == SYNTAX_ROLE_STRING);
    const char *headerClose = strstr(source, "h>");
    assert(headerClose != nullptr);
    assert(C23Highlights_roleAt(highlights, (bytes) (headerClose - source))
           == SYNTAX_ROLE_STRING);
    assert(roleOf(highlights, source, "< right") == SYNTAX_ROLE_OPERATOR);
    const char *stringize = strstr(source, "#x");
    assert(stringize != nullptr);
    assert(C23Highlights_roleAt(highlights, (bytes) (stringize - source))
           == SYNTAX_ROLE_PUNCTUATION);
    assert(roleOf(highlights, source, "/** doc */") == SYNTAX_ROLE_DOC_COMMENT);
    assert(roleOf(highlights, source, "// regular") == SYNTAX_ROLE_COMMENT);
    assert(roleOf(highlights, source, "int add") == SYNTAX_ROLE_KEYWORD);
    assert(roleOf(highlights, source, "add(") == SYNTAX_ROLE_FUNCTION);
    assert(roleOf(highlights, source, "left") == SYNTAX_ROLE_VARIABLE);
    assert(roleOf(highlights, source, "u8") == SYNTAX_ROLE_TYPE);
    assert(roleOf(highlights, source, "Byte") == SYNTAX_ROLE_TYPE);
    assert(roleOf(highlights, source, "THROW") == SYNTAX_ROLE_MACRO);
    assert(roleOf(highlights, source, "Console_log") == SYNTAX_ROLE_FUNCTION);
    assert(roleOf(highlights, source, "message") == SYNTAX_ROLE_VARIABLE);
    assert(roleOf(highlights, source, "value") == SYNTAX_ROLE_VARIABLE);
    assert(roleOf(highlights, source, "field") == SYNTAX_ROLE_MEMBER);
    bytes previousEnd = 0u;
    for (bytes index = 0u; index < C23Highlights_getCount(highlights); ++index) {
        bytes start = C23Highlights_getStart(highlights, index);
        bytes end = C23Highlights_getEnd(highlights, index);
        assert(start >= previousEnd);
        assert(end > start);
        assert(end <= length);
        assert(C23Highlights_getRole(highlights, index) != SYNTAX_ROLE_NONE);
        previousEnd = end;
    }
    for (bytes at = 0u; at < length; ++at) {
        u8 byte = (u8) source[at];
        bool whitespace = byte == ' ' || byte == '\t' || byte == '\r' || byte == '\n';
        assert(whitespace || C23Highlights_roleAt(highlights, at) != SYNTAX_ROLE_NONE);
    }
    assert(roleOf(highlights, source, "typedef") == SYNTAX_ROLE_KEYWORD);
    assert(memcmp(original, source, sizeof source) == 0);
    assert(C23Highlights_getStart(highlights, SIZE_MAX) == 0u);
    assert(C23Highlights_getEnd(highlights, SIZE_MAX) == 0u);
    assert(C23Highlights_getRole(highlights, SIZE_MAX) == SYNTAX_ROLE_NONE);
    assert(C23Highlights_roleAt(highlights, SIZE_MAX) == SYNTAX_ROLE_NONE);
    BoundedText projection = C23Highlights_toString(highlights);
    assert(strstr(projection.text, "document=1") != nullptr);
    projection = C23Highlights_toStringStruct(highlights);
    assert(strstr(projection.text, "capacity=") != nullptr);
    C23Highlights_free(highlights);
}

static fn testAdmission() {
    assert(C23Highlights_zero() != nullptr);
    C23Highlights *empty = C23Highlights(1u, nullptr, 0u);
    assert(empty != nullptr);
    assert(C23Highlights_getCount(empty) == 0u);
    assert(C23Highlights_roleAt(empty, 0u) == SYNTAX_ROLE_NONE);
    C23Highlights_free(empty);
    assert(C23Highlights(0u, "int x;", 6u) == nullptr);
    assert(C23Highlights(1u, nullptr, 1u) == nullptr);
    C23Highlights_free(nullptr);
    BoundedText projection = C23Highlights_toString(nullptr);
    assert(strcmp(projection.text, "nullptr") == 0);
    projection = C23Highlights_toStringStruct(nullptr);
    assert(strcmp(projection.text, "nullptr") == 0);
    assert(C23Highlights_getCount(nullptr) == 0u);
    assert(C23Highlights_getDocumentId(nullptr) == 0u);
    assert(C23Highlights_roleAt(nullptr, 0u) == SYNTAX_ROLE_NONE);
}

static i32 suite_c23_highlights() {
    testClassification();
    testAdmission();
    return 0;
}

/** Suite: c23_inlay_hints (from adapters/c/c23_inlay_hints_test.c). */
static i32 suite_c23_inlay_hints() {
    const char source[] =
        "int add(int left, int right);\n"
        "int main(void) { return add(1, add(2, 3)); }\n";
    char original[sizeof source];
    memcpy(original, source, sizeof source);

    C23InlayHints *hints = C23InlayHints(77u, source, sizeof source - 1u);
    assert(hints != nullptr);
    assert(C23InlayHints_getDocumentId(hints) == 77u);
    assert(C23InlayHints_getCount(hints) == 4u);
    BoundedText valueProjection = C23InlayHints_toString(hints);
    assert(strstr(valueProjection.text, "document=77") != nullptr);
    BoundedText structProjection = C23InlayHints_toStringStruct(hints);
    assert(strstr(structProjection.text, "labelByteCount=") != nullptr);
    assert(structProjection.truncated);
    const char *first = strstr(source, "add(1") + strlen("add(");
    const char *outerSecond = strstr(source, "add(2");
    const char *nestedFirst = outerSecond + strlen("add(");
    const char *nestedSecond = strstr(source, "2, 3") + strlen("2, ");
    assert(C23InlayHints_getOffset(hints, 0u) == (bytes) (first - source));
    assert(C23InlayHints_getOffset(hints, 1u) == (bytes) (outerSecond - source));
    assert(C23InlayHints_getOffset(hints, 2u) == (bytes) (nestedFirst - source));
    assert(C23InlayHints_getOffset(hints, 3u) == (bytes) (nestedSecond - source));
    assert(strcmp(C23InlayHints_getLabel(hints, 0u), "left:") == 0);
    assert(strcmp(C23InlayHints_getLabel(hints, 1u), "right:") == 0);
    assert(strcmp(C23InlayHints_getLabel(hints, 2u), "left:") == 0);
    assert(C23InlayHints_getLabelLength(hints, 3u) == 6u);
    assert(strcmp(C23InlayHints_getLabel(hints, 3u), "right:") == 0);
    assert(C23InlayHints_getOffset(hints, 4u) == 0u);
    assert(C23InlayHints_getLabel(hints, 4u) == nullptr);
    assert(C23InlayHints_getLabelLength(hints, 4u) == 0u);
    assert(memcmp(source, original, sizeof source) == 0);
    C23InlayHints_free(hints);

    const char duplicateDeclaration[] =
        "int f(int a);\nint f(int a) { return a; }\nint g(void) { return f(1); }";
    hints = C23InlayHints(81u, duplicateDeclaration, strlen(duplicateDeclaration));
    assert(hints != nullptr);
    assert(C23InlayHints_getCount(hints) == 1u);
    const char *definitionParameter = strstr(duplicateDeclaration, "int f(int a) {")
        + strlen("int f(int ");
    const char *callArgument = strstr(duplicateDeclaration, "f(1)") + strlen("f(");
    assert(C23InlayHints_getOffset(hints, 0u) == (bytes) (callArgument - duplicateDeclaration));
    assert(C23InlayHints_getOffset(hints, 0u) != (bytes) (definitionParameter - duplicateDeclaration));
    assert(strcmp(C23InlayHints_getLabel(hints, 0u), "a:") == 0);
    C23InlayHints_free(hints);

    const char unsupportedDeclarators[][96] = {
        "int f(int a[N]); int g(void) { return f(1); }",
        "int f(void (*cb)(bytes)); int g(void) { return f(0); }",
        "int f(struct Foo); int g(void) { return f(0); }",
        "int f(int a[3]); int g(void) { return f(1); }"
    };
    for (bytes index = 0u; index < sizeof unsupportedDeclarators / sizeof unsupportedDeclarators[0]; ++index) {
        hints = C23InlayHints((u32) (82u + index), unsupportedDeclarators[index],
                              strlen(unsupportedDeclarators[index]));
        assert(hints != nullptr);
        assert(C23InlayHints_getCount(hints) == 0u);
        C23InlayHints_free(hints);
    }

    const char memberCall[] = "int f(int a); int g(struct S *s) { return s->f(1); }";
    hints = C23InlayHints(86u, memberCall, strlen(memberCall));
    assert(hints != nullptr);
    assert(C23InlayHints_getCount(hints) == 0u);
    C23InlayHints_free(hints);

    const char expressionCall[] = "int g(void) { f(a + b.sh); f(1); return 0; }";
    hints = C23InlayHints(90u, expressionCall, strlen(expressionCall));
    assert(hints != nullptr);
    assert(C23InlayHints_getCount(hints) == 0u);
    C23InlayHints_free(hints);

    const char unsupportedDefinition[] =
        "int f(int a); int f(int a[3]) { return a[0]; } int g(void) { return f(1); }";
    hints = C23InlayHints(91u, unsupportedDefinition, strlen(unsupportedDefinition));
    assert(hints != nullptr);
    assert(C23InlayHints_getCount(hints) == 1u);
    const char *validCall = strstr(unsupportedDefinition, "f(1)") + strlen("f(");
    assert(C23InlayHints_getOffset(hints, 0u) == (bytes) (validCall - unsupportedDefinition));
    C23InlayHints_free(hints);

    const char emptySource[] = "";
    hints = C23InlayHints(87u, emptySource, 0u);
    assert(hints != nullptr);
    assert(C23InlayHints_getCount(hints) == 0u);
    C23InlayHints_free(hints);
    hints = C23InlayHints(88u, nullptr, 0u);
    assert(hints != nullptr);
    assert(C23InlayHints_getCount(hints) == 0u);
    C23InlayHints_free(hints);

    const char zeroParameterCall[] = "int done(void); int run(void) { return done(); }";
    hints = C23InlayHints(89u, zeroParameterCall, strlen(zeroParameterCall));
    assert(hints != nullptr);
    assert(C23InlayHints_getCount(hints) == 0u);
    C23InlayHints_free(hints);

    hints = C23InlayHints_0();
    assert(hints != nullptr);
    assert(C23InlayHints_getDocumentId(hints) == 0u);
    assert(C23InlayHints_getCount(hints) == 0u);
    C23InlayHints_free(hints);
    hints = C23InlayHints_zero();
    assert(hints != nullptr);
    assert(C23InlayHints_getDocumentId(hints) == 0u);
    assert(C23InlayHints_getCount(hints) == 0u);
    C23InlayHints_free(hints);

    const char noSignature[] = "int call(void) { return unknown(1); }";
    hints = C23InlayHints(78u, noSignature, strlen(noSignature));
    assert(hints != nullptr);
    assert(C23InlayHints_getCount(hints) == 0u);
    C23InlayHints_free(hints);

    const char tooManyArguments[] = "int f(int value); int g(void) { return f(1, 2); }";
    hints = C23InlayHints(80u, tooManyArguments, strlen(tooManyArguments));
    assert(hints != nullptr);
    assert(C23InlayHints_getCount(hints) == 0u);
    C23InlayHints_free(hints);

    const char wrongCount[] = "int f(int value); int g(void) { return f(); }";
    hints = C23InlayHints(79u, wrongCount, strlen(wrongCount));
    assert(hints != nullptr);
    assert(C23InlayHints_getCount(hints) == 0u);
    C23InlayHints_free(hints);

    hints = C23InlayHints(0u, source, sizeof source - 1u);
    assert(hints == nullptr);
    assert(C23InlayHints_getCount(nullptr) == 0u);
    assert(C23InlayHints_getDocumentId(nullptr) == 0u);
    assert(C23InlayHints_getOffset(nullptr, 0u) == 0u);
    assert(C23InlayHints_getLabel(nullptr, 0u) == nullptr);
    assert(C23InlayHints_getLabelLength(nullptr, 0u) == 0u);
    valueProjection = C23InlayHints_toString(nullptr);
    assert(strcmp(valueProjection.text, "nullptr") == 0);
    structProjection = C23InlayHints_toStringStruct(nullptr);
    assert(strcmp(structProjection.text, "nullptr") == 0);
    C23InlayHints_free(nullptr);
    return 0;
}

/** Suite: c23_lex_step (from adapters/c/c23_lex_step_test.c). */
static i32 suite_c23_lex_step() {
    C23LexStep empty = C23LexStep();
    assert(!empty.hasSpan);
    SyntaxSpan emptySpan = empty.span;
    SourceRange emptyRange = emptySpan.range;
    assert(emptyRange.documentId == 0u);
    assert(emptyRange.startByte == 0u);
    assert(emptyRange.endByte == 0u);
    C23LexStep zero = C23LexStep_zero();
    assert(!zero.hasSpan);
    C23LexStep directEmpty = C23LexStep_0();
    assert(!directEmpty.hasSpan);
    C23LexStep present = C23LexStep(true,
        SyntaxSpan_3(SourceRange_3(7u, 2u, 5u), SYNTAX_ROLE_IDENTIFIER, nullptr));
    C23LexStep directPresent = C23LexStep_2(true,
        SyntaxSpan_3(SourceRange_3(8u, 1u, 2u), SYNTAX_ROLE_KEYWORD, nullptr));
    assert(directPresent.hasSpan);
    assert(C23LexStep_hasSpan(&present));
    SyntaxSpan presentSpan = C23LexStep_getSpan(&present);
    assert(presentSpan.range.documentId == 7u);
    assert(!C23LexStep_hasSpan(nullptr));
    SyntaxSpan nullSpan = C23LexStep_getSpan(nullptr);
    assert(nullSpan.range.documentId == 0u);
    C23LexStep suppressed = C23LexStep(false,
        SyntaxSpan_3(SourceRange_3(9u, 3u, 6u), SYNTAX_ROLE_KEYWORD, nullptr));
    assert(!suppressed.hasSpan);
    SyntaxSpan suppressedSpan = suppressed.span;
    assert(suppressedSpan.range.documentId == 0u);
    assert(!C23LexStep_toString(&present).truncated);
    BoundedText nullProjection = C23LexStep_toString(nullptr);
    assert(BoundedText_equals(&nullProjection, "nullptr"));
    assert(!C23LexStep_toStringStruct(&present).truncated);
    return 0;
}

/** Suite: c23_lexer (from adapters/c/c23_lexer_test.c). */
static C23LexStep take(C23Lexer *lexer, SyntaxRole role, bytes start, bytes end) {
    C23LexStep step = C23Lexer_next(lexer);
    SyntaxSpan span = step.span;
    SourceRange range = span.range;
    if (step.hasSpan && (span.role != role || range.startByte != start
                         || range.endByte != end))
        fprintf(stderr, "expected role %s [%zu,%zu), got %s [%llu,%llu)\n",
                SyntaxRole_name(role), start, end, SyntaxRole_name(span.role),
                (u64) range.startByte,
                (u64) range.endByte);
    assert(step.hasSpan);
    assert(span.role == role);
    assert(range.documentId == C23Lexer_getDocumentId(lexer));
    assert(range.startByte == start);
    assert(range.endByte == end);
    assert(end <= C23Lexer_getLength(lexer));
    return step;
}

static bool sourceWhitespace(u8 byte) {
    return byte == ' ' || byte == '\t' || byte == '\r' || byte == '\n'
        || byte == '\f' || byte == '\v';
}

static fn assertCoverage(u32 documentId, const char *source, bytes length) {
    C23Lexer *lexer = C23Lexer(documentId, source, length);
    assert(lexer != nullptr);
    bytes coveredThrough = 0u;
    C23LexStep step = C23Lexer_next(lexer);
    while (step.hasSpan) {
        SyntaxSpan span = step.span;
        SourceRange range = span.range;
        assert(range.documentId == documentId);
        assert(range.startByte >= coveredThrough);
        for (bytes byte = coveredThrough; byte < range.startByte; ++byte)
            assert(sourceWhitespace((u8) source[byte]));
        assert(range.startByte < range.endByte);
        assert(range.endByte <= length);
        coveredThrough = range.endByte;
        step = C23Lexer_next(lexer);
    }
    for (bytes byte = coveredThrough; byte < length; ++byte)
        assert(sourceWhitespace((u8) source[byte]));
    C23Lexer_free(lexer);
}

static i32 suite_c23_lexer() {
    _Static_assert(SYNTAX_ROLE_INVALID == 41, "existing syntax role ordinals stay stable");
    _Static_assert(SYNTAX_ROLE_IDENTIFIER == 42, "identifier is appended after existing roles");
    assert(strcmp(SyntaxRole_name(SYNTAX_ROLE_IDENTIFIER), "identifier") == 0);
    assert(strcmp(SyntaxRole_styleKey(SYNTAX_ROLE_IDENTIFIER), "text") == 0);
    assert(C23Lexer_getDocumentId(nullptr) == 0u);
    assert(C23Lexer_getSource(nullptr) == nullptr);
    assert(C23Lexer_getLength(nullptr) == 0u);
    assert(C23Lexer_getOffset(nullptr) == 0u);
    assert(C23Lexer_getProfile(nullptr) == C23_LEXER_PROFILE_STRICT_C23);
    assert(C23Lexer_isDone(nullptr));
    const char *keywords[] = {
        "alignas", "alignof", "auto", "bool", "break", "case", "char", "char8_t",
        "const", "constexpr", "continue", "default", "do", "d64", "else", "enum",
        "extern", "false", "f32", "for", "goto", "if", "inline", "int", "long",
        "nullptr", "register", "restrict", "return", "short", "signed", "sizeof", "static",
        "static_assert", "struct", "switch", "thread_local", "true", "typedef", "typeof",
        "typeof_unqual", "union", "unsigned", "void", "volatile", "while", "_Alignas",
        "_Alignof", "_Atomic", "_BitInt", "_Bool", "_Complex", "_Decimal32", "_Decimal64",
        "_Decimal128", "_Generic", "_Imaginary", "_Noreturn", "_Static_assert", "_Thread_local"
    };
    char keywordSource[1024] = {0};
    bytes keywordLength = 0u;
    for (bytes index = 0u; index < sizeof keywords / sizeof keywords[0]; ++index) {
        if (index != 0u)
            keywordSource[keywordLength++] = ' ';
        bytes wordLength = strlen(keywords[index]);
        memcpy(keywordSource + keywordLength, keywords[index], wordLength);
        keywordLength += wordLength;
    }
    C23Lexer *lexer = C23Lexer(16u, keywordSource, keywordLength);
    bytes keywordOffset = 0u;
    for (bytes index = 0u; index < sizeof keywords / sizeof keywords[0]; ++index) {
        bytes wordLength = strlen(keywords[index]);
        take(lexer, SYNTAX_ROLE_KEYWORD, keywordOffset, keywordOffset + wordLength);
        keywordOffset += wordLength + 1u;
    }
    assert(!C23Lexer_next(lexer).hasSpan);
    C23Lexer_free(lexer);
    lexer = C23Lexer();
    assert(lexer != nullptr);
    assert(C23Lexer_isDone(lexer));
    C23Lexer_free(lexer);
    C23Lexer_free(nullptr);
    lexer = C23Lexer_zero();
    assert(lexer != nullptr && C23Lexer_isDone(lexer));
    C23Lexer_free(lexer);
    lexer = C23Lexer_0();
    assert(lexer != nullptr && C23Lexer_isDone(lexer));
    C23Lexer_free(lexer);
    lexer = C23Lexer_3(32u, nullptr, 0u);
    assert(lexer != nullptr && C23Lexer_getLength(lexer) == 0u);
    C23Lexer_free(lexer);
    assert(C23Lexer_3(0u, "x", 1u) == nullptr);

    const char *source = "alignas bool true false nullptr char8_t ordinary TYPE call() [[ ]] 1e+2\n";
    lexer = C23Lexer(17u, source, strlen(source));
    assert(lexer != nullptr);
    take(lexer, SYNTAX_ROLE_KEYWORD, 0u, 7u);
    take(lexer, SYNTAX_ROLE_KEYWORD, 8u, 12u);
    take(lexer, SYNTAX_ROLE_KEYWORD, 13u, 17u);
    take(lexer, SYNTAX_ROLE_KEYWORD, 18u, 23u);
    take(lexer, SYNTAX_ROLE_KEYWORD, 24u, 31u);
    take(lexer, SYNTAX_ROLE_KEYWORD, 32u, 39u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 40u, 48u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 49u, 53u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 54u, 58u);
    take(lexer, SYNTAX_ROLE_BRACKET, 58u, 59u);
    take(lexer, SYNTAX_ROLE_BRACKET, 59u, 60u);
    take(lexer, SYNTAX_ROLE_BRACKET, 61u, 62u);
    take(lexer, SYNTAX_ROLE_BRACKET, 62u, 63u);
    take(lexer, SYNTAX_ROLE_BRACKET, 64u, 65u);
    take(lexer, SYNTAX_ROLE_BRACKET, 65u, 66u);
    take(lexer, SYNTAX_ROLE_NUMBER, 67u, 71u);
    assert(!C23Lexer_next(lexer).hasSpan);
    assert(C23Lexer_isDone(lexer));
    C23Lexer_free(lexer);

    source = "u8\"hi\" 0x1.fp+2 1'000 %:%: [[ ]]";
    lexer = C23Lexer(23u, source, strlen(source));
    take(lexer, SYNTAX_ROLE_STRING, 0u, 6u);
    take(lexer, SYNTAX_ROLE_NUMBER, 7u, 15u);
    take(lexer, SYNTAX_ROLE_NUMBER, 16u, 21u);
    take(lexer, SYNTAX_ROLE_PUNCTUATION, 22u, 26u);
    take(lexer, SYNTAX_ROLE_BRACKET, 27u, 28u);
    take(lexer, SYNTAX_ROLE_BRACKET, 28u, 29u);
    take(lexer, SYNTAX_ROLE_BRACKET, 30u, 31u);
    take(lexer, SYNTAX_ROLE_BRACKET, 31u, 32u);
    C23Lexer_free(lexer);

    source = "u\"s\" U\"s\" L\"s\" u8'c' L'c'";
    lexer = C23Lexer(28u, source, strlen(source));
    take(lexer, SYNTAX_ROLE_STRING, 0u, 4u);
    take(lexer, SYNTAX_ROLE_STRING, 5u, 9u);
    take(lexer, SYNTAX_ROLE_STRING, 10u, 14u);
    take(lexer, SYNTAX_ROLE_CHARACTER, 15u, 20u);
    take(lexer, SYNTAX_ROLE_CHARACTER, 21u, 25u);
    C23Lexer_free(lexer);

    static const char *const punctuators[] = {
        "%:%:", "<<=", ">>=", "...", "->", "++", "--", "&&", "||",
        "<=", ">=", "==", "!=", "*=", "/=", "%=", "+=", "-=", "<<", ">>",
        "&=", "^=", "|=", "##", "<:", ":>", "<%", "%>", "%:",
        "[", "]", "(", ")", "{", "}", ".", "&", "*", "+", "-", "~", "!", "/",
        "%", "<", ">", "^", "|", "?", ":", ";", "=", ",", "#"
    };
    char punctuatorSource[512] = {0};
    bytes punctuatorLength = 0u;
    bytes punctuatorOffsets[sizeof punctuators / sizeof punctuators[0]] = {0};
    for (bytes index = 0u; index < sizeof punctuators / sizeof punctuators[0]; ++index) {
        if (index != 0u)
            punctuatorSource[punctuatorLength++] = ' ';
        punctuatorOffsets[index] = punctuatorLength;
        bytes tokenLength = strlen(punctuators[index]);
        memcpy(punctuatorSource + punctuatorLength, punctuators[index], tokenLength);
        punctuatorLength += tokenLength;
    }
    lexer = C23Lexer(27u, punctuatorSource, punctuatorLength);
    for (bytes index = 0u; index < sizeof punctuators / sizeof punctuators[0]; ++index) {
        bytes tokenLength = strlen(punctuators[index]);
        C23LexStep step = C23Lexer_next(lexer);
        SyntaxSpan span = step.span;
        SourceRange range = span.range;
        assert(step.hasSpan);
        assert(range.startByte == punctuatorOffsets[index]);
        assert(range.endByte == punctuatorOffsets[index] + tokenLength);
        assert(memcmp(punctuatorSource + range.startByte, punctuators[index], tokenLength) == 0);
        if (strcmp(punctuators[index], "<:") == 0 || strcmp(punctuators[index], ":>") == 0
            || strcmp(punctuators[index], "<%") == 0 || strcmp(punctuators[index], "%>") == 0
            || (tokenLength == 1u && strchr("()[]{}", punctuators[index][0]) != nullptr))
            assert(span.role == SYNTAX_ROLE_BRACKET);
        else if ((tokenLength == 1u && strchr(".,:;#", punctuators[index][0]) != nullptr)
                 || strcmp(punctuators[index], "...") == 0
                 || strcmp(punctuators[index], "##") == 0
                 || strcmp(punctuators[index], "%:") == 0
                 || strcmp(punctuators[index], "%:%:") == 0)
            assert(span.role == SYNTAX_ROLE_PUNCTUATION);
        else
            assert(span.role == SYNTAX_ROLE_OPERATOR);
    }
    assert(!C23Lexer_next(lexer).hasSpan);
    C23Lexer_free(lexer);

    const u8 malformed[] = {0xE1u, 0x80u, 'x', 0u, 'y'};
    lexer = C23Lexer(18u, (const char*) malformed, sizeof malformed);
    take(lexer, SYNTAX_ROLE_INVALID, 0u, 2u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 2u, 3u);
    take(lexer, SYNTAX_ROLE_INVALID, 3u, 4u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 4u, 5u);
    assert(!C23Lexer_next(lexer).hasSpan);

    assert(!C23Lexer_setSource(lexer, 0u, "bad", 3u));
    assert(C23Lexer_getDocumentId(lexer) == 18u);
    assert(C23Lexer_getOffset(lexer) == 5u);
    assert(!C23Lexer_setSource(lexer, 19u, nullptr, 1u));
    assert(C23Lexer_getDocumentId(lexer) == 18u);
    assert(!C23Lexer_setProfile(lexer, (C23LexerProfile) 99));
    assert(C23Lexer_getProfile(lexer) == C23_LEXER_PROFILE_STRICT_C23);
    assert(C23Lexer_setProfile(lexer, C23_LEXER_PROFILE_VEX_ANNOTATION));
    const char *replacement = "name";
    assert(C23Lexer_setSource(lexer, 26u, replacement, 4u));
    assert(C23Lexer_getProfile(lexer) == C23_LEXER_PROFILE_VEX_ANNOTATION);
    assert(C23Lexer_getSource(lexer) == replacement);
    assert(C23Lexer_getLength(lexer) == 4u);
    assert(C23Lexer_getOffset(lexer) == 0u);
    assert(!C23Lexer_isDone(lexer));
    BoundedText structProjection = C23Lexer_toStringStruct(lexer);
    assert(strstr(structProjection.text, "documentId=26") != nullptr);
    BoundedText valueProjection = C23Lexer_toString(lexer);
    assert(strstr(valueProjection.text, "document=26") != nullptr);
    C23Lexer_free(lexer);

    const u8 nulInString[] = {'"', 'a', 0u, 'b', '"'};
    lexer = C23Lexer(35u, (const char*) nulInString, sizeof nulInString);
    take(lexer, SYNTAX_ROLE_INVALID, 0u, 3u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 3u, 4u);
    take(lexer, SYNTAX_ROLE_INVALID, 4u, 5u);
    C23Lexer_free(lexer);

    const u8 nulEscapedInString[] = {'"', 'a', '\\', 0u, 'b', '"'};
    lexer = C23Lexer(36u, (const char*) nulEscapedInString, sizeof nulEscapedInString);
    take(lexer, SYNTAX_ROLE_INVALID, 0u, 4u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 4u, 5u);
    take(lexer, SYNTAX_ROLE_INVALID, 5u, 6u);
    C23Lexer_free(lexer);

    const u8 nulInCharacter[] = {'\'', 'a', 0u, '\''};
    lexer = C23Lexer(37u, (const char*) nulInCharacter, sizeof nulInCharacter);
    take(lexer, SYNTAX_ROLE_INVALID, 0u, 3u);
    take(lexer, SYNTAX_ROLE_INVALID, 3u, 4u);
    C23Lexer_free(lexer);

    const u8 maximalSubparts[] = {
        0xE0u, 0x80u, 0x80u, 0xF1u, 0x80u, 'x'
    };
    lexer = C23Lexer(29u, (const char*) maximalSubparts, sizeof maximalSubparts);
    take(lexer, SYNTAX_ROLE_INVALID, 0u, 1u);
    take(lexer, SYNTAX_ROLE_INVALID, 1u, 2u);
    take(lexer, SYNTAX_ROLE_INVALID, 2u, 3u);
    take(lexer, SYNTAX_ROLE_INVALID, 3u, 5u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 5u, 6u);
    C23Lexer_free(lexer);

    const u8 commentBytes[] = {'/', '*', 'a', 0xE1u, 0x80u, 'x', '*', '/', 'z'};
    lexer = C23Lexer(24u, (const char*) commentBytes, sizeof commentBytes);
    take(lexer, SYNTAX_ROLE_COMMENT, 0u, 3u);
    take(lexer, SYNTAX_ROLE_INVALID, 3u, 5u);
    take(lexer, SYNTAX_ROLE_COMMENT, 5u, 8u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 8u, 9u);
    C23Lexer_free(lexer);

    const u8 stringBytes[] = {'"', 'a', 0xE1u, 0x80u, 'b', '"'};
    lexer = C23Lexer(25u, (const char*) stringBytes, sizeof stringBytes);
    take(lexer, SYNTAX_ROLE_STRING, 0u, 2u);
    take(lexer, SYNTAX_ROLE_INVALID, 2u, 4u);
    take(lexer, SYNTAX_ROLE_STRING, 4u, 6u);
    C23Lexer_free(lexer);

    const char validUtf8String[] = {'"', (char) 0xC3u, (char) 0xA9u, '"'};
    lexer = C23Lexer(33u, validUtf8String, sizeof validUtf8String);
    take(lexer, SYNTAX_ROLE_STRING, 0u, sizeof validUtf8String);
    C23Lexer_free(lexer);

    source = ";;INTENTION(\"x\")\n";
    lexer = C23Lexer(20u, source, strlen(source));
    take(lexer, SYNTAX_ROLE_PUNCTUATION, 0u, 1u);
    take(lexer, SYNTAX_ROLE_PUNCTUATION, 1u, 2u);
    C23Lexer_free(lexer);

    lexer = C23Lexer(20u, source, strlen(source));
    assert(C23Lexer_setProfile(lexer, C23_LEXER_PROFILE_VEX_ANNOTATION));
    C23LexStep sigil = take(lexer, SYNTAX_ROLE_ANNOTATION_SIGIL, 0u, 2u);
    assert(strcmp(sigil.span.styleKey, "annotation.sigil") == 0);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 2u, 11u);
    take(lexer, SYNTAX_ROLE_BRACKET, 11u, 12u);
    take(lexer, SYNTAX_ROLE_STRING, 12u, 15u);
    take(lexer, SYNTAX_ROLE_BRACKET, 15u, 16u);
    C23Lexer_free(lexer);

    source = "int value; ;;INTENTION(\"x\")";
    lexer = C23Lexer(39u, source, strlen(source));
    assert(C23Lexer_setProfile(lexer, C23_LEXER_PROFILE_VEX_ANNOTATION));
    take(lexer, SYNTAX_ROLE_KEYWORD, 0u, 3u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 4u, 9u);
    take(lexer, SYNTAX_ROLE_PUNCTUATION, 9u, 10u);
    take(lexer, SYNTAX_ROLE_PUNCTUATION, 11u, 12u);
    take(lexer, SYNTAX_ROLE_PUNCTUATION, 12u, 13u);
    C23Lexer_free(lexer);

    source = "/* open";
    lexer = C23Lexer(21u, source, strlen(source));
    take(lexer, SYNTAX_ROLE_INVALID, 0u, strlen(source));
    C23Lexer_free(lexer);

    source = "\"bad\nnext";
    lexer = C23Lexer(22u, source, strlen(source));
    take(lexer, SYNTAX_ROLE_INVALID, 0u, 4u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 5u, 9u);
    C23Lexer_free(lexer);

    source = "// doc\nname /* done */";
    lexer = C23Lexer(30u, source, strlen(source));
    take(lexer, SYNTAX_ROLE_COMMENT, 0u, 6u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 7u, 11u);
    take(lexer, SYNTAX_ROLE_COMMENT, 12u, 22u);
    C23Lexer_free(lexer);

    source = "/** doc */ /*! doc */ /// doc\n//! doc";
    lexer = C23Lexer(34u, source, strlen(source));
    take(lexer, SYNTAX_ROLE_DOC_COMMENT, 0u, 10u);
    take(lexer, SYNTAX_ROLE_DOC_COMMENT, 11u, 21u);
    take(lexer, SYNTAX_ROLE_DOC_COMMENT, 22u, 29u);
    take(lexer, SYNTAX_ROLE_DOC_COMMENT, 30u, 37u);
    C23Lexer_free(lexer);

    source = "a\\\nb.sh";
    lexer = C23Lexer(31u, source, strlen(source));
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 0u, 1u);
    take(lexer, SYNTAX_ROLE_INVALID, 1u, 2u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 3u, 4u);
    C23Lexer_free(lexer);

    source = "\"a\\\nb.sh";
    lexer = C23Lexer(38u, source, strlen(source));
    take(lexer, SYNTAX_ROLE_INVALID, 0u, 3u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 4u, 5u);
    C23Lexer_free(lexer);

    source = "'c\\\nd";
    lexer = C23Lexer(39u, source, strlen(source));
    take(lexer, SYNTAX_ROLE_INVALID, 0u, 3u);
    take(lexer, SYNTAX_ROLE_IDENTIFIER, 4u, 5u);
    C23Lexer_free(lexer);

    const char *coverageSamples[] = {
        "int a; // comment\nchar *b.sh = \"text\";",
        "a\\\nb.sh",
        "\"a\\\nb.sh\"",
        "'a\\\nb.sh'",
        (const char*) nulInString,
        (const char*) nulEscapedInString,
        (const char*) nulInCharacter
    };
    const bytes coverageLengths[] = {
        strlen(coverageSamples[0]), strlen(coverageSamples[1]), strlen(coverageSamples[2]),
        strlen(coverageSamples[3]), sizeof nulInString, sizeof nulEscapedInString,
        sizeof nulInCharacter
    };
    for (bytes index = 0u; index < sizeof coverageSamples / sizeof coverageSamples[0]; ++index)
        assertCoverage((u32) (40u + index), coverageSamples[index], coverageLengths[index]);

    assert(!C23Lexer_setSource(nullptr, 1u, "x", 1u));
    assert(!C23Lexer_setProfile(nullptr, C23_LEXER_PROFILE_STRICT_C23));
    assert(C23Lexer_getOffset(nullptr) == 0u);
    assert(!C23Lexer_next(nullptr).hasSpan);
    BoundedText nullProjection = C23Lexer_toString(nullptr);
    assert(BoundedText_equals(&nullProjection, "nullptr"));
    BoundedText nullStructProjection = C23Lexer_toStringStruct(nullptr);
    assert(BoundedText_equals(&nullStructProjection, "nullptr"));
    return 0;
}

/** Suite: reference (from semantic/reference_test.c). */
static i32 suite_reference() {
    Reference unresolved = Reference();
    Reference zero = Reference_zero();
    assert(!Reference_isResolved(&unresolved));
    assert(!Reference_isResolved(&zero));
    SourceRange range = SourceRange(4, 11, 15);
    Reference reference = Reference(8, range, REFERENCE_ROLE_WRITE, true);
    assert(Reference_getTargetSymbolId(&reference) == 8);
    assert(Reference_getRole(&reference) == REFERENCE_ROLE_WRITE);
    assert(Reference_isResolved(&reference));
    Reference_setResolved(&reference, false);
    assert(!Reference_isResolved(&reference));
    assert(!Reference_isResolved(nullptr));
    Reference_setRole(nullptr, REFERENCE_ROLE_READ);
    return 0;
}

/** Suite: symbol (from semantic/symbol_test.c). */
static i32 suite_symbol() {
    SourceRange range = SourceRange(2, 0, 3);
    Symbol zero = Symbol_zero();
    assert(Symbol_getId(&zero) == 0);
    Symbol symbol = Symbol(42, 9, SYMBOL_KIND_FUNCTION, "paint", range);
    assert(Symbol_getId(&symbol) == 42);
    assert(Symbol_getScopeId(&symbol) == 9);
    assert(Symbol_getKind(&symbol) == SYMBOL_KIND_FUNCTION);
    assert(strcmp(Symbol_getName(&symbol), "paint") == 0);
    Symbol_setName(&symbol, "draw");
    assert(strcmp(Symbol_getName(&symbol), "draw") == 0);
    assert(Symbol_getName(nullptr) == nullptr);
    Symbol_setId(nullptr, 3);
    return 0;
}

/** Suite: dependency_graph (from index/dependency_graph_test.c). */
static i32 suite_dependency_graph() {
    LanguageProject *project = LanguageProject_2(71u, "/work/graph");
    assert(project != nullptr);
    const ProjectFile *first = LanguageProject_addFile(
        project, "src/first.c", PROJECT_FILE_KIND_TEXT, "c23");
    const ProjectFile *second = LanguageProject_addFile(
        project, "include/second.h", PROJECT_FILE_KIND_TEXT, "c23");
    const ProjectFile *third = LanguageProject_addFile(
        project, "include/third.h", PROJECT_FILE_KIND_TEXT, "c23");
    const ProjectFile *fourth = LanguageProject_addFile(
        project, "src/fourth.c", PROJECT_FILE_KIND_TEXT, "c23");
    assert(first != nullptr && second != nullptr && third != nullptr && fourth != nullptr);

    DependencyGraph *graph = DependencyGraph_1(project);
    assert(graph != nullptr && DependencyGraph_getProjectId(graph) == 71u);
    assert(DependencyGraph_getDependencyCount(nullptr, 1u) == 0u);
    assert(DependencyGraph_getDependentCount(graph, 4u) == 0u);
    u64 firstDeps[] = {2u, 3u};
    u64 secondDeps[] = {4u};
    u64 thirdDeps[] = {4u};
    u64 fourthDeps[] = {1u};
    assert(DependencyGraph_setDependencies(graph, 1u, firstDeps, 2u));
    assert(DependencyGraph_setDependencies(graph, 2u, secondDeps, 1u));
    assert(DependencyGraph_setDependencies(graph, 3u, thirdDeps, 1u));
    assert(DependencyGraph_setDependencies(graph, 4u, fourthDeps, 1u));
    assert(DependencyGraph_getDependencyCount(graph, 1u) == 2u);
    assert(DependencyGraph_getDependencyAt(graph, 1u, 0u) == 2u);
    assert(DependencyGraph_getDependencyAt(graph, 1u, 1u) == 3u);
    assert(DependencyGraph_getDependencyAt(graph, 1u, 2u) == 0u);
    assert(DependencyGraph_getDependentCount(graph, 4u) == 2u);
    assert(DependencyGraph_getDependentAt(graph, 4u, 0u) == 2u);
    assert(DependencyGraph_getDependentAt(graph, 4u, 1u) == 3u);
    assert(DependencyGraph_isAffectedBy(graph, 1u, 4u));
    assert(DependencyGraph_isAffectedBy(graph, 4u, 3u));
    assert(DependencyGraph_isAffectedBy(graph, 2u, 2u));
    assert(!DependencyGraph_isAffectedBy(graph, 1u, 99u));

    u64 duplicateDeps[] = {2u, 2u};
    assert(!DependencyGraph_setDependencies(graph, 1u, duplicateDeps, 2u));
    assert(DependencyGraph_getDependencyCount(graph, 1u) == 2u);
    u64 unknownDeps[] = {99u};
    assert(!DependencyGraph_setDependencies(graph, 1u, unknownDeps, 1u));
    assert(DependencyGraph_getDependencyAt(graph, 1u, 1u) == 3u);
    assert(!DependencyGraph_setDependencies(graph, 1u, nullptr, 1u));
    assert(!DependencyGraph_setDependencies(graph, 99u, nullptr, 0u));
    assert(DependencyGraph_setDependencies(graph, 1u, nullptr, 0u));
    assert(DependencyGraph_getDependencyCount(graph, 1u) == 0u);
    assert(!DependencyGraph_isAffectedBy(graph, 1u, 4u));

    DependencyGraph_free(graph);
    DependencyGraph_free(nullptr);
    LanguageProject_free(project);
    return 0;
}

/** Suite: file_analysis (from index/file_analysis_test.c). */
static i32 suite_file_analysis() {
    FileAnalysis *analysis = FileAnalysis_4(2u, 20u, 4u, 99u);
    assert(analysis != nullptr);
    assert(FileAnalysis_getFileId(analysis) == 2u);
    assert(FileAnalysis_getDocumentId(analysis) == 20u);
    assert(FileAnalysis_getDocumentRevision(analysis) == 4u);
    assert(FileAnalysis_getCompilationContextId(analysis) == 99u);

    char name[] = "load";
    Symbol symbol = Symbol_5(200u, 1u, SYMBOL_KIND_FUNCTION, name,
                             SourceRange_3(20u, 0u, 4u));
    assert(FileAnalysis_addSymbol(analysis, symbol));
    name[0] = 'X';
    Symbol saved = FileAnalysis_getSymbolAt(analysis, 0u);
    assert(strcmp(saved.name, "load") == 0);
    assert(!FileAnalysis_addSymbol(analysis, saved));
    assert(FileAnalysis_getSymbolCount(analysis) == 1u);

    Reference unresolved = Reference_4(0u, SourceRange_3(20u, 8u, 12u),
                                      REFERENCE_ROLE_CALL, false);
    assert(FileAnalysis_addReference(analysis, unresolved));
    Reference invalid = Reference_4(8u, SourceRange_3(20u, 8u, 12u),
                                   REFERENCE_ROLE_CALL, false);
    assert(!FileAnalysis_addReference(analysis, invalid));
    assert(FileAnalysis_getReferenceCount(analysis) == 1u);
    assert(!FileAnalysis_getReferenceAt(analysis, 0u).resolved);
    FileAnalysis_free(analysis);
    return 0;
}

/** Suite: project_index (from index/project_index_test.c). */
static Symbol makeFunction(u64 id, u32 documentId, bytes start, bytes end,
                           const char *name) {
    return Symbol_5(id, 1u, SYMBOL_KIND_FUNCTION, name,
                    SourceRange_3(documentId, start, end));
}

static i32 suite_project_index() {
    LanguageProject *project = LanguageProject_2(6u, "/work/project");
    assert(project != nullptr);
    assert(LanguageProject_addFile(project, "include/api.h", PROJECT_FILE_KIND_TEXT, "c23") != nullptr);
    assert(LanguageProject_addFile(project, "src/api.c", PROJECT_FILE_KIND_TEXT, "c23") != nullptr);
    ProjectIndex *index = ProjectIndex_1(project);
    assert(index != nullptr && ProjectIndex_getProjectId(index) == 6u);

    FileAnalysis *header = FileAnalysis_4(1u, 101u, 4u, 70u);
    assert(header != nullptr);
    assert(FileAnalysis_addSymbol(header, makeFunction(400u, 101u, 2u, 6u, "load")));
    assert(ProjectIndex_publish(index, header));
    FileAnalysis_free(header);

    FileAnalysis *implementation = FileAnalysis_4(2u, 102u, 1u, 70u);
    assert(implementation != nullptr);
    assert(FileAnalysis_addSymbol(implementation,
                                  makeFunction(400u, 102u, 8u, 12u, "load")));
    assert(FileAnalysis_addReference(implementation,
        Reference_4(400u, SourceRange_3(102u, 20u, 24u), REFERENCE_ROLE_CALL, true)));
    assert(FileAnalysis_addReference(implementation,
        Reference_4(0u, SourceRange_3(102u, 30u, 34u), REFERENCE_ROLE_CALL, false)));
    assert(ProjectIndex_publish(index, implementation));
    FileAnalysis_free(implementation);

    assert(ProjectIndex_getAnalysisCount(index) == 2u);
    assert(ProjectIndex_getDeclarationCount(index, 400u, 70u) == 2u);
    Symbol declaration = ProjectIndex_getDeclarationAt(index, 400u, 70u, 1u);
    assert(strcmp(declaration.name, "load") == 0);
    assert(declaration.declarationRange.documentId == 102u);
    assert(ProjectIndex_getReferenceCount(index, 400u, 70u) == 1u);
    Reference usage = ProjectIndex_getReferenceAt(index, 400u, 70u, 0u);
    assert(usage.range.documentId == 102u && usage.resolved);
    assert(ProjectIndex_getReferenceAt(index, 400u, 70u, 1u).targetSymbolId == 0u);
    assert(ProjectIndex_findAnalysis(index, 1u, 70u) != nullptr);

    FileAnalysis *stale = FileAnalysis_4(1u, 101u, 3u, 70u);
    assert(stale != nullptr);
    assert(FileAnalysis_addSymbol(stale, makeFunction(400u, 101u, 2u, 6u, "load")));
    assert(!ProjectIndex_publish(index, stale));
    FileAnalysis_free(stale);
    assert(FileAnalysis_getDocumentRevision(ProjectIndex_findAnalysis(index, 1u, 70u)) == 4u);

    FileAnalysis *conflict = FileAnalysis_4(2u, 102u, 2u, 70u);
    assert(conflict != nullptr);
    assert(FileAnalysis_addSymbol(conflict, makeFunction(400u, 102u, 8u, 12u, "unrelated")));
    assert(!ProjectIndex_publish(index, conflict));
    FileAnalysis_free(conflict);
    assert(ProjectIndex_getDeclarationCount(index, 400u, 70u) == 2u);

    FileAnalysis *unknown = FileAnalysis_4(90u, 190u, 1u, 70u);
    assert(unknown != nullptr);
    assert(!ProjectIndex_publish(index, unknown));
    FileAnalysis_free(unknown);

    ProjectIndex_free(index);
    LanguageProject_free(project);
    return 0;
}

/** Suite: bounded_text (from text/bounded_text_test.c). */
static i32 suite_bounded_text() {
    BoundedText empty = BoundedText();
    assert(BoundedText_getLength(&empty) == 0u);
    BoundedText text = BoundedText("hello");
    assert(BoundedText_equals(&text, "hello"));
    assert(!BoundedText_isTruncated(&text));
    char longText[BOUNDED_TEXT_CAPACITY + 4u];
    memset(longText, 'x', sizeof longText);
    longText[sizeof longText - 1u] = '\0';
    BoundedText cut = BoundedText(longText);
    assert(BoundedText_isTruncated(&cut));
    assert(BoundedText_getLength(&cut) == BOUNDED_TEXT_CAPACITY - 1u);
    assert(BoundedText_equals(nullptr, "x") == false);
    return 0;
}

/** Suite: role (from syntax/role_test.c). */
static i32 suite_role() {
    assert(strcmp(SyntaxRole_name(SYNTAX_ROLE_DEREFERENCE), "operator.deref") == 0);
    assert(strcmp(SyntaxRole_styleKey(SYNTAX_ROLE_DEREFERENCE), "operator.deref") == 0);
    assert(SyntaxRole_isValid(SYNTAX_ROLE_MACRO_PARAMETER));
    assert(!SyntaxRole_isValid(SYNTAX_ROLE_NONE));
    assert(SyntaxRole_isValid(SYNTAX_ROLE_IDENTIFIER));
    assert(strcmp(SyntaxRole_name(SYNTAX_ROLE_IDENTIFIER), "identifier") == 0);
    assert(strcmp(SyntaxRole_styleKey(SYNTAX_ROLE_IDENTIFIER), "text") == 0);
    for (u32 value = 0u; value <= (u32) SYNTAX_ROLE_IDENTIFIER; ++value) {
        const char *name = SyntaxRole_name((SyntaxRole) value);
        const char *key = SyntaxRole_styleKey((SyntaxRole) value);
        assert(name != nullptr && name[0] != '\0');
        assert(key != nullptr && key[0] != '\0');
        if (value != (u32) SYNTAX_ROLE_INVALID)
            assert(strcmp(name, "invalid") != 0);
    }
    assert(!SyntaxRole_isValid((SyntaxRole) ((u32) SYNTAX_ROLE_IDENTIFIER + 1u)));
    assert(strcmp(SyntaxRole_name((SyntaxRole) 999u), "invalid") == 0);
    return 0;
}

/** Suite: token_stream (from syntax/token_stream_test.c). */
static i32 fakeSession;

static any openBad(u32 documentId, const char *data, bytes length) {
    (discard) documentId;
    (discard) data;
    (discard) length;
    return &fakeSession;
}

static LanguageLexResult nextOutOfBounds(any session) {
    assert(session == &fakeSession);
    SyntaxSpan span = SyntaxSpan_3(SourceRange_3(40u, 0u, UINT64_MAX),
                                   SYNTAX_ROLE_IDENTIFIER, nullptr);
    return LanguageLexResult_2(true, span);
}

static fn closeBad(any session) {
    assert(session == &fakeSession);
}

static i32 suite_token_stream() {
    const char source[] = "int value = 23; // declaration\n";
    TextSnapshot *snapshot = TextSnapshot(40u, 7u, source, sizeof source - 1u);
    assert(snapshot != nullptr);
    LanguageRegistry *registry = LanguageRegistry_0();
    assert(registry != nullptr);
    assert(LanguageRegistry_register(registry, C23Adapter_adapter()));
    LanguageEngine *engine = LanguageEngine_1(registry);
    assert(engine != nullptr);
    assert(LanguageEngine_open(engine, "c23", 55u, snapshot));
    TokenStream *stream = TokenStream_collect(engine, snapshot);
    assert(stream != nullptr);
    assert(TextSnapshot_getReferenceCount(snapshot) == 3u);
    assert(TokenStream_isComplete(stream));
    assert(TokenStream_getDocumentId(stream) == 40u);
    assert(TokenStream_getDocumentRevision(stream) == 7u);
    assert(TokenStream_getCompilationContextId(stream) == 55u);
    assert(TokenStream_getCount(stream) == 6u);
    Token first = TokenStream_getAt(stream, 0u);
    assert(first.kind == TOKEN_KIND_KEYWORD);
    assert(first.range.documentId == 40u && first.range.startByte == 0u
           && first.range.endByte == 3u);
    Token second = TokenStream_getAt(stream, 1u);
    assert(second.kind == TOKEN_KIND_IDENTIFIER);
    assert(second.range.startByte == 4u && second.range.endByte == 9u);
    Token third = TokenStream_getAt(stream, 2u);
    assert(third.kind == TOKEN_KIND_OPERATOR);
    Token fourth = TokenStream_getAt(stream, 3u);
    assert(fourth.kind == TOKEN_KIND_NUMBER);
    Token fifth = TokenStream_getAt(stream, 4u);
    assert(fifth.kind == TOKEN_KIND_PUNCTUATION);
    Token sixth = TokenStream_getAt(stream, 5u);
    assert(sixth.kind == TOKEN_KIND_COMMENT);
    assert(TokenStream_getAt(stream, 6u).kind == TOKEN_KIND_UNKNOWN);
    BoundedText projection = TokenStream_toString(stream);
    assert(strstr(projection.text, "document=40") != nullptr);
    projection = TokenStream_toStringStruct(stream);
    assert(strstr(projection.text, "context=55") != nullptr);

    TextSnapshot_free(snapshot);
    assert(TextSnapshot_getReferenceCount(snapshot) == 2u);
    LanguageEngine_close(engine);
    assert(TokenStream_isComplete(stream));
    assert(TokenStream_collect(engine, snapshot) == nullptr);

    const LanguageAdapter invalidAdapter = {
        .languageId = "invalid-test", .open = openBad,
        .next = nextOutOfBounds, .close = closeBad
    };
    assert(LanguageRegistry_register(registry, &invalidAdapter));
    assert(LanguageEngine_open(engine, "invalid-test", 56u, snapshot));
    assert(TokenStream_collect(engine, snapshot) == nullptr);
    TokenStream_free(stream);
    LanguageEngine_free(engine);
    LanguageRegistry_free(registry);
    return 0;
}

/** Runs all automated vex/language suites or a single named suite passed as argv[1]. */
i32 main(i32 argc, utf8 **argv) {
    const SuiteEntry suites[] = {
        { "token", suite_token },
        { "diagnostic", suite_diagnostic },
        { "syntax_span", suite_syntax_span },
        { "style_key_registry", suite_style_key_registry },
        { "text_style", suite_text_style },
        { "line_index", suite_line_index },
        { "source_range", suite_source_range },
        { "text_document", suite_text_document },
        { "text_snapshot", suite_text_snapshot },
        { "build_target", suite_build_target },
        { "language_project", suite_language_project },
        { "project_configuration", suite_project_configuration },
        { "project_file", suite_project_file },
        { "language_adapter", suite_language_adapter },
        { "language_engine", suite_language_engine },
        { "language_lex_result", suite_language_lex_result },
        { "language_registry", suite_language_registry },
        { "c23_adapter", suite_c23_adapter },
        { "diff_adapter", suite_diff_adapter },
        { "c23_highlights", suite_c23_highlights },
        { "c23_inlay_hints", suite_c23_inlay_hints },
        { "c23_lex_step", suite_c23_lex_step },
        { "c23_lexer", suite_c23_lexer },
        { "reference", suite_reference },
        { "symbol", suite_symbol },
        { "dependency_graph", suite_dependency_graph },
        { "file_analysis", suite_file_analysis },
        { "project_index", suite_project_index },
        { "bounded_text", suite_bounded_text },
        { "role", suite_role },
        { "token_stream", suite_token_stream },
    };
    const utf8 *filter = argc > 1 ? argv[1] : nullptr;
    bytes ran = 0;
    i32 failed = 0;

    for (bytes i = 0; i < sizeof(suites) / sizeof(suites[0]); i++) {
        if (filter && strcmp(filter, suites[i].name) != 0)
            continue;
        if (suites[i].run() != 0)
            failed++;
        ran++;
    }

    if (filter && ran == 0) {
        fprintf(stderr, "language_test: unknown suite '%s'\n", filter);
        return 2;
    }
    if (failed != 0) {
        fprintf(stderr, "language_test: %d suite(s) FAILED\n", failed);
        return 1;
    }
    puts("language_test: PASS");
    return 0;
}
