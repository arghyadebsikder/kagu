# Tickets — Phase 5 to 7

Semantic analysis, interpreter, Emscripten packaging.

---

## Phase 5 — Semantic analysis

### T-050 — Symbol table with scopes

**Depends on:** T-044
**Files:** `compiler/include/symtab.h`, `compiler/src/symtab.c`

**Prompt:**
> Implement a scoped symbol table.
> ```c
> typedef struct {
>     char *name; DataType type;
>     int is_function, param_count, declared_line;
>     DataType *param_types;
> } Symbol;
>
> void    st_init(void);
> void    st_free(void);
> void    st_push_scope(void);
> void    st_pop_scope(void);
> int     st_declare(const char *name, DataType t, int line);   /* 0 if already in current scope */
> Symbol *st_lookup(const char *name);          /* searches inner to outer, NULL if absent */
> Symbol *st_lookup_current(const char *name);  /* current scope only */
> ```
> Array of scopes, each an array of `Symbol`. Linear search is fine at this size — do not add a hash table, it is unnecessary complexity for a program of a few hundred lines.
>
> The table is global state. Add `st_init`/`st_free` to `reset_all()` per AGENTS.md rule 3.

**Acceptance criteria:**
- [ ] Inner scope shadows outer correctly
- [ ] `st_pop_scope` frees the scope's symbols
- [ ] Redeclaration in the same scope returns 0; in a nested scope it succeeds

**Manual test:** unit test that pushes 3 scopes, declares `x` in each, looks it up at each level, pops back, and confirms the outer `x` is visible again.
```bash
valgrind --leak-check=full /tmp/tsym
```
Expected: assertions pass, no leaks. Then push and pop 1000 scopes in a loop to confirm no growth.

---

### T-051 — Scope resolution: undeclared and redeclared

**Depends on:** T-050
**Files:** `compiler/include/semantic.h`, `compiler/src/semantic.c`, `compiler/src/messages.c`

**Prompt:**
> Implement the semantic walker. Push a scope on entering a block or function body, pop on leaving.
>
> Two checks in this ticket:
> - **Undeclared variable.** `Line N: "total" declare kora hoy nai.` When the name is close to a keyword (use `keyword_suggest` from T-012), add the suggestion `Tumi ki "jodi" bolte cheyecho?`
> - **Redeclaration in the same scope.** `Line N: "x" agei declare kora hoyeche (line M).` Include the original line — a student needs to know where the first one was.
>
> Function declarations go into the global scope and are collected in a **first pass** before walking bodies, so a function can call another declared later in the file.
>
> Put every user-facing string in `compiler/src/messages.c`.

**Acceptance criteria:**
- [ ] Undeclared use reports with the correct line
- [ ] Redeclaration reports both lines
- [ ] A misspelled keyword used as a statement gets a suggestion
- [ ] Forward function calls work

**Manual test:**
```bash
cat > /tmp/sem1.bnl <<'EOF'
shongkha x = 5;
shongkha x = 6;
dekhao(total);
kaj shongkha a() { ferot b(); }
kaj shongkha b() { ferot 1; }
{
    shongkha x = 7;
    dekhao(x);
}
EOF
./build/bnlangc /tmp/sem1.bnl
```
Expected exactly 2 errors: redeclaration on line 2 mentioning line 1, and undeclared `total` on line 3. Lines 4-5 must **not** error (forward reference). Line 7 must **not** error (new scope).

Read the messages out loud. If a first-year student would not understand them, rewrite them now.

---

### T-052 — Type checking

**Depends on:** T-051
**Files:** `compiler/src/semantic.c`

**Prompt:**
> Fill `node->inferred` for every expression node while walking, and check types.
>
> Rules for v1:
> - `shongkha` and `doshomik` mix freely; the result is `doshomik` if either side is.
> - `lekha` does not combine with numbers under any operator.
> - Assigning `lekha` to a numeric variable, or the reverse, is an error: `Line N: shongkha-te lekha rakha jabe na.`
> - Comparison operators require both sides numeric or both string; result is int.
> - `&&`, `||`, `!` require numeric operands.
> - A non-comparison expression used as a condition is a warning-level error: `Line N: jodi() er bhitore tulona (comparison) lagbe.`
>
> `inferred` must be filled before codegen runs, because T-043's format string synthesis depends on it. After this ticket, remove the "default identifiers to int" fallback from codegen.

**Acceptance criteria:**
- [ ] `int + float` infers float
- [ ] `string + int` errors
- [ ] `dekhao` now emits `%.2f` for a float variable, not `%d`
- [ ] All existing tests still pass

