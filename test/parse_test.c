#include "vex.h"
#include "parse.h"
#include "adapters/keywords.h"
#include "re/primitive/vex-string.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static fn testCAndRustMixedProject(ParseEngine *engine)
{
    u32 rootDir = ParseEngine_addDirectory(engine, "project", 0u);
    u32 incDir = ParseEngine_addDirectory(engine, "project/include", rootDir);
    u32 srcDir = ParseEngine_addDirectory(engine, "project/src", rootDir);
    assert(rootDir != 0u && incDir != 0u && srcDir != 0u);

    string cHeader =
        "/** Public engine header */\n"
        "#define MAX_SLOTS 64\n"
        "#define CLAMP(a, b) ((a) < (b) ? (a) : (b))\n"
        "typedef struct Widget Widget;\n"
        "extern int compute_score(const int *input);\n";

    string cSource =
        "#include \"engine.h\"\n"
        "static int s_counter = 0;\n"
        "int g_mode = 1;\n"
        "/** Computes score and exercises variable sequencing */\n"
        "int compute_score(const int *input) {\n"
        "    int x = 4;\n"
        "    x = 6;\n"
        "    int *safe = MemoryArena_alloc(arena, 0, 32);\n"
        "    if (!input) {\n"
        "        MemoryArena_free(arena, safe);\n"
        "        return 0;\n"
        "    }\n"
        "    int okRead = safe;\n"
        "    MemoryArena_free(arena, safe);\n"
        "    int *buf = MemoryArena_alloc(arena, 0, 64);\n"
        "    int *alias = buf;\n"
        "    MemoryArena_free(arena, buf);\n"
        "    int badRead = alias;\n"
        "    MemoryArena_free(arena, alias);\n"
        "    return x + okRead + badRead;\n"
        "}\n";

    string rustSource =
        "/// Rust FFI caller into C compute_score\n"
        "use std::ffi::c_int;\n"
        "pub trait Scorer {\n"
        "    fn score(&self) -> i32;\n"
        "}\n"
        "pub fn run_bridge() {\n"
        "    let mut val = 10;\n"
        "    val = 20;\n"
        "    compute_score(val);\n"
        "    println!(\"done\");\n"
        "}\n";

    ParseFileResult *hRes = ParseEngine_parseFile(
        engine, incDir, "project/include/engine.h", PARSE_LANG_UNKNOWN, cHeader, strlen(cHeader));
    ParseFileResult *cRes = ParseEngine_parseFile(
        engine, srcDir, "project/src/engine.c", PARSE_LANG_UNKNOWN, cSource, strlen(cSource));
    ParseFileResult *rRes = ParseEngine_parseFile(
        engine, srcDir, "project/src/bridge.rs", PARSE_LANG_UNKNOWN, rustSource, strlen(rustSource));

    assert(hRes != nullptr && cRes != nullptr && rRes != nullptr);
    assert(ParseFileResult_lang(hRes) == PARSE_LANG_C);
    assert(ParseFileResult_lang(rRes) == PARSE_LANG_RUST);

    u32 resolved = ParseEngine_resolveProject(engine);
    assert(resolved > 0u);

    ParseProjectIndex *idx = ParseEngine_index(engine);
    const ParseMetaEntry *macroVar = ParseProjectIndex_findByName(idx, "MAX_SLOTS", META_KIND_MACRO_VAR);
    const ParseMetaEntry *macroFn = ParseProjectIndex_findByName(idx, "CLAMP", META_KIND_MACRO_FUNC);
    const ParseMetaEntry *typedefSym = ParseProjectIndex_findByName(idx, "Widget", META_KIND_TYPEDEF);
    const ParseMetaEntry *staticSym = ParseProjectIndex_findByName(idx, "s_counter", META_KIND_STATIC_VAR);
    const ParseMetaEntry *globalSym = ParseProjectIndex_findByName(idx, "g_mode", META_KIND_GLOBAL_VAR);
    const ParseMetaEntry *fnSym = ParseProjectIndex_findByName(idx, "compute_score", META_KIND_FUNCTION);
    const ParseMetaEntry *traitSym = ParseProjectIndex_findByName(idx, "Scorer", META_KIND_TRAIT);

    assert(macroVar != nullptr);
    assert(macroFn != nullptr);
    assert(typedefSym != nullptr);
    assert(staticSym != nullptr);
    assert(globalSym != nullptr);
    assert(fnSym != nullptr);
    assert(traitSym != nullptr);
    ParseMetaEntry fnCopy = *fnSym;
    assert(ParseProjectIndex_countUsagesOf(idx, fnCopy.id) >= 1u);

    assert(ParseFileResult_countSpansOfKind(hRes, HL_KIND_DOC_COMMENT) >= 1u);
    assert(ParseFileResult_countSpansOfKind(cRes, HL_KIND_VARIABLE_REREF) >= 1u);
    assert(ParseFileResult_countSpansOfKind(rRes, HL_KIND_DOC_COMMENT) >= 1u);
    assert(ParseFileResult_countSpansOfKind(rRes, HL_KIND_MACRO) >= 1u);

    VarSequence *cSeq = ParseFileResult_sequence(cRes);
    assert(VarSequence_countDiagsOfKind(cSeq, SEQ_DIAG_REASSIGNED_VAR) >= 1u);
    assert(VarSequence_countDiagsOfKind(cSeq, SEQ_DIAG_USE_AFTER_FREE) == 1u);
    assert(VarSequence_countDiagsOfKind(cSeq, SEQ_DIAG_DOUBLE_FREE) == 1u);

    GrammarReport *cGram = ParseFileResult_grammar(cRes);
    assert(GrammarReport_countOfKind(cGram, GRAMMAR_DIAG_CONST_TYPE_STYLE) >= 1u);
    assert(GrammarReport_countOfTier(cGram, GRAMMAR_TIER_HARD_COMPILE) == 0u);
    assert(GrammarReport_count(ParseFileResult_grammar(rRes)) == 0u);
}

