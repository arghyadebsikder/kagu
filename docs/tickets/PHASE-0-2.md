# Tickets — Phase 0 to 2

Setup, foundation utilities, lexer.

Each ticket has: dependencies, a prompt you can paste into a coding agent, acceptance criteria, and manual test steps you run yourself.

**Rule: a ticket is not done until you have run the manual test with your own hands and seen the expected output.**

---

## Phase 0 — Setup

### T-001 — Repository skeleton and build scripts

**Depends on:** nothing
**Files:** `Makefile`, `scripts/build_native.sh`, `scripts/build_wasm.sh`, `compiler/cli/main.c`, `.gitignore`, all directories

**Prompt:**
> Create the BNLang repository skeleton exactly as described in AGENTS.md "Repository layout". Create empty placeholder headers in `compiler/include/` and empty `.c` files in `compiler/src/` for: lexer, parser, ast, semantic, codegen, interp, symtab, error, strbuf, keywords, messages, json_out.
>
> Write `compiler/cli/main.c` as a stub that parses these flags: `--tokens`, `--ast`, `--run`, `--json`, and a filename. For now it should just read the file into a string and print its length, so we can verify the build works end to end.
>
> Write `scripts/build_native.sh` using: `gcc -std=c11 -Wall -Wextra -g -Icompiler/include compiler/src/*.c compiler/api/*.c compiler/cli/main.c -o build/bnlangc`. Make it create `build/` if missing and exit non-zero on failure.
>
> Write `scripts/build_wasm.sh` with the emcc command from the TRD section 9.2. It should print a clear message and exit 1 if `emcc` is not on PATH.
>
> `.gitignore` should exclude `build/`, `node_modules/`, `*.o`.

**Acceptance criteria:**
- [ ] `./scripts/build_native.sh` produces `build/bnlangc` with zero warnings
- [ ] Every directory in the layout exists
- [ ] `build/` is gitignored

**Manual test:**
```bash
./scripts/build_native.sh
echo 'dekhao("test");' > /tmp/a.bnl
./build/bnlangc /tmp/a.bnl
```
Expected: prints a character count, exit code 0. No compiler warnings anywhere in the build output.

```bash
./scripts/build_wasm.sh
```
Expected: either builds, or prints a clear "emcc not found" message. It must not print a raw shell error.

---

### T-002 — Emscripten + Hermes spike ⚠️ CRITICAL, DO THIS FIRST

**Depends on:** T-001
**Files:** `spike/hello.c`, `spike/build.sh`, `spike/RNTest/`

This ticket exists to find out, in week one, whether the whole architecture works. Do not write the lexer before this passes.

**Prompt:**
> Create a minimal spike to prove that Emscripten output runs inside React Native's Hermes engine.
>
> 1. Write `spike/hello.c` with one exported function:
> ```c
> #ifdef __EMSCRIPTEN__
>   #include <emscripten/emscripten.h>
> #else
>   #define EMSCRIPTEN_KEEPALIVE
> #endif
> #include <stdlib.h>
> #include <string.h>
> #include <stdio.h>
>
> EMSCRIPTEN_KEEPALIVE char *spike_echo(const char *input) {
>     char *out = malloc(strlen(input) + 64);
>     sprintf(out, "{\"ok\":true,\"echo\":\"%s\",\"len\":%zu}", input, strlen(input));
>     return out;
> }
> EMSCRIPTEN_KEEPALIVE void spike_free(char *p) { free(p); }
> ```
> 2. Write `spike/build.sh` with the emcc flags from TRD 9.2, exporting `_spike_echo` and `_spike_free`.
> 3. Create a blank React Native app in `spike/RNTest/`, copy `hello.js` into it, and write a screen with a TextInput and a button that calls the function and shows the returned JSON.

**Acceptance criteria:**
- [ ] `spike/build.sh` produces `spike/hello.js`
- [ ] Node can load it and call `spike_echo`
- [ ] The React Native app on a real Android device shows the JSON result
- [ ] No `eval` or `new Function` appears in the generated JS (`grep -c "new Function" spike/hello.js` returns 0)

