# tree-sitter-odin

[Odin](https://odin-lang.org) grammar for [tree-sitter](https://tree-sitter.github.io).

Companion Emacs mode: [cpoile/odin-ts-mode](https://github.com/cpoile/odin-ts-mode).

## Overview

- Extends upstream Odin coverage with fixed-capacity dynamic arrays
  (`[dynamic; N]T`), `#soa_split`, procedure types and literals, counted
  `#unroll` loops, inline `asm` templates (`asm_body`, `asm_operands`),
  triple-quoted strings, `**` / `%%=`, and newer calling conventions.
- Unifies named and inline struct fields under `field`, separates
  `procedure_declaration` (`body: (block)` / `body: (uninitialized)`) from
  `procedure_type`, and keeps `ts_lex` under Tree-sitter's 300-state `-O2`
  threshold.
- See `queries/highlights.scm`, `queries/indents.scm`, and `queries/locals.scm`
  for query examples.

## Build and test

Generated sources are checked in (Tree-sitter CLI 0.26.3, ABI 14). After
editing `grammar.js`, regenerate with `--abi 14` and commit `src/` with it.

```sh
tree-sitter generate --abi 14
tree-sitter test
```

Build and install the shared library for Emacs on macOS (on Linux, use
`-shared -fPIC` and `.so`):

```sh
dest="$HOME/.emacs.d/tree-sitter"
mkdir -p "$dest"
cc -O2 -dynamiclib -Isrc src/parser.c src/scanner.c -o "$dest/libtree-sitter-odin.dylib"
```

## Coverage

Compared against the fork base (`f0890f8`) across the Odin compiler repository
(`base`, `core`, `vendor`, `examples`, `tests`):

| Corpus | Files | Errors (`f0890f8`) | Remaining (`master`) |
| --- | ---: | ---: | ---: |
| Odin `709b1cf510` | 3,347 | 195 | 3* |
| Odin `534c79eed` | 3,503 | 238 | 5* |

\*Remaining files are negative test fixtures under `tests/issues` (or an
upstream-fixed doc syntax typo in `709b1cf510`).

## Benchmarks

`test/benchmark.c` and `test/compare.py` time in-memory full parses and midpoint
single-character incremental edits (`VERIFY=1` checks that every incremental
reparse matches a fresh parse — 0 mismatches across 3,331 eligible files):

```sh
cc -O2 -Isrc test/benchmark.c src/parser.c src/scanner.c \
  $(pkg-config --cflags --libs tree-sitter) -o bench_odin
find "$ODIN_ROOT" -name '*.odin' | VERIFY=1 ./bench_odin > run1.txt
```

Interleaved 3-pass medians across 3,136 comparable files from Odin `709b1cf510`
(`cc -O2` on macOS arm64, milliseconds):

| Revision | Full p50 | Full p95 | Edit p50 | Edit p95 |
| --- | ---: | ---: | ---: | ---: |
| Fork base (`f0890f8`) | 0.218 | 2.850 | 0.019 | 0.186 |
| Syntax coverage (`dc1c137`) | 0.243 | 3.234 | 0.024 | 0.281 |
| Shared record grammar & scanner (`0ead960`) | 0.232 | 3.035 | 0.016 | 0.155 |
| Current (`master`) | **0.202** | **2.611** | **0.014** | **0.138** |
