# AGENTS.md

Instructions for any AI coding agent working in this repository (Claude Code, Cursor, Codex, etc.).

Read this file fully before writing code. Read `docs/grammar.ebnf` and `docs/keywords.md` before touching the lexer or parser.

---

## What this project is

BNLang is a source-to-source compiler. It reads a small programming language whose keywords are Bangalish (Bangla written in English letters) and emits standard C source code. The compiler is written in C, compiled to JavaScript with Emscripten, and runs inside a React Native app.

This is a **university Compiler Design course project**. That has consequences for how you write code:

- The author must be able to explain every line in an oral exam. Write plain, readable C. No clever tricks.
- Standard textbook techniques are preferred over optimal ones. A hand-written recursive-descent parser is correct here even though a parser generator would be less work.
- Comments should explain *why*, and should name the technique (`/* panic-mode recovery: skip to a statement boundary */`).

---

## Hard rules

These are not style preferences. Breaking any of them breaks the build or the product.

1. **No `printf` in `compiler/src/`.** All output goes into a `StrBuf`. All errors go into an `ErrorList`. Under Emscripten, stdout is invisible to the app. The only file allowed to print is `compiler/cli/main.c`.

2. **No file I/O in `compiler/src/` or `compiler/api/`.** The compiler takes a string and returns a string. Reading files happens only in the CLI.

3. **Reset all global and static state at the top of `bnlang_compile()`.** This function runs many times in one app session. Leftover state causes bugs that take hours to find. If you add a new global, add its reset to `reset_all()` in the same commit.

4. **Every `malloc` has a matching `free` path.** AST nodes go through the arena (`node_new`), so they are freed in one loop. Anything outside the arena you free yourself.

5. **Never use `eval`, `new Function`, or WebAssembly in the JS layer.** React Native's Hermes engine blocks all three. The Emscripten build uses `-s WASM=0 -s DYNAMIC_EXECUTION=0` for this reason. Do not change those flags. Additionally, Metro Bundler crashes if it sees Node.js `fs` module imports. Emscripten must be run with `-s ENVIRONMENT=web` to prevent generating `require('node:fs')`.

6. **No new dependencies without asking.** The compiler is plain C11 with the standard library onlsy. No lex, no yacc, no external parser library.

7. **`compiler/src/` must not include any Emscripten header.** Only `compiler/api/bnlang_api.c` may, and it must be guarded:
   ```c
   #ifdef __EMSCRIPTEN__
     #include <emscripten/emscripten.h>
   #else
     #define EMSCRIPTEN_KEEPALIVE
   #endif
   ```

8. **Keep `compiler/src/json_out.c` and `app/src/types.ts` in sync.** If you change the result JSON, change both in the same commit. Both files carry a comment pointing at the other.

---

## Build and test commands

```bash
# native build (use this for all development)
./scripts/build_native.sh          # -> build/bnlangc

# run the compiler on one file
./build/bnlangc file.bnl           # print generated C
./build/bnlangc --tokens file.bnl  # print token list
./build/bnlangc --ast file.bnl     # print AST
./build/bnlangc --run file.bnl     # interpret and print output
./build/bnlangc --json file.bnl    # print the JSON result

# test suite
./tests/run_tests.sh               # golden-file tests, native build
node tests/run_tests.js            # same cases through the Emscripten build

# emscripten build
./scripts/build_wasm.sh            # -> build/bnlang.js

# memory
valgrind --leak-check=full ./build/bnlangc tests/cases/001_hello.bnl
```

**Always develop against the native build.** Rebuilding the app to test a parser change wastes hours. The native CLI gives you `gdb` and `valgrind` too.

---

## Definition of done

A ticket is not finished until all of these are true:

- [ ] Code compiles with `-Wall -Wextra` and **zero warnings**
- [ ] `./tests/run_tests.sh` passes with no regressions
- [ ] At least one new test case added under `tests/cases/` or `tests/errors/`
- [ ] `valgrind` reports no leaks on the new test case
- [ ] The manual test steps in the ticket were actually run, and the output matched
- [ ] `docs/` updated if the grammar, keywords, or JSON schema changed

Do not mark a ticket done because the code looks right. Run the manual test.

---

## Code style

```c
/* Types: PascalCase */
typedef struct { ... } TokenType;

/* Functions: snake_case, prefixed by module */
static Token lexer_scan_number(Lexer *l);
void         parser_init(Parser *p, Token *tokens, int count);

/* Static for anything not in the header */
static void synchronize(Parser *p);

/* Struct fields: snake_case */
int  line;
char *lexeme;
```

- 4 spaces, no tabs.
- Braces on the same line.
- One module per file. `lexer.c` does lexing only.
- Function names in `parser.c` mirror the EBNF rule names exactly (`parse_comparison`, `parse_unary`). This is intentional and makes the code defensible in the viva. Do not rename them.
- Keep functions under about 60 lines. If a parser function grows past that, the grammar rule probably needs splitting.

---

## Error message rules

Error messages are shown to a first-year student with weak English. They are part of the product, not debug output.

**Format:** `Line <n>: <what is wrong in Bangalish>.`
**Optional suggestion:** `<what to do about it in Bangalish>.`

Good:
```
Line 4: ";" missing.
Line ses korte semicolon (;) dao.
```

Bad:
```
Parse error: expected T_SEMICOLON, got T_RBRACE at 4:18
```

Rules:
- Always include the line number.
- Name the actual symbol in quotes so the student can search for it.
- Never print internal token type names (`T_SEMICOLON`) to the user.
- When you can suggest a fix, do.
- Keep messages under about 12 words.

Keep every user-facing string in `compiler/src/messages.c` so they can be reviewed in one place.

---

## What to do when the spec is unclear

Stop and ask. Do not invent language features.

Specifically, do **not** add without being asked:
- arrays, pointers, structs
- `switch`, `do-while`, `goto`
- string concatenation with `+`
- type inference / `var`-style declarations
- standard library functions beyond `printf` and `scanf`

Scope creep is the main risk to this project's deadline. v1 scope is fixed in the PRD.

---

## Repository layout

```
compiler/include/   headers
compiler/src/       compiler phases (no printf, no file I/O, no Emscripten)
compiler/api/       bnlang_compile / bnlang_free
compiler/cli/       development CLI (the only place printf is allowed)
tests/cases/        NNN_name.bnl + NNN_name.expected.c
tests/errors/       eNN_name.bnl + eNN_name.expected.txt
scripts/            build scripts
app/                React Native app
web/                browser version (also the backup demo)
docs/               grammar, keywords, architecture, report
```

---

## Commit messages

```
lexer: add alias table for keyword spelling variants
parser: panic-mode recovery on statement boundaries
codegen: synthesise printf format string from argument types
fix: reset symbol table between compiles
test: add error cases for missing semicolon
```

One ticket per commit where possible. Reference the ticket ID in the body.

---

## Things that will waste your time if you forget them

- Hermes does not support WebAssembly. The Emscripten build must be plain JS.
- The compiler is called repeatedly in one process. Globals must be reset.
- `nao(x)` for a string variable does **not** take `&`. `scanf("%s", name)`, not `&name`.
- The parser must not stop at the first error. Panic-mode recovery is a requirement, not a nice-to-have.
- Android keyboards hide `{ } ; ( )`. The editor needs a symbol toolbar or the app is unusable.
