# `kagu` CLI Reference

`kagu` is the native command-line toolchain for BNLang (v2.1). It compiles BNLang source code into standard C, runs the system C compiler, provides diagnostics, and formats compiler stages for terminal or pipeline usage.

---

## Synopsis

```bash
kagu <subcommand> [flags] [file.bnl]
```

Invoking `kagu` with no arguments prints the general help listing and exits with code `2`.

---

## Subcommands

| Subcommand | Description | Arguments | Exit Codes |
|---|---|---|---|
| `run` | Compiles with system C compiler and runs the binary | `<file.bnl>` | `0`, `1`, `2`, `3`, `4`, or program exit status |
| `build` | Compiles BNLang and produces an executable binary | `<file.bnl> [-o <path>]` | `0`, `1`, `2`, `3`, `4` |
| `c` | Emits standard C source code to stdout or file | `<file.bnl> [-o <path>]` | `0`, `1`, `2` |
| `check` | Validates syntax and semantics; silent on success | `<file.bnl>` | `0` (success), `1` (errors), `2` |
| `tokens` | Prints token stream produced by lexer | `<file.bnl>` | `0`, `1`, `2` |
| `ast` | Prints abstract syntax tree dump | `<file.bnl>` | `0`, `1`, `2` |
| `json` | Emits complete compilation result as JSON | `<file.bnl>` | `0` (success), `1` (compile errors), `2` |
| `doctor` | Inspects system environment and locates C compiler | *(none)* | `0` (found), `3` (not found) |
| `version` | Prints BNLang and toolchain version | *(none)* | `0` |
| `help` | Displays general help or help for a specific subcommand | `[subcommand]` | `0` (or `2` if subcommand unknown) |

---

## Flags

Flags may appear before or after the subcommand or file argument.

| Flag | Description | Applicable Subcommands |
|---|---|---|
| `-o <path>` | Specifies the output destination path. When used with `c`, writes generated C to `<path>`. When used with `build`, sets the binary name. | `c`, `build` |
| `--no-color` | Disables ANSI terminal color formatting in error and diagnostic output. | `check`, `c`, `run`, `build`, `tokens`, `ast`, `json` |
| `--keep` | Preserves temporary files and directories created during compilation. | `run`, `build` |
| `--interp` | Executes code using the built-in tree-walking interpreter rather than invoking the external C compiler. In this mode, `nao()` reads from stdin all at once (split by whitespace), differing from real execution which performs interactive terminal I/O. | `run` |
| `--verbose` | Displays verbose diagnostics, including the underlying C compiler command line and invocation output. | `run`, `build` |

---

## Exit Codes

Exit codes conform to TRD v2 §9.3:

| Code | Meaning |
|:---:|---|
| `0` | **Success**: Operation completed without errors. |
| `1` | **BNLang Compile Errors**: Lexical, syntactic, or semantic errors in the user's source code. |
| `2` | **Usage / File Error**: Missing subcommand, unknown subcommand, unknown flag, file not found (K2), or invalid file extension (K3). |
| `3` | **No C Compiler**: System C compiler (`gcc`, `clang`, `cc`) could not be detected (K1). |
| `4` | **C Compiler Rejected C Code**: The host C compiler rejected the generated C source. This represents an internal compiler bug (K4). |
| `*` | **Program Exit Code**: When using `kagu run`, if execution starts, the user program's own exit status passes through. |

---

## Streams and Pipeline Usage

- **Artifacts on `stdout`**: Only the requested primary output appears on standard output:
  - `kagu c file.bnl` prints pure C source.
  - `kagu tokens file.bnl` prints the token table.
  - `kagu ast file.bnl` prints the AST text.
  - `kagu json file.bnl` prints JSON.
  - `kagu run file.bnl` connects user program standard streams (`stdin`, `stdout`, `stderr`) directly, supporting interactive keyboard input with `nao()`. When `--interp` is passed, input is read in bulk from `stdin`.
- **Diagnostics on `stderr`**: All compile errors, tool warnings, and usage messages go to standard error. This guarantees `kagu c file.bnl > out.c` creates a clean C file that can be compiled directly without manual editing.
- **Terminal Color Handling**: ANSI colors are automatically enabled when outputting to an interactive terminal, and automatically stripped when piped (e.g. `kagu check file.bnl | cat`) or when `--no-color` is supplied.

---

## Examples

```bash
# Compile and run a program
kagu run hello.bnl

# Emit generated C to stdout or save to file
kagu c hello.bnl
kagu c hello.bnl -o hello.c

# Check syntax and semantic validity
kagu check hello.bnl

# Inspect compiler frontend stages
kagu tokens hello.bnl
kagu ast hello.bnl
kagu json hello.bnl

# Check compiler setup
kagu doctor

# Display help
kagu help
kagu help run
```
