# Tickets — Phase 3 to 4

Parser, AST, code generation. This is the core of the compiler and the part the examiner will read most closely.

---

## Phase 3 — Parser and AST

### T-030 — AST node type and arena

**Depends on:** T-020
**Files:** `compiler/include/ast.h`, `compiler/src/ast.c`

**Prompt:**
> Implement the AST from TRD section 4.3: a single `Node` struct with a `NodeType` tag and a union of per-node payloads. Include all node types listed in the TRD.
>
> Allocate every node through:
> ```c
> Node *node_new(NodeType type, int line);
> void  node_add_child(Node ***list, int *count, int *cap, Node *child);
> void  ast_arena_free_all(void);   /* frees every node allocated since reset */
> void  ast_arena_reset(void);
> ```
> The arena is a growable array of `Node*` held in a file-static variable. `ast_arena_free_all` walks that array once, frees any strings owned by each node, then frees the nodes. There is **no recursive free**, which removes double-free bugs entirely.
>
> Because the arena is global state, add `ast_arena_reset()` to the list of things reset in `bnlang_compile` (see AGENTS.md hard rule 3).
>
> Also write `char *ast_to_string(Node *root)` which renders the tree as an indented text dump for `--ast`.

**Acceptance criteria:**
- [ ] Every node type can be created and rendered
- [ ] `ast_arena_free_all` frees everything, verified by valgrind
- [ ] Calling reset then building a new tree works with no stale pointers

**Manual test:** write a unit test that builds a small tree by hand, dumps it, frees it, resets, builds another, dumps again.
```bash
valgrind --leak-check=full /tmp/tast
```
Expected: both dumps correct, zero leaks. The second build proves the reset works — this is the bug that will bite you in the app if you skip it.

---

### T-031 — Parser: expressions with precedence

**Depends on:** T-030, T-023
**Files:** `compiler/include/parser.h`, `compiler/src/parser.c`

**Prompt:**
> Implement recursive-descent parsing of expressions following the EBNF in `docs/grammar.ebnf`, from `expression` down to `primary`.
>
> Write **one function per grammar rule**, named exactly after the rule: `parse_expression`, `parse_assignment`, `parse_logic_or`, `parse_logic_and`, `parse_equality`, `parse_comparison`, `parse_term`, `parse_factor`, `parse_unary`, `parse_call`, `parse_primary`. Do not merge them and do not rename them — the layering *is* the precedence handling, and the author has to explain it in the oral exam.
>
> Binary operators are left-associative (loop, building the tree leftward). Assignment is right-associative (recurse). Assignment target must be an identifier; anything else is an error `Line N: ekhane assign kora jabe na.`

**Acceptance criteria:**
- [ ] `2 + 3 * 4` parses as `2 + (3 * 4)`
- [ ] `10 - 3 - 2` parses as `(10 - 3) - 2`
- [ ] `a = b = 5` parses as `a = (b = 5)`
- [ ] `!x && y` parses as `(!x) && y`
- [ ] `(2 + 3) * 4` respects the parentheses

**Manual test:**
```bash
cat > /tmp/prec.bnl <<'EOF'
shongkha a = 2 + 3 * 4;
shongkha b = 10 - 3 - 2;
shongkha c = (2 + 3) * 4;
shongkha d = 1 < 2 && 3 > 2;
EOF
./build/bnlangc --ast /tmp/prec.bnl
```
Read the dump by hand. For line 1 you must see `Binary +` with `Literal 2` on the left and `Binary *` on the right. If `*` is on the left, your precedence layering is inverted.

Keep this output. Paste it into your report — the derivation of one expression is exactly the kind of evidence the course wants.

---

### T-032 — Parser: statements

**Depends on:** T-031
**Files:** `compiler/src/parser.c`

**Prompt:**
> Add statement parsing per the EBNF: `block`, `exprStmt`, `printStmt` (`dekhao`), `inputStmt` (`nao`), `ifStmt` (`jodi` / `nahole jodi` / `nahole`), `whileStmt` (`jotokkhon`), `forStmt` (`chalao`), `returnStmt` (`ferot`), `breakStmt` (`thamo`).
>
> `nahole jodi` chains build nested `N_IF` nodes in the `else_b` slot, which maps directly onto C's `else if`.
>
> Every statement requires its terminating `;` where the grammar says so. A missing one produces `Line N: ";" missing.` with suggestion `Line ses korte semicolon (;) dao.`