**Manual test:**
```bash
cat > /tmp/types.bnl <<'EOF'
shongkha a = 5;
doshomik b = 2.5;
lekha s = "hi";
doshomik c = a + b;
shongkha d = s;
dekhao(b);
EOF
./build/bnlangc /tmp/types.bnl
```
Expected: 1 error on line 5. Line 4 must be fine. In the generated C, line 6 must emit `printf("%.2f", b)` — **not** `%d`. This is the check that proves T-043 and T-052 are wired together.

Then rerun the full suite:
```bash
./tests/run_tests.sh
```
Some `.expected.c` files will now change because floats print differently. Review each diff by hand before updating.

---

### T-053 — Function checks

**Depends on:** T-052
**Files:** `compiler/src/semantic.c`

**Prompt:**
> Add checks:
> - **Wrong argument count.** `Line N: "jog" e 2 ta argument lage, tumi 3 ta diyecho.`
> - **Argument type mismatch.** `Line N: "jog" er 1 number argument e shongkha lagbe.`
> - **Calling an undefined function.** `Line N: "jgo" naame kono kaj nai.` with a suggestion if a declared function name is within edit distance 2.
> - **Missing return.** If a function body has no reachable `ferot`, report `Line N: "jog" theke kichu ferot dewa hoy nai.` Use a simple check: does the last statement of the body, or every branch of a trailing if/else, return.
> - **`ferot` at top level** (outside any function) is an error.

**Acceptance criteria:**
- [ ] All four checks fire with correct line numbers
- [ ] A function ending in `if/else` where both branches return is accepted
- [ ] Misspelled function name gets a suggestion

**Manual test:**
```bash
cat > /tmp/fn.bnl <<'EOF'
kaj shongkha jog(shongkha a, shongkha b) { ferot a + b; }
kaj shongkha noret(shongkha a) { dekhao(a); }
kaj shongkha ok(shongkha a) {
    jodi (a > 0) { ferot 1; } nahole { ferot 0; }
}
shongkha r = jog(1, 2, 3);
shongkha q = jgo(1, 2);
EOF
./build/bnlangc /tmp/fn.bnl
```
Expected 3 errors: missing return on line 2, wrong arg count on line 6, unknown function on line 7 suggesting `jog`. Line 3-5 must **not** error.

---

### T-054 — Control-flow checks and message review

**Depends on:** T-053
**Files:** `compiler/src/semantic.c`, `compiler/src/messages.c`

**Prompt:**
> Add: `thamo` outside a loop is an error — `Line N: "thamo" shudhu loop er bhitore kaj kore.` Track loop depth in the walker.
>
> Then review every message in `messages.c`. For each one check: is there a line number, is the symbol in quotes, is it under 12 words, would a first-year student know what to do next. Rewrite any that fail.
>
> Produce `docs/error_messages.md` listing every message with its trigger condition and an example. This becomes an appendix in the report and a checklist for the evaluation study.

**Acceptance criteria:**
- [ ] `thamo` outside a loop errors; inside a loop it does not
- [ ] `docs/error_messages.md` covers every message in `messages.c`
- [ ] No message contains an internal token name

**Manual test:**
```bash
grep -o 'T_[A-Z_]*' compiler/src/messages.c
```
Expected: no output. If a token name leaks into a user message, fix it.

Then the real test: show `docs/error_messages.md` to two people who are not programmers. Ask what each message means. Any message they cannot explain gets rewritten. This takes 20 minutes and improves the product more than any code change in this phase.

---

## Phase 6 — Interpreter

### T-060 — Value type and environment

**Depends on:** T-054
**Files:** `compiler/include/interp.h`, `compiler/src/interp.c`

**Prompt:**
> Implement the runtime value and environment per TRD section 8.
> ```c
> typedef struct { DataType type; union { int i; double f; char *s; } as; } Value;
> typedef struct Env Env;
> Env  *env_new(Env *parent);
> void  env_define(Env *e, const char *name, Value v);
> int   env_get(Env *e, const char *name, Value *out);
> int   env_set(Env *e, const char *name, Value v);
> void  env_free(Env *e);
> ```
> String values own their memory. Copy on assignment; free on scope exit.

**Acceptance criteria:**
- [ ] Nested environments resolve to the nearest binding
- [ ] `env_set` on an outer variable updates the outer one
- [ ] No leaks with string values

**Manual test:** unit test with 3 nested envs, string values in each, free all.
```bash
valgrind --leak-check=full /tmp/tenv
```

---

### T-061 — Interpreter: expressions and statements

