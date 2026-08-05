# BNLang — Product Requirements Document (PRD)

| Field | Value |
|---|---|
| Project | BNLang: A Bangalish-to-C Compiler and Learning App |
| Document | PRD v1.0 |
| Course | Compiler Design |
| Status | Draft for review |
| Author | *(your name)* |
| Supervisor | *(supervisor name)* |

---

## 1. Summary

BNLang is a small programming language whose keywords are written in Bangalish (Bangla typed with English letters). A compiler written in C translates BNLang source into standard C source. The compiler is packaged inside an offline mobile application, so a student can type a program, see the generated C code next to it, and read error messages written in their own language.

The product is not a replacement for C. It is a bridge that a beginner uses for a few weeks and then leaves behind. Every design decision in this document follows from that.

---

## 2. Problem

First-year students in Bangladesh usually meet three difficulties at the same time in their first programming course:

1. **Unfamiliar keywords.** `if`, `while`, `printf` carry no meaning for a student with weak English.
2. **Unreadable errors.** `error: expected ';' before '}' token` gives a beginner no idea what to do next.
3. **No fast feedback loop.** Setting up a compiler on a laptop is a barrier. Many students only run code in a lab, once or twice a week.

The third point is why this is a mobile app. Almost every student has a phone; far fewer have a working development environment at home.

---

## 3. Goals and non-goals

### 3.1 Goals

- **G1** Let a beginner write a working program in under five minutes with no prior C knowledge.
- **G2** Always show the generated C code next to the BNLang code, so the student learns real C syntax passively.
- **G3** Report errors in Bangalish, with a line number and a concrete suggestion.
- **G4** Work fully offline on a mid-range Android phone.
- **G5** Demonstrate a complete compiler frontend (lexer, parser, AST, semantic analysis, code generation) for the course requirement.

### 3.2 Non-goals

- Not a general-purpose language. No modules, no structs, no dynamic memory in v1.
- Not a replacement for a C compiler. The generated C is meant to be readable, not optimised.
- No cloud sync, no accounts, no leaderboard, no gamification in v1.
- Not aiming to support Bangla script (Unicode) input in v1. Bangalish only.

### 3.3 Explicit design decision: operators stay as symbols

An earlier draft used word operators, for example `boro na soman` for `>=`. This is rejected. Word operators are longer to type, ambiguous to spell, and they break goal G2 because the student never sees `>=` until they look at the generated C.

Final rule: **keywords are translated, operators are not.**

```
jodi (boyosh >= 18) {
    dekhao("Tumi akta adult");
}
```

---

## 4. Target users

| Persona | Description | What they need |
|---|---|---|
| **Rafi, 18** | First-year CSE student, weak English, no laptop at home | Type a program on his phone, see it work, understand the error when it fails |
| **Nusrat, 19** | First-year student, has a laptop, struggles with syntax errors | Understand *why* her C program fails; uses BNLang to check her logic first |
| **Mr. Karim, lecturer** | Teaches Programming Fundamentals to 60 students | A tool he can point students to that does not need lab setup |
| **Examiner** | Evaluates the Compiler Design project | Clear evidence of a real compiler pipeline, tests, and documentation |

Primary user is Rafi. Where two requirements conflict, decide in his favour.

---

## 5. Product scope

### 5.1 Language features (v1)

| Feature | BNLang | Generated C |
|---|---|---|
| Integer variable | `shongkha x = 5;` | `int x = 5;` |
| Decimal variable | `doshomik pi = 3.14;` | `float pi = 3.14;` |
| Text variable | `lekha naam = "Rafi";` | `char naam[100] = "Rafi";` |
| Output | `dekhao("Hello");` | `printf("Hello");` |
| Input | `nao(x);` | `scanf("%d", &x);` |
| Condition | `jodi (x > 5) { }` | `if (x > 5) { }` |
| Else-if | `nahole jodi (x > 3) { }` | `else if (x > 3) { }` |
| Else | `nahole { }` | `else { }` |
| Loop (while) | `jotokkhon (x < 10) { }` | `while (x < 10) { }` |
| Loop (for) | `chalao (i = 0; i < 5; i = i + 1) { }` | `for (i = 0; i < 5; i++) { }` |
| Break | `thamo;` | `break;` |
| Function | `kaj jog(shongkha a, shongkha b) { ferot a + b; }` | `int jog(int a, int b) { return a + b; }` |
| Comment | `// ...` | `// ...` |

