# tree-sitter-odin

[![CI][ci]](https://github.com/tree-sitter-grammars/tree-sitter-odin/actions/workflows/ci.yml)
[![discord][discord]](https://discord.gg/w7nTvsVJhm)
[![matrix][matrix]](https://matrix.to/#/#tree-sitter-chat:matrix.org)
[![crates][crates]](https://crates.io/crates/tree-sitter-odin)
[![npm][npm]](https://www.npmjs.com/package/tree-sitter-odin)
[![pypi][pypi]](https://pypi.org/project/tree-sitter-odin)

[Odin](https://odin-lang.org) grammar for [tree-sitter](https://tree-sitter.github.io)

[ci]: https://img.shields.io/github/actions/workflow/status/tree-sitter-grammars/tree-sitter-odin/ci.yml?logo=github&label=CI
[discord]: https://img.shields.io/discord/1063097320771698699?logo=discord&label=discord
[matrix]: https://img.shields.io/matrix/tree-sitter-chat%3Amatrix.org?logo=matrix&label=matrix
[npm]: https://img.shields.io/npm/v/tree-sitter-odin?logo=npm
[crates]: https://img.shields.io/crates/v/tree-sitter-odin?logo=rust
[pypi]: https://img.shields.io/pypi/v/tree-sitter-odin?logo=pypi&logoColor=ffd242

## Odin correctness branch

This branch extends the Odin grammar with fixed-capacity dynamic arrays,
`#soa_split`, procedure types and literals, counted `#unroll` loops, assembly
templates, triple-quoted strings and newer calling conventions. Generated
sources use ABI 14. Rebuild them with Tree-sitter CLI 0.26.3 after editing
`grammar.js`.

```sh
tree-sitter generate --abi 14
tree-sitter test
tree-sitter parse path/to/example.odin
```

For Emacs on macOS, run the following from this checkout. Adjust the
destination for a custom Emacs directory. Restart Emacs after replacing
a loaded library.

```sh
dest="$HOME/.emacs.d/tree-sitter"
mkdir -p "$dest"
cc -O2 -dynamiclib -Isrc src/parser.c src/scanner.c -o "$dest/odin-new.dylib" &&
  mv "$dest/odin-new.dylib" "$dest/libtree-sitter-odin.dylib"
```

## What editor queries can rely on

- A named procedure is a `procedure_declaration`. Use `(procedure body: (block))`
  for a definition, `(procedure body: (uninitialized))` for a stub and
  `procedure_type` for a signature used as a type.
- Named and inline structs now share `field` nodes. Change queries for
  `(struct_type (struct_member))` to `(struct_type (field))`. Grouped
  identifiers such as `x, y: int` belong to the same field.
- A counted loop has a `for_statement` with an `unroll_directive` child.
  Assembly templates expose parameters, result types, operand groups and
  an `asm_body`. The grammar balances target-specific tokens inside the body.
  Instruction semantics and register validity belong to the compiler.
- A clean parse only establishes syntactic acceptance. Use the corpus to
  check node ownership, fields and expression shape. Type-dependent calls
  and conversions can have the same syntax.

## Coverage

The upstream grammar at d2ca8ef and this fork's starting point f0890f8
differ in how procedure results are parsed. The numbers below compare
f0890f8 with this branch. Each row uses the same files for both parsers.

| Corpus | Files | Initial errors (files) | Remaining |
| --- | ---: | ---: | ---: |
| Odin 709b1cf510 | 3,347 | 195 | 3 |
| Odin 534c79eed | 3,503 | 238 | 5 |
| Additional local projects | 641 | 44 | 4 |

The compiler corpora include base, core, vendor, examples and tests.
At 534c79eed all five remaining files are negative fixtures under
`tests/issues` covering missing operands, ellipsis arguments, invalid
exponents, imaginary literals and invalid constant initializers in control
flow. At 709b1cf510 two are negative fixtures and the third is an extra
closing parenthesis in the ignored intrinsics documentation, fixed upstream.
The additional projects include incomplete editor history, a non-Odin
fixture and two OLS builtin files with placeholder or malformed syntax.

## Reproducing the measurements

Use a C compiler, Python 3 and the Tree-sitter runtime development files
(0.25 locally). Set `ODIN_ROOT` to the compiler checkout. Keep paths,
file contents and order identical across runs. Set `TS_PREFIX` if the runtime
is installed outside `/opt/homebrew`. The benchmark compiles the
parser directly into each executable to keep parser versions isolated.

```sh
set -eu
out=$(mktemp -d)
mkdir "$out/before"
git archive f0890f8 src | tar -xf - -C "$out/before"
find "$ODIN_ROOT/base" "$ODIN_ROOT/core" "$ODIN_ROOT/vendor" \
     "$ODIN_ROOT/examples" "$ODIN_ROOT/tests" -type f -name '*.odin' >"$out/files"
ts_prefix=${TS_PREFIX:-/opt/homebrew}
build_parser() {
    cc -O2 -I"$1/src" test/benchmark.c "$1/src/parser.c" "$1/src/scanner.c" \
       -I"$ts_prefix/include" -L"$ts_prefix/lib" -ltree-sitter -o "$2"
}
build_parser "$out/before" "$out/old"
build_parser . "$out/new"
"$out/old" <"$out/files" >"$out/positions"
for run in 1 2 3; do
    for version in old new; do
        "$out/$version" "$out/positions" <"$out/files" >"$out/$version$run"
    done
done
python3 test/compare.py "$out/old" "$out/new"
VERIFY=1 "$out/new" "$out/positions" <"$out/files" >"$out/verified"
```

The driver times in-memory full parses and one ASCII identifier replacement
near the midpoint of each eligible file. The edit timer includes
`ts_tree_edit` and reparsing with the edited tree. Verification compares
symbols, byte ranges, missing nodes, child counts and field names against a
fresh parse. Exit status 2 indicates a mismatch. Report columns are byte
offset, file size, initial error flag, full and edit milliseconds, equality
flag (checked only with VERIFY) and path.

The table uses the median of three runs per file, then percentiles across
3,136 comparable files from 709b1cf510. It excludes file I/O and editor
fontification. Times are in milliseconds.

| Revision | Full median | Full p95 | Edit median | Edit p95 |
| --- | ---: | ---: | ---: | ---: |
| Starting point f0890f8 | 0.218 | 2.850 | 0.019 | 0.186 |
| Syntax coverage dc1c137 | 0.243 | 3.234 | 0.024 | 0.281 |
| Shared record grammar and scanner 0ead960 | 0.232 | 3.035 | 0.016 | 0.155 |
| Lexer, value-scoping, GLR and scanner pass 6d6cc63 | 0.202 | 2.611 | 0.014 | 0.138 |

Consolidating calling-convention and directive tokens brought `ts_lex` back
below Tree-sitter's 300-state threshold so `parser.c` compiles with full
optimization instead of `optimize off`. Scoping `procedure` and inline `asm`
calls to value positions, resolving compound-literal vs block braces
statically, and trimming the external scanner cut parser states from 19,869
to 14,579 and conflicts from 20 to 9, beating f0890f8 on both full and
incremental parses. Future changes should measure both paths and retain the
negative fixtures. All 3,331 eligible incremental edits in the local
distribution produced the same tree as a fresh parse.