**Depends on:** T-060
**Files:** `compiler/src/interp.c`

**Prompt:**
> Implement `eval_expr` and `exec_stmt` over the AST. `dekhao` appends to an output `StrBuf` rather than printing. Numeric formatting must match what the generated C would print: `%d` for int, `%.2f` for float.
>
> Division by zero is a runtime error, not a crash: `Line N: shunno diye bhag kora jabe na.`
>
> Add guards from the TRD: maximum 1,000,000 loop iterations and maximum call depth 200. Exceeding either produces a runtime error. Without these, an infinite loop freezes the phone app with no way out.

**Acceptance criteria:**
- [ ] Interpreter output matches the compiled C program's output exactly
- [ ] Infinite loop terminates with an error in under 2 seconds
- [ ] Division by zero reports an error

**Manual test:** this is the important one — compare both execution paths.
```bash
for f in tests/cases/*.bnl; do
  ./build/bnlangc "$f" > /tmp/o.c
  gcc /tmp/o.c -o /tmp/p 2>/dev/null && /tmp/p > /tmp/c_out.txt
  ./build/bnlangc --run "$f" > /tmp/i_out.txt
  diff -q /tmp/c_out.txt /tmp/i_out.txt || echo "MISMATCH: $f"
done
```
Expected: no mismatches. If the interpreter and the generated C disagree, the student sees output that does not match the C code shown next to it, which destroys the whole teaching premise. Add this loop to `run_tests.sh`.

```bash
echo 'jotokkhon (1 == 1) { }' > /tmp/inf.bnl
time ./build/bnlangc --run /tmp/inf.bnl
```
Expected: error message, finishes in about 1 second.

---

### T-062 — Interpreter: functions and input

**Depends on:** T-061
**Files:** `compiler/src/interp.c`, `compiler/cli/main.c`

**Prompt:**
> Add user function calls: new environment with the parent set to global (not the caller — this language has no closures), bind parameters, execute body, catch `ferot` via a return flag on the interpreter state.
>
> Implement `nao(x)`: read the next whitespace-separated token from a pre-supplied input string. The interpreter takes `const char *stdin_data` as a parameter. If input is exhausted, report `Line N: input ses hoye geche.`
>
> Add `--input "5 10"` to the CLI so input can be tested from the command line.

**Acceptance criteria:**
- [ ] Recursion works to depth 100 and errors cleanly at 200
- [ ] `nao` reads values in order
- [ ] Exhausted input reports an error, not a crash

**Manual test:**
```bash
cat > /tmp/in.bnl <<'EOF'
shongkha a; shongkha b;
nao(a); nao(b);
dekhao("Jog: ", a + b, "\n");
EOF
./build/bnlangc --run --input "5 10" /tmp/in.bnl
```
Expected: `Jog: 15`

```bash
cat > /tmp/rec.bnl <<'EOF'
kaj shongkha fact(shongkha n) {
    jodi (n <= 1) { ferot 1; }
    ferot n * fact(n - 1);
}
dekhao(fact(10));
EOF
./build/bnlangc --run /tmp/rec.bnl
```
Expected: `3628800`. Then change 10 to 500 and confirm you get a depth error, not a segfault.

---

## Phase 7 — Emscripten packaging

### T-070 — JSON output

**Depends on:** T-062
**Files:** `compiler/src/json_out.c`, `compiler/include/json_out.h`

**Prompt:**
> Build the result JSON exactly as specified in TRD section 7.1. Use `sb_append_escaped` for every string value.
>
> Include: `ok`, `c_code`, `output`, `errors[]` (kind, line, col, message, suggestion), `tokens[]`, `ast`, `timing_ms`.
>
> Timing: measure each phase with `clock()`. This costs nothing and gives you a table for the report.
>
> Put a comment at the top of the file: `/* KEEP IN SYNC WITH app/src/types.ts */`

**Acceptance criteria:**
- [ ] Output is valid JSON for every test case including ones with quotes and newlines
- [ ] `suggestion: null` when absent, not `""`
- [ ] Timing numbers present

**Manual test:**
```bash
for f in tests/cases/*.bnl tests/errors/*.bnl; do
  ./build/bnlangc --json "$f" | python3 -m json.tool > /dev/null || echo "BAD JSON: $f"
done
```
Expected: no output. Every file must produce parseable JSON.

Then specifically test escaping:
```bash
echo 'dekhao("she said \"hi\"\n");' > /tmp/q.bnl
./build/bnlangc --json /tmp/q.bnl | python3 -m json.tool
```
Expected: parses cleanly, and the `c_code` field contains the correct escaped C.

