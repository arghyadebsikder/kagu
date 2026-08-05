> **Note on responsible use.** This document is a plan. The code, the grammar decisions and the report text must be written by you. Where you take an idea, an algorithm or a design from a source (Hedy, a compiler textbook, Emscripten documentation, a Stack Overflow answer), cite it in the report. An examiner in a compiler course will ask you to explain any part of your parser on the spot.

---

# BNLang — Technical Requirements Document (TRD)

| Field | Value |
|---|---|
| Project | BNLang: A Bangalish-to-C Compiler and Learning App |
| Document | TRD v1.0 |
| Companion | BNLang PRD v1.0 |
| Status | Draft for review |

---

## 1. Scope

This document describes how the compiler and app are built. It covers the language grammar, the compiler phases, the data structures, the API contract between C and JavaScript, the build system, and the test plan.

The classification is important for the report: BNLang is a **source-to-source compiler** (transpiler). It implements a full compiler frontend (lexical analysis, syntax analysis, semantic analysis, intermediate representation) and a code generator whose target is C source rather than machine code. Say this precisely in the report or an examiner will raise it.

---

## 2. Architecture

```
┌──────────────────────────────────────────────┐
│         React Native app (TypeScript)        │
│   Editor · Output · C view · Stages · Ref    │
└───────────────────┬──────────────────────────┘
                    │  bridge.ts
                    │  compile(source: string): CompileResult
                    ▼
┌──────────────────────────────────────────────┐
│      bnlang.js  (Emscripten output, JS)      │
│      cwrap → bnlang_compile(const char*)     │
└───────────────────┬──────────────────────────┘
                    │
                    ▼
┌──────────────────────────────────────────────┐
│            Compiler core (pure C)            │
│                                              │
│  source ─► Lexer ─► Parser ─► AST            │
│                                 │            │
│                    Semantic analysis         │
│                                 │            │
│                  ┌──────────────┴────────┐   │
│                  ▼                       ▼   │
│           Code generator          Interpreter│
│                  │                       │   │
│            C source string        run output │
│                  └──────────┬────────────┘   │
│                             ▼                │
│                   JSON result string         │
└──────────────────────────────────────────────┘
```

Key property: the compiler core has **no dependency on Emscripten, React Native, or any file system**. It takes a string and returns a string. This lets you build and debug it on a laptop with `gcc` and `gdb`, which is much faster than debugging through a phone.

---

## 3. Language specification

### 3.1 Grammar (EBNF)

```ebnf
program      = { declaration } ;

declaration  = funcDecl | varDecl | statement ;

funcDecl     = "kaj" type IDENT "(" [ params ] ")" block ;
params       = type IDENT { "," type IDENT } ;

varDecl      = type IDENT [ "=" expression ] ";" ;
type         = "shongkha" | "doshomik" | "lekha" ;

statement    = exprStmt
             | printStmt
             | inputStmt
             | ifStmt
             | whileStmt
             | forStmt
             | returnStmt
             | breakStmt
             | block ;

block        = "{" { declaration } "}" ;
exprStmt     = expression ";" ;
printStmt    = "dekhao" "(" arguments ")" ";" ;
inputStmt    = "nao" "(" IDENT ")" ";" ;
ifStmt       = "jodi" "(" expression ")" block
               { "nahole" "jodi" "(" expression ")" block }
               [ "nahole" block ] ;
whileStmt    = "jotokkhon" "(" expression ")" block ;
forStmt      = "chalao" "(" [ exprStmt ] expression ";" expression ")" block ;
returnStmt   = "ferot" [ expression ] ";" ;
breakStmt    = "thamo" ";" ;

expression   = assignment ;
assignment   = IDENT "=" assignment | logicOr ;
logicOr      = logicAnd { "||" logicAnd } ;
logicAnd     = equality { "&&" equality } ;
equality     = comparison { ( "==" | "!=" ) comparison } ;
comparison   = term { ( ">" | ">=" | "<" | "<=" ) term } ;
term         = factor { ( "+" | "-" ) factor } ;
factor       = unary { ( "*" | "/" | "%" ) unary } ;
unary        = ( "!" | "-" ) unary | call ;
call         = primary [ "(" [ arguments ] ")" ] ;
arguments    = expression { "," expression } ;
primary      = NUMBER | STRING | IDENT | "(" expression ")" ;
```

