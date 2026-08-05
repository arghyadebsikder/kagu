# BNLang — Ticket Index

45 tickets across 9 phases. Work them in order. Tick the box only after you have run the manual test yourself and seen the expected output.

**Two tickets matter more than the rest:**

- **T-002** must be done first. It is the only ticket that can invalidate the whole architecture, and it takes one day.
- **T-042** is the halfway point. When the generated C compiles and runs, the project is past its real risk.

---

## Phase 0 — Setup (`tickets/PHASE-0-2.md`)

- [ ] T-001 Repository skeleton and build scripts
- [ ] T-002 ⚠️ Emscripten + Hermes spike — **do this first**

## Phase 1 — Foundation

- [ ] T-010 String buffer
- [ ] T-011 Error list
- [ ] T-012 Keyword table with aliases and suggestions

## Phase 2 — Lexer

- [ ] T-020 Token type and lexer core
- [ ] T-021 Lexer: numbers, strings, comments
- [ ] T-022 Lexer: identifiers, keywords, operators
- [ ] T-023 CLI token dump

## Phase 3 — Parser and AST (`tickets/PHASE-3-4.md`)

- [ ] T-030 AST node type and arena
- [ ] T-031 Parser: expressions with precedence
- [ ] T-032 Parser: statements
- [ ] T-033 Parser: declarations and functions
- [ ] T-034 Panic-mode error recovery
- [ ] T-035 CLI AST dump and depth guard

## Phase 4 — Code generation

- [ ] T-040 Codegen: expressions
- [ ] T-041 Codegen: statements and indentation
- [ ] T-042 ⭐ Codegen: program structure and functions — **milestone**
- [ ] T-043 Codegen: printf format string synthesis
- [ ] T-044 Golden-file test harness

## Phase 5 — Semantic analysis (`tickets/PHASE-5-7.md`)

- [ ] T-050 Symbol table with scopes
- [ ] T-051 Undeclared and redeclared variables
- [ ] T-052 Type checking
- [ ] T-053 Function checks
- [ ] T-054 Control-flow checks and message review

## Phase 6 — Interpreter

- [ ] T-060 Value type and environment
- [ ] T-061 Interpreter: expressions and statements
- [ ] T-062 Interpreter: functions and input

## Phase 7 — Emscripten packaging

- [ ] T-070 JSON output
- [ ] T-071 API entry point and state reset
- [ ] T-072 Emscripten build and Node test runner
- [ ] T-073 Web page (backup demo)

## Phase 8 — Mobile app (`tickets/PHASE-8-9.md`)

- [ ] T-080 App skeleton, bridge, and types
- [ ] T-081 Editor screen
- [ ] T-082 Run, output, and error list
- [ ] T-083 C code view
- [ ] T-084 Syntax highlighting
- [ ] T-085 File management and autosave
- [ ] T-086 Examples and reference screen
- [ ] T-087 Stages screen (tokens and AST)

## Phase 9 — Course extras

- [ ] T-090 Usage logging for the evaluation study
- [ ] T-091 Performance pass on a low-end device
- [ ] T-092 Evaluation study
- [ ] T-093 Report and presentation

---

## Suggested schedule (11 weeks)

| Week | Tickets |
|---|---|
| 1 | T-001, T-002, T-010, T-011, T-012 |
| 2 | T-020 to T-023 |
| 3 | T-030 to T-035 |
| 4 | T-040 to T-044 |
| 5 | T-050 to T-054 |
| 6 | T-060 to T-062 |
| 7 | T-070 to T-073 |
| 8 | T-080 to T-083 |
| 9 | T-084 to T-087 |
| 10 | T-090, T-091, T-092 |
| 11 | T-093 |

Week 1 looks light but includes the spike, which can consume the whole week if Hermes gives trouble. That is fine — it is the right week to lose.

---

## How to use a ticket with a coding agent

1. Give the agent `AGENTS.md` first (most tools read it automatically if it's in the repo root).
2. Paste the **Prompt** block from the ticket.
3. When it says it's finished, run the **Manual test** yourself. Do not trust "all tests pass" without seeing the output.
4. Run `./tests/run_tests.sh` to check for regressions in earlier tickets.
5. Run `valgrind` if the ticket touches C.
6. Commit with the ticket ID in the message.

If the agent starts adding features that are not in the ticket — arrays, `switch`, a hash table for the symbol table — stop it and point at the "What to do when the spec is unclear" section of `AGENTS.md`. Scope creep is the main deadline risk on this project.

---

## Standing rules

- Every bug fix adds a test case in the same commit.
- Every ticket that touches C gets a valgrind run.
- Every new global variable gets added to `reset_all()` in the same commit.
- Never change `-s WASM=0` or `-s DYNAMIC_EXECUTION=0` in the emcc flags.
- Keep the web version working. It is your presentation-day backup.