static fn testObjcCppJavaCsharp(ParseEngine *engine)
{
    u32 dir = ParseEngine_addDirectory(engine, "project/multi", 0u);

    string objcSrc =
        "#import <AppKit/AppKit.h>\n"
        "/** Native macOS delegate protocol */\n"
        "@protocol VexRenderDelegate\n"
        "@optional\n"
        "@end\n"
        "@interface VexHostView\n"
        "@property NSWindow *window;\n"
        "@end\n"
        "void release_twice() {\n"
        "    void *ref = CFDataCreate(0);\n"
        "    CFRelease(ref);\n"
        "    CFRelease(ref);\n"
        "}\n";

    string cppSrc =
        "/// C++ engine namespace\n"
        "namespace gfx {\n"
        "class Renderer {\n"
        "public:\n"
        "    virtual void draw();\n"
        "};\n"
        "}\n";

    string javaSrc =
        "/** Java service */\n"
        "public abstract class Greeter {\n"
        "    public abstract void logAll(String... args);\n"
        "    public void legacyPrint(String[] items) {\n"
        "        int x[];\n"
        "        int count = 1;\n"
        "        count = 2;\n"
        "    }\n"
        "}\n";

    string csSrc =
        "/// C# interface\n"
        "namespace App {\n"
        "public interface IRunner {\n"
        "    void Run(params string[] args);\n"
        "}\n"
        "}\n";

    ParseFileResult *mRes = ParseEngine_parseFile(engine, dir, "project/multi/host.m", PARSE_LANG_UNKNOWN, objcSrc, strlen(objcSrc));
    ParseFileResult *cppRes = ParseEngine_parseFile(engine, dir, "project/multi/render.cpp", PARSE_LANG_UNKNOWN, cppSrc, strlen(cppSrc));
    ParseFileResult *jRes = ParseEngine_parseFile(engine, dir, "project/multi/Greeter.java", PARSE_LANG_UNKNOWN, javaSrc, strlen(javaSrc));
    ParseFileResult *csRes = ParseEngine_parseFile(engine, dir, "project/multi/Runner.cs", PARSE_LANG_UNKNOWN, csSrc, strlen(csSrc));

    assert(mRes != nullptr && cppRes != nullptr && jRes != nullptr && csRes != nullptr);

    ParseProjectIndex *idx = ParseEngine_index(engine);
    assert(ParseProjectIndex_findByName(idx, "VexRenderDelegate", META_KIND_PROTOCOL) != nullptr);
    assert(ParseProjectIndex_findByName(idx, "VexHostView", META_KIND_CLASS) != nullptr);
    assert(ParseProjectIndex_findByName(idx, "Renderer", META_KIND_CLASS) != nullptr);
    assert(ParseProjectIndex_findByName(idx, "Greeter", META_KIND_ABSTRACT_CLASS) != nullptr);
    assert(ParseProjectIndex_findByName(idx, "logAll", META_KIND_ABSTRACT_METHOD) != nullptr);
    assert(ParseProjectIndex_findByName(idx, "IRunner", META_KIND_INTERFACE) != nullptr);

    const ParseMetaEntry *varargsParam = ParseProjectIndex_findByName(idx, "args", META_KIND_PARAMETER);
    const ParseMetaEntry *arrayParam = ParseProjectIndex_findByName(idx, "items", META_KIND_PARAMETER);
    assert(varargsParam != nullptr && arrayParam != nullptr);
    ParseMetaEntry vp = *varargsParam;
    ParseMetaEntry ap = *arrayParam;
    assert((vp.flags & META_FLAG_VARARGS) != 0u);
    assert((ap.flags & META_FLAG_ARRAY_PARAM) != 0u);

    assert(VarSequence_countDiagsOfKind(ParseFileResult_sequence(mRes), SEQ_DIAG_DOUBLE_FREE) == 1u);
    assert(VarSequence_countDiagsOfKind(ParseFileResult_sequence(jRes), SEQ_DIAG_REASSIGNED_VAR) >= 1u);

    GrammarReport *jGram = ParseFileResult_grammar(jRes);
    assert(GrammarReport_countOfTier(jGram, GRAMMAR_TIER_HARD_COMPILE) == 0u);
    assert(GrammarReport_countOfKind(jGram, GRAMMAR_DIAG_JAVA_C_STYLE_ARRAY) == 1u);
    assert(GrammarReport_countOfKind(jGram, GRAMMAR_DIAG_VARARGS_VS_ARRAY) == 1u);
    assert(GrammarReport_countOfTier(jGram, GRAMMAR_TIER_SUGGESTIVE) == 2u);

    assert(GrammarReport_count(ParseFileResult_grammar(mRes)) == 0u);
    assert(GrammarReport_count(ParseFileResult_grammar(cppRes)) == 0u);
    assert(GrammarReport_count(ParseFileResult_grammar(csRes)) == 0u);
    assert(ParseFileResult_countSpansOfKind(cppRes, HL_KIND_DOC_COMMENT) >= 1u);
    assert(ParseFileResult_countSpansOfKind(csRes, HL_KIND_DOC_COMMENT) >= 1u);
}