This grammar is LL(1)-friendly and suits a recursive-descent parser. Precedence is encoded in the layering of `logicOr` down to `unary`, which is the standard approach and avoids a separate precedence table.

### 3.2 Keyword table

| BNLang | Accepted aliases | C output | Token type |
|---|---|---|---|
| `shongkha` | songkha, sonkha | `int` | T_TYPE_INT |
| `doshomik` | doshmik | `float` | T_TYPE_FLOAT |
| `lekha` | lekha | `char[100]` | T_TYPE_STR |
| `dekhao` | dekhaw, dekhao | `printf` | T_PRINT |
| `nao` | nao, neo | `scanf` | T_INPUT |
| `jodi` | zodi, jodi | `if` | T_IF |
| `nahole` | nahle, na hole | `else` | T_ELSE |
| `jotokkhon` | jotokhon | `while` | T_WHILE |
| `chalao` | chalaw | `for` | T_FOR |
| `kaj` | kaj | *(function)* | T_FUNC |
| `ferot` | ferot, firot | `return` | T_RETURN |
| `thamo` | thamo, thamao | `break` | T_BREAK |
| `sotti` | sotti | `1` | T_TRUE |
| `mittha` | mitthya | `0` | T_FALSE |

The alias mechanism is a flat lookup table checked after an identifier is scanned. Cost is one `strcmp` loop over roughly 30 entries, which is nothing at these input sizes.

---

## 4. Compiler phases

### 4.1 Lexical analysis (`lexer.c`)

Hand-written scanner, single pass, no regex, no lex/flex. Reasons: no external dependency, full control over error positions, and the course expects you to be able to explain it.

State kept in a struct:

```c
typedef struct {
    const char *src;
    int  start;       /* start of current lexeme */
    int  current;     /* current scan position   */
    int  line;
    int  col;
    ErrorList *errors;
} Lexer;
```

Token:

```c
typedef struct {
    TokenType type;
    char     *lexeme;    /* owned, malloc'd */
    int       line;
    int       col;
    union {
        double num;
        char  *str;
    } literal;
} Token;
```

Rules:

- Whitespace and `// comments` skipped, but line counter still advances.
- Numbers: digits, optional single `.` followed by digits.
- Strings: double quotes only, no escape sequences in v1 except `\n` and `\"`.
- Identifiers: `[a-zA-Z_][a-zA-Z0-9_]*`, then checked against the keyword and alias table.
- Unknown character produces an error but scanning continues, so multiple errors can be reported.

**Keyword suggestion (FR-14).** When an identifier is not a keyword and not previously declared, compute Levenshtein distance against every keyword. If the smallest distance is 1 or 2, attach a suggestion to the error. The implementation is the standard dynamic-programming table; with roughly 30 keywords and short words this is negligible.

### 4.2 Syntax analysis (`parser.c`)

Recursive descent, one function per grammar rule. Function names mirror the EBNF exactly, which makes the code easy to defend in a viva.

**Error recovery: panic mode with synchronisation.** On a parse error, record it, then discard tokens until reaching a token that can start a new statement (`;`, `}`, or any statement keyword). Then continue parsing. This is what allows FR-12 (report all errors, not just the first).

```c
static void synchronize(Parser *p) {
    advance(p);
    while (!at_end(p)) {
        if (previous(p).type == T_SEMICOLON) return;
        switch (peek(p).type) {
            case T_IF: case T_WHILE: case T_FOR:
            case T_FUNC: case T_RETURN: case T_PRINT:
            case T_TYPE_INT: case T_TYPE_FLOAT: case T_TYPE_STR:
                return;
            default: advance(p);
        }
    }
}
```

Mention error recovery explicitly in the report. It is a real compiler-design topic and most student projects stop at the first error.

### 4.3 AST (`ast.h`, `ast.c`)

Single tagged-union node type. Simpler than a class hierarchy in C and easy to walk.