Operators supported: `+ - * / %`, `> < >= <= == !=`, `&& || !`, `=`.

Functions are included in v1 deliberately. Without them the language covers only the first three weeks of a course, which is too short a useful life.

### 5.2 Out of scope for v1

Arrays, pointers, structs, file I/O, `switch`, `do-while`, recursion depth guards, multi-file programs.

---

## 6. Functional requirements

### 6.1 Editor

| ID | Requirement | Priority |
|---|---|---|
| FR-01 | User can type and edit BNLang code in a text editor with line numbers | Must |
| FR-02 | Keywords, strings, numbers and comments are shown in different colours | Must |
| FR-03 | Pressing Enter keeps the indentation of the previous line | Should |
| FR-04 | A toolbar row gives one-tap insert for `{ } ( ) ; " =` (phone keyboards hide these) | Must |
| FR-05 | User can open a set of built-in example programs | Must |
| FR-06 | The current file is saved automatically to device storage | Must |
| FR-07 | User can create, rename and delete `.bnl` files | Should |

FR-04 is easy to overlook and matters a lot. Typing `{` on an Android keyboard takes three taps.

### 6.2 Compiler

| ID | Requirement | Priority |
|---|---|---|
| FR-10 | Compilation runs on the device with no network connection | Must |
| FR-11 | Compilation of a 100-line program completes in under 500 ms | Must |
| FR-12 | The compiler reports **all** errors found, not only the first | Must |
| FR-13 | Every error has a line number, a column, and a Bangalish message | Must |
| FR-14 | When an unknown word is close to a keyword, the compiler suggests the keyword | Should |
| FR-15 | The compiler accepts common alternate spellings of keywords | Should |

FR-15 detail: Bangalish has no fixed spelling. `jodi` / `zodi`, `dekhao` / `dekhaw`, `shongkha` / `songkha` must all be accepted. This is handled by an alias table in the lexer.

FR-14 detail: if the user writes `jdi`, the message should read
`Line 4: "jdi" chinte parlam na. Tumi ki "jodi" bolte cheyecho?`

### 6.3 Output

| ID | Requirement | Priority |
|---|---|---|
| FR-20 | Generated C code is shown next to (or one swipe from) the BNLang code | Must |
| FR-21 | Generated C is correctly indented and readable | Must |
| FR-22 | User can run the program and see its output inside the app | Must |
| FR-23 | User can copy the generated C code to clipboard | Must |
| FR-24 | User can view the token list produced by the lexer | Should |
| FR-25 | User can view the AST as an indented tree | Could |

FR-22 note: execution is a **must**, not a future enhancement. A student who never sees output will not stay engaged. Implementation is a tree-walking interpreter over the existing AST (see TRD section 8), not a real C runtime.

FR-24 and FR-25 exist mainly for the Compiler Design course. They show the internal stages and are worth marks, but a beginner will ignore them. Keep them on a separate tab.

### 6.4 Learning support

| ID | Requirement | Priority |
|---|---|---|
| FR-30 | A reference screen lists every keyword with its C equivalent and an example | Must |
| FR-31 | Tapping a keyword in the editor shows a short explanation | Could |
| FR-32 | Example programs are ordered from easy to hard | Should |

---

## 7. User flows

### 7.1 First launch

1. App opens directly on the editor with `hello.bnl` already loaded and filled with a working example.
2. User taps **Cholao** (Run).
3. Output panel shows `Hello, prithibi!`.
4. User swipes to the C tab and sees the equivalent C program.

No sign-up, no tutorial screen, no permission request. The first thing the user sees is working code.

### 7.2 Compile with an error

1. User edits code and taps **Cholao**.
2. Compilation fails. The error list appears below the editor.
3. Each error shows line number and Bangalish message.
4. Tapping an error scrolls the editor to that line and highlights it.
5. User fixes and taps **Cholao** again.

### 7.3 Learning the C equivalent

1. User writes a `jodi` block.
2. User opens the C tab.
3. The corresponding `if` block is visible with the same structure and indentation.

The two panes should look structurally similar. This is what makes the mapping obvious without any explanation text.

---

## 8. Screens