static fn testTabMarkupAndDocumentFamilies(ParseEngine *engine)
{
    u32 dir = ParseEngine_addDirectory(engine, "project/other", 0u);

    string pySrc =
        "\"\"\"Python module doc\"\"\"\n"
        "import os\n"
        "class Worker:\n"
        "    @abstractmethod\n"
        "    def run(self):\n"
        "        x = 4\n"
        "        x = 6\n";

    string vbSrc =
        "''' VB XML doc comment\n"
        "Public Module MainMod\n"
        "    Public MustOverride Sub Execute(ParamArray args As String)\n"
        "    Dim total As Integer\n"
        "    total = 10\n"
        "End Module\n";

    string yamlSrc =
        "# YAML config\n"
        "enabled: true\n"
        "port: 8080\n";

    string htmlSrc =
        "<!DOCTYPE html>\n"
        "<!-- Hero -->\n"
        "<a href=\"docs/guide.md\">Guide</a><br>\n";

    string xmlSrc =
        "<?xml version=\"1.0\"?>\n"
        "<manifest name=\"most-vexing-parse\"><item /></manifest>\n";

    string mdSrc =
        "# Architecture\n"
        "See [spec](spec.md) and `ParseEngine`.\n"
        "```c\n"
        "int x = 1;\n"
        "```\n";

    string diffSrc =
        "--- a/file.c\n"
        "+++ b/file.c\n"
        "@@ -1,2 +1,2 @@\n"
        "-int x = 1;\n"
        "+int x = 2;\n";

    ParseFileResult *pyRes = ParseEngine_parseFile(engine, dir, "project/other/worker.py", PARSE_LANG_UNKNOWN, pySrc, strlen(pySrc));
    ParseFileResult *vbRes = ParseEngine_parseFile(engine, dir, "project/other/main.vb", PARSE_LANG_UNKNOWN, vbSrc, strlen(vbSrc));
    ParseFileResult *ymRes = ParseEngine_parseFile(engine, dir, "project/other/config.yaml", PARSE_LANG_UNKNOWN, yamlSrc, strlen(yamlSrc));
    ParseFileResult *htRes = ParseEngine_parseFile(engine, dir, "project/other/index.html", PARSE_LANG_UNKNOWN, htmlSrc, strlen(htmlSrc));
    ParseFileResult *xmRes = ParseEngine_parseFile(engine, dir, "project/other/manifest.xml", PARSE_LANG_UNKNOWN, xmlSrc, strlen(xmlSrc));
    ParseFileResult *mdRes = ParseEngine_parseFile(engine, dir, "project/other/README.md", PARSE_LANG_UNKNOWN, mdSrc, strlen(mdSrc));
    ParseFileResult *dfRes = ParseEngine_parseFile(engine, dir, "project/other/change.diff", PARSE_LANG_UNKNOWN, diffSrc, strlen(diffSrc));

    assert(pyRes && vbRes && ymRes && htRes && xmRes && mdRes && dfRes);

    assert(GrammarReport_count(ParseFileResult_grammar(pyRes)) == 0u);
    assert(GrammarReport_count(ParseFileResult_grammar(vbRes)) == 0u);
    assert(GrammarReport_count(ParseFileResult_grammar(ymRes)) == 0u);
    assert(GrammarReport_count(ParseFileResult_grammar(htRes)) == 0u);
    assert(GrammarReport_count(ParseFileResult_grammar(xmRes)) == 0u);
    assert(GrammarReport_count(ParseFileResult_grammar(mdRes)) == 0u);
    assert(GrammarReport_count(ParseFileResult_grammar(dfRes)) == 0u);

    ParseProjectIndex *idx = ParseEngine_index(engine);
    assert(ParseProjectIndex_findByName(idx, "Worker", META_KIND_CLASS) != nullptr);
    assert(ParseProjectIndex_findByName(idx, "run", META_KIND_ABSTRACT_METHOD) != nullptr);
    assert(ParseProjectIndex_findByName(idx, "MainMod", META_KIND_NAMESPACE) != nullptr);
    assert(ParseProjectIndex_findByName(idx, "Execute", META_KIND_ABSTRACT_METHOD) != nullptr);
    assert(ParseProjectIndex_findByName(idx, "Architecture", META_KIND_HEADING) != nullptr);
    assert(ParseProjectIndex_findByName(idx, "manifest", META_KIND_CLASS) != nullptr);

    assert(ParseFileResult_countSpansOfKind(pyRes, HL_KIND_DOC_COMMENT) >= 1u);
    assert(ParseFileResult_countSpansOfKind(pyRes, HL_KIND_VARIABLE_REREF) >= 1u);
    assert(ParseFileResult_countSpansOfKind(vbRes, HL_KIND_DOC_COMMENT) >= 1u);
    assert(ParseFileResult_countSpansOfKind(ymRes, HL_KIND_COMMENT) >= 1u);
    assert(ParseFileResult_countSpansOfKind(htRes, HL_KIND_COMMENT) >= 1u);
    assert(ParseFileResult_countSpansOfKind(xmRes, HL_KIND_DIRECTIVE) >= 1u);
    assert(ParseFileResult_countSpansOfKind(mdRes, HL_KIND_HEADING) >= 1u);
    assert(ParseFileResult_countSpansOfKind(mdRes, HL_KIND_LINK) >= 1u);
    assert(ParseFileResult_countSpansOfKind(mdRes, HL_KIND_CODE_BLOCK) >= 2u);
    assert(ParseFileResult_countSpansOfKind(dfRes, HL_KIND_HEADING) >= 1u);
}