```c
typedef enum {
    N_PROGRAM, N_VAR_DECL, N_FUNC_DECL, N_BLOCK,
    N_IF, N_WHILE, N_FOR, N_RETURN, N_BREAK,
    N_PRINT, N_INPUT, N_EXPR_STMT,
    N_BINARY, N_UNARY, N_ASSIGN, N_CALL,
    N_LITERAL_NUM, N_LITERAL_STR, N_VARIABLE
} NodeType;

typedef struct Node Node;

struct Node {
    NodeType type;
    int line;
    DataType inferred;      /* filled by semantic analysis */
    union {
        struct { Node **items; int count; }            program;
        struct { DataType t; char *name; Node *init; } var_decl;
        struct { Node *cond, *then_b, *else_b; }       if_stmt;
        struct { Node *cond, *body; }                  while_stmt;
        struct { Node *init, *cond, *step, *body; }    for_stmt;
        struct { TokenType op; Node *left, *right; }   binary;
        struct { TokenType op; Node *operand; }        unary;
        struct { char *name; Node *value; }            assign;
        struct { char *name; Node **args; int argc; }  call;
        struct { double value; }                       num;
        struct { char *value; }                        str;
        struct { char *name; }                         variable;
        /* ... */
    } as;
};
```

All nodes are allocated through `node_new()` and recorded in a single arena list. Freeing is then one loop rather than a recursive walk. This removes a whole class of double-free bugs and matters because `bnlang_compile` runs many times in one app session.

### 4.4 Semantic analysis (`semantic.c`)

Walks the AST with a scoped symbol table.

Symbol table: array of scopes, each scope an array of `{name, type, is_function, param_count}`. Linear search per scope is fine at this size. Push a scope on `{`, pop on `}`.

Checks performed:

| Check | Example message (Bangalish) |
|---|---|
| Undeclared variable | `Line 7: "total" declare kora hoy nai.` |
| Redeclaration in same scope | `Line 4: "x" agei declare kora hoyeche (line 2).` |
| Type mismatch in assignment | `Line 9: shongkha-te lekha rakha jabe na.` |
| Wrong argument count | `Line 12: "jog" e 2 ta argument lage, tumi 3 ta diyecho.` |
| Non-numeric condition | `Line 5: jodi() er bhitore tulona (comparison) lagbe.` |
| `thamo` outside a loop | `Line 8: "thamo" shudhu loop er bhitore kaj kore.` |
| Missing return in non-void function | `Line 3: "jog" theke kichu ferot dewa hoy nai.` |

Type rules for v1 are deliberately simple: `shongkha` and `doshomik` mix freely with the result promoted to `doshomik`; `lekha` does not mix with either.

### 4.5 Code generation (`codegen.c`)

Walks the AST and appends to a `StrBuf`. Output must be readable, since the student reads it.

Rules:

- Emit `#include <stdio.h>` and `#include <string.h>` at the top.
- Wrap top-level statements in `int main(void) { ... return 0; }`.
- Emit user functions before `main`.
- Indent by four spaces per nesting level.
- `dekhao` needs a format string built from argument types: `int` → `%d`, `float` → `%.2f`, `char[]` → `%s`.
- `nao(x)` becomes `scanf("%d", &x);` for int, and `scanf("%s", x);` for strings (no `&`).

Example:

```
kaj shongkha jog(shongkha a, shongkha b) {
    ferot a + b;
}

shongkha x = 5;
dekhao("Jogfol: ", jog(x, 3));
```

produces

```c
#include <stdio.h>
#include <string.h>

int jog(int a, int b) {
    return a + b;
}

int main(void) {
    int x = 5;
    printf("Jogfol: %d", jog(x, 3));
    return 0;
}
```

---

## 5. String buffer (`strbuf.c`)

Everything that produces output uses one growable buffer type. Written first because the rest depends on it.

```c
typedef struct { char *data; size_t len, cap; } StrBuf;

void sb_init(StrBuf *b);
void sb_append(StrBuf *b, const char *s);
void sb_appendf(StrBuf *b, const char *fmt, ...);
void sb_append_escaped(StrBuf *b, const char *s);  /* for JSON */
char *sb_take(StrBuf *b);   /* transfers ownership, caller frees */
void sb_free(StrBuf *b);
```