**Acceptance criteria:**
- [ ] `jodi / nahole jodi / nahole` chain produces correctly nested nodes
- [ ] `chalao` with an empty init clause parses
- [ ] Nested blocks to depth 5 parse correctly
- [ ] Missing `;` produces the exact message above

**Manual test:**
```bash
cat > /tmp/stmt.bnl <<'EOF'
shongkha x = 5;
jodi (x > 10) {
    dekhao("boro");
} nahole jodi (x > 3) {
    dekhao("majhari");
} nahole {
    dekhao("choto");
}
jotokkhon (x > 0) {
    x = x - 1;
}
chalao (i = 0; i < 3; i = i + 1) {
    dekhao(i);
}
EOF
./build/bnlangc --ast /tmp/stmt.bnl
```
Expected: no errors. In the dump, the second `If` node must appear **inside** the `else` branch of the first, not as a sibling.

---

### T-033 — Parser: declarations and functions

**Depends on:** T-032
**Files:** `compiler/src/parser.c`

**Prompt:**
> Add `varDecl` (`shongkha` / `doshomik` / `lekha`) with optional initialiser, and `funcDecl` (`kaj <type> <name>(<params>) { ... }`).
>
> Parameters are a comma-separated list of `type name`. Zero parameters is valid. Function calls are already handled in `parse_call` from T-031; make sure the argument list allows zero arguments.
>
> Nested function declarations are an error: `Line N: kaj er bhitore arek kaj banano jabe na.`

**Acceptance criteria:**
- [ ] `kaj shongkha jog(shongkha a, shongkha b) { ferot a + b; }` parses
- [ ] Zero-parameter and zero-argument forms work
- [ ] Nested `kaj` produces the error above, not a crash

**Manual test:**
```bash
cat > /tmp/func.bnl <<'EOF'
kaj shongkha jog(shongkha a, shongkha b) {
    ferot a + b;
}
kaj shongkha nil() {
    ferot 0;
}
shongkha r = jog(2, 3) + nil();
dekhao(r);
EOF
./build/bnlangc --ast /tmp/func.bnl
```
Expected: two `FuncDecl` nodes, one with 2 params and one with 0. The expression on line 6 shows a `Binary +` with two `Call` children.

---

### T-034 — Panic-mode error recovery

**Depends on:** T-033
**Files:** `compiler/src/parser.c`

**Prompt:**
> Implement panic-mode error recovery exactly as in TRD section 4.2. On a parse error: record it, call `synchronize()`, and continue parsing.
>
> `synchronize()` advances until the previous token was `;`, or the next token can begin a statement (`jodi`, `jotokkhon`, `chalao`, `kaj`, `ferot`, `dekhao`, `nao`, `thamo`, or any type keyword), or EOF.
>
> Add a `panic` flag so that errors raised *while already recovering* are not reported. Without this, one real error produces a cascade of five fake ones and the error list becomes useless to a student.
>
> Comment the function with `/* panic-mode recovery */` and name the synchronisation set in the comment. This is a marked topic in the course.

**Acceptance criteria:**
- [ ] A file with 3 independent errors reports exactly 3, not 1 and not 15
- [ ] Parsing reaches EOF, never loops forever
- [ ] Errors after recovery have correct line numbers

**Manual test:**
```bash
cat > /tmp/multi.bnl <<'EOF'
shongkha a = 5
shongkha b = 10;
dekhao(b
shongkha c = ;
dekhao(c);
EOF
./build/bnlangc --ast /tmp/multi.bnl
```
Expected: **exactly 3 errors**, on lines 1, 3 and 4. Line 2 and line 5 are valid and must not produce errors.

Count them. If you get 1, recovery is not running. If you get 8, the panic flag is missing. Both are wrong.

Then check it terminates on garbage:
```bash
head -c 2000 /dev/urandom | tr -dc 'a-z{}();' > /tmp/junk.bnl
timeout 5 ./build/bnlangc --ast /tmp/junk.bnl; echo "exit=$?"
```
Expected: finishes well under 5 seconds, `exit` is 1 not 124. If it's 124 the parser hung.