**Manual test:**
```bash
cd spike && ./build.sh
grep -c "new Function\|eval(" hello.js     # must be 0
node -e "
require('./hello.js')().then(m => {
  const f = m.cwrap('spike_echo','number',['string']);
  const p = f('hello');
  console.log(m.UTF8ToString(p));
  m._spike_free(p);
});"
```
Expected: `{"ok":true,"echo":"hello","len":5}`

Then on device:
```bash
cd spike/RNTest && npx react-native run-android
```
Type `hello` in the box, tap the button. Expected: the same JSON appears on screen.

**If this fails:** stop and switch to the hidden-WebView fallback in TRD 9.2 before writing any compiler code. Finding this out in week 1 costs a day. Finding it out in week 8 costs the project.

---

## Phase 1 — Foundation

### T-010 — String buffer

**Depends on:** T-001
**Files:** `compiler/include/strbuf.h`, `compiler/src/strbuf.c`

**Prompt:**
> Implement a growable string buffer in C11.
> ```c
> typedef struct { char *data; size_t len, cap; } StrBuf;
> void  sb_init(StrBuf *b);
> void  sb_append(StrBuf *b, const char *s);
> void  sb_append_char(StrBuf *b, char c);
> void  sb_appendf(StrBuf *b, const char *fmt, ...);
> void  sb_append_escaped(StrBuf *b, const char *s);
> void  sb_indent(StrBuf *b, int level);   /* 4 spaces per level */
> char *sb_take(StrBuf *b);                /* transfer ownership, caller frees */
> void  sb_free(StrBuf *b);
> ```
> Capacity doubles on growth, starting at 256. `sb_append_escaped` escapes for JSON: `"`, `\`, newline, tab, carriage return, and control characters below 0x20 as `\u00XX`. `sb_appendf` uses `vsnprintf` twice, first to measure. After `sb_take` the buffer is reset to empty and must be safe to reuse.

**Acceptance criteria:**
- [ ] Handles a 1 MB append without corruption
- [ ] `sb_take` then `sb_append` works without crashing
- [ ] No leaks under valgrind

**Manual test:** write `tests/unit/test_strbuf.c` and build it standalone.
```bash
gcc -std=c11 -Wall -Wextra -Icompiler/include compiler/src/strbuf.c tests/unit/test_strbuf.c -o /tmp/tsb
valgrind --leak-check=full /tmp/tsb
```
Expected: all assertions pass, `0 errors from 0 contexts`, no leaks.

Check escaping by hand:
```
input:  he said "hi"\n
output: he said \"hi\"\\n
```

---

### T-011 — Error list

**Depends on:** T-010
**Files:** `compiler/include/error.h`, `compiler/src/error.c`

**Prompt:**
> Implement the error collection module from TRD section 6.
> ```c
> typedef enum { E_LEXICAL, E_SYNTAX, E_SEMANTIC, E_RUNTIME } ErrorKind;
> typedef struct {
>     ErrorKind kind; int line, col;
>     char *message; char *suggestion;   /* both owned, suggestion may be NULL */
> } CompileError;
> typedef struct { CompileError *items; int count, cap; } ErrorList;
>
> void err_init(ErrorList *e);
> void err_add(ErrorList *e, ErrorKind k, int line, int col, const char *msg);
> void err_add_hint(ErrorList *e, ErrorKind k, int line, int col,
>                   const char *msg, const char *suggestion);
> void err_addf(ErrorList *e, ErrorKind k, int line, int col, const char *fmt, ...);
> void err_sort(ErrorList *e);           /* by line, then col */
> void err_free(ErrorList *e);
> ```
> Messages are copied, not referenced. Cap the list at 50 errors; after that, silently ignore further additions so a broken file cannot produce thousands of messages.

**Acceptance criteria:**
- [ ] Errors are stored in order and sortable by position
- [ ] The 51st error is dropped without crashing
- [ ] All strings freed by `err_free`

**Manual test:**
```bash
gcc -std=c11 -Wall -Wextra -Icompiler/include compiler/src/strbuf.c compiler/src/error.c tests/unit/test_error.c -o /tmp/terr
valgrind --leak-check=full /tmp/terr
```
Add 60 errors in the test, assert `count == 50`. Expected: no leaks, assertions pass.

---

### T-012 — Keyword table with aliases and suggestions

**Depends on:** T-010
**Files:** `compiler/include/keywords.h`, `compiler/src/keywords.c`, `docs/keywords.md`

**Prompt:**
> Implement the keyword lookup from TRD section 3.2.
> ```c
> TokenType   keyword_lookup(const char *word);          /* T_IDENT if not a keyword */
> const char *keyword_suggest(const char *word);         /* NULL if nothing close */
> const char *keyword_to_c(TokenType t);
> int         levenshtein(const char *a, const char *b);
> ```
> `keyword_lookup` checks a flat table of `{ text, TokenType }`, including all spelling aliases listed in `docs/keywords.md`. Comparison is case-sensitive (the language is lowercase).
>
> `keyword_suggest` computes Levenshtein distance against every canonical keyword and returns the closest one if the distance is 1 or 2 and the word is at least 3 characters long. Return NULL otherwise. Use the standard dynamic-programming implementation with two rolling rows.
>
> Also write `docs/keywords.md` as the single source of truth: a table of canonical keyword, accepted aliases, C equivalent, token type.

**Acceptance criteria:**
- [ ] Every canonical keyword and alias resolves to the right token type
- [ ] `jdi` suggests `jodi`; `xyz` suggests nothing; `if` suggests nothing
- [ ] `docs/keywords.md` matches the table in `keywords.c` exactly

**Manual test:**
```bash
gcc -std=c11 -Wall -Wextra -Icompiler/include compiler/src/keywords.c tests/unit/test_keywords.c -o /tmp/tkw
/tmp/tkw
```
Check these by hand:

| Input | Expected |
|---|---|
| `jodi` | T_IF |
| `zodi` | T_IF |
| `shongkha` | T_TYPE_INT |
| `songkha` | T_TYPE_INT |
| `total` | T_IDENT, no suggestion |
| `jdi` | T_IDENT, suggests `jodi` |
| `dekhaoo` | T_IDENT, suggests `dekhao` |
| `x` | T_IDENT, no suggestion (too short) |

Also open `docs/keywords.md` and compare it line by line against the table in the source. They drift easily.

---

## Phase 2 — Lexer

### T-020 — Token type and lexer core

**Depends on:** T-011, T-012
**Files:** `compiler/include/token.h`, `compiler/include/lexer.h`, `compiler/src/lexer.c`

**Prompt:**
> Define the `Token` struct and `TokenType` enum from TRD 4.1, then implement the lexer skeleton: init, `advance`, `peek`, `peek_next`, `at_end`, `match`, and `make_token`, plus whitespace and `//` comment skipping.
>
> Track `line` and `col` accurately. `col` resets to 1 on each newline and points at the first character of the lexeme.
>
> Main entry:
> ```c
> Token *lexer_scan(const char *src, int *out_count, ErrorList *errors);
> void   tokens_free(Token *tokens, int count);
> ```
> The final token in the array is always `T_EOF`. Unknown characters produce an E_LEXICAL error and are skipped, so scanning continues and multiple errors can be reported.

