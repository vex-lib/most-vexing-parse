# Most Vexing Parse (`vex/parse`)

R3 multi-language 4-pillar parsing engine, semantic index, and build-graph emitter for Vexgraph (consumed by `semicolon` and `b`).

```bash
cmake --build build --target parse_test && ./build/parse_test
```

## About

`most-vexing-parse` (`vex/parse/`) is the single parsing, diagnostics, highlighting, and project-graph layer for Vexgraph. Instead of writing 13 separate one-off lexers or maintaining manual makefiles, it splits parsing into **4 lexer families** and **4 analysis pillars**, then emits `b`-compatible build graphs (`.b/graph.json` or `.smc/.b/graph.json`) and `compile_commands.json` directly from the resolved project index.

## Architecture

### 4 Analysis Pillars

| Pillar | Directory | Responsibility |
| :--- | :--- | :--- |
| 1. Metadata & Graph | `metadata/` | Global `ParseProjectIndex` (directories, files, symbols, cross-file usages, go-to-definition) plus `ParseGraph_emitBGraph` and `ParseGraph_emitCompileCommands` |
| 2. Sequencing | `sequence/` | Per-file `VarSequence` tracking variable declarations, reads, writes, releases, and memory safety faults (double-free, use-after-free, uninitialized read) |
| 3. Grammar | `grammar/` | 4-tier `GrammarReport` separating hard compile blockers (`HARD_COMPILE`), runtime misbehavior (`HARD_BEHAVIOR`), prose/idiom suggestions (`SUGGESTIVE`), and naming/spelling metadata (`PROSE_GRAMMAR`) |
| 4. Highlighting | `highlight/` | `HighlightStream` of language-neutral byte spans (`KEYWORD`, `TYPE`, `FUNCTION`, `VARIABLE`, `STRING`, `NUMBER`, `COMMENT`, `DOC_COMMENT`, `PREPROCESSOR`, `ANNOTATION`, `TAG`, `DIFF_*`) |

### 4 Lexer Families & 13 Adapters

- **`lexer/bracket/` (`BracketLexer`)**: Declarative `BracketLangSpec` driving C, C++, Objective-C, C#, Java, and Rust.
- **`lexer/tab/` (`TabLexer`)**: Indentation-driven lexer for Python, Visual Basic, and YAML.
- **`lexer/markup/` (`MarkupLexer`)**: Tag/attribute lexer for HTML and XML.
- **`lexer/document/` (`DocumentLexer`)**: Structured document lexer for Markdown and unified Diffs.

Every language adapter lives in its own `adapters/<lang>/` folder and registers into `ParseEngine` via `ParseEngine_registerBuiltinAdapters`.

## Collaboration with `b` and `semicolon`

1. `semicolon` scans a workspace directory through `ParseEngine` (updating highlights, 4-tier grammar warnings, and variable sequencing live on edit).
2. `ParseGraph_emitBGraph(index, ".smc/.b/graph.json")` derives build targets, entry points (`main` as `exe`, libraries as `lib`/`jar`), `-iquote` include directories, and cross-unit link dependencies directly from `ParseProjectIndex`.
3. `b graph build` / `b graph run` auto-discovers `.smc/.b/graph.json` (or `.b/graph.json`), compiles units through each language's `Adapter.compileUnit` / `Adapter.packTarget`, and invalidates cached objects whenever a source file or any transitive local `#include "..."` header changes.

## Build and test

Built as `vex_parse` in the workspace root `CMakeLists.txt`:

```bash
cmake --build build --target parse_test && ./build/parse_test
```

## Scope and Limitations

- **Consumer-owned presentation**: Emits byte spans, diagnostic tiers, and symbol offsets only; terminal/GUI color palettes and rendering live in `semicolon` and `determinant`.
- **Single-pass structural lexing**: Does not run a full C preprocessor or macro expander; macro-heavy conditional compilation is analyzed lexically.
- **No direct compiler invocation**: `parse` emits `graph.json` and `compile_commands.json`; executing compilers and packers is owned exclusively by `b`.