Growth doubles capacity. `sb_append_escaped` handles `"`, `\`, newline and control characters, which is required for the JSON result.

---

## 6. Error handling (`error.c`)

No `printf` anywhere in the compiler. Everything goes into a list.

```c
typedef enum { E_LEXICAL, E_SYNTAX, E_SEMANTIC, E_RUNTIME } ErrorKind;

typedef struct {
    ErrorKind kind;
    int   line, col;
    char *message;      /* Bangalish */
    char *suggestion;   /* optional, may be NULL */
} CompileError;

typedef struct { CompileError *items; int count, cap; } ErrorList;
```

Reasons for this design: it satisfies FR-12, it makes the compiler testable from a script, and it works under Emscripten where stdout is not visible to the app.

---

## 7. API contract (`bnlang_api.c`)

Exactly two exported functions.

```c
#ifdef __EMSCRIPTEN__
  #include <emscripten/emscripten.h>
#else
  #define EMSCRIPTEN_KEEPALIVE
#endif

EMSCRIPTEN_KEEPALIVE char *bnlang_compile(const char *source);
EMSCRIPTEN_KEEPALIVE void  bnlang_free(char *ptr);
```

`bnlang_compile` must, in order:

1. Reset all global/static state. **This is the most common source of bugs in this design.** The function is called many times per session and leftover state from the previous compile causes failures that are hard to trace.
2. Run lexer → parser → semantic → codegen (and interpreter if requested).
3. Serialise everything into one JSON string.
4. Free all internal allocations.
5. Return the JSON string, owned by the caller.

### 7.1 Result schema

```json
{
  "ok": true,
  "c_code": "#include <stdio.h>\n...",
  "output": "Jogfol: 8\n",
  "errors": [],
  "tokens": [
    { "type": "T_TYPE_INT", "lexeme": "shongkha", "line": 1, "col": 1 }
  ],
  "ast": "Program\n  VarDecl int x\n    Literal 5\n",
  "timing_ms": { "lex": 1, "parse": 2, "semantic": 1, "codegen": 1 }
}
```

On failure:

```json
{
  "ok": false,
  "c_code": "",
  "output": "",
  "errors": [
    {
      "kind": "syntax",
      "line": 4,
      "col": 18,
      "message": "Line 4: \";\" missing.",
      "suggestion": "Line ses korte semicolon (;) dao."
    }
  ],
  "tokens": [],
  "ast": ""
}
```

The TypeScript type in `app/src/types.ts` must match this exactly. Put a comment in both `json_out.c` and `types.ts` pointing at each other, because when they drift the bug is silent and annoying.

---

## 8. Execution (`interp.c`)

Requirement FR-22 needs the program to actually run. Compiling and executing real C on a phone is not practical, so a tree-walking interpreter runs over the AST that already exists.

- Environment: linked list of scopes, each a small array of `{name, Value}`.
- `Value` is a tagged union of `int`, `float`, `char*`.
- `dekhao` appends to an output `StrBuf` instead of printing.
- `nao` reads from a pre-supplied input string, split by whitespace. The app collects input in a text field before running. This avoids interactive I/O across the JS boundary, which would be much harder.
- Guards: maximum 1,000,000 loop iterations and maximum call depth 200, both producing a runtime error rather than freezing the app.

Roughly 400 to 500 lines. It reuses the AST, so the marginal cost is low compared to what it adds to the product.

---

## 9. Build system

### 9.1 Native (development)

```bash
gcc -std=c11 -Wall -Wextra -g -Icompiler/include \
    compiler/src/*.c compiler/api/*.c compiler/cli/main.c \
    -o build/bnlangc
```

The CLI tool is not optional. Build it on day one. Without it you rebuild the whole app to test a parser change, which wastes hours. With it you also get `gdb` and `valgrind`.

```bash
./build/bnlangc tests/cases/001_hello.bnl          # print generated C
./build/bnlangc --tokens tests/cases/001_hello.bnl # print token list
./build/bnlangc --ast    tests/cases/001_hello.bnl # print AST
./build/bnlangc --run    tests/cases/001_hello.bnl # interpret
```

### 9.2 Emscripten

```bash
emcc compiler/src/*.c compiler/api/*.c \
  -Icompiler/include \
  -o build/bnlang.js \
  -O2 \
  -s WASM=0 \
  -s DYNAMIC_EXECUTION=0 \
  -s MODULARIZE=1 \
  -s EXPORT_NAME=createBNLang \
  -s EXPORTED_FUNCTIONS='["_bnlang_compile","_bnlang_free","_malloc","_free"]' \
  -s EXPORTED_RUNTIME_METHODS='["cwrap","UTF8ToString","stringToUTF8","lengthBytesUTF8"]' \
  -s ALLOW_MEMORY_GROWTH=1
```

Two flags matter most:

- `WASM=0` — React Native's Hermes engine does not provide the `WebAssembly` global, so the compiler must be emitted as plain JavaScript. Slower in theory, irrelevant in practice for inputs of this size.
- `DYNAMIC_EXECUTION=0` — stops Emscripten from generating `eval` / `new Function`, which Hermes blocks.

**Verify this in week one.** Compile a ten-line C file that returns a string, import it in a blank React Native project, and confirm you get the string back. Do this before porting the real compiler. If Hermes rejects something, you want to find out on ten lines, not two thousand.

Fallback if it fails: run the Emscripten output inside a hidden `WebView` (`-s WASM=1 -s SINGLE_FILE=1`) and pass messages via `injectJavaScript` and `onMessage`. More moving parts, but a full browser engine, so WASM works.

---

## 10. React Native integration

```ts
// app/src/compiler/bridge.ts
import createBNLang from './bnlang.js';
import type { CompileResult } from '../types';

let mod: any = null;
let compileFn: ((src: string) => number) | null = null;

export async function initCompiler(): Promise<void> {
  if (mod) return;
  mod = await createBNLang();
  compileFn = mod.cwrap('bnlang_compile', 'number', ['string']);
}

export function compile(source: string): CompileResult {
  if (!compileFn) throw new Error('Compiler not initialised');
  const ptr = compileFn(source);
  try {
    return JSON.parse(mod.UTF8ToString(ptr)) as CompileResult;
  } finally {
    mod._bnlang_free(ptr);   // always free, even if JSON.parse throws
  }
}
```

The `finally` block matters. Without it, a malformed JSON response leaks memory on every failed compile.

Call `initCompiler()` once at app start behind a splash screen. Module instantiation takes a few hundred milliseconds and should not happen on the first tap of Run.

Compilation is synchronous and fast enough to run on the JS thread. If profiling shows jank on low-end devices, move it behind `InteractionManager.runAfterInteractions`.

---

## 11. File structure

```
bnlang/
├── compiler/
│   ├── include/    token.h lexer.h ast.h parser.h semantic.h
│   │               codegen.h interp.h symtab.h error.h strbuf.h keywords.h
│   ├── src/        lexer.c parser.c ast.c semantic.c codegen.c interp.c
│   │               symtab.c error.c strbuf.c keywords.c json_out.c
│   ├── api/        bnlang_api.c
│   ├── cli/        main.c
│   └── Makefile
├── tests/
│   ├── cases/      NNN_name.bnl + NNN_name.expected.c
│   ├── errors/     eNN_name.bnl + eNN_name.expected.txt
│   ├── run_tests.sh
│   └── run_tests.js
├── scripts/        build_native.sh  build_wasm.sh
├── build/          (gitignored)
├── app/
│   ├── src/
│   │   ├── compiler/   bnlang.js  bridge.ts
│   │   ├── screens/    EditorScreen.tsx OutputScreen.tsx CCodeScreen.tsx
│   │   │               StagesScreen.tsx ReferenceScreen.tsx FilesScreen.tsx
│   │   ├── components/ CodeEditor.tsx ErrorList.tsx SymbolToolbar.tsx
│   │   ├── examples/   *.bnl
│   │   └── types.ts
│   └── App.tsx
├── web/            index.html  style.css
├── docs/           grammar.ebnf  keywords.md  architecture.md  report/
└── README.md
```

---

## 12. Testing

### 12.1 Golden-file tests

```bash
#!/bin/bash
pass=0; fail=0
for f in tests/cases/*.bnl; do
  exp="${f%.bnl}.expected.c"
  if ./build/bnlangc "$f" | diff -q - "$exp" > /dev/null; then
    pass=$((pass+1))
  else
    echo "FAIL: $f"; fail=$((fail+1))
  fi
done
echo "passed $pass, failed $fail"
```

Target: at least 30 positive cases and 20 error cases. Every time you fix a bug, add the case that caught it. An automated regression suite is straightforward to build and most student projects do not have one.

### 12.2 Emscripten build test

```js
// tests/run_tests.js — same cases, through the JS build
const createBNLang = require('../build/bnlang.js');
```

Running the same test files through both builds catches divergence between them.

### 12.3 Memory

```bash
valgrind --leak-check=full ./build/bnlangc tests/cases/001_hello.bnl
```

Run weekly. Also add a loop test that compiles the same source 500 times through the JS build and checks that memory does not grow, since this is exactly what a long app session does.

### 12.4 Device testing

Test on a low-end Android device (2 GB RAM), not only on an emulator. Check compile time, app startup time and memory after 50 compiles.

---

## 13. Performance targets

| Operation | Target | Notes |
|---|---|---|
| Compile 100 lines | < 500 ms | plain-JS Emscripten build, mid-range phone |
| Compiler module init | < 1000 ms | once at app start |
| Editor keystroke latency | < 50 ms | syntax highlighting must not block typing |
| Memory after 50 compiles | no upward trend | verifies state reset and freeing |

Syntax highlighting should be debounced by around 150 ms. Re-highlighting the whole document on every keystroke is the usual cause of laggy mobile editors.

---

## 14. Milestones

| Week | Deliverable | Done when |
|---|---|---|
| 1 | Emscripten hello-world proven inside RN; repo skeleton; `strbuf.c`, `error.c` | 10-line C function callable from RN |
| 2 | Lexer + CLI token dump | `--tokens` output correct on 10 files |
| 3 | Parser + AST + `--ast` dump | all grammar rules parse; panic-mode recovery works |
| 4 | Code generator | generated C compiles with `gcc` and runs correctly |
| 5 | Semantic analysis + Bangalish errors | all 7 checks in §4.4 implemented |
| 6 | Interpreter | `--run` produces correct output |
| 7 | Emscripten build + JSON API + Node tests | same results from both builds |
| 8 | RN app: editor, run, C view, errors | end-to-end on a real device |
| 9 | Stages screen, reference screen, examples, web page | feature complete |
| 10 | Evaluation study with students | data collected |
| 11 | Report and presentation | submitted |

Weeks 1 to 4 carry the real risk. If the generated C compiles and runs by end of week 4, the project is safe.

---

## 15. Technical risks

| Risk | Response |
|---|---|
| Hermes cannot load the Emscripten JS module | Week-1 spike; WebView fallback documented in §9.2 |
| Global state not reset between compiles | Single `reset_all()` at top of `bnlang_compile`; 500-compile loop test |
| AST memory leaks | Arena allocation, single free loop; weekly `valgrind` |
| `dekhao` format-string generation wrong for mixed types | Semantic analysis fills `inferred` on every argument node before codegen runs |
| Deep recursion overflows the stack | Cap nesting depth at 64 in the parser, report a clean error |
| Editor lag from syntax highlighting | Debounce 150 ms; consider a lightweight tokenizer in TS for highlighting only |

---

## 16. Points to emphasise in the report

These are the parts an examiner in a compiler course will look for. Make each one a named subsection with a code excerpt.

1. Hand-written lexer with an alias table and edit-distance keyword suggestion
2. Recursive-descent parser matching the EBNF one function per rule
3. Precedence handled by grammar layering, with the derivation shown for one expression
4. Panic-mode error recovery with a synchronisation set
5. Scoped symbol table and the seven semantic checks
6. AST design and the arena-based memory strategy
7. Code generation, including format-string synthesis for `dekhao`
8. Automated golden-file regression suite with pass/fail counts
9. Portability: one C source tree targeting native, Android, iOS and web