**Acceptance criteria:**
- [ ] Empty input yields exactly one `T_EOF` token
- [ ] Line and column numbers are correct across multi-line input
- [ ] An unknown character does not abort scanning

**Manual test:** after T-023, use `--tokens`. For now write a small unit test that scans `"{ }\n( )"` and asserts positions:

| Token | line | col |
|---|---|---|
| `{` | 1 | 1 |
| `}` | 1 | 3 |
| `(` | 2 | 1 |
| `)` | 2 | 3 |

Off-by-one errors in `col` are common. Check them now, not later, because every error message depends on this.

---

### T-021 — Lexer: numbers, strings, comments

**Depends on:** T-020
**Files:** `compiler/src/lexer.c`

**Prompt:**
> Add literal scanning to the lexer.
>
> Numbers: one or more digits, optionally followed by `.` and one or more digits. `3.` and `.5` are errors with a clear message. Store the value in `token.literal.num`. Emit `T_NUMBER`.
>
> Strings: double quotes only. Support escapes `\n`, `\t`, `\"`, `\\`. Any other backslash sequence is an error. An unterminated string is an error reported at the opening quote with message `Line N: string er ses e " nai.`. Store the decoded value in `token.literal.str`. Emit `T_STRING`.
>
> Comments: `//` to end of line, skipped entirely but the line counter still advances.