static fn testFourDiagnosticTiers(ParseEngine *engine)
{
    u32 dir = ParseEngine_addDirectory(engine, "project/tiers", 0u);

    string tierAllC =
        "/** Computes teh lenght of a matrix */\n"
        "#define bad_macro 42\n"
        "int analyze_grid() {\n"
        "    int n = 0;\n"
        "    n = n;\n"
        "    n = n + 1;\n"
        "    if (n = 5) {\n"
        "        int cell = grid[col][row];\n"
        "    }\n"
        "    while (1) {\n"
        "        n = 2;\n"
        "    }\n"
        "    return n;\n"
        "}\n";

    string tierJava =
        "public class badService {\n"
        "    public void run() {\n"
        "        int x[32];\n"
        "        int[16] y;\n"
        "    }\n"
        "}\n";

    string badC =
        "#include\n"
        "int broken_fn() {\n"
        "    int noSemi = 5\n"
        "    const char *s = \"unterminated;\n"
        "    int x = (1 + 2;\n"
        "    /* unclosed comment\n";

    string badObjc =
        "@end\n"
        "@interface MissingEnd\n"
        "@property NSWindow *win;\n";

    string badPy =
        "def bad_header(a)\n"
        " \tx = \"open\n"
        "\"\"\"unclosed doc\n";

    string badVb =
        "Public Module OpenMod\n"
        "    Dim n As Integer\n";

    string badYaml =
        "\tbad_tab: true\n"
        "missing_colon_entry\n";

    string badHtml =
        "<div><span></p></section>\n"
        "<a href=\"broken>link\n";

    string badMd =
        "See [broken](url_without_close\n"
        "```c\n"
        "int x = 1;\n";

    string badDiff =
        "@@ -1,3 +1,3 missing_close\n"
        "+int y = 2;\n";

    ParseFileResult *tC = ParseEngine_parseFile(engine, dir, "project/tiers/tiers.c", PARSE_LANG_UNKNOWN, tierAllC, strlen(tierAllC));
    ParseFileResult *tJ = ParseEngine_parseFile(engine, dir, "project/tiers/badService.java", PARSE_LANG_UNKNOWN, tierJava, strlen(tierJava));
    ParseFileResult *cBad = ParseEngine_parseFile(engine, dir, "project/tiers/bad.c", PARSE_LANG_UNKNOWN, badC, strlen(badC));
    ParseFileResult *mBad = ParseEngine_parseFile(engine, dir, "project/tiers/bad.m", PARSE_LANG_UNKNOWN, badObjc, strlen(badObjc));
    ParseFileResult *pBad = ParseEngine_parseFile(engine, dir, "project/tiers/bad.py", PARSE_LANG_UNKNOWN, badPy, strlen(badPy));
    ParseFileResult *vBad = ParseEngine_parseFile(engine, dir, "project/tiers/bad.vb", PARSE_LANG_UNKNOWN, badVb, strlen(badVb));
    ParseFileResult *yBad = ParseEngine_parseFile(engine, dir, "project/tiers/bad.yaml", PARSE_LANG_UNKNOWN, badYaml, strlen(badYaml));
    ParseFileResult *hBad = ParseEngine_parseFile(engine, dir, "project/tiers/bad.html", PARSE_LANG_UNKNOWN, badHtml, strlen(badHtml));
    ParseFileResult *dBad = ParseEngine_parseFile(engine, dir, "project/tiers/bad.md", PARSE_LANG_UNKNOWN, badMd, strlen(badMd));
    ParseFileResult *fBad = ParseEngine_parseFile(engine, dir, "project/tiers/bad.diff", PARSE_LANG_UNKNOWN, badDiff, strlen(badDiff));

    assert(tC && tJ && cBad && mBad && pBad && vBad && yBad && hBad && dBad && fBad);

    GrammarReport *tcg = ParseFileResult_grammar(tC);
    assert(GrammarReport_countOfTier(tcg, GRAMMAR_TIER_HARD_COMPILE) == 0u);
    assert(GrammarReport_countOfKind(tcg, GRAMMAR_DIAG_SELF_ASSIGNMENT) == 1u);
    assert(GrammarReport_countOfKind(tcg, GRAMMAR_DIAG_ASSIGN_IN_CONDITION) == 1u);
    assert(GrammarReport_countOfKind(tcg, GRAMMAR_DIAG_INFINITE_LOOP_NO_BREAK) == 1u);
    assert(GrammarReport_countOfTier(tcg, GRAMMAR_TIER_HARD_BEHAVIOR) == 3u);
    assert(GrammarReport_countOfKind(tcg, GRAMMAR_DIAG_VERBOSE_INCREMENT) == 1u);
    assert(GrammarReport_countOfKind(tcg, GRAMMAR_DIAG_COL_ROW_SWAP) == 1u);
    assert(GrammarReport_countOfTier(tcg, GRAMMAR_TIER_SUGGESTIVE) == 2u);
    assert(GrammarReport_countOfKind(tcg, GRAMMAR_DIAG_NAMING_STYLE) == 1u);
    assert(GrammarReport_countOfKind(tcg, GRAMMAR_DIAG_SPELLING) == 2u);
    assert(GrammarReport_countOfTier(tcg, GRAMMAR_TIER_PROSE_GRAMMAR) == 3u);

    GrammarReport *tjg = ParseFileResult_grammar(tJ);
    assert(GrammarReport_countOfKind(tjg, GRAMMAR_DIAG_NAMING_STYLE) == 1u);
    assert(GrammarReport_countOfKind(tjg, GRAMMAR_DIAG_JAVA_C_STYLE_ARRAY) == 1u);
    assert(GrammarReport_countOfKind(tjg, GRAMMAR_DIAG_JAVA_ARRAY_SIZE_DECL) == 2u);
    assert(GrammarReport_countOfTier(tjg, GRAMMAR_TIER_HARD_COMPILE) == 2u);
    assert(GrammarReport_countOfTier(tjg, GRAMMAR_TIER_SUGGESTIVE) == 1u);
    assert(GrammarReport_countOfTier(tjg, GRAMMAR_TIER_PROSE_GRAMMAR) == 1u);

    GrammarReport *cg = ParseFileResult_grammar(cBad);
    assert(GrammarReport_countOfKind(cg, GRAMMAR_DIAG_PREPROC_MALFORMED) == 1u);
    assert(GrammarReport_countOfKind(cg, GRAMMAR_DIAG_MISSING_SEMICOLON) >= 1u);
    assert(GrammarReport_countOfKind(cg, GRAMMAR_DIAG_UNTERMINATED_STRING) == 1u);
    assert(GrammarReport_countOfKind(cg, GRAMMAR_DIAG_UNBALANCED_PARENS) == 1u);
    assert(GrammarReport_countOfKind(cg, GRAMMAR_DIAG_UNTERMINATED_COMMENT) == 1u);
    assert(GrammarReport_countOfKind(cg, GRAMMAR_DIAG_UNBALANCED_BRACES) == 1u);

    GrammarReport *mg = ParseFileResult_grammar(mBad);
    assert(GrammarReport_countOfKind(mg, GRAMMAR_DIAG_OBJC_STRAY_END) == 1u);
    assert(GrammarReport_countOfKind(mg, GRAMMAR_DIAG_OBJC_UNCLOSED_BLOCK) == 1u);

    GrammarReport *pg = ParseFileResult_grammar(pBad);
    assert(GrammarReport_countOfKind(pg, GRAMMAR_DIAG_PYTHON_MISSING_COLON) == 1u);
    assert(GrammarReport_countOfKind(pg, GRAMMAR_DIAG_MIXED_INDENTATION) == 1u);
    assert(GrammarReport_countOfKind(pg, GRAMMAR_DIAG_UNTERMINATED_STRING) == 1u);
    assert(GrammarReport_countOfKind(pg, GRAMMAR_DIAG_UNTERMINATED_COMMENT) == 1u);

    GrammarReport *vg = ParseFileResult_grammar(vBad);
    assert(GrammarReport_countOfKind(vg, GRAMMAR_DIAG_VB_UNCLOSED_BLOCK) == 1u);

    GrammarReport *yg = ParseFileResult_grammar(yBad);
    assert(GrammarReport_countOfKind(yg, GRAMMAR_DIAG_YAML_TAB_INDENT) == 1u);
    assert(GrammarReport_countOfKind(yg, GRAMMAR_DIAG_YAML_MISSING_COLON) == 1u);

    GrammarReport *hg = ParseFileResult_grammar(hBad);
    assert(GrammarReport_countOfKind(hg, GRAMMAR_DIAG_MARKUP_MISMATCHED_TAG) >= 1u);
    assert(GrammarReport_countOfKind(hg, GRAMMAR_DIAG_MARKUP_UNCLOSED_TAG) >= 1u);
    assert(GrammarReport_countOfKind(hg, GRAMMAR_DIAG_UNTERMINATED_STRING) == 1u);

    GrammarReport *dg = ParseFileResult_grammar(dBad);
    assert(GrammarReport_countOfKind(dg, GRAMMAR_DIAG_MD_BROKEN_LINK) == 1u);
    assert(GrammarReport_countOfKind(dg, GRAMMAR_DIAG_MD_UNCLOSED_FENCE) == 1u);

    GrammarReport *fg = ParseFileResult_grammar(fBad);
    assert(GrammarReport_countOfKind(fg, GRAMMAR_DIAG_DIFF_MALFORMED_HUNK) == 1u);
}