---

### T-035 — CLI AST dump and parser depth guard

**Depends on:** T-034
**Files:** `compiler/cli/main.c`, `compiler/src/parser.c`

**Prompt:**
> Wire `--ast` in the CLI to print `ast_to_string(root)` followed by the error list.
>
> Add a nesting depth counter to the parser. If depth exceeds 64, report `Line N: onek beshi nested block.` and stop descending. This prevents a stack overflow from deeply nested input, which would crash the app rather than showing an error.

**Acceptance criteria:**
- [ ] `--ast` prints a readable indented tree
- [ ] 100 nested blocks produce an error, not a segfault

**Manual test:**
```bash
python3 -c "print('{'*100 + '}'*100)" > /tmp/deep.bnl
./build/bnlangc --ast /tmp/deep.bnl; echo "exit=$?"
```
Expected: a depth error message, `exit=1`, **no segfault**. Run it under valgrind too — a stack overflow here would crash the phone app.

---

## Phase 4 — Code generation

### T-040 — Codegen: expressions

**Depends on:** T-035
**Files:** `compiler/include/codegen.h`, `compiler/src/codegen.c`

**Prompt:**
> Implement expression code generation into a `StrBuf`. Walk the AST and emit C.
>
> Emit parentheses around binary sub-expressions only where needed to preserve meaning. A simple correct approach: track the precedence of the parent and parenthesise when the child binds looser. Do not parenthesise everything — the output is read by a student and `((2)+((3)*(4)))` teaches nothing.
>
> Map operators one to one. `sotti` emits `1`, `mittha` emits `0`.

**Acceptance criteria:**
- [ ] `2 + 3 * 4` emits `2 + 3 * 4` (no redundant parens)
- [ ] `(2 + 3) * 4` emits `(2 + 3) * 4` (parens preserved because they matter)
- [ ] Generated expressions compile under `gcc -Wall`

**Manual test:** after T-042 you can compile the whole file. For now:
```bash
echo 'shongkha z = (2 + 3) * 4 - 10 / 2;' > /tmp/e.bnl
./build/bnlangc /tmp/e.bnl
```
Expected output contains `int z = (2 + 3) * 4 - 10 / 2;` — note the first parens kept, no others added.

---

### T-041 — Codegen: statements and indentation

**Depends on:** T-040
**Files:** `compiler/src/codegen.c`

**Prompt:**
> Emit all statement types. Indent 4 spaces per nesting level using `sb_indent`.
>
> `chalao (i = 0; i < 5; i = i + 1)` emits `for (i = 0; i < 5; i = i + 1)`. Do not convert `i = i + 1` into `i++` — the student wrote the long form and should see the long form, so the mapping stays obvious.
>
> `jodi` chains emit `if / else if / else` on the C brace style used throughout the project.
>
> Readability of the output is a product requirement, not cosmetic. It is the thing the student is learning from.

**Acceptance criteria:**
- [ ] Indentation correct to nesting depth 4
- [ ] `else if` emitted on one line, not as a nested `else { if ... }`
- [ ] Output passes `gcc -Wall` with no warnings

**Manual test:**
```bash
./build/bnlangc /tmp/stmt.bnl > /tmp/out.c
cat -A /tmp/out.c | head -20     # -A shows spaces/tabs; verify 4 spaces, no tabs
gcc -Wall -Wextra /tmp/out.c -o /tmp/prog && echo "compiled clean"
```
Expected: `compiled clean`, no warnings, and visually the C looks like something you would write by hand.

---

### T-042 — Codegen: program structure and functions

**Depends on:** T-041
**Files:** `compiler/src/codegen.c`

**Prompt:**
> Emit the full program: `#include <stdio.h>` and `#include <string.h>`, then all user function definitions, then `int main(void) { ... return 0; }` wrapping the top-level statements.
>
> Variable declarations map: `shongkha` → `int`, `doshomik` → `float`, `lekha` → `char name[100]`. A `lekha` with an initialiser emits `char name[100] = "value";`.
>
> `ferot` emits `return`. `thamo` emits `break`.

**Acceptance criteria:**
- [ ] Generated program compiles and runs correctly
- [ ] Functions appear before `main`
- [ ] `lekha` declarations emit valid array syntax