| Screen | Contents |
|---|---|
| **Editor** | Code area, line numbers, symbol toolbar, Run button, file name |
| **Output** | Program output, or the error list if compilation failed |
| **C Code** | Generated C, read-only, with a Copy button |
| **Stages** | Two sub-tabs: Tokens and AST (for course demonstration) |
| **Reference** | Keyword table, operator table, example programs |
| **Files** | List of saved `.bnl` files |

Editor, Output and C Code should be reachable by swiping. The others can sit behind a menu.

---

## 9. Success metrics

Measured during the evaluation study (section 10).

| Metric | Target |
|---|---|
| Time from app open to first successful program (new user) | Under 5 minutes |
| Students who can explain what the generated `if` statement does after 30 min use | 70% |
| Compile time, 100-line program, mid-range phone | Under 500 ms |
| Crash-free sessions | 99% |
| Error messages rated "understandable" by students | 80% |

---

## 10. Evaluation plan

A working app alone is usually not enough for a good project grade. The plan below turns the project into something with evidence behind it.

**Participants:** 15 to 20 first-year students who have had at most two weeks of C.

**Method:**

1. **Pre-test (10 min).** Five short questions: read a small C program and say what it prints.
2. **Session (30 min).** Students use BNLang to solve four tasks of increasing difficulty.
3. **Post-test (10 min).** Five equivalent C-reading questions, different values.
4. **Survey (5 min).** Five-point scale on: ease of writing, clarity of error messages, usefulness of the side-by-side C view.

**Data collected automatically in-app** (stored locally, exported as CSV):

- number of compile attempts per task
- number and type of errors per attempt
- time to first successful compile per task

**Analysis:** compare pre-test and post-test scores; report the most frequent error categories; report survey means.

The error-frequency data is useful twice. It supports the report, and it tells you which error messages need rewriting.

---

## 11. Release plan

### v0.1 — Compiler only (CLI)

Lexer, parser, AST, codegen. Runs on a laptop with `gcc`. No app.
*Exit criterion:* `./bnlangc hello.bnl` produces a C file that `gcc` compiles and runs.

### v0.2 — Semantic analysis and errors

Symbol table, undeclared variable detection, type mismatch, multiple-error reporting, Bangalish messages.

### v0.3 — Emscripten build

Compiler exposed as `bnlang_compile(source) -> JSON`. Tested from Node.js.

### v1.0 — Mobile app

Editor, side-by-side C, interpreter for execution, error list, reference screen, examples.

### v1.1 — Course extras

Token viewer, AST viewer, in-app usage logging for the evaluation study.

### Later (not in this course)

Arrays, pointers, `switch`, debug/step mode, export `.c` file, desktop version.

---

## 12. Risks

| Risk | Impact | Response |
|---|---|---|
| React Native's Hermes engine cannot run the compiler | Blocks the whole app | Emscripten compiles to plain JS (`-s WASM=0`), which Hermes runs. Test with a 10-line C file in week 1 before porting anything. |
| Spelling variation in Bangalish frustrates users | High | Alias table plus edit-distance suggestions (FR-14, FR-15) |
| Scope creep into arrays/pointers | Deadline miss | Feature freeze after v0.3. Everything else goes in "Future work". |
| App build breaks on demo day | Grade impact | The Emscripten build also runs in a browser. Keep a web page as backup demo. |
| Memory leaks across repeated compiles | Crashes after ~50 compiles | Reset all global state at entry to `bnlang_compile`; run `valgrind` on the CLI build weekly |

---

## 13. Open questions

1. Should the reference screen text be in Bangalish, English, or both? (Suggest both.)
2. Should the app allow editing the generated C directly? (Suggest no. It would make the app a C IDE, which is a different product.)
3. Minimum Android version. (Suggest Android 8, covers most low-end devices in use.)

---

## 14. Related work

The project should acknowledge and compare against existing work, because a reviewer will ask.

- **Hedy** (Felienne Hermans, TU Delft) — gradual programming language with translated keywords in many languages, targets Python, browser-based. Published research exists.
- **Citrine**, **Kalaam**, **ezhil** — non-English programming languages.

BNLang differs in four ways: it targets **C** rather than Python, it is **offline mobile** rather than browser-based, it is specific to **Bangalish**, and it **shows the generated target code** as a teaching device rather than hiding it.

*(Verify all of these before citing. Check current project pages and any peer-reviewed papers, and cite properly in the report.)*