static fn testGraphAndCompileCommandsEmission()
{
    ParseEngine *pe = ParseEngine();
    assert(pe != nullptr);
    ParseEngine_registerBuiltinAdapters(pe);

    u32 incDir = ParseEngine_addDirectory(pe, "inc", 0u);
    u32 libDir = ParseEngine_addDirectory(pe, "calc", 0u);
    u32 appDir = ParseEngine_addDirectory(pe, "app", 0u);
    u32 jDir = ParseEngine_addDirectory(pe, "jmod", 0u);

    string hdr = "int calc_add(int a, int b);\n";
    string libSrc =
        "#include \"calc.h\"\n"
        "int calc_add(int a, int b) {\n"
        "    return a + b;\n"
        "}\n";
    string appSrc =
        "#include \"calc.h\"\n"
        "int main() {\n"
        "    return calc_add(2, 3);\n"
        "}\n";
    string jSrc =
        "public class Hello {\n"
        "    public static void main(String... args) {\n"
        "    }\n"
        "}\n";

    assert(ParseEngine_parseFile(pe, incDir, "inc/calc.h", PARSE_LANG_UNKNOWN, hdr, strlen(hdr)) != nullptr);
    assert(ParseEngine_parseFile(pe, libDir, "calc/calc.c", PARSE_LANG_UNKNOWN, libSrc, strlen(libSrc)) != nullptr);
    assert(ParseEngine_parseFile(pe, appDir, "app/main.c", PARSE_LANG_UNKNOWN, appSrc, strlen(appSrc)) != nullptr);
    assert(ParseEngine_parseFile(pe, jDir, "jmod/Hello.java", PARSE_LANG_UNKNOWN, jSrc, strlen(jSrc)) != nullptr);
    assert(ParseEngine_resolveProject(pe) >= 1u);

    ParseProjectIndex *idx = ParseEngine_index(pe);
    assert(ParseGraph_emitBGraph(idx, "/tmp/parse_graph_test.json"));
    assert(ParseGraph_emitCompileCommands(idx, "/tmp/proj", "/tmp/parse_cc_test.json"));

    FILE *gf = fopen("/tmp/parse_graph_test.json", "rb");
    assert(gf != nullptr);
    utf8 gbuf[8192];
    bytes glen = fread(gbuf, 1, sizeof(gbuf) - 1u, gf);
    gbuf[glen] = 0u;
    fclose(gf);

    assert(string_contains(gbuf, "\"name\": \"calc\""));
    assert(string_contains(gbuf, "\"kind\": \"lib\""));
    assert(string_contains(gbuf, "\"name\": \"app\""));
    assert(string_contains(gbuf, "\"kind\": \"exe\""));
    assert(string_contains(gbuf, "\"headers\": [\"inc/calc.h\"]"));
    assert(string_contains(gbuf, "\"targets\": [\"calc\"]"));
    assert(string_contains(gbuf, "\"kind\": \"jar\""));
    assert(string_contains(gbuf, "\"adapter\": \"java\""));

    FILE *cf = fopen("/tmp/parse_cc_test.json", "rb");
    assert(cf != nullptr);
    utf8 cbuf[8192];
    bytes clen = fread(cbuf, 1, sizeof(cbuf) - 1u, cf);
    cbuf[clen] = 0u;
    fclose(cf);
    assert(string_contains(cbuf, "\"-iquote\", \"inc\""));
    assert(string_contains(cbuf, "\"file\": \"app/main.c\""));

    remove("/tmp/parse_graph_test.json");
    remove("/tmp/parse_cc_test.json");
    ParseEngine_destroy(pe);
}