**Manual test:** this is the milestone that proves the compiler works end to end.
```bash
./build/bnlangc /tmp/func.bnl > /tmp/out.c
cat /tmp/out.c
gcc -Wall -Wextra /tmp/out.c -o /tmp/prog
/tmp/prog
```
Expected: prints `5`. Read `/tmp/out.c` yourself and check it looks like normal C.

**If this passes, the project is past its biggest risk.** Everything after this is improvement rather than uncertainty.

---

### T-043 — Codegen: printf format string synthesis

**Depends on:** T-042
**Files:** `compiler/src/codegen.c`

**Prompt:**
> `dekhao` takes any number of arguments of mixed types and must produce one `printf` call with a correct format string.
>
> Build the format string by walking the arguments and appending `%d` for int, `%.2f` for float, `%s` for string. String **literals** are inlined into the format string directly rather than passed as `%s` arguments, because that is what a human would write. Escape any `%` inside a literal as `%%`.
>
> `dekhao("Total: ", x, " taka\n")` where x is int emits:
> ```c
> printf("Total: %d taka\n", x);
> ```
> `nao(x)` emits `scanf("%d", &x)` for int and float, and `scanf("%s", name)` for `lekha` — **no `&` for strings**, that is a classic bug.
>
> This requires argument types, so it depends on `inferred` being filled by semantic analysis. Until T-052 exists, infer literal types directly and default identifiers to int.

**Acceptance criteria:**
- [ ] Mixed-type `dekhao` produces one correct `printf`
- [ ] Literal `%` is escaped
- [ ] `nao` on a string has no `&`
- [ ] Output compiles with `-Wall -Wformat` and no warnings

**Manual test:**
```bash
cat > /tmp/print.bnl <<'EOF'
shongkha x = 5;
doshomik y = 2.5;
lekha n = "Rafi";
dekhao("Name: ", n, " Age: ", x, " GPA: ", y, "\n");
dekhao("100% done\n");
nao(x);
nao(n);
EOF
./build/bnlangc /tmp/print.bnl > /tmp/out.c
gcc -Wall -Wextra -Wformat /tmp/out.c -o /tmp/prog
```
Expected: **zero warnings**. `-Wformat` catches format/argument mismatches, which is exactly the bug class this ticket risks. Check by eye that line 5 emitted `100%% done` and that `scanf` for `n` has no `&`.

---

### T-044 — Golden-file test harness

**Depends on:** T-043
**Files:** `tests/run_tests.sh`, `tests/cases/*`, `tests/errors/*`

**Prompt:**
> Write `tests/run_tests.sh` per TRD 12.1. For each `tests/cases/NNN_name.bnl`, run the compiler, diff against `NNN_name.expected.c`, count pass/fail. For each `tests/errors/eNN_name.bnl`, run the compiler and diff the error output against `eNN_name.expected.txt`.
>
> Print a summary line and exit non-zero if anything failed. Add a `--update` flag that regenerates expected files, but print a loud warning when it is used.
>
> Then write at least 20 positive cases covering: hello world, all three types, arithmetic, all operators, if/else-if/else, while, for, nested loops, functions with 0/1/2 params, recursion, mixed-type dekhao, nao. And at least 12 error cases: missing semicolon, missing brace, missing paren, undeclared variable, unterminated string, bad number, unknown character, multiple errors in one file, empty file, only comments, deeply nested, garbage input.

**Acceptance criteria:**
- [ ] `./tests/run_tests.sh` runs all cases and prints a summary
- [ ] Exit code is non-zero when a case fails
- [ ] At least 20 positive and 12 error cases exist
- [ ] Every `.expected.c` file has been read by a human and is actually correct

**Manual test:**
```bash
./tests/run_tests.sh
echo "exit=$?"
```
Expected: `passed 32, failed 0`, `exit=0`.

Now deliberately break something to prove the harness works:
```bash
# temporarily change one character in codegen.c, rebuild, rerun
./tests/run_tests.sh; echo "exit=$?"
```
Expected: failures reported, `exit=1`. A test suite that cannot fail is not a test suite. Revert the change afterwards.

**From now on:** every bug you fix gets a new test case added in the same commit. This is the cheapest possible insurance and it looks good in the report.