---

### T-071 — API entry point and state reset

**Depends on:** T-070
**Files:** `compiler/api/bnlang_api.c`

**Prompt:**
> Implement `bnlang_compile` and `bnlang_free` per TRD section 7, with the Emscripten guard from AGENTS.md rule 7.
>
> The function must, in this order: call `reset_all()`, lex, parse, semantic, codegen, optionally interpret, serialise to JSON, free everything internal, return the JSON string.
>
> Write `reset_all()` and make it reset: the AST arena, the symbol table, any static counters in the lexer and parser, the loop depth, the nesting depth, and the interpreter state. Add a comment listing every global in the project so future changes remember to update it.
>
> Add a second entry `bnlang_compile_with_input(const char *src, const char *stdin_data)`.

**Acceptance criteria:**
- [ ] 500 consecutive calls produce identical results for identical input
- [ ] Memory does not grow across those calls
- [ ] `reset_all` covers every global

**Manual test:** this is the ticket where the most dangerous bug in the project lives.
```bash
cat > /tmp/loop.c <<'EOF'
#include <stdio.h>
#include <stdlib.h>
extern char *bnlang_compile(const char *);
extern void  bnlang_free(char *);
int main(void) {
    const char *src = "shongkha x = 5;\ndekhao(x);\n";
    char *first = bnlang_compile(src);
    char *copy = strdup(first);
    bnlang_free(first);
    for (int i = 0; i < 500; i++) {
        char *r = bnlang_compile(src);
        if (strcmp(r, copy) != 0) { printf("DIVERGED at %d\n", i); return 1; }
        bnlang_free(r);
    }
    printf("500 identical\n");
    free(copy);
    return 0;
}
EOF
gcc -std=c11 -Icompiler/include compiler/src/*.c compiler/api/*.c /tmp/loop.c -o /tmp/loop
valgrind --leak-check=full /tmp/loop
```
Expected: `500 identical`, and valgrind reports zero leaks and zero errors.

If it diverges, a global is not being reset. Find it now. This exact bug in the app looks like "the compiler randomly stops working after using it for a while" and is miserable to debug through a phone.

---

### T-072 — Emscripten build and Node test runner

**Depends on:** T-071, T-002
**Files:** `scripts/build_wasm.sh`, `tests/run_tests.js`

**Prompt:**
> Finalise `scripts/build_wasm.sh` with the exact flags from TRD 9.2. Verify `-s WASM=0` and `-s DYNAMIC_EXECUTION=0` are present — see AGENTS.md rule 5.
>
> Write `tests/run_tests.js` that loads `build/bnlang.js`, runs every case in `tests/cases/` and `tests/errors/`, and compares against the same expected files the shell harness uses. Print a summary and exit non-zero on failure.
>
> Add a memory loop test: compile the same source 500 times, sampling `process.memoryUsage().heapUsed` every 50 iterations, and fail if it grows by more than 20%.

**Acceptance criteria:**
- [ ] Native and JS builds produce identical results on every test case
- [ ] No `eval` or `new Function` in the output
- [ ] Memory loop test passes

**Manual test:**
```bash
./scripts/build_wasm.sh
grep -c "new Function\|[^a-zA-Z]eval(" build/bnlang.js
node tests/run_tests.js
```
Expected: grep returns 0, all tests pass, memory stable.

Then compare the two builds directly:
```bash
./tests/run_tests.sh && node tests/run_tests.js && echo "both builds agree"
```
Any divergence between them usually means undefined behaviour in the C — most often reading uninitialised memory, which native gcc tolerates and Emscripten does not. Run the native build under valgrind if you see this.

---

### T-073 — Web page (backup demo)

**Depends on:** T-072
**Files:** `web/index.html`, `web/style.css`

**Prompt:**
> Write a single-page browser version: a textarea for BNLang on the left, generated C and output on the right, a Run button, and an error list below. Load `bnlang.js` directly. Keep it under 200 lines total, no framework, no build step.
>
> Include a dropdown of the example programs from `app/src/examples/`.

**Acceptance criteria:**
- [ ] Works by opening `web/index.html` after a local server start
- [ ] Shows generated C, output, and errors
- [ ] Examples load

**Manual test:**
```bash
cp build/bnlang.js web/
cd web && python3 -m http.server 8000
```
Open `http://localhost:8000`, type a program, click Run. Check all three panels update.

**Keep this working.** It is your demo if the Android build breaks on presentation day, and it costs almost nothing to maintain since it uses the same `bnlang.js`.
