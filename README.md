# language

R3 syntax, styling, lexical adapter, and project-index layer for Vexgraph (consumed by `semicolon`).

```bash
python3 tests/language/run.py
python3 tests/semicolon/editor/run.py
```

## About

`language` defines the language-neutral document, token, styling, syntax, and index contracts used by editor hosts. Its long-term design loads per-language grammars as hot-swappable dylibs via `hotcwap` so adding a language never rebuilds the IDE; today it implements the core value/document/index contracts and a direct C23 lexical adapter statically linked by `semicolon`.

## Features

- **Document and token values (`document/`, `token/`, `semantic/`)**: Immutable revisioned text snapshots, byte-to-line/UTF position indexes, `SourceRange`, `Token`, `Symbol`, and `Reference`.
- **Styling and diagnostics**: `BoundedText`, `TextStyle` (inherited colors, text attributes, independently colored underline/squiggle/strike), `StyleKeyRegistry`, `SyntaxRole`, `SyntaxSpan`, and `Diagnostic`.
- **Engine and registry (`lang/`, `syntax/`)**: Callback lexer adapter contract, explicit language-ID registry, and snapshot-bound `TokenStream` validation.
- **Project model and index (`project/`, `index/`)**: Caller-fed file inventory, language configuration, build targets, versioned per-file symbol/reference staging, and transitive invalidation over caller-supplied dependency edges.
- **Adapters (`adapters/c23/`, `adapters/c/`, `adapters/diff/`)**:
  - `C23Lexer`: strict C23 lexical span producer registered as `c23`.
  - `C23Highlights`: conservative lexical role refinement (types, functions, variables/members, macros/constants, `#include <...>` headers, regular vs doc comments).
  - `C23InlayHints`: same-snapshot parameter-name labels for simple direct calls.
  - Unified-diff line classifier (`adapters/diff/`).

## Build and test

From the `worktree/` root:

```bash
python3 tests/language/run.py
python3 tests/semicolon/editor/run.py
```

Owner tests compile under strict C23 (`-Wall -Wextra -Werror`) in both normal and ASan/UBSan modes on macOS arm64.

## Future

- Register a standalone umbrella build target in `./tools/b`.
- Add filesystem project discovery, a full C23 parser/AST, semantic resolution, and an automatic invalidation scheduler.
- Finalize the hot-swappable grammar dylib ABI (`hotcwap` integration) and add LSP transport.

## Scope and Limitations

- **Lexical only**: `C23Lexer` and `C23Highlights` do not parse, expand macros, or resolve cross-file symbols; `C23InlayHints` covers only simple same-snapshot direct calls.
- **No filesystem discovery or LSP**: `project/` and `index/` accept caller-fed inventories and dependency edges only.
- **No umbrella build target yet**: Verified through local owner test runners on macOS arm64; non-macOS platforms are unproven.
- **Consumer-owned presentation**: Emits syntax roles and byte anchors only; color themes and rendering stay in the host (`semicolon` / `determinant`).