static fn testAllExtendedLanguages(ParseEngine *engine)
{
    u32 dir = ParseEngine_addDirectory(engine, "project/ext", 0u);

    string htmlPoly =
        "<html><head><style>body { color: #ff0000; }</style></head>"
        "<body><script>const x = 42; function run(a) { return a + x; }</script>"
        "<?php echo \"hi\"; ?></body></html>\n";
    ParseFileResult *hp = ParseEngine_parseFile(engine, dir, "project/ext/poly.html", PARSE_LANG_UNKNOWN, htmlPoly, strlen(htmlPoly));
    assert(hp != nullptr);
    assert(ParseFileResult_countSpansOfKind(hp, HL_KIND_TAG) >= 6u);
    assert(ParseFileResult_countSpansOfKind(hp, HL_KIND_KEY) >= 1u);
    assert(ParseFileResult_countSpansOfKind(hp, HL_KIND_KEYWORD) >= 3u);
    assert(ParseFileResult_countSpansOfKind(hp, HL_KIND_NUMBER) >= 2u);

    string mdRich = "# Title\nThis has **bold**, *italic*, `code`, and <span class=\"ok\">tag</span>.\n";
    ParseFileResult *mr = ParseEngine_parseFile(engine, dir, "project/ext/rich.md", PARSE_LANG_UNKNOWN, mdRich, strlen(mdRich));
    assert(mr != nullptr);
    assert(ParseFileResult_countSpansOfKind(mr, HL_KIND_BOLD) == 1u);
    assert(ParseFileResult_countSpansOfKind(mr, HL_KIND_ITALIC) == 1u);
    assert(ParseFileResult_countSpansOfKind(mr, HL_KIND_CODE_BLOCK) == 1u);
    assert(ParseFileResult_countSpansOfKind(mr, HL_KIND_TAG) >= 2u);
    assert(ParseFileResult_countSpansOfKind(mr, HL_KIND_ATTRIBUTE) >= 1u);

    string icls = "<scheme name=\"Dark\"><option name=\"TEXT\" value=\"ffffff\" /></scheme>\n";
    ParseFileResult *ic = ParseEngine_parseFile(engine, dir, "project/ext/Dark.icls", PARSE_LANG_UNKNOWN, icls, strlen(icls));
    assert(ic != nullptr && ParseFileResult_lang(ic) == PARSE_LANG_XML);
    assert(ParseFileResult_countSpansOfKind(ic, HL_KIND_TAG) >= 2u);
    assert(ParseFileResult_countSpansOfKind(ic, HL_KIND_ATTRIBUTE) >= 3u);

    string json = "{ \"name\": \"semicolon\", \"count\": 37, \"ok\": true }\n";
    ParseFileResult *jsn = ParseEngine_parseFile(engine, dir, "project/ext/cfg.json", PARSE_LANG_UNKNOWN, json, strlen(json));
    assert(jsn != nullptr && ParseFileResult_countSpansOfKind(jsn, HL_KIND_KEY) == 3u);

    string sql = "-- users\nSELECT id, name FROM users WHERE active = 1;\n";
    ParseFileResult *sq = ParseEngine_parseFile(engine, dir, "project/ext/q.sql", PARSE_LANG_UNKNOWN, sql, strlen(sql));
    assert(sq != nullptr && ParseFileResult_countSpansOfKind(sq, HL_KIND_KEYWORD) >= 3u);

    string env = "# db\nDATABASE_URL=sqlite://app.db\n";
    ParseFileResult *ev = ParseEngine_parseFile(engine, dir, "project/ext/.env", PARSE_LANG_UNKNOWN, env, strlen(env));
    assert(ev != nullptr && ParseFileResult_countSpansOfKind(ev, HL_KIND_KEY) == 1u);

    string csv = "name,lang,ok\nsemicolon,c,true\n";
    ParseFileResult *cv = ParseEngine_parseFile(engine, dir, "project/ext/table.csv", PARSE_LANG_UNKNOWN, csv, strlen(csv));
    assert(cv != nullptr && ParseFileResult_countSpansOfKind(cv, HL_KIND_BOLD) == 3u);

    string asmSrc = ".globl _main\n_main:\n    mov x0, #42\n    ret\n";
    ParseFileResult *as = ParseEngine_parseFile(engine, dir, "project/ext/entry.s", PARSE_LANG_UNKNOWN, asmSrc, strlen(asmSrc));
    assert(as != nullptr && ParseFileResult_countSpansOfKind(as, HL_KIND_REGISTER) >= 1u);
    assert(ParseFileResult_countSpansOfKind(as, HL_KIND_DIRECTIVE) >= 1u);

    string luaSrc = "local function greet(name)\n    return \"hi\"\nend\n";
    ParseFileResult *lu = ParseEngine_parseFile(engine, dir, "project/ext/init.lua", PARSE_LANG_UNKNOWN, luaSrc, strlen(luaSrc));
    assert(lu != nullptr && ParseFileResult_countSpansOfKind(lu, HL_KIND_KEYWORD) >= 3u);

    string zigSrc = "pub fn main() void { const x: u32 = 7; }\n";
    ParseFileResult *zg = ParseEngine_parseFile(engine, dir, "project/ext/main.zig", PARSE_LANG_UNKNOWN, zigSrc, strlen(zigSrc));
    assert(zg != nullptr && ParseFileResult_countSpansOfKind(zg, HL_KIND_KEYWORD) >= 2u);

    string odinSrc = "package main\nmain :: proc() { x: int = 1 }\n";
    ParseFileResult *od = ParseEngine_parseFile(engine, dir, "project/ext/main.odin", PARSE_LANG_UNKNOWN, odinSrc, strlen(odinSrc));
    assert(od != nullptr && ParseFileResult_countSpansOfKind(od, HL_KIND_KEYWORD) >= 2u);

    string inoSrc = "void setup() { pinMode(13, OUTPUT); }\n";
    ParseFileResult *ino = ParseEngine_parseFile(engine, dir, "project/ext/blink.ino", PARSE_LANG_UNKNOWN, inoSrc, strlen(inoSrc));
    assert(ino != nullptr && ParseFileResult_lang(ino) == PARSE_LANG_ARDUINO);

    string leanSrc = "theorem id_eq (n : Nat) : n = n := by rfl\n";
    ParseFileResult *ln = ParseEngine_parseFile(engine, dir, "project/ext/proof.lean", PARSE_LANG_UNKNOWN, leanSrc, strlen(leanSrc));
    assert(ln != nullptr && ParseFileResult_countSpansOfKind(ln, HL_KIND_KEYWORD) >= 2u);

    string wlSrc = "Module[{x = 2}, Simplify[x^2 + 1]]\n";
    ParseFileResult *wl = ParseEngine_parseFile(engine, dir, "project/ext/calc.wl", PARSE_LANG_UNKNOWN, wlSrc, strlen(wlSrc));
    assert(wl != nullptr && ParseFileResult_countSpansOfKind(wl, HL_KIND_KEYWORD) >= 1u);

    string txt = "plain white text\n";
    ParseFileResult *pt = ParseEngine_parseFile(engine, dir, "project/ext/notes.txt", PARSE_LANG_UNKNOWN, txt, strlen(txt));
    assert(pt != nullptr && ParseFileResult_lang(pt) == PARSE_LANG_PLAINTEXT && ParseFileResult_spanCount(pt) == 0u);

    string tsSrc = "export interface Node { id: number; }\n";
    ParseFileResult *ts = ParseEngine_parseFile(engine, dir, "project/ext/node.ts", PARSE_LANG_UNKNOWN, tsSrc, strlen(tsSrc));
    assert(ts != nullptr && ParseFileResult_countSpansOfKind(ts, HL_KIND_KEYWORD) >= 2u);

    string mmSrc = "@interface Bridge\n@end\n";
    ParseFileResult *mm = ParseEngine_parseFile(engine, dir, "project/ext/bridge.mm", PARSE_LANG_UNKNOWN, mmSrc, strlen(mmSrc));
    assert(mm != nullptr && ParseFileResult_lang(mm) == PARSE_LANG_OBJCPP);
}