**Acceptance criteria:**
- [ ] `3.14` parses to 3.14, `42` parses to 42
- [ ] `3.` and `.5` produce errors, not crashes
- [ ] `"a\nb"` decodes to a 3-character string with a real newline
- [ ] Unterminated string reports at the opening quote's line

**Manual test:**
```bash
cat > /tmp/lex.bnl <<'EOF'
// comment line
shongkha a = 42;
doshomik b = 3.14;
lekha c = "hello\nworld";
lekha d = "unterminated
EOF
./build/bnlangc --tokens /tmp/lex.bnl
```
Expected: comment produces no token; `42` is T_NUMBER; `3.14` is T_NUMBER; the `hello\nworld` string shows a real newline when printed; one error for the unterminated string on line 5 and **nothing after it crashes**.

---

### T-022 — Lexer: identifiers, keywords, suggestions

**Depends on:** T-021
**Files:** `compiler/src/lexer.c`

**Prompt:**
> Add identifier scanning: `[a-zA-Z_][a-zA-Z0-9_]*`. After scanning, call `keyword_lookup`. If it returns `T_IDENT`, keep it as an identifier — do **not** call `keyword_suggest` here, because most identifiers are legitimate variable names. Suggestions are attached later in semantic analysis when we know the name was never declared.
>
> Also add all operator and punctuation tokens: `+ - * / % = == != < <= > >= && || ! ( ) { } ; ,`. Use maximal munch: `==` must not lex as two `=`.

**Acceptance criteria:**
- [ ] `jodi` lexes as T_IF, `jodix` lexes as T_IDENT
- [ ] `>=` is one token, `> =` is two
- [ ] `&&` is one token, `&` alone is an error
- [ ] Aliases from `docs/keywords.md` all resolve

**Manual test:**
```bash
cat > /tmp/ops.bnl <<'EOF'
a >= b
a > = b
a == b
a = b
a && b
a & b
EOF
./build/bnlangc --tokens /tmp/ops.bnl
```
Expected: line 1 gives one T_GE. Line 2 gives T_GT then T_ASSIGN. Line 5 gives one T_AND. Line 6 gives an error for the single `&`, and scanning continues to EOF.

---

### T-023 — CLI token dump

**Depends on:** T-022
**Files:** `compiler/cli/main.c`

**Prompt:**
> Implement `--tokens` in the CLI. Read the file, run `lexer_scan`, print one token per line in this format:
> ```
> 1:1    T_TYPE_INT      shongkha
> 1:10   T_IDENT         x
> 1:12   T_ASSIGN        =
> 1:14   T_NUMBER        5          (5.000000)
> ```
> Then print any errors:
> ```
> --- errors (1) ---
> Line 4: ";" missing.
> ```
> Exit code 0 if no errors, 1 if there were errors. This is the first place `printf` is allowed.

**Acceptance criteria:**
- [ ] Columns line up
- [ ] Literal values shown for numbers and strings
- [ ] Exit code reflects error state

**Manual test:**
```bash
./build/bnlangc --tokens tests/cases/001_hello.bnl
echo "exit=$?"
```
Expected: readable aligned output, `exit=0`.

```bash
echo 'shongkha x = @;' > /tmp/bad.bnl
./build/bnlangc --tokens /tmp/bad.bnl
echo "exit=$?"
```
Expected: tokens printed up to the error, one lexical error listed, `exit=1`.

**Now run valgrind** — this is the first end-to-end path:
```bash
valgrind --leak-check=full ./build/bnlangc --tokens tests/cases/001_hello.bnl
```
Expected: `All heap blocks were freed`. If not, fix `tokens_free` before moving on. Leaks are far cheaper to fix now than after the parser exists.