static fn testCorpusVersionsAndConfidence()
{
    assert(PARSE_C_KEYWORD_COUNT >= 40u);
    assert(PARSE_JAVA_KEYWORD_COUNT >= 40u);
    assert(PARSE_RUST_KEYWORD_COUNT >= 34u);
    assert(PARSE_C_CONSTRUCT_COUNT >= 12u);
    assert(PARSE_JAVA_CONSTRUCT_COUNT >= 9u);
    assert(PARSE_RUST_CONSTRUCT_COUNT >= 9u);

    ParseEngine *pe = ParseEngine();
    assert(pe != nullptr);
    ParseEngine_registerBuiltinAdapters(pe);
    u32 dir = ParseEngine_addDirectory(pe, "corpus", 0u);

    string c99Src =
        "#include <stdint.h>\n"
        "#define DO_STEP(acc, d) \\\n"
        "    do { \\\n"
        "        (acc) += (d); \\\n"
        "    } while (0)\n"
        "static inline void step(int *restrict p) { int a = 0; DO_STEP(a, 1); }\n";
    ParseFileResult *rC99 = ParseEngine_parseFile(pe, dir, "corpus/c/c99_features.c", PARSE_LANG_C, c99Src, strlen(c99Src));
    assert(rC99 != nullptr);
    assert(ParseFileResult_version(rC99) == PARSE_VER_C99);
    assert(GrammarReport_countOfTier(ParseFileResult_grammar(rC99), GRAMMAR_TIER_HARD_COMPILE) == 0u);

    string c23Src =
        "static constexpr int STEP = 4;\n"
        "static int readVal(int *p) { return p == nullptr ? STEP : *p; }\n";
    ParseFileResult *rC23 = ParseEngine_parseFile(pe, dir, "corpus/c/c23_features.c", PARSE_LANG_C, c23Src, strlen(c23Src));
    assert(rC23 != nullptr && ParseFileResult_version(rC23) == PARSE_VER_C23);

    string j8Src = "public final class App { public static void main(String[] args) {} }\n";
    ParseFileResult *rJ8 = ParseEngine_parseFile(pe, dir, "corpus/java/java8.java", PARSE_LANG_JAVA, j8Src, strlen(j8Src));
    assert(rJ8 != nullptr && ParseFileResult_version(rJ8) == PARSE_VER_JAVA8);

    string j17Src = "public sealed interface Shape permits Circle {} public record Circle(int r) implements Shape {}\n";
    ParseFileResult *rJ17 = ParseEngine_parseFile(pe, dir, "corpus/java/java17.java", PARSE_LANG_JAVA, j17Src, strlen(j17Src));
    assert(rJ17 != nullptr && ParseFileResult_version(rJ17) == PARSE_VER_JAVA17);

    string j25Src = "void main() { IO.println(\"hi\"); }\n";
    ParseFileResult *rJ25 = ParseEngine_parseFile(pe, dir, "corpus/java/java25.java", PARSE_LANG_JAVA, j25Src, strlen(j25Src));
    assert(rJ25 != nullptr && ParseFileResult_version(rJ25) == PARSE_VER_JAVA25);

    string rs21Src = "pub async fn run() { println!(\"ok\"); }\n";
    ParseFileResult *rRs21 = ParseEngine_parseFile(pe, dir, "corpus/rust/r21.rs", PARSE_LANG_RUST, rs21Src, strlen(rs21Src));
    assert(rRs21 != nullptr && ParseFileResult_version(rRs21) == PARSE_VER_RUST2021);

    string rs24Src = "pub gen fn ticks() -> u32 { yield 1; }\n";
    ParseFileResult *rRs24 = ParseEngine_parseFile(pe, dir, "corpus/rust/r24.rs", PARSE_LANG_RUST, rs24Src, strlen(rs24Src));
    assert(rRs24 != nullptr && ParseFileResult_version(rRs24) == PARSE_VER_RUST2024);

    string confSrc = "int bad() { int *p = MemoryArena_alloc(a, 0, 8); MemoryArena_free(a, p); MemoryArena_free(a, p); int x = (1 + 2; return x; }\n";
    ParseFileResult *rConf = ParseEngine_parseFile(pe, dir, "corpus/c/conf.c", PARSE_LANG_C, confSrc, strlen(confSrc));
    assert(rConf != nullptr);
    const GrammarReport *cg = ParseFileResult_grammar(rConf);
    assert(GrammarReport_count(cg) >= 1u);
    const GrammarDiagnostic *gd = GrammarReport_at(cg, 0u);
    assert(gd != nullptr && (*gd).confidence == PARSE_CONF_LEXICAL);
    const VarSequence *cs = ParseFileResult_sequence(rConf);
    assert(VarSequence_diagCount(cs) >= 1u);
    const SeqDiagnostic *sd = VarSequence_diagAt(cs, 0u);
    assert(sd != nullptr && (*sd).confidence == PARSE_CONF_STRUCTURAL);

    FILE *cf = fopen("/tmp/parse_project_jni.json", "wb");
    assert(cf != nullptr);
    string jniCfg = "{ \"languages\": { \"c\": \"c23\", \"java\": \"java25\" } }\n";
    (discard) fwrite(jniCfg, 1u, strlen(jniCfg), cf);
    fclose(cf);
    assert(ParseEngine_loadProjectConfig(pe, "/tmp/parse_project_jni.json"));
    assert(ParseEngine_langVersion(pe, PARSE_LANG_C) == PARSE_VER_C23);
    assert(ParseEngine_langVersion(pe, PARSE_LANG_JAVA) == PARSE_VER_JAVA25);
    ParseFileResult *jniC = ParseEngine_parseFile(pe, dir, "jni/native.c", PARSE_LANG_C, "int f() { return 1; }\n", 22u);
    ParseFileResult *jniJ = ParseEngine_parseFile(pe, dir, "jni/Bridge.java", PARSE_LANG_JAVA, "public class Bridge {}\n", 23u);
    assert(jniC != nullptr && ParseFileResult_version(jniC) == PARSE_VER_C23);
    assert(jniJ != nullptr && ParseFileResult_version(jniJ) == PARSE_VER_JAVA25);
    remove("/tmp/parse_project_jni.json");

    ParseEngine_destroy(pe);
}

i32 main()
{
    ParseEngine *engine = ParseEngine();
    assert(engine != nullptr);
    ParseEngine_registerBuiltinAdapters(engine);

    testCAndRustMixedProject(engine);
    testObjcCppJavaCsharp(engine);
    testTabMarkupAndDocumentFamilies(engine);
    testFourDiagnosticTiers(engine);
    testAllExtendedLanguages(engine);
    testGraphAndCompileCommandsEmission();
    testCorpusVersionsAndConfidence();

    ParseProjectIndex *idx = ParseEngine_index(engine);
    print("parse_test PASS: dirs=", ParseProjectIndex_dirCount(idx),
          " files=", ParseProjectIndex_fileCount(idx),
          " metas=", ParseProjectIndex_metaCount(idx),
          " usages=", ParseProjectIndex_usageCount(idx));

    ParseEngine_destroy(engine);
    Parse_arenaShutdown();
    return 0;
}
